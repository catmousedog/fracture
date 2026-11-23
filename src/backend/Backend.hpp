#pragma once

#include "fractals/Filter.hpp"
#include "fractals/Fractal.hpp"
#include "fractals/Function.hpp"
#include "fractals/Precision.hpp"

class Backend
{
    /* ==================== NESTED CLASS ==================== */
  public:
    struct State
    {
        State()                   = default;
        State(const State& other) = default;

        State& operator=(const State& other)        = default;
        bool   operator==(const State& other) const = default;

        Fractal fractal;
        real    offsetX = 0.0f, offsetY = 0.0f;
        real    zoom    = 1.0f;
        float   maxIter = 100; // allow decimals internally for smooth increasing

        Function function = Function::Iterative;

        Filter filter = Filter::GrayScale;
    };

    struct Stats
    {
        double ns = 0; // nanoseconds of previous compute
    };

    /* ======================== SETUP ======================= */

    Backend(State& state)
        : _state(state)
    {
    }
    virtual ~Backend()                 = default;
    Backend(const Backend&)            = delete;
    Backend(Backend&&)                 = delete;
    Backend& operator=(const Backend&) = delete;

    /* ================== PUBLIC FUNCTIONS ================== */

    void update();

    void resize();

    void changeFractal();

    void markDirty();

    /* ================== HELPER FUNCTIONS ================= */
  private:
    virtual void onResize() = 0;

    virtual void onFractalChange() = 0;

    virtual void recompute() = 0;

    /* ================= GETTERS AND SETTERS ================ */
  public:
    const State& getSettings() const { return _state; }

    const Stats& getStats() const { return _stats; }

    /* ====================== VARIABLES ===================== */

  protected:
    State& _state; // current settings
    Stats  _stats;

  private:
    bool _dirty = true;
};