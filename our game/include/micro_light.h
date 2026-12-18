// 由李松原完成。
#pragma once
#include <string>

struct LevelData;
int RunMicroLight(int argc, char** argv, const std::string& levelPath = {},
                  const LevelData* preview = nullptr);
