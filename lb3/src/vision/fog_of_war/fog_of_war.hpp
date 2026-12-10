#pragma once
#include <vector>

struct FogOfWar {
    std::vector<bool> explored;
    std::vector<bool> visible;

    FogOfWar(int h, int w);
    void update(int h, int w);
};