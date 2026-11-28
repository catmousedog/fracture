#include "Widgets.hpp"

#include "imgui.h"

////////////////////////////////////////////////////////////

namespace
{

constexpr ImGuiDataType ImGuiReal = std::is_same_v<real, double> ? ImGuiDataType_Double : ImGuiDataType_Float;

}

////////////////////////////////////////////////////////////

bool widgets::Slider::draw(const char* label, std::span<real> v)
{
    return ImGui::SliderScalarN(label, ImGuiReal, v.data(), int(v.size()), &min, &max);
}

////////////////////////////////////////////////////////////

bool widgets::Drag::draw(const char* label, std::span<real> v)
{
    return ImGui::DragScalarN(label, ImGuiReal, v.data(), int(v.size()), float(speed));
}

////////////////////////////////////////////////////////////

bool widgets::Mouse::draw(const char* label, std::span<real> v)
{
    // the text field; the mouse part lives in Fracture
    return ImGui::InputScalarN(label, ImGuiReal, v.data(), int(v.size()), nullptr, nullptr, "%.6f");
}
////////////////////////////////////////////////////////////