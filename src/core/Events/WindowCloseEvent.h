//
// Created by divmone on 1/17/2026.
//

#ifndef ENGINE_WINDOWCLOSEEVENT_H
#define ENGINE_WINDOWCLOSEEVENT_H

#include "Event.h"

class WindowCloseEvent: public Event {
public:
    WindowCloseEvent() = default;

    virtual EventType getEventType() const override;
    virtual const std::string getEventName() const override;
};


#endif //ENGINE_WINDOWCLOSEEVENT_H
