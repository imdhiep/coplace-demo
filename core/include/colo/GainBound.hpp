#pragma once
#include "colo/Dataset.hpp"
#include "colo/ErrorBound.hpp"
#include "colo/NewPlaceEvaluator.hpp"

namespace colo {

// Bound on |estimated gain - true gain| for the gain of opening a place, computed from a threshold sample.
// G^ - G = (N^ - N)(1/D' - 1/D) + sum_f (A^_f - A_f) / D', where A_f is the
// utility of the instances of f that start to participate. The first term is at
// most eps(score) u_q / D'. Each A^_f is a Horvitz-Thompson sum with terms bounded
// by tau_f and variance only from instances with utility below tau_f, so
// |A^_f - A_f| <= sqrt(2 tau_f A_f^low L') + 2 tau_f L' / 3, with
// L' = ln(2 Q / delta) over Q (query, pattern, feature) triples. True values are
// replaced by upper confidence values obtained by inverting the same inequality.
class GainBound {
public:
    GainBound(const BernsteinBound& scoreBound, int samplePerFeature, double delta, double queryTriples);
    double operator()(const GainEstimate& estimate, const Snapshot& snapshot, int feature, double utility) const;

private:
    const BernsteinBound& scoreBound_;
    int samplePerFeature_;
    double logTerm_;
};

}  // namespace colo
