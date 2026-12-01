#include "colo/GainBound.hpp"

#include <cmath>
#include <stdexcept>

#include "colo/Check.hpp"
#include "colo/PatternState.hpp"

namespace colo {

GainBound::GainBound(const BernsteinBound& scoreBound, int samplePerFeature, double delta, double queryTriples)
    : scoreBound_(scoreBound), samplePerFeature_(samplePerFeature) {
    if (!(delta > 0.0 && delta < 1.0) || !(queryTriples >= 1.0)) fail<std::invalid_argument>("gain bound");
    logTerm_ = std::log(2.0 * queryTriples / delta);
}

double GainBound::operator()(const GainEstimate& e, const Snapshot& snapshot, int feature, double utility) const {
    const std::vector<int> features = Pattern::decode(e.pattern);
    const double denominatorAfter = ScoreTable::denominator(e.pattern, snapshot) + utility;
    // Upper confidence value of the true score, then its Bernstein radius.
    const double m = samplePerFeature_;
    double bound = scoreBound_.radiusAt(e.before) * utility / denominatorAfter;
    if (!e.joins || !e.sampledChange) return bound;  // the change near p carries no sampling error
    for (std::size_t i = 0; i < features.size(); ++i) {
        if (features[i] == feature) continue;  // the new instance is counted exactly
        const double tau = snapshot.totalUtility(features[i]) / m;
        // Instances with utility >= tau are always sampled and add no error, so the
        // variance term only needs the utility of instances below the threshold.
        const double added = upperConfidence(e.addedUncertainByFeature[i], tau, logTerm_);
        bound += (std::sqrt(2.0 * tau * added * logTerm_) + 2.0 * tau * logTerm_ / 3.0) / denominatorAfter;
    }
    return bound;
}

}  // namespace colo
