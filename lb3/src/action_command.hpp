#pragma once

enum class ActionCommandType {
    kNone,
    kBump,
    kUseAbility,
    kBuildingProcess,
    kUseItem,
    kChooseUpgrade,
    kEndTurn
};

struct ActionCommand {
    ActionCommandType type_ = ActionCommandType::kNone;

    int id_actor = -1;

    int target_h_ = -1;
    int target_w_ = -1;

    int data_ = -1;
};