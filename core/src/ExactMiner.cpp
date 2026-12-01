#include "colo/ExactMiner.hpp"

namespace colo {

PatternState ExactMiner::mine(const Snapshot& snapshot) const {
    PatternState state(snapshot);
    for (int i = 0; i < snapshot.size(); ++i) state.record(i, 1.0, enumerator_.participation(i));
    return state;
}

}  // namespace colo
