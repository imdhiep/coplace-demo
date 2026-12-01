#pragma once
#include <vector>

#include "colo/CliqueEnumerator.hpp"
#include "colo/PatternState.hpp"

namespace colo {

struct GainEstimate {
    PatternKey pattern;
    double before;  // score without the new instance
    double after;   // score with the new instance
    double gain;    // after - before
    bool joins;     // the new instance lies in a row instance of the pattern
    // Utility mass of the instances that start to participate, per feature of
    // the pattern in pattern order (estimated with HT weights on a sampled state).
    std::vector<double> addedByFeature;
    // The part of addedByFeature that comes from instances sampled with
    // probability below one. Only this part has sampling error.
    std::vector<double> addedUncertainByFeature;
    bool sampledChange;  // the change near p was estimated from the sample
};

// How the change near the new instance is computed.
//  Sampled:    only sampled instances count, with their Horvitz-Thompson weights.
//  ExactLocal: every instance within the neighbor distance of p is checked; the
//              participation of an instance the state does not know is computed
//              on demand. The change is then exact and only the score before the
//              insertion comes from the state.
enum class LocalChange { Sampled, ExactLocal };

// Answers "what if an instance of `feature` with this utility opened at p?"
// from a PatternState. Only instances within the neighbor distance of p can
// change, and only from not participating to participating.
class NewPlaceEvaluator {
public:
    NewPlaceEvaluator(const PatternState& state, const CliqueEnumerator& enumerator,
                    LocalChange mode = LocalChange::Sampled)
        : state_(state), enumerator_(enumerator), mode_(mode) {}

    // `targets` are patterns that contain `feature`.
    std::vector<GainEstimate> evaluate(const Point& p, int feature, double utility,
                                       const std::vector<PatternKey>& targets) const;

private:
    // Whether instance o takes part in c, and the weight it adds if it starts to.
    bool participates(int o, PatternKey c) const;
    double addedWeight(int o) const;

    const PatternState& state_;
    const CliqueEnumerator& enumerator_;
    LocalChange mode_;
};

}  // namespace colo
