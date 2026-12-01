#pragma once

#include "flavours/Widgets.hpp"
#include "util/Basics.hpp"

#include <glm/glm.hpp>

// same typedef as imgui.h
typedef int ImGuiDataType;

struct Flavour
{
    struct Field
    {
        string            name;
        ImGuiDataType     type   = 0;
        size_t            offset = 0;
        size_t            dim    = 0;
        vector<std::byte> data;
        vector<Widget>    widgets;
        bool              operator==(const Field&) const = default;
    };

    string        name;
    size_t        offset = 0, size = 0; // per flavour offset and size
    vector<Field> fields;

    bool operator==(const Flavour&) const = default;

    void write(span<std::byte> dst) const;
};

struct Flavours
{
    size_t  size = 0; // total ubo size
    Flavour fractal, function, filter;

    Flavours(string fractalName, string functionName, string filterName)
    {
        fractal.name  = fractalName;
        function.name = functionName;
        filter.name   = filterName;
    }

    bool operator==(const Flavours&) const = default;

    void write(span<std::byte> dst) const;
};
