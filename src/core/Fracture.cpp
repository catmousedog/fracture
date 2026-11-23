#include "Fracture.hpp"
#include "backend/GPUBackend.hpp"
#include "vulkan/VulkanCore.hpp"

////////////////////////////////////////////////////////////

Fracture::Fracture()
    : _vulkanCore(&_window),
      _renderer(_vulkanCore, &_window),
      _ui(_state),
      _backend(std::make_unique<GPUBackend>(_vulkanCore, _renderer.getImage(), _renderer.getGraphicsQueue(), _state))
{
    _prevState = _state;
}

////////////////////////////////////////////////////////////

void Fracture::mainLoop()
{
    while (!_window.shouldClose())
    {
        _window.pollEvents();
        Window::Input input = _window.consumeInput();
        if (!_ui.captureMouse())
            updateFractal(input);

        _renderer.beginUIFrame();       // prepare ImGui
        _ui.draw(_backend->getStats()); // create widgets
        updateBackend();                // WIP: backend switching
        // _backend->setSettings(_settings); // flag backend to recompute if needed
        _renderer.draw(*_backend); // record graphics and ImGui (recompute if flagged)
    }
    _vulkanCore.waitIdle();
}

////////////////////////////////////////////////////////////

void Fracture::updateFractal(const Window::Input& input)
{
    // SCROLL
    if (input.scroll)
    {
        // CTRL
        if (input.ctrl)
        {
            float iterFactor = std::pow(1.1f, input.scroll);
            _state.maxIter *= iterFactor;
            _state.maxIter = std::max(_state.maxIter, 1.f);
        }
        else
        {
            float zoomFactor = std::pow(1.1f, -input.scroll);
            float oldZoom    = _state.zoom;
            float newZoom    = oldZoom * zoomFactor;

            _state.offsetX += input.mouseX * (oldZoom - newZoom);
            _state.offsetY += input.mouseY * (oldZoom - newZoom);
            _state.zoom = newZoom;
        }
    }
    // DRAG
    _state.offsetX -= input.dragX * _state.zoom;
    _state.offsetY -= input.dragY * _state.zoom;
}

////////////////////////////////////////////////////////////

void Fracture::updateBackend()
{
    // Fractal changed
    if (_state.fractal.index() != _prevState.fractal.index())
    {
        // Fractal type changed
        _backend->changeFractal();
    }
    else if (_state.fractal != _prevState.fractal)
    {
        // Fractal data changed.
    }
    // Function changed
    if (_state.function != _prevState.function)
    {
        _prevState.function = _state.function;
    }
    // FIlter changed
    if (_state.filter != _prevState.filter)
    {
        _prevState.filter = _state.filter;
    }

    // other Fractal settings changed
    if (_state != _prevState)
    {
        _prevState = _state;
        _backend->markDirty();
    }
}

////////////////////////////////////////////////////////////