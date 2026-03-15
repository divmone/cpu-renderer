//
// Created by divmone on 1/17/2026.
//

#include "WindowCloseEvent.h"

EventType WindowCloseEvent::getEventType() const{
    return EventType::WindowClose;
}

const std::string WindowCloseEvent::getEventName() const{
    return "WindowClose";
}
