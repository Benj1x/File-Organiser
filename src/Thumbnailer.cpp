// SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "Thumbnailer.h"
#include "PathUtils.h"
#include <cmath>
#include <cstring>
#include <juce_cryptography/juce_cryptography.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <mutex>

#if FILEORGANISER_HAVE_FFMPEG
extern "C"
{
 #include <libavcodec/avcodec.h>
 #include <libavformat/avformat.h>
 #include <libavutil/display.h>
 #include <libavutil/imgutils.h>
 #include <libswscale/swscale.h>
}
#endif

#if JUCE_WINDOWS
 #include <windows.h>
 #include <shlobj.h>
 #include <shobjidl.h>
#endif

#if FILEORGANISER_HAVE_POPPLER
 #include <poppler-document.h>
 #include <poppler-image.h>
 #include <poppler-page-renderer.h>
 #include <poppler-page.h>
#endif

namespace
{
    bool hasExtension (const juce::String& ext, std::initializer_list<const char*> list)
    {
        for (auto* e : list)
            if (ext == e)
                return true;
        return false;
    }

    bool isTextExtension (const juce::String& ext)
    {
        return hasExtension (ext, { "txt", "md", "markdown", "rst", "log", "csv", "tsv", "json", "xml", "yaml", "yml",
                                    "toml", "ini", "cfg", "conf", "c", "cc", "cpp", "cxx", "h", "hh", "hpp", "hxx",
                                    "py", "js", "mjs", "ts", "tsx", "jsx", "java", "kt", "cs", "rs", "go", "rb", "php",
                                    "lua", "sh", "bash", "zsh", "fish", "ps1", "bat", "cmake", "html", "htm", "css",
                                    "scss", "sql", "tex", "gitignore", "dockerfile", "makefile" });
    }

    juce::Image scaledToFit (int srcW, int srcH, int maxSize, int& outW, int& outH)
    {
        const double scale = juce::jmin (1.0, (double) maxSize / juce::jmax (srcW, srcH));
        outW = juce::jmax (1, juce::roundToInt (srcW * scale));
        outH = juce::jmax (1, juce::roundToInt (srcH * scale));
        return juce::Image (juce::Image::ARGB, outW, outH, true, juce::SoftwareImageType());
    }

    //==========================================================================
    // freedesktop thumbnail cache

    juce::File thumbnailCacheDir()
    {
        if (auto* xdg = std::getenv ("XDG_CACHE_HOME"); xdg != nullptr && *xdg != 0)
            return juce::File (juce::String::fromUTF8 (xdg)).getChildFile ("thumbnails");

        return juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile (".cache/thumbnails");
    }

    /** file:// URI encoded the way Qt/GLib do, which is what the cache is keyed by. */
    juce::String fileUri (const juce::File& file)
    {
        static const char* keep = "/!$&'()*+,;=:@~-._";
        juce::String uri ("file://");
        const auto utf8 = file.getFullPathName().toStdString();

        for (unsigned char c : utf8)
        {
            if (juce::CharacterFunctions::isLetterOrDigit ((char) c) && c < 0x80)
                uri << (char) c;
            else if (std::strchr (keep, (int) c) != nullptr && c != 0)
                uri << (char) c;
            else
                uri << '%' << juce::String::toHexString ((int) c).toUpperCase().paddedLeft ('0', 2);
        }
        return uri;
    }

    /** Reads a PNG text chunk value (tEXt or uncompressed iTXt) by keyword. */
    juce::String pngTextValue (const juce::MemoryBlock& png, const char* wantedKey)
    {
        auto* d = static_cast<const juce::uint8*> (png.getData());
        const size_t size = png.getSize();
        size_t pos = 8; // PNG signature

        while (pos + 8 <= size)
        {
            const auto length = (size_t) juce::ByteOrder::bigEndianInt (d + pos);
            const juce::String type ((const char*) d + pos + 4, 4);
            if (pos + 12 + length > size || type == "IDAT" || type == "IEND")
                break;

            if (type == "tEXt" || type == "iTXt")
            {
                const char* body = (const char*) d + pos + 8;
                const juce::String key (body, strnlen (body, length));
                if (key == wantedKey)
                {
                    size_t valueStart = (size_t) key.length() + 1;
                    if (type == "iTXt") // compression flag, method, language\0, translated keyword\0
                    {
                        valueStart += 2;
                        for (int nulls = 0; valueStart < length && nulls < 2; ++valueStart)
                            if (body[valueStart] == 0)
                                ++nulls;
                    }
                    if (valueStart <= length)
                        return juce::String::fromUTF8 (body + valueStart, (int) (length - valueStart));
                }
            }
            pos += 12 + length;
        }
        return {};
    }

