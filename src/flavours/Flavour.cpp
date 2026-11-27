#include "Flavour.hpp"

#include <cstring>

////////////////////////////////////////////////////////////

size_t Flavour::Field::size() const
{
    return std::visit([](const auto& v) { return sizeof(v); }, variant);
}

////////////////////////////////////////////////////////////

size_t Flavour::size() const
{
    size_t size = 0;
    for (const Field& field : fields)
        size += field.size();
    return size;
}

////////////////////////////////////////////////////////////

size_t Flavours::size() const
{
    return fractal.size() + function.size() + filter.size();
}

////////////////////////////////////////////////////////////

void Flavour::write(std::span<std::byte> dst) const
{
    for (const Field& field : fields)
    {
        std::visit(
            [&dst](const auto& v)
            {
                std::memcpy(dst.data(), &v, sizeof(v)); //
            },
            field.variant
        );
    }
}

////////////////////////////////////////////////////////////

void Flavours::write(std::span<std::byte> dst) const
{
    fractal.write(dst.first(fractal.size()));
    dst = dst.subspan(fractal.size()); // remove fractal UBO

    function.write(dst.first(function.size()));
    dst = dst.subspan(function.size()); // remove function UBO

    filter.write(dst.first(filter.size()));
}

////////////////////////////////////////////////////////////