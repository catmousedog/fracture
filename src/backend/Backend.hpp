#pragma once

#include "core/State.hpp"

class Backend
{
    /* ==================== NESTED CLASS ==================== */
  public:
    struct Stats
    {
        double ns = 0; // nanoseconds of previous compute
    };

    /* ======================== SETUP ======================= */

    Backend(State& state);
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