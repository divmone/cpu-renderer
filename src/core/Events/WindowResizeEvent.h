//
// Created by divmone on 1/23/2026.
//

#pragma once

#include <cstdint>
#include "Event.h"

class WindowResizeEvent: public Event{
public:
    WindowResizeEvent(uint32_t width, uint32_t height): width_(width), height_(height){}

    EventType getEventType() const override{
        return EventType::WindowResize;
    }

    const std::string getEventName() const override{
        return "WindowResize";
    }

    uint32_t width_;
    uint32_t height_;
};