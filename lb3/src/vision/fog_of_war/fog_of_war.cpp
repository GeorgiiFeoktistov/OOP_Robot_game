#include "fog_of_war.hpp"

FogOfWar::FogOfWar(int h, int w) {
    update(h, w);
}

void FogOfWar::update(int h, int w) {
    explored.resize(h * w, false);
    visible.resize(h * w, false);
}