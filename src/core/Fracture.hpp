#pragma once

#include "backend/Backend.hpp"
#include "render/Renderer.hpp"
#include "render/UI.hpp"
#include "slang/SlangContext.hpp"
#include "window/Window.hpp"

class Fracture
{
    /* ======================== SETUP ======================= */
  public:
    Fracture();

    /* ================== PUBLIC FUNCTIONS ================== */

    void mainLoop();

    void discover();

    /* ================== HELPER FUNCTIONS ================== */
  private:
    void consumeInput(const Window::Input& input);

    void updateFlavours();

    /* ====================== VARIABLES ===================== */
  private:
    // discovered names in the shader dir
    vector<string> _fractalNames;
    vector<string> _functionNames;
    vector<string> _filterNames;

    // window that will use GLFW implementation
    Window _window;

    VulkanCore _vulkanCore;

    // renderer that will use Vulkan implementation
    Renderer _renderer;

    // used for Slang reflection
    SlangContext _slang;

    // backend to calculate flavour outputs
    State                    _state, _prevState;
    std::unique_ptr<Backend> _backend;

    // UI is agnostic to renderer or flavour
    UI _ui;
};