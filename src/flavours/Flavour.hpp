#pragma once

#include "flavours/Widgets.hpp"
#include "util/Basics.hpp"

#include <glm/glm.hpp>
#include <span>
#include <variant>

struct Flavour
{
    struct Field
    {
        typedef std::variant<real, glm::vec<2, real>> Variant;

        string  name;
        size_t  offset = 0;
        Variant variant;
        Widget  widget;

        bool operator==(const Field&) const = default;
    };

    string        name;
    size_t        offset = 0, size = 0;
    vector<Field> fields;

    bool operator==(const Flavour&) const = default;

    void write(std::span<std::byte> dst) const;
};

struct Flavours
{
    size_t  size = 0;
    Flavour fractal, function, filter;

    Flavours(string fractalName, string functionName, string filterName)
    {
        fractal.name  = fractalName;
        function.name = functionName;
        filter.name   = filterName;
    }

    bool operator==(const Flavours&) const = default;

    void write(std::span<std::byte> dst) const;
};
