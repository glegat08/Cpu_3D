#pragma once

#include <cstdint>

enum class Color : uint32_t
{
    Black   = 0xFF000000,
    White   = 0xFFFFFFFF,
    Red     = 0xFFFF0000,
    Green   = 0xFF00FF00,
    Blue    = 0xFF0000FF,
    Yellow  = 0xFFFFFF00,
    Cyan    = 0xFF00FFFF,
    Magenta = 0xFFFF00FF,
    Gray    = 0xFF808080,
    Orange  = 0xFFFFA500
};
