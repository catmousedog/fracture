#pragma once

#include "util/Basics.hpp"

#include <span>
#include <variant>

namespace widgets
{

struct Slider
{
    real min, max;

    bool draw(const char* label, std::span<real> v);

    bool operator==(const Slider&) const = default;
};
struct Drag
{
    real speed;

    bool draw(const char* label, std::span<real> v);

    bool operator==(const Drag&) const = default;
};
struct Mouse
{
    bool draw(const char* label, std::span<real> v);

    bool operator==(const Mouse&) const = default;
};

}; // namespace widgets

using Widget = std::variant<widgets::Slider, widgets::Drag, widgets::Mouse>;