#include "colo/ChangeAttributor.hpp"

#include <algorithm>

namespace colo {

double ChangeAttributor::weighted(const PatternState& state, int index, PatternKey pattern, double value) {
    if (!state.known(index) || !state.participates(index, pattern)) return 0.0;
    return value / state.inclusionProbability(index);
}

double ChangeAttributor::neighborhoodTerm(const PatternState& before, int j, const PatternState& after, int i,
                                         PatternKey pattern, double utility) const {
    if (!before.known(j) || !after.known(i)) return 0.0;
    const int flip = static_cast<int>(after.participates(i, pattern)) - static_cast<int>(before.participates(j, pattern));
    if (flip == 0) return 0.0;
    const double pb = before.inclusionProbability(j), pa = after.inclusionProbability(i);
    const double joint = coordination_ == SeedCoordination::Persistent ? std::min(pb, pa) : pb * pa;
    return flip * utility / joint;
}

std::vector<Contribution> ChangeAttributor::contributions(PatternKey c, const PatternState& before,
                                                        const PatternState& after) const {
    const Snapshot& sb = before.snapshot();
    const Snapshot& sa = after.snapshot();
    const double scoreBefore = before.table().score(c, sb);
    const double denominatorAfter = ScoreTable::denominator(c, sa);
    std::vector<Contribution> out;
    auto add = [&](int id, Cause cause, double value) {
        if (value != 0.0) out.push_back(Contribution{id, cause, value / denominatorAfter});
    };
    for (int i = 0; i < sa.size(); ++i) {
        const Instance& o = sa.at(i);
        if (!Pattern::contains(c, o.feature)) continue;
        const int j = sb.indexOfId(o.id);
        if (j < 0) {
            add(o.id, Cause::Inserted, weighted(after, i, c, o.utility) - scoreBefore * o.utility);
            continue;
        }
        const double oldUtility = sb.at(j).utility;
        add(o.id, Cause::Utility, weighted(after, i, c, o.utility - oldUtility) - scoreBefore * (o.utility - oldUtility));
        add(o.id, Cause::Neighborhood, neighborhoodTerm(before, j, after, i, c, oldUtility));
    }
    for (int j = 0; j < sb.size(); ++j) {
        const Instance& o = sb.at(j);
        if (!Pattern::contains(c, o.feature) || sa.indexOfId(o.id) >= 0) continue;
        add(o.id, Cause::Deleted, -weighted(before, j, c, o.utility) + scoreBefore * o.utility);
    }
    return out;
}

Attribution ChangeAttributor::attribute(PatternKey c, const PatternState& before, const PatternState& after) const {
    Attribution result;
    for (const Contribution& x : contributions(c, before, after)) {
        result.byCause[static_cast<int>(x.cause)] += x.value;
        result.deltaScore += x.value;
    }
    return result;
}

}  // namespace colo
