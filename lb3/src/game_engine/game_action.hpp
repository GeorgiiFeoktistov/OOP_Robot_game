#pragma once

class Unit;

enum class UnitType {
    kRobot,
    kFactory
};

enum class GameActionType {
    kNoAction,
    kSpawnUnit,
    kAttackAction,
    kHealAction
};

struct GameAction {
    GameActionType type_;
    
    int data_ = 1;
    UnitType unit_type_ = UnitType::kRobot;
};