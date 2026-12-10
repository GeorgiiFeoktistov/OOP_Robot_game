#pragma once

#include "../i_ivent_listener.hpp"
#include <vector>

enum class EventType {
    kUnitSpawned,
    kSpawnError,
    kUnitDied,

    kUnitMoved,
    kMoveError,

    kAttacked,
    kHealed,
    kXpReceived,
    
    kAbilityUsed,
    kAbilityError,

    kStatusApplied,
    kStatusExpired,
    kShieldAbsorbed,
    kCellStatusTriggered,

    kLevelUpAvailable,
    kUpgradeApplied,

    kItemReceived,
    kItemUsed,

    kGameError,
    kUnknownId,
    kUnknownGameAction,
    kUnknownActionCommand
};

struct Event {
    EventType type;
    int actor_id = -1;
    int target_id = -1;
    
    int value = 0;           
    
    int target_h = -1;
    int target_w = -1;
};

class EventQueue {
private:
    std::vector<Event> event_buffer_;
    std::vector<IEventListener*> listeners_;

public:
    void subscribe(IEventListener* listener);
    void push(const Event& event);
    void dispatch();
};