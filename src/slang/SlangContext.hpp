#pragma once

#include "flavours/Flavour.hpp"
#include "util/Basics.hpp"

#include <glm/glm.hpp>
#include <memory>

class SlangContext
{
  public:
    explicit SlangContext();
    ~SlangContext();

    vector<uint32_t> compileComputeShader(Flavours& flavours);

  private:
    struct Impl;
    std::unique_ptr<Impl> _impl;
};