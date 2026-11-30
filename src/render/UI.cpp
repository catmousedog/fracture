#include "UI.hpp"

#include "util/Time.hpp"

#include "imgui.h"

#include <chrono>

////////////////////////////////////////////////////////////

namespace
{

constexpr float  collapseButtonSize = 32.0f;
constexpr ImVec4 bgColor            = ImVec4(.1f, .1f, .2f, .5f);
constexpr ImVec4 bgColorFocused     = ImVec4(.1f, .1f, .2f, 1.f);
constexpr ImVec4 bgColorHighlight   = ImVec4(.2f, .2f, .3f, 1.f);

constexpr ImGuiDataType ImGuiDataType_Real = std::is_same_v<real, double> ? ImGuiDataType_Double : ImGuiDataType_Float;

ImGuiKey toImGui(widgets::Mouse::Modifier m)
{
    switch (m)
    {
    case widgets::Mouse::Shift:
        return ImGuiMod_Shift;
    case widgets::Mouse::Alt:
        return ImGuiMod_Alt;
    case widgets::Mouse::Ctrl:
        return ImGuiMod_Ctrl;
    }
}

} // namespace

////////////////////////////////////////////////////////////

UI::UI(State& state)
    : _state(state)
{
}

////////////////////////////////////////////////////////////

template <>
void UI::drawWidget(widgets::Slider& slider, Flavour::Field& field)
{
    std::visit(
        [&](auto& v)
        {
            ImGui::SliderScalar(
                field.name.c_str(), ImGuiDataType_Real, &v, &slider.min, &slider.max
            ); // DOES NOT WORK IF VARIANT IS real2 (I think)
        },
        field.variant
    );
}

////////////////////////////////////////////////////////////

template <>
void UI::drawWidget(widgets::Drag& drag, Flavour::Field& field)
{
    real s;
    switch (drag.scaling)
    {
    case widgets::Drag::Scaling::Fixed:
        s = drag.speed;
    case widgets::Drag::Scaling::Zoom:
        s = drag.speed * _state.push.zoom;
    }

    std::visit(
        [&](auto& v)
        {
            ImGui::DragScalar(
                field.name.c_str(), ImGuiDataType_Real, &v, float(s)
            ); // DOES NOT WORK IF VARIANT IS real2 (I think)
        },
        field.variant
    );

    return;
}

////////////////////////////////////////////////////////////

template <>
void UI::drawWidget(widgets::Mouse& mouse, Flavour::Field& field)
{
    ImGui::Checkbox(field.name.c_str(), &mouse.enabled);
    if (mouse.enabled && ImGui::IsKeyDown(toImGui(mouse.mod)) && !ImGui::GetIO().WantCaptureMouse)
    {
        // write the complex-plane cursor into vals
    }
}

////////////////////////////////////////////////////////////

void UI::draw(const Backend::Stats& stats)
{
    auto [width, height] = ImGui::GetIO().DisplaySize;

    ImVec2 mousePos = ImGui::GetMousePos();

    if (_collapsed)
    {
        bool mouseNearEdge = mousePos.x >= width - collapseButtonSize && //
                             mousePos.x <= width &&                      //
                             mousePos.y >= 0 &&                          //
                             mousePos.y <= height;                       //
        if (mouseNearEdge)
        {
            ImGui::SetNextWindowPos(ImVec2(width - collapseButtonSize, (height - collapseButtonSize) / 2.f));
            ImGui::SetNextWindowSize(ImVec2(collapseButtonSize, collapseButtonSize));
            ImGui::Begin(
                "##ExpandArrow",
                nullptr,
                ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                    ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoBackground
            );

            ImGui::PushStyleColor(ImGuiCol_Button, bgColor);
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, bgColorFocused);
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, bgColorHighlight);

            if (ImGui::ArrowButton("##id", ImGuiDir_Left))
                _collapsed = false;

            ImGui::PopStyleColor(3);
            ImGui::End();
        }
    }
    else
    {
        bool mouseInUI = mousePos.x >= width - _uiWidth && //
                         mousePos.x <= width &&            //
                         mousePos.y >= 0 &&                //
                         mousePos.y <= height;             //

        ImGui::PushStyleColor(ImGuiCol_WindowBg, mouseInUI ? bgColorFocused : bgColor);

        ImGui::SetNextWindowPos(ImVec2(width - _uiWidth, 0));
        ImGui::SetNextWindowSize(ImVec2(_uiWidth, height), ImGuiCond_Once);
        ImGui::SetNextWindowSizeConstraints(ImVec2(50, height), ImVec2(FLT_MAX, height));
        ImGui::Begin(
            "Controls", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse
        );
        _uiWidth = ImGui::GetWindowWidth();

        /* ===================== UI - BEGIN ===================== */

        // --- Fractal Settings --- //
        ImGui::Text("Fractal Settings");
        auto& fractal = _state.flavours.fractal;

        /* ====================== TEMP WIP ====================== */
        // auto components = [](auto& v)
        // {
        //     if constexpr (std::is_same_v<std::decay_t<decltype(v)>, real>)
        //         return span<real>(&v, 1);
        //     else
        //         return span<real>(&v.x, 2);
        // };

        for (auto& field : fractal.fields)
        {
            std::visit([&](auto& w, auto& v) { drawWidget(w, field); }, field.widget, field.variant);
        }
        /* ====================================================== */

        // for (auto& field : fractal.fields)
        // std::visit([&](auto& w) { w.draw(field.name,); }, field.widget);

        ImGui::Separator();

        // --- Function Settings --- //
        ImGui::Text("Function Settings");
        // enumListBox("Function", _settings.function);
        ImGui::Separator();

        // --- Filter Settings --- //
        ImGui::Text("Filter Settings");
        // enumListBox("Filter", _settings.filter);
        ImGui::Separator();

        auto ns = std::chrono::nanoseconds{(long long)stats.ns};
        ImGui::Text("Render time: %s", Time::formatTime<std::chrono::microseconds>(ns).c_str());

        ImGui::DragScalar("Offset X", ImGuiDataType_Double, &_state.push.offsetX, 0.01 * _state.push.zoom);
        ImGui::DragScalar("Offset Y", ImGuiDataType_Double, &_state.push.offsetY, 0.01 * _state.push.zoom);

        double zMin = 1e-15, zMax = 4.0;
        ImGui::SliderScalar(
            "Zoom", ImGuiDataType_Double, &_state.push.zoom, &zMin, &zMax, "%.3e", ImGuiSliderFlags_Logarithmic
        );

        int maxIter = _state.push.maxIter;
        if (ImGui::InputInt("Max Iterations", &maxIter))
            _state.push.maxIter = maxIter;

        /* ====================== UI - END ====================== */

        ImGui::PopStyleColor();
        ImGui::End();

        ImGui::SetNextWindowPos(
            ImVec2(width - _uiWidth - collapseButtonSize, height * 0.5f - collapseButtonSize * 0.5f)
        );
        ImGui::SetNextWindowSize(ImVec2(collapseButtonSize, collapseButtonSize));
        ImGui::Begin(
            "##CollapseArrow",
            nullptr,
            ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoBackground
        );
        ImGui::PushStyleColor(ImGuiCol_Button, bgColor);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, bgColorFocused);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, bgColorHighlight);

        if (ImGui::ArrowButton("##collapse", ImGuiDir_Right))
            _collapsed = true;

        ImGui::PopStyleColor(3);
        ImGui::End();
    }
}

////////////////////////////////////////////////////////////

bool UI::captureMouse() const
{
    return ImGui::GetIO().WantCaptureMouse;
}

////////////////////////////////////////////////////////////