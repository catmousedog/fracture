#include "SlangContext.hpp"

#include "flavours/Widgets.hpp"
#include "util/Basics.hpp"
#include "util/Log.hpp"

#include "imgui.h"

#include <slang-com-ptr.h>
#include <slang.h>

#include <array>
#include <cstring>

using Slang::ComPtr;

////////////////////////////////////////////////////////////

namespace
{

////////////////////////////////////////////////////////////

constexpr const char* real_name()
{
    if constexpr (std::is_same_v<real, float>)
        return "float";
    else if constexpr (std::is_same_v<real, double>)
        return "double";
    else
        return "";
}

////////////////////////////////////////////////////////////

ImGuiDataType convert(slang::TypeReflection::ScalarType type)
{
    using enum slang::TypeReflection::ScalarType;
    switch (type)
    {
    case Int32:
        return ImGuiDataType_S32;
    case UInt32:
        return ImGuiDataType_U32;
    case Float32:
        return ImGuiDataType_Float;
    case Float64:
        return ImGuiDataType_Double;
    default:
        FATAL("unsupported scalar type: {}", int(type));
    }
}

////////////////////////////////////////////////////////////

} // namespace

////////////////////////////////////////////////////////////

struct SlangContext::Impl
{
    ComPtr<slang::IGlobalSession> global;
    ComPtr<slang::ISession>       session;

    Impl()
    {
        slang::createGlobalSession(global.writeRef());

        slang::TargetDesc target{};
        target.format  = SLANG_SPIRV;
        target.profile = global->findProfile("spirv_1_5");

        slang::CompilerOptionEntry opt{};
        opt.name            = slang::CompilerOptionName::VulkanUseEntryPointName;
        opt.value.kind      = slang::CompilerOptionValueKind::Int;
        opt.value.intValue0 = 1;

        slang::PreprocessorMacroDesc macros[] = {{"REAL", real_name()}}; // turn into macro?

        const char* searchPaths[] = {
            SHADER_SOURCE_DIR,
            SHADER_SOURCE_DIR "/fractals",
            SHADER_SOURCE_DIR "/functions",
            SHADER_SOURCE_DIR "/filter",
        };
        slang::SessionDesc sd{};
        sd.targets                  = &target;
        sd.targetCount              = 1;
        sd.searchPaths              = searchPaths;
        sd.searchPathCount          = std::size(searchPaths);
        sd.compilerOptionEntries    = &opt;
        sd.compilerOptionEntryCount = 1;
        sd.preprocessorMacros       = macros;
        sd.preprocessorMacroCount   = 1;

        global->createSession(sd, session.writeRef());
    }
};

////////////////////////////////////////////////////////////

SlangContext::SlangContext()
    : _impl(std::make_unique<Impl>())
{
}

////////////////////////////////////////////////////////////

SlangContext::~SlangContext() { }

////////////////////////////////////////////////////////////

vector<u_int32_t> SlangContext::compileComputeShader(Flavours& flavours)
{
    // load correct shader, flavours, entry point
    ComPtr<slang::IBlob>       diag;
    slang::IModule*            compute  = _impl->session->loadModule("compute", diag.writeRef());
    slang::IModule*            fractal  = _impl->session->loadModule(flavours.fractal.name.data(), diag.writeRef());
    slang::IModule*            function = _impl->session->loadModule(flavours.function.name.data(), diag.writeRef());
    slang::IModule*            filter   = _impl->session->loadModule(flavours.filter.name.data(), diag.writeRef());
    ComPtr<slang::IEntryPoint> entry;
    compute->findEntryPointByName("compMain", entry.writeRef());

    // Shader name + 3 flavours + entry point
    std::array<slang::IComponentType*, 5> parts = {compute, fractal, function, filter, entry};

    // create linked
    ComPtr<slang::IComponentType> composite, linked;
    _impl->session->createCompositeComponentType(parts.data(), parts.size(), composite.writeRef(), diag.writeRef());
    composite->link(linked.writeRef(), diag.writeRef());

    // Reflection
    auto* layout = linked->getLayout();
    for (unsigned i = 0; i < layout->getParameterCount(); i++)
    {
        slang::VariableLayoutReflection* var = layout->getParameterByIndex(i);
        if (string_view(var->getName()) != "flavours") // hard coded name in compute.slang
            continue;

        auto* constantBuffer = var->getTypeLayout()->getElementTypeLayout(); // ConstantBuffer<Flavours>
        flavours.size        = constantBuffer->getSize();                    // total UBO size

        // for each flavour: fractal, function, filter
        for (unsigned k = 0; k < constantBuffer->getFieldCount(); k++)
        {
            auto* slangFlavour = constantBuffer->getFieldByIndex(k);

            string_view flavourName = slangFlavour->getName();

            if (flavourName == "fractal")
                fillFlavour(slangFlavour, flavours.fractal);
            else if (flavourName == "function")
                fillFlavour(slangFlavour, flavours.function);
            else if (flavourName == "filter")
                fillFlavour(slangFlavour, flavours.filter);
            else
                FATAL("Unrecognized flavour name: {}", flavourName);
        }
    }

    // Compile
    ComPtr<slang::IBlob> spirv;
    linked->getEntryPointCode(0, 0, spirv.writeRef(), diag.writeRef());
    auto* p = (const uint32_t*)spirv->getBufferPointer();
    return {p, p + spirv->getBufferSize() / 4};
}

////////////////////////////////////////////////////////////

void SlangContext::fillFlavour(slang::VariableLayoutReflection* slangFlavour, Flavour& flavour)
{
    auto* slangFlavourType = slangFlavour->getTypeLayout();
    flavour.offset         = slangFlavour->getOffset();   // offset within Flavours
    flavour.size           = slangFlavourType->getSize(); // size of Flavour

    // for each fields of the flavour (UBO)
    flavour.fields.clear();
    for (uint32_t j = 0; j < slangFlavourType->getFieldCount(); j++)
    {
        auto* slangField       = slangFlavourType->getFieldByIndex(j);
        auto* slangFieldLayout = slangField->getTypeLayout();

        // copy default values from the shader
        ComPtr<ISlangBlob> def;
        slangField->getVariable()->getDefaultValueBlob(def.writeRef());
        if (!def)
        {
            FATAL(
                "SlangField does not have a default value for : {} : {}", slangFlavour->getName(), slangField->getName()
            );
        }

        // slang API reflection
        const auto kind = slangFieldLayout->getKind();
        if (kind != slang::TypeReflection::Kind::Scalar && kind != slang::TypeReflection::Kind::Vector)
            FATAL("{} must be a scalar or vector", slangField->getName());

        const size_t size = slangFieldLayout->getSize();
        if (def->getBufferSize() != size)
            FATAL("default value size mismatch: {}", slangField->getName());

        // parse from slang to Flavour::Field
        Flavour::Field flavourField{
            .name    = slangField->getName(),
            .type    = convert(slangFieldLayout->getScalarType()),
            .offset  = slangField->getOffset(),
            .dim     = slangFieldLayout->getColumnCount(), // scalar: 1, vector: N
            .data    = vector<std::byte>(size),            // allocate, zero-filled
            .widgets = {},
        };

        // copy memory into variant and do size check
        std::memcpy(flavourField.data.data(), def->getBufferPointer(), size);

        // create widgets from slang attributes
        slang::VariableReflection* var = slangField->getVariable();
        for (unsigned a = 0; a < var->getUserAttributeCount(); a++)
        {
            auto*       attr = var->getUserAttributeByIndex(a);
            string_view name = attr->getName();

            if (name == "Slider")
            {
                float min, max;
                attr->getArgumentValueFloat(0, &min);
                attr->getArgumentValueFloat(1, &max);
                flavourField.widgets.push_back(widgets::Slider{.min = min, .max = max});
            }
            else if (name == "Drag")
            {
                float speed;
                int   scaling;
                attr->getArgumentValueFloat(0, &speed);
                attr->getArgumentValueInt(1, &scaling);
                flavourField.widgets.push_back(
                    widgets::Drag{.scaling = widgets::Drag::Scaling(scaling), .speed = speed}
                );
            }
            else if (name == "Mouse")
            {
                flavourField.widgets.push_back(widgets::Mouse{});
            }
        }

        // store Field in Flavour
        flavour.fields.push_back(flavourField);
    }
}

////////////////////////////////////////////////////////////