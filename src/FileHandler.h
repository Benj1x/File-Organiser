#include <iostream>
#include <ctime>
#include <fstream>
#include "FileCard.h"
#include <cmath>
#include <sstream>
#include <iomanip>
using namespace std;


void openFileOs(std::string path);
void revealFileOs(std::string path);

int caller();
void loadFiles(juce::File test, juce::OwnedArray<FileCard>& fileCards);
juce::String resoloution(juce::int64 size);