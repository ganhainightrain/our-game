// 由王梓秋在ai辅助下完成。
#pragma once
#include "combat.h"
#include <cmath>
#include <iostream>
#include <string>
#include <vector>
extern int checks, failures;
#define CHECK(expr) do { ++checks; if (!(expr)) { ++failures; std::cout << "FAIL " << __FILE__ << ':' << __LINE__ << " " #expr "\n"; } } while (0)
inline bool Near(float a, float b, float eps = 0.01f) { return std::fabs(a - b) < eps; }
struct TestMap {
    std::vector<std::string> cells;
    std::vector<const char*> rows;
    TestMap(int w = 40, int h = 20) : cells(h, std::string(w, '.')) {
        for (int y = 0; y < h; ++y) cells[y][0] = cells[y][w-1] = '#';
        cells[0] = cells[h-1] = std::string(w, '#');
    }
    TileMapView View() {
        rows.clear(); for (const auto& s : cells) rows.push_back(s.c_str());
        return {static_cast<int>(cells[0].size()), static_cast<int>(cells.size()), rows.data()};
    }
};
void PhysicsTests();
void PlayerTests();
void CombatTests();
