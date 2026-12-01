#pragma once
#include <array>
#include <vector>

#include "colo/PatternState.hpp"

namespace colo {

enum class Cause { Inserted = 0, Deleted = 1, Utility = 2, Neighborhood = 3 };
constexpr int kCauseCount = 4;

struct Attribution {
    double deltaScore = 0.0;                    // score after - score before
    std::array<double, kCauseCount> byCause{};  // parts that sum to deltaScore
};

// Splits the change of one pattern's score between two snapshots into the parts
// caused by inserted, deleted, utility-changed instances and by instances whose
// participation changed because a neighbor appeared or disappeared.
// Delta = sum_o [a'(o) - a(o) - score_before (u'(o) - u(o))] / D_after,
// a(o) = u(o) [o participates]. Participation terms use the Horvitz-Thompson
// weight of the state they come from, utility terms are exact.
//
// When both samples come from the same persistent seeds, an instance is in
// both samples with probability min(p_before, p_after). The neighborhood part,
// which only counts instances whose participation flipped, is then estimated
// from the instances kept in both samples. Most instances do not flip, so this
// part has a small variance. With independent seeds the joint probability is
// p_before * p_after.
enum class SeedCoordination { Persistent, Independent };

// The (estimated) part of the change contributed by one instance.
struct Contribution {
    int id;
    Cause cause;
    double value;  // already divided by the denominator after the change
};

class ChangeAttributor {
public:
    explicit ChangeAttributor(SeedCoordination coordination = SeedCoordination::Persistent)
        : coordination_(coordination) {}
    Attribution attribute(PatternKey pattern, const PatternState& before, const PatternState& after) const;
    // Nonzero contributions of single instances; they sum to attribute().deltaScore.
    std::vector<Contribution> contributions(PatternKey pattern, const PatternState& before,
                                            const PatternState& after) const;

private:
    static double weighted(const PatternState& state, int index, PatternKey pattern, double value);
    double neighborhoodTerm(const PatternState& before, int j, const PatternState& after, int i, PatternKey pattern,
                            double utility) const;

    SeedCoordination coordination_;
};

}  // namespace colo
