#pragma once

#include "backend/Backend.hpp"

class UI
{
  public:
    UI(State& state);

    virtual ~UI() = default;

  private:
    template <typename W>
    void drawWidget(W& w, Flavour::Field& field);

  public:
    void draw(const Backend::Stats& stats);

    bool captureMouse() const;

  private:
    State& _state;

    float _uiWidth   = 200.0f;
    bool  _collapsed = false;
};