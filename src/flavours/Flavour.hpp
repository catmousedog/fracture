#pragma once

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
        size_t  offset; // ubo offset from slang reflection
        Variant variant;

        bool operator==(const Field&) const = default;

        size_t size() const;
    };

    string        name;
    vector<Field> fields;

    bool operator==(const Flavour&) const = default;

    size_t size() const;

    void write(std::span<std::byte> dst) const;
};

struct Flavours
{
    Flavour fractal, function, filter;

    Flavours(string fractalName, string functionName, string filterName)
    {
        fractal.name  = fractalName;
        function.name = functionName;
        filter.name   = filterName;
    }

    bool operator==(const Flavours&) const = default;

    size_t size() const;

    void write(std::span<std::byte> dst) const;
};
