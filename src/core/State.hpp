#pragma once

#include "core/PushConstants.hpp"
#include "flavours/Flavour.hpp"
#include "util/Basics.hpp"

struct State
{
    State(string fractalName, string functionName, string filterName)
        : flavours(fractalName, functionName, filterName)
    {
    }
    State(const State&) = default;

    State& operator=(const State&)        = default;
    bool   operator==(const State&) const = default;

    Flavours flavours;

    PushConstants push;
};