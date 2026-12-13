#pragma once
// Compile-only stub of the Logos module context. Real builds use logos-module-builder.
#include <string>

class LogosModuleContext {
public:
    virtual ~LogosModuleContext() = default;
    std::string instancePersistencePath() const { return {}; }
};
