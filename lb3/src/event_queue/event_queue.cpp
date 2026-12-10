#include "event_queue.hpp"

void EventQueue::subscribe(IEventListener* listener) {
    if (listener) {
        listeners_.push_back(listener);
    }
}

void EventQueue::push(const Event& event) {
    event_buffer_.push_back(event);
}

void EventQueue::dispatch() {
    for (const auto& event : event_buffer_) {
        for (auto* listener : listeners_) {
            listener->on_event(event);
        }
    }

    event_buffer_.clear();
}