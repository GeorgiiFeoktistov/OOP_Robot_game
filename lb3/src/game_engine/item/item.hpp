#pragma once

#include <string>

enum class ItemType {
    kHealthPotion = 0,
    kEnergyDrink = 1,
    kAttackBooster = 2
};

struct Item {
    ItemType type;
    int value;
};