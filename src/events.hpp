#pragma once
#include <variant>

struct KeyPressedEvent { int key; bool repeat; };
struct KeyReleasedEvent { int key; };
struct MouseMovedEvent { double x, y; };
struct MouseButtonPressedEvent { int button; };
struct MouseScrolledEvent { double xOffset, yOffset; };

using EngineEvent = std::variant<
    KeyPressedEvent,
    KeyReleasedEvent,
    MouseMovedEvent,
    MouseButtonPressedEvent,
    MouseScrolledEvent
>;

