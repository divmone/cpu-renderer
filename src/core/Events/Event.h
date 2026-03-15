//
// Created by divmone on 1/17/2026.
//

#ifndef ENGINE_EVENT_H
#define ENGINE_EVENT_H

#include <functional>
#include <string>

enum class EventType{
    None = 0,
    WindowClose,
    KeyDown,
    WindowResize,
    KeyUp,
    MouseMove
};

class Event {
public:
    virtual ~Event() = default;

    virtual EventType getEventType() const = 0;
    virtual const std::string getEventName() const= 0;

    bool isHandled_ = false;
};

using EventCallbackFn = std::function<void(Event&)>;

#endif //ENGINE_EVENT_H
