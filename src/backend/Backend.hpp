#pragma once

#include "flavours/Flavour.hpp"
#include "flavours/PushConstants.hpp"

class Backend
{
    /* ==================== NESTED CLASS ==================== */
  public:
    struct State
    {
        State(string fractalName, string functionName, string filterName)
            : flavours(fractalName, functionName, filterName)
        {
        }
        State(const State&) = default;

        State& operator=(const State&)        = default;
        bool   operator==(const State&) const = default;

        Flavours flavours;

        PushConstants push;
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

    void changeFlavour();

    void updateFlavour();

    void markDirty();

    /* ================== HELPER FUNCTIONS ================= */
  private:
    virtual void onResize() = 0;

    virtual void onFlavourChange() = 0;

    virtual void onFlavourUpdate() = 0;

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