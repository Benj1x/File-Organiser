#include <iostream>
#include <ctime>
#include <fstream>
#include <exiv2/exiv2.hpp>
#include "FileHandler.h"

using namespace std;

int caller()
{
    openFileOs("/var/home/benj1/Downloads/525078777_18047601773624089_8512635063527737968_n.jpg");
    return 0;
}

void openFileOs(std::string path) {
    #ifdef _WIN32
        std::string command = "start \"\" \"" + path + "\"";
    #elif __APPLE__
        std::string command = "open \"" + path + "\"";
    #else
    // Linux / BSD / other Unix
    std::string command = "xdg-open \"" + path + "\"";
#endif
    std::system(command.c_str());

    return;       
}