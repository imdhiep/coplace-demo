#pragma once
#include "colo/CliqueEnumerator.hpp"
#include "colo/PatternState.hpp"

namespace colo {

// Computes the participation of every instance (the exact reference).
class ExactMiner {
public:
    explicit ExactMiner(const CliqueEnumerator& enumerator) : enumerator_(enumerator) {}
    PatternState mine(const Snapshot& snapshot) const;

private:
    const CliqueEnumerator& enumerator_;
};

}  // namespace colo
