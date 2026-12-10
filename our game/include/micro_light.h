#pragma once
#include <string>

// An empty path selects the built-in Micro Light level.
int RunMicroLight(int argc, char** argv, const std::string& levelPath = {});
