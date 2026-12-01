#include "colo/ErrorBound.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "colo/Check.hpp"

namespace colo {

namespace {
double binomial(int n, int k) {
    double r = 1.0;
    for (int i = 1; i <= k; ++i) r = r * (n - k + i) / i;
    return r;
}
}  // namespace

double upperConfidence(double yHat, double scale, double log) {
    const double a = std::sqrt(scale * log / 2.0);
    const double root = a + std::sqrt(a * a + std::max(0.0, yHat) + 2.0 * scale * log / 3.0);
    return root * root;
}

namespace {
double allPairs(int featureCount, int maxPatternSize) {
    double patternsPerFeature = 0.0;
    for (int j = 1; j < maxPatternSize; ++j) patternsPerFeature += binomial(featureCount - 1, j);
    return featureCount * patternsPerFeature;
}
}  // namespace

BernsteinBound::BernsteinBound(int samplePerFeature, double delta, int featureCount, int maxPatternSize,
                               int snapshots)
    : BernsteinBound(samplePerFeature, delta, allPairs(featureCount, maxPatternSize) * snapshots) {}

BernsteinBound::BernsteinBound(int samplePerFeature, double delta, double events)
    : samplePerFeature_(samplePerFeature) {
    if (!(delta > 0.0 && delta < 1.0) || !(events >= 1.0)) fail<std::invalid_argument>("bound parameters");
    logTerm_ = std::log(2.0 * events / delta);
}

double BernsteinBound::operator()(double score) const {
    const double m = samplePerFeature_;
    return std::sqrt(2.0 * score * logTerm_ / m) + 2.0 * logTerm_ / (3.0 * m);
}

double BernsteinBound::radiusAt(double estimate) const {
    return (*this)(std::min(1.0, upperConfidence(estimate, 1.0 / samplePerFeature_, logTerm_)));
}

}  // namespace colo
