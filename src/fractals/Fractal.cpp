#include "Fractal.hpp"

#include <array>
#include <cstring>
#include <glm/glm.hpp>
#include <memory>
#include <span>

#include "Precision.hpp"

/* ================= FRACTAL BASE CLASS ================= */

struct Fractal
{
    struct Type
    {
        // plain enum uses enclosing scope Fractal::
        enum Value : uint32_t
        {
            Mandelbrot,
            BurningShip,
            Julia
        };

        // make type non-aggregate
        constexpr Type(Value v)
            : value(v)
        {
        }

        // allow implicit conversion
        constexpr             operator Value() const { return value; }
        constexpr std::string toString() const { return names[value]; }

        Value value;

        static constexpr std::array all{Mandelbrot, BurningShip, Julia};

      private:
        static constexpr std::array names{"Mandelbrot", "BurningShip", "Julia"};
    };

    virtual ~Fractal() = default;

    virtual size_t                   uboSize() const { return 0; }
    virtual void                     pack(std::span<std::byte> bytes) const { }
    virtual std::unique_ptr<Fractal> clone() const                          = 0;
    virtual bool                     operator==(const Fractal& other) const = 0;

    virtual Type type() const = 0;
};

/* ====================== FRACTALS ====================== */

struct Mandelbrot : Fractal
{
    std::unique_ptr<Fractal> clone() const override { return std::make_unique<Mandelbrot>(*this); }
    bool operator==(const Fractal& other) const override { return dynamic_cast<const Mandelbrot*>(&other) != nullptr; }

    Type type() const override { return Type::Mandelbrot; }
};

struct BurningShip : Fractal
{
    std::unique_ptr<Fractal> clone() const override { return std::make_unique<BurningShip>(*this); }
    bool operator==(const Fractal& other) const override { return dynamic_cast<const BurningShip*>(&other) != nullptr; }

    Type type() const override { return Type::BurningShip; }
};

struct Julia : Fractal
{
    struct UBO
    {
        glm::vec<2, real> c{};

        bool operator==(const UBO& other) const = default;
    } ubo;

    size_t                   uboSize() const override { return sizeof(UBO); }
    void                     pack(std::span<std::byte> dst) const override { std::memcpy(dst.data(), &ubo, uboSize()); }
    std::unique_ptr<Fractal> clone() const override { return std::make_unique<Julia>(*this); }
    bool                     operator==(const Fractal& other) const override
    {
        auto julia = dynamic_cast<const Julia*>(&other);
        return julia && ubo == julia->ubo;
    }

    Type type() const override { return Type::Julia; }
};

/* ============ FRACTAL POINTER HELPER =========== */

// Use this helper instead of a unique_ptr<Fractal>
struct FractalPtr
{
    std::unique_ptr<FractalVariant> ptr;

    FractalPtr(const FractalVariant& fractal)
        : ptr(fractal.clone())
    {
    }
    FractalPtr(const FractalPtr& other)
        : ptr(other.ptr->clone())
    {
    }

    void set(Fractal::Type type)
    {
        switch (type)
        {
        case Fractal::Type::Mandelbrot:
            ptr = std::make_unique<Mandelbrot>();
            break;
        case Fractal::Type::BurningShip:
            ptr = std::make_unique<BurningShip>();
            break;
        case Fractal::Type::Julia:
            ptr = std::make_unique<Julia>();
            break;
        }
    }

    FractalPtr& operator=(const FractalPtr& other)
    {
        if (this == &other)
            return *this;

        ptr = other.ptr ? other.ptr->clone() : nullptr;

        return *this;
    }

    bool                  operator==(const FractalPtr& other) const { return ptr.get() == other.ptr.get(); }
    FractalVariant*       operator->() { return ptr.get(); }
    const FractalVariant* operator->() const { return ptr.get(); }
};
