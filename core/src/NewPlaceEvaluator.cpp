#include "colo/NewPlaceEvaluator.hpp"

#include <algorithm>
#include <stdexcept>

#include "colo/Check.hpp"

namespace colo {

bool NewPlaceEvaluator::participates(int o, PatternKey c) const {
    if (state_.known(o)) return state_.participates(o, c);
    const std::vector<PatternKey> patterns = enumerator_.participation(o);
    return std::binary_search(patterns.begin(), patterns.end(), c);
}

double NewPlaceEvaluator::addedWeight(int o) const {
    const double u = state_.snapshot().at(o).utility;
    return mode_ == LocalChange::ExactLocal ? u : u / state_.inclusionProbability(o);
}

std::vector<GainEstimate> NewPlaceEvaluator::evaluate(const Point& p, int feature, double utility,
                                                    const std::vector<PatternKey>& targets) const {
    const Snapshot& snapshot = state_.snapshot();
    const auto rows = enumerator_.rowInstancesWith(p, feature);
    std::vector<GainEstimate> gains;
    gains.reserve(targets.size());
    for (PatternKey c : targets) {
        if (!Pattern::contains(c, feature)) fail<std::invalid_argument>("target pattern must contain the feature");
        const double numerator = state_.table().numerator(c);
        const double denominator = ScoreTable::denominator(c, snapshot);
        const std::vector<int> features = Pattern::decode(c);
        std::vector<double> addedByFeature(features.size(), 0.0), addedUncertain(features.size(), 0.0);
        double added = 0.0;
        bool joins = false;
        auto it = rows.find(c);
        if (it != rows.end()) {
            joins = true;
            added += utility;
            for (int o : it->second) {
                if (mode_ == LocalChange::Sampled && !state_.known(o)) continue;
                if (participates(o, c)) continue;
                const double w = addedWeight(o);
                added += w;
                const auto pos = std::find(features.begin(), features.end(), snapshot.at(o).feature) - features.begin();
                addedByFeature[pos] += w;
                if (mode_ == LocalChange::Sampled && state_.inclusionProbability(o) < 1.0) addedUncertain[pos] += w;
            }
        }
        const double before = numerator / denominator;
        const double after = (numerator + added) / (denominator + utility);
        gains.push_back(GainEstimate{c, before, after, after - before, joins, std::move(addedByFeature), std::move(addedUncertain),
                                     mode_ == LocalChange::Sampled});
    }
    return gains;
}

}  // namespace colo
