#include "colo/PatternState.hpp"

#include <algorithm>
#include <stdexcept>

#include "colo/Check.hpp"

namespace colo {

double ScoreTable::numerator(PatternKey pattern) const {
    auto it = numerator_.find(pattern);
    return it == numerator_.end() ? 0.0 : it->second;
}

double ScoreTable::denominator(PatternKey pattern, const Snapshot& snapshot) {
    double total = 0.0;
    for (int f : Pattern::decode(pattern)) total += snapshot.totalUtility(f);
    return total;
}

double ScoreTable::score(PatternKey pattern, const Snapshot& snapshot) const {
    const double d = denominator(pattern, snapshot);
    return d > 0.0 ? numerator(pattern) / d : 0.0;
}

PatternState::PatternState(const Snapshot& snapshot)
    : snapshot_(snapshot), probability_(snapshot.size(), 0.0), patterns_(snapshot.size()) {}

void PatternState::record(int index, double inclusionProbability, std::vector<PatternKey> patterns) {
    if (!(inclusionProbability > 0.0 && inclusionProbability <= 1.0)) fail<std::invalid_argument>("probability");
    if (known(index)) fail<std::logic_error>("instance recorded twice");
    probability_[index] = inclusionProbability;
    ++knownCount_;
    const double weight = snapshot_.at(index).utility / inclusionProbability;
    for (PatternKey c : patterns) table_.add(c, weight);
    patterns_[index] = std::move(patterns);
}

bool PatternState::participates(int index, PatternKey pattern) const {
    const std::vector<PatternKey>& ps = patterns_[index];
    return std::binary_search(ps.begin(), ps.end(), pattern);
}

}  // namespace colo
