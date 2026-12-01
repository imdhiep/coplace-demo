#pragma once
#include <unordered_map>
#include <vector>

#include "colo/Dataset.hpp"
#include "colo/Pattern.hpp"

namespace colo {

// Participating utility per pattern, summed over the instances recorded so far.
class ScoreTable {
public:
    void add(PatternKey pattern, double value) { numerator_[pattern] += value; }
    double numerator(PatternKey pattern) const;
    double score(PatternKey pattern, const Snapshot& snapshot) const;
    static double denominator(PatternKey pattern, const Snapshot& snapshot);
    const std::unordered_map<PatternKey, double>& numerators() const { return numerator_; }

private:
    std::unordered_map<PatternKey, double> numerator_;
};

// What is known about the participation of the instances of one snapshot.
// An instance is either unknown (not sampled) or known with its inclusion
// probability p. Its utility enters the table with the Horvitz-Thompson
// weight u/p, so an exact state is the special case p = 1 for every instance.
class PatternState {
public:
    explicit PatternState(const Snapshot& snapshot);

    void record(int index, double inclusionProbability, std::vector<PatternKey> patterns);

    const Snapshot& snapshot() const { return snapshot_; }
    bool known(int index) const { return probability_[index] > 0.0; }
    double inclusionProbability(int index) const { return probability_[index]; }
    bool participates(int index, PatternKey pattern) const;
    const std::vector<PatternKey>& patternsOf(int index) const { return patterns_[index]; }
    const ScoreTable& table() const { return table_; }
    int knownCount() const { return knownCount_; }

private:
    const Snapshot& snapshot_;
    std::vector<double> probability_;
    std::vector<std::vector<PatternKey>> patterns_;
    ScoreTable table_;
    int knownCount_ = 0;
};

}  // namespace colo
