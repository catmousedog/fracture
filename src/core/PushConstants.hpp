#pragma once

#include "util/Basics.hpp"

struct PushConstants
{
    alignas(sizeof(real)) real offsetX = 0.;
    alignas(sizeof(real)) real offsetY = 0.;
    alignas(sizeof(real)) real zoom    = 1.;
    alignas(4) float maxIter           = 100.f;

    bool operator==(const PushConstants&) const = default;
};