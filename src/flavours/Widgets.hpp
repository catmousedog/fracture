#pragma once

#include "util/Basics.hpp"

#include <variant>

namespace widgets
{

/* ==================== SLANG ATTRIBUTES =================== */

struct Slider
{
    real min, max;

    bool operator==(const Slider&) const = default;
};

struct Drag
{
    enum Scaling
    {
        Fixed = 0,
        Zoom  = 1
    } scaling;

    real speed;

    bool operator==(const Drag&) const = default;
};
struct Mouse
{
    enum Modifier
    {
        Shift = 0,
        Alt   = 1,
        Ctrl  = 2
    } mod;

    bool operator==(const Mouse&) const = default;

    bool enabled = true;
};

}; // namespace widgets

using Widget = std::variant<widgets::Slider, widgets::Drag, widgets::Mouse>;