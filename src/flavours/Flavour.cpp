#include "Flavour.hpp"

#include <cstring>

////////////////////////////////////////////////////////////

void Flavour::write(std::span<std::byte> dst) const
{
    for (const Field& field : fields)
    {
        std::visit(
            [&](const auto& v)
            {
                std::memcpy(dst.data() + field.offset, &v, sizeof(v)); //
            },
            field.variant
        );
    }
}

////////////////////////////////////////////////////////////

void Flavours::write(std::span<std::byte> dst) const
{
    fractal.write(dst.subspan(fractal.offset, fractal.size));
    function.write(dst.subspan(function.offset, function.size));
    filter.write(dst.subspan(filter.offset, filter.size));
}

////////////////////////////////////////////////////////////