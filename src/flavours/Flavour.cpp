#include "Flavour.hpp"

#include <cstring>

////////////////////////////////////////////////////////////

void Flavour::write(span<std::byte> dst) const
{
    for (const Field& field : fields)
        std::memcpy(dst.data() + field.offset, field.data.data(), field.data.size());
}

////////////////////////////////////////////////////////////

void Flavours::write(span<std::byte> dst) const
{
    fractal.write(dst.subspan(fractal.offset, fractal.size));
    function.write(dst.subspan(function.offset, function.size));
    filter.write(dst.subspan(filter.offset, filter.size));
}

////////////////////////////////////////////////////////////