# windows-clang-toolchain.cmake
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)

set(LLVM_MINGW_ROOT /home/Benj1/Documents/Github/File-Organiser/llvmB)
set(CMAKE_C_COMPILER   ${LLVM_MINGW_ROOT}/bin/clang)
set(CMAKE_CXX_COMPILER ${LLVM_MINGW_ROOT}/bin/clang++)
set(CMAKE_RC_COMPILER  ${LLVM_MINGW_ROOT}/bin/llvm-rc)

# Tell Clang to target Windows and to use the cross sysroot
set(CMAKE_C_COMPILER_TARGET   x86_64-w64-windows-gnu)
set(CMAKE_CXX_COMPILER_TARGET x86_64-w64-windows-gnu)
set(CMAKE_SYSROOT             ${LLVM_MINGW_ROOT}/x86_64-w64-windows-gnu)

# Use the LLVM linker instead of the host linker
set(CMAKE_EXE_LINKER_FLAGS "-fuse-ld=lld")
