//
// Created by divmone on 1/17/2026.
//

#ifndef ENGINE_KEYEVENT_H
#define ENGINE_KEYEVENT_H

#include "Event.h"

enum class KeyCode{
    K_None = 0,
    K_Escape,
    K_Left,
    K_Right,
    K_Up,
    K_Down,
    K_W,
    K_A,
    K_S,
    K_D,
    K_Q,
    K_E,
    K_Space,
    K_Enter,
    K_M
};

class KeyEvent: public Event {
public:
    virtual const KeyCode getKeyCode() const = 0;
protected:
    KeyEvent(KeyCode keyCode): keyCode_(keyCode){}

    KeyCode keyCode_;
};

class KeyUpEvent : public KeyEvent {
public:
    KeyUpEvent(KeyCode keyCode) : KeyEvent(keyCode) {}

    EventType getEventType() const override {
        return EventType::KeyUp;
    }

    const std::string getEventName() const override {
        return "KeyUp";
    }

    const KeyCode getKeyCode() const override {
        return keyCode_;
    }
};

#endif //ENGINE_KEYEVENT_H
