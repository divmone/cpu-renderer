//
// Created by divmone on 2/4/2026.
//

#pragma once

#include "Event.h"

class MouseMoveEvent: public Event{
public:
    MouseMoveEvent(int x, int y): x(x), y(y){}

    std::pair<int, int> getXY(){
        return {x, y};
    }

    const std::string getEventName() const override{
        return "MouseMoveEvent";
    }

    EventType getEventType() const override{
        return EventType::MouseMove;
    }

private:
    int x, y;
};