   #if FILEORGANISER_HAVE_FFMPEG
    //==========================================================================
    // FFmpeg helpers

    struct FormatContext
    {
        AVFormatContext* ctx = nullptr;
        ~FormatContext() { if (ctx != nullptr) avformat_close_input (&ctx); }
    };

    struct CodecContext
    {
        AVCodecContext* ctx = nullptr;
        ~CodecContext() { avcodec_free_context (&ctx); }
    };

    int rotationToOrientation (double degreesCounterClockwise)
    {
        // av_display_rotation_get() returns the counter-clockwise rotation to undo.
        const int r = ((int) std::lround (-degreesCounterClockwise) % 360 + 360) % 360;
        switch (r)
        {
            case 90:  return 6; // rotate clockwise
            case 180: return 3;
            case 270: return 8; // rotate counter-clockwise
            default:  return 1;
        }
    }

    int streamOrientation (const AVStream* stream)
    {
       #if LIBAVCODEC_VERSION_INT >= AV_VERSION_INT(60, 31, 102)
        const auto* side = av_packet_side_data_get (stream->codecpar->coded_side_data,
                                                    stream->codecpar->nb_coded_side_data,
                                                    AV_PKT_DATA_DISPLAYMATRIX);
        if (side != nullptr && side->size >= 9 * sizeof (int32_t))
            return rotationToOrientation (av_display_rotation_get (reinterpret_cast<const int32_t*> (side->data)));
       #else
        juce::ignoreUnused (stream);
       #endif
        return 1;
    }

    juce::Image frameToImage (const AVFrame* frame, int maxSize)
    {
        int w = 0, h = 0;
        auto image = scaledToFit (frame->width, frame->height, maxSize, w, h);

        auto* sws = sws_getContext (frame->width, frame->height, (AVPixelFormat) frame->format,
                                    w, h, AV_PIX_FMT_BGRA, SWS_BICUBIC, nullptr, nullptr, nullptr);
        if (sws == nullptr)
            return {};

        // swscale's SIMD paths write whole blocks of pixels and can run past the
        // end of each row (e.g. a 460 px wide video), so never let it write into
        // JUCE's tightly-packed bitmap directly: convert into a padded FFmpeg
        // buffer first, then copy the visible pixels across.
        uint8_t* dst[4] = {};
        int dstStride[4] = {};
        if (av_image_alloc (dst, dstStride, w, h, AV_PIX_FMT_BGRA, 64) < 0)
        {
            sws_freeContext (sws);
            return {};
        }

        const int scaledRows = sws_scale (sws, frame->data, frame->linesize, 0, frame->height, dst, dstStride);
        sws_freeContext (sws);

        if (scaledRows > 0)
        {
            // JUCE ARGB images are stored as BGRA bytes on little-endian machines.
            juce::Image::BitmapData bitmap (image, juce::Image::BitmapData::writeOnly);
            const auto rowBytes = (size_t) w * 4;
            for (int y = 0; y < juce::jmin (h, scaledRows); ++y)
                std::memcpy (bitmap.getLinePointer (y), dst[0] + (size_t) y * (size_t) dstStride[0], rowBytes);
        }

        av_freep (&dst[0]);
        return scaledRows > 0 ? image : juce::Image();
    }

    void initialiseFFmpegLogging()
    {
        static std::once_flag once;
        std::call_once (once, [] { av_log_set_level (AV_LOG_QUIET); });
    }
   #endif

   #if JUCE_WINDOWS
    //==========================================================================
    // Windows Explorer thumbnails

    juce::Image imageFromHBitmap (HBITMAP bitmap)
    {
        BITMAP info {};
        if (GetObject (bitmap, sizeof (info), &info) == 0 || info.bmWidth <= 0 || info.bmHeight == 0)
            return {};

        const int w = info.bmWidth, h = std::abs (info.bmHeight);
        BITMAPINFO bmi {};
        bmi.bmiHeader.biSize = sizeof (BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = w;
        bmi.bmiHeader.biHeight = -h; // top-down rows
        bmi.bmiHeader.biPlanes = 1;
        bmi.bmiHeader.biBitCount = 32;
        bmi.bmiHeader.biCompression = BI_RGB;

        juce::Image image (juce::Image::ARGB, w, h, true, juce::SoftwareImageType());
        juce::Image::BitmapData data (image, juce::Image::BitmapData::writeOnly);

        std::vector<juce::uint8> pixels ((size_t) w * (size_t) h * 4);
        HDC dc = GetDC (nullptr);
        const int rows = GetDIBits (dc, bitmap, 0, (UINT) h, pixels.data(), &bmi, DIB_RGB_COLORS);
        ReleaseDC (nullptr, dc);
        if (rows == 0)
            return {};

        // Thumbnails without transparency report alpha 0 everywhere; treat them as opaque.
        bool anyAlpha = false;
        for (size_t i = 3; i < pixels.size() && ! anyAlpha; i += 4)
            anyAlpha = pixels[i] != 0;

        for (int y = 0; y < h; ++y)
        {
            auto* src = pixels.data() + (size_t) y * (size_t) w * 4;
            auto* dst = data.getLinePointer (y);
            std::memcpy (dst, src, (size_t) w * 4); // BGRA, same layout as JUCE ARGB
            if (! anyAlpha)
                for (int x = 0; x < w; ++x)
                    dst[x * 4 + 3] = 255;
        }
        return image;
    }
   #endif

    //==========================================================================
    // Text / SVG (message thread)

    juce::Image renderTextPage (const juce::String& text, int maxSize)
    {
        const int h = maxSize, w = juce::roundToInt (maxSize * 0.77f);
        juce::Image image (juce::Image::ARGB, w, h, true);
        juce::Graphics g (image);

        g.fillAll (juce::Colour (0xFFF4F1FA));

        const float fontSize = (float) h / 30.0f;
        g.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), fontSize, juce::Font::plain));
        g.setColour (juce::Colour (0xFF2A2140));

        const float margin = fontSize * 1.2f;
        float y = margin;
        for (auto& line : juce::StringArray::fromLines (text))
        {
            if (y > (float) h - margin)
                break;
            g.drawText (line.replace ("\t", "    "), juce::Rectangle<float> (margin, y, (float) w - 2 * margin, fontSize * 1.3f),
                        juce::Justification::centredLeft, false);
            y += fontSize * 1.35f;
        }
        return image;
    }

    juce::Image renderSvg (const juce::String& svg, int maxSize)
    {
        auto xml = juce::XmlDocument::parse (svg);
        if (xml == nullptr)
            return {};

        auto drawable = juce::Drawable::createFromSVG (*xml);
        if (drawable == nullptr)
            return {};

        auto bounds = drawable->getDrawableBounds();
        if (bounds.isEmpty())
            return {};

        int w = 0, h = 0;
        auto image = scaledToFit (juce::roundToInt (bounds.getWidth() * 4), juce::roundToInt (bounds.getHeight() * 4), maxSize, w, h);
        juce::Graphics g (image);
        drawable->drawWithin (g, image.getBounds().toFloat(), juce::RectanglePlacement::centred, 1.0f);
        return image;
    }

    /** Reads the start of a text file; empty if it looks binary. */
    juce::String readTextSnippet (const juce::File& file)
    {
        juce::FileInputStream in (file);
        if (! in.openedOk())
            return {};

        juce::MemoryBlock block;
        in.readIntoMemoryBlock (block, 8192);
        auto* data = static_cast<const char*> (block.getData());
        size_t size = block.getSize();

        if (size == 0 || std::memchr (data, 0, size) != nullptr)
            return {};

        // Cut at the last newline so a multi-byte character is never split.
        if (size == 8192)
            for (size_t i = size; i-- > 0;)
                if (data[i] == '\n')
                {
                    size = i;
                    break;
                }

        if (! juce::CharPointer_UTF8::isValidString (data, (int) size))
        {
            std::string ascii (data, size);
            for (auto& c : ascii)
                if ((unsigned char) c >= 0x80)
                    c = '?';
            return juce::String (ascii);
        }

        return juce::String::fromUTF8 (data, (int) size);
    }
}

//==============================================================================
juce::Image Thumbnailer::downscale (const juce::Image& img, int maxSize)
{
    const int longest = juce::jmax (img.getWidth(), img.getHeight());
    if (! img.isValid() || longest <= maxSize)
        return img;

    const double scale = (double) maxSize / longest;
    return img.rescaled (juce::jmax (1, juce::roundToInt (img.getWidth() * scale)),
                         juce::jmax (1, juce::roundToInt (img.getHeight() * scale)),
                         juce::Graphics::highResamplingQuality);
}

juce::Image Thumbnailer::applyOrientation (const juce::Image& src, int orientation)
{
    if (orientation <= 1 || orientation > 8 || ! src.isValid())
        return src;

    const float w = (float) src.getWidth(), h = (float) src.getHeight();
    const bool swapsAxes = orientation >= 5;
    juce::AffineTransform t;

    switch (orientation)
    {
        case 2: t = juce::AffineTransform::scale (-1.0f, 1.0f).translated (w, 0); break;
        case 3: t = juce::AffineTransform::rotation (juce::MathConstants<float>::pi).translated (w, h); break;
        case 4: t = juce::AffineTransform::scale (1.0f, -1.0f).translated (0, h); break;
        case 5: t = juce::AffineTransform::rotation (juce::MathConstants<float>::halfPi).scaled (-1.0f, 1.0f); break;
        case 6: t = juce::AffineTransform::rotation (juce::MathConstants<float>::halfPi).translated (h, 0); break;
        case 7: t = juce::AffineTransform::rotation (-juce::MathConstants<float>::halfPi).scaled (-1.0f, 1.0f).translated (h, w); break;
        case 8: t = juce::AffineTransform::rotation (-juce::MathConstants<float>::halfPi).translated (0, w); break;
        default: break;
    }

    juce::Image out (juce::Image::ARGB, swapsAxes ? src.getHeight() : src.getWidth(),
                     swapsAxes ? src.getWidth() : src.getHeight(), true, juce::SoftwareImageType());
    juce::Graphics g (out);
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImageTransformed (src, t);
    return out;
}

//==============================================================================
juce::String Thumbnailer::systemCacheFileName (const juce::File& file)
{
    return juce::MD5 (fileUri (file).toUTF8()).toHexString() + ".png";
}

juce::Image Thumbnailer::fromSystemCache (const juce::File& file, int maxSize)
{
   #if JUCE_LINUX || JUCE_BSD
    const auto name = systemCacheFileName (file);
    const auto cache = thumbnailCacheDir();
    const auto fileMTime = file.getLastModificationTime().toMilliseconds() / 1000;

    // Prefer the size closest to what we need, larger first.
    juce::StringArray sizes { "x-large", "xx-large", "large", "normal" };
    if (maxSize <= 256)
        sizes = { "large", "x-large", "xx-large", "normal" };

    for (auto& size : sizes)
    {
        auto thumb = cache.getChildFile (size).getChildFile (name);
        if (! thumb.existsAsFile())
            continue;

        juce::MemoryBlock png;
        if (! thumb.loadFileAsData (png))
            continue;

        // The spec requires Thumb::MTime; skip thumbnails of an older version of the file.
        const auto mtime = pngTextValue (png, "Thumb::MTime");
        if (mtime.isNotEmpty() && (juce::int64) mtime.getDoubleValue() != fileMTime)
            continue;

        auto image = juce::ImageFileFormat::loadFrom (png.getData(), png.getSize());
        if (image.isValid())
            return downscale (image, maxSize);
    }
   #elif JUCE_WINDOWS
    // Ask Explorer's thumbnail providers (the same previews Explorer shows,
    // served from its thumbnail cache when available).
    const HRESULT init = CoInitializeEx (nullptr, COINIT_MULTITHREADED);
    juce::Image image;

    IShellItemImageFactory* factory = nullptr;
    if (SUCCEEDED (SHCreateItemFromParsingName (file.getFullPathName().toWideCharPointer(), nullptr,
                                                IID_PPV_ARGS (&factory))))
    {
        HBITMAP bitmap = nullptr;
        // SIIGBF_THUMBNAILONLY: don't fall back to the generic file-type icon.
        if (SUCCEEDED (factory->GetImage ({ maxSize, maxSize }, (SIIGBF) (SIIGBF_BIGGERSIZEOK | SIIGBF_THUMBNAILONLY), &bitmap)))
        {
            image = downscale (imageFromHBitmap (bitmap), maxSize);
            DeleteObject (bitmap);
        }
        factory->Release();
    }

    if (SUCCEEDED (init))
        CoUninitialize();
    return image;
   #else
    juce::ignoreUnused (file, maxSize);
   #endif
    return {};
}

juce::Image Thumbnailer::fromMedia (const juce::File& file, int maxSize)
{
   #if ! FILEORGANISER_HAVE_FFMPEG
    juce::ignoreUnused (file, maxSize);
    return {};
   #else
    initialiseFFmpegLogging();

    FormatContext format;
    if (avformat_open_input (&format.ctx, file.getFullPathName().toRawUTF8(), nullptr, nullptr) < 0)
        return {};
    if (avformat_find_stream_info (format.ctx, nullptr) < 0)
        return {};

    // Audio files (and some videos) carry cover art as an "attached picture".
    for (unsigned i = 0; i < format.ctx->nb_streams; ++i)
    {
        const auto* stream = format.ctx->streams[i];
        if ((stream->disposition & AV_DISPOSITION_ATTACHED_PIC) != 0 && stream->attached_pic.size > 0)
        {
            auto cover = juce::ImageFileFormat::loadFrom (stream->attached_pic.data, (size_t) stream->attached_pic.size);
            if (cover.isValid())
                return downscale (cover, maxSize);
        }
    }

    const AVCodec* codec = nullptr;
    const int videoIndex = av_find_best_stream (format.ctx, AVMEDIA_TYPE_VIDEO, -1, -1, &codec, 0);
    if (videoIndex < 0 || codec == nullptr)
        return {};

    auto* stream = format.ctx->streams[videoIndex];
    CodecContext decoder;
    decoder.ctx = avcodec_alloc_context3 (codec);
    if (decoder.ctx == nullptr || avcodec_parameters_to_context (decoder.ctx, stream->codecpar) < 0)
        return {};
    decoder.ctx->thread_count = 1; // several thumbnails decode in parallel already
    if (avcodec_open2 (decoder.ctx, codec, nullptr) < 0)
        return {};

    // Skip intros / black first frames: seek ~10% in (at most 30 s).
    if (format.ctx->duration > 0)
    {
        const auto target = juce::jmin (format.ctx->duration / 10, (int64_t) 30 * AV_TIME_BASE);
        av_seek_frame (format.ctx, -1, target, AVSEEK_FLAG_BACKWARD);
    }

    AVPacket* packet = av_packet_alloc();
    AVFrame* frame = av_frame_alloc();
    juce::Image result;

    for (int packets = 0; packets < 600 && ! result.isValid(); ++packets)
    {
        const bool endOfFile = av_read_frame (format.ctx, packet) < 0;
        if (! endOfFile && packet->stream_index != videoIndex)
        {
            av_packet_unref (packet);
            continue;
        }

        avcodec_send_packet (decoder.ctx, endOfFile ? nullptr : packet);
        av_packet_unref (packet);

        if (avcodec_receive_frame (decoder.ctx, frame) == 0)
            result = frameToImage (frame, maxSize);

        if (endOfFile)
            break;
    }

    av_frame_free (&frame);
    av_packet_free (&packet);
    return applyOrientation (result, streamOrientation (stream));
   #endif
}

bool Thumbnailer::isPdfSupported()
{
   #if FILEORGANISER_HAVE_POPPLER
    return true;
   #else
    return false;
   #endif
}

juce::Image Thumbnailer::fromPdf (const juce::File& file, int maxSize)
{
   #if FILEORGANISER_HAVE_POPPLER
    // Poppler has some global state; render one PDF at a time to be safe.
    static std::mutex popplerLock;
    std::lock_guard<std::mutex> lock (popplerLock);

    static std::once_flag once;
    std::call_once (once, [] { poppler::set_debug_error_function ([] (const std::string&, void*) {}, nullptr); });

    std::unique_ptr<poppler::document> doc (poppler::document::load_from_file (toLibraryPath (file)));
    if (doc == nullptr || doc->is_locked() || doc->pages() < 1)
        return {};

    std::unique_ptr<poppler::page> page (doc->create_page (0));
    if (page == nullptr)
        return {};

    const auto rect = page->page_rect(); // in points (72 dpi)
    const double longest = juce::jmax (rect.width(), rect.height());
    if (longest <= 0)
        return {};
    const double dpi = 72.0 * maxSize / longest;

    poppler::page_renderer renderer;
    renderer.set_render_hint (poppler::page_renderer::antialiasing, true);
    renderer.set_render_hint (poppler::page_renderer::text_antialiasing, true);
    renderer.set_image_format (poppler::image::format_argb32);

    auto rendered = renderer.render_page (page.get(), dpi, dpi);
    if (! rendered.is_valid() || rendered.width() <= 0 || rendered.height() <= 0)
        return {};

    // Both use native-endian 32-bit premultiplied ARGB, so rows can be copied as-is.
    juce::Image image (juce::Image::ARGB, rendered.width(), rendered.height(), false, juce::SoftwareImageType());
    {
        juce::Image::BitmapData bitmap (image, juce::Image::BitmapData::writeOnly);
        const auto rowBytes = (size_t) rendered.width() * 4;
        for (int y = 0; y < rendered.height(); ++y)
            std::memcpy (bitmap.getLinePointer (y), rendered.const_data() + (size_t) y * (size_t) rendered.bytes_per_row(), rowBytes);
    }
    return image;
   #else
    juce::ignoreUnused (file, maxSize);
    return {};
   #endif
}

//==============================================================================
Thumbnailer::Result Thumbnailer::create (const juce::File& file, int maxSize)
{
    Result result;
    result.image = fromSystemCache (file, maxSize);
    if (result.image.isValid())
        return result;

    const auto ext = file.getFileExtension().trimCharactersAtStart (".").toLowerCase();

    if (hasExtension (ext, { "mp4", "m4v", "mov", "mkv", "avi", "webm", "wmv", "flv", "mpg", "mpeg", "3gp", "ts", "mts",
                             "mp3", "flac", "m4a", "ogg", "opus", "aac", "wma", "wav", "aiff" }))
    {
        result.image = fromMedia (file, maxSize);
    }
    else if (ext == "pdf")
    {
        result.image = fromPdf (file, maxSize);
    }
    else if (ext == "svg" && file.getSize() < 4 * 1024 * 1024)
    {
        result.deferred = { Deferred::Type::Svg, file.loadFileAsString() };
    }
    else if (isTextExtension (ext) || (ext.isEmpty() && file.getSize() < 1024 * 1024))
    {
        if (auto text = readTextSnippet (file); text.trim().isNotEmpty())
            result.deferred = { Deferred::Type::Text, text };
    }

    return result;
}

juce::Image Thumbnailer::renderDeferred (const Deferred& deferred, int maxSize)
{
    JUCE_ASSERT_MESSAGE_THREAD

    switch (deferred.type)
    {
        case Deferred::Type::Text: return renderTextPage (deferred.content, maxSize);
        case Deferred::Type::Svg:  return renderSvg (deferred.content, maxSize);
        case Deferred::Type::None:
        default:                   return {};
    }
}
