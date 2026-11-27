#include "Fracture.hpp"
#include "backend/GPUBackend.hpp"
#include "vulkan/VulkanCore.hpp"
#include <filesystem>

////////////////////////////////////////////////////////////

namespace
{

////////////////////////////////////////////////////////////

vector<string> listShaders(const std::filesystem::path& dir)
{
    vector<string> names;
    for (const auto& entry : std::filesystem::directory_iterator(dir))
    {
        if (entry.is_regular_file() && entry.path().extension() == ".slang")
            names.push_back(entry.path().stem().string());
    }
    std::ranges::sort(names);
    return names;
}

////////////////////////////////////////////////////////////

} // namespace

////////////////////////////////////////////////////////////

Fracture::Fracture()
    : _vulkanCore(&_window),
      _renderer(_vulkanCore, &_window),
      _state("mandelbrot", "iterative", "grayscale"),
      _prevState(_state),
      _backend(
          std::make_unique<GPUBackend>(_slang, _vulkanCore, _renderer.getImage(), _renderer.getGraphicsQueue(), _state)
      ),
      _ui(_state)
{
}

////////////////////////////////////////////////////////////

void Fracture::mainLoop()
{
    while (!_window.shouldClose())
    {
        _window.pollEvents();
        Window::Input input = _window.consumeInput();
        if (!_ui.captureMouse())
            consumeInput(input);

        _renderer.beginUIFrame();       // prepare ImGui
        _ui.draw(_backend->getStats()); // create widgets
        updateFlavours();               // WIP: backend switching
        // _backend->setSettings(_settings); // flag backend to recompute if needed
        _renderer.draw(*_backend); // record graphics and ImGui (recompute if flagged)
    }
    _vulkanCore.waitIdle();
}

////////////////////////////////////////////////////////////

void Fracture::discover()
{
    const std::filesystem::path root = SHADER_SOURCE_DIR;
    _fractalNames                    = listShaders(root / "fractals");
    _functionNames                   = listShaders(root / "functions");
    _filterNames                     = listShaders(root / "filter");
}

////////////////////////////////////////////////////////////

void Fracture::consumeInput(const Window::Input& input)
{
    // SCROLL
    if (input.scroll)
    {
        // CTRL
        if (input.ctrl)
        {
            float iterFactor = std::pow(1.1f, input.scroll);
            _state.push.maxIter *= iterFactor;
            _state.push.maxIter = std::max(_state.push.maxIter, 1.f);
        }
        else
        {
            float zoomFactor = std::pow(1.1f, -input.scroll);
            float oldZoom    = _state.push.zoom;
            float newZoom    = oldZoom * zoomFactor;

            _state.push.offsetX += input.mouseX * (oldZoom - newZoom);
            _state.push.offsetY += input.mouseY * (oldZoom - newZoom);
            _state.push.zoom = newZoom;
        }
    }
    // DRAG
    _state.push.offsetX -= input.dragX * _state.push.zoom;
    _state.push.offsetY -= input.dragY * _state.push.zoom;

    if (_state.push != _prevState.push)
    {
        _prevState = _state;
        _backend->markDirty();
    }
}

////////////////////////////////////////////////////////////

void Fracture::updateFlavours()
{
    auto& frac = _state.flavours.fractal;
    auto& func = _state.flavours.function;
    auto& filt = _state.flavours.filter;

    auto& pfrac = _prevState.flavours.fractal;
    auto& pfunc = _prevState.flavours.function;
    auto& pfilt = _prevState.flavours.filter;

    // Any flavour changed
    if (frac.name != pfrac.name || func.name != pfunc.name || filt.name != pfilt.name)
        _backend->changeFlavour();

    // Flavour settings changed
    else if (frac != pfrac || func != pfunc || filt != pfilt)
    {
        _prevState = _state;
        _backend->markDirty();
    }
}

////////////////////////////////////////////////////////////