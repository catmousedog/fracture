#pragma once

#include "flavours/Flavour.hpp"
#include "util/Basics.hpp"

#include <glm/glm.hpp>
#include <memory>

namespace slang
{

struct VariableLayoutReflection;

}

class SlangContext
{
  public:
    explicit SlangContext();
    ~SlangContext();

    vector<uint32_t> compileComputeShader(Flavours& flavours);

  private:
    void fillFlavour(slang::VariableLayoutReflection* slangFlavour, Flavour& flavour);

    struct Impl;
    std::unique_ptr<Impl> _impl;
};