//
// Created by divmone on 1/17/2026.
//

#ifndef ENGINE_KEYDOWNEVENT_H
#define ENGINE_KEYDOWNEVENT_H

#include "KeyEvent.h"
class KeyDownEvent: public KeyEvent {
public:
    KeyDownEvent(const KeyCode keyCode): KeyEvent(keyCode){}
    EventType getEventType() const override {
        return EventType::KeyDown;
    }

    const std::string getEventName() const override {
        return "KeyDown";
    }

    const KeyCode getKeyCode() const override {
        return keyCode_;
    }
};


#endif //ENGINE_KEYDOWNEVENT_H
