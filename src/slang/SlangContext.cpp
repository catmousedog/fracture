#include "SlangContext.hpp"

#include "flavours/Widgets.hpp"
#include "util/Basics.hpp"
#include "util/Log.hpp"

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

constexpr Flavour::Field::Variant convert(slang::TypeReflection* type)
{
    switch (type->getKind())
    {
    case slang::TypeReflection::Kind::Scalar:
        return real{};
    case slang::TypeReflection::Kind::Vector:

        switch (type->getElementCount())
        {
        case 2:
            return glm::vec<2, real>{};
        }

        break;
    default:
        break;
    }

    FATAL("slang reflection could not be converted to SlangData");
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
        if (std::string_view(var->getName()) != "flavours") // hard coded name in compute.slang
            continue;

        auto* constantBuffer = var->getTypeLayout()->getElementTypeLayout(); // ConstantBuffer<Flavours>
        flavours.size        = constantBuffer->getSize();                    // total UBO size

        // for each flavour: fractal, function, filter
        for (unsigned k = 0; k < constantBuffer->getFieldCount(); k++)
        {
            auto* slangFlavour = constantBuffer->getFieldByIndex(k);

            std::string_view flavourName = slangFlavour->getName();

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

        // parse from slang API to Flavour::Field
        Flavour::Field flavourField{
            .name    = slangField->getName(),
            .offset  = slangField->getOffset(), // offset within Flavour::Field
            .variant = convert(slangFieldLayout->getType())
        };

        // copy memory into variant and do size check
        std::visit(
            [&](auto& sf)
            {
                if (def->getBufferSize() != sizeof(sf)) // size of Flavour::Field
                    FATAL(
                        "SlangField does not match buffer size for: {} : {}",
                        slangFlavour->getName(),
                        slangField->getName()
                    );

                std::memcpy(&sf, def->getBufferPointer(), sizeof(sf));
            },
            flavourField.variant
        );

        // store widget attribute
        slang::VariableReflection* var = slangField->getVariable();
        if (auto* a = var->findUserAttributeByName(_impl->global, "Slider"))
        {
            float min, max;
            a->getArgumentValueFloat(0, &min);
            a->getArgumentValueFloat(1, &max);
            flavourField.widget = widgets::Slider{.min = min, .max = max};
        }
        else if (var->findUserAttributeByName(_impl->global, "Drag"))
        {
            flavourField.widget = widgets::Drag{};
        }
        else if (var->findUserAttributeByName(_impl->global, "Mouse"))
        {
            flavourField.widget = widgets::Mouse{};
        }
        else
        {
            // WIP Don't error here since empty UBO would also fail here?
            Log::error("Unrecognized attribute in slang reflection: {}", var->getName());
        }

        // store Field in Flavour
        flavour.fields.push_back(flavourField);
    }
}

////////////////////////////////////////////////////////////