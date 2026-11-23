#pragma once

#include <glm/glm.hpp>
#include <span>
#include <variant>

#include "Precision.hpp"

/* ====================== FRACTALS ====================== */

struct Mandelbrot
{
    static constexpr const char* name = "Mandelbrot";

    bool operator==(const Mandelbrot&) const = default;
};

struct BurningShip
{
    static constexpr const char* name = "BurningShip";

    bool operator==(const BurningShip&) const = default;
};

struct Julia
{
    static constexpr const char* name = "Julia";
    struct UBO
    {
        glm::vec<2, real> c{};
        bool              operator==(const UBO&) const = default;
    } ubo;

    bool operator==(const Julia&) const = default;
};

using FractalVariant = std::variant<Mandelbrot, BurningShip, Julia>;

template <typename T>
concept HasUBO = requires(T t) { t.ubo; };

struct Fractal
{
    /* ============= LOTS OF COMPILE TIME MAGIC ============= */
    // This just avoids having to manually define a large table of all Variants.
    static constexpr auto names = []<size_t... I>(std::index_sequence<I...>)
    {
        return std::array<const char*, sizeof...(I)>{std::variant_alternative_t<I, FractalVariant>::name...};
    }(std::make_index_sequence<std::variant_size_v<FractalVariant>>{});

    // turn runtime index into a FractalVariant
    FractalVariant variantFromIndex(size_t i)
    {
        // build an array of raw function pointers (using the operator+ on a lambda)
        static constexpr auto make = []<size_t... I>(std::index_sequence<I...>)
        {
            return std::array<FractalVariant (*)(), sizeof...(I)>{
                +[]() -> FractalVariant
                {
                    return FractalVariant{std::in_place_index<I>};
                }...
            };
        }(std::make_index_sequence<std::variant_size_v<FractalVariant>>{});
        return make[i]();
    }
    /* ====================================================== */

    size_t index() const { return fractal.index(); }

    void setIndex(size_t i) { fractal = variantFromIndex(i); }

    constexpr std::string name() const
    {
        return std::visit([](auto& f) { return f.name; }, fractal);
    }

    std::span<const std::byte> uboBytes() const
    {
        return std::visit(
            [](const auto& f) -> std::span<const std::byte>
            {
                if constexpr (HasUBO<std::remove_cvref_t<decltype(f)>>)
                    return std::as_bytes(std::span{&f.ubo, 1});
                else
                    return {};
            },
            fractal
        );
    }

    bool operator==(const Fractal&) const = default;

  private:
    FractalVariant fractal;
};