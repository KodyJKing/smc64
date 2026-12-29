#pragma once

#include "spark/mod/ModId.hpp"

namespace Mod::Mario::ThirdPersonFix {
    void registerHandlers(Spark::ModId modId);
    void free();
}
