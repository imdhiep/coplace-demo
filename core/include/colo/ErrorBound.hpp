#pragma once

namespace colo {

// Largest y with y <= yHat + sqrt(2 scale y log) + 2 scale log / 3, i.e. an upper
// confidence value for a quantity whose Bernstein radius has this form.
double upperConfidence(double yHat, double scale, double log);

// Bernstein bound eps(x) = sqrt(2 x L / m) + 2 L / (3 m) for a score value x,
// with L = ln(2 P T / delta) over P feature-pattern pairs and T snapshots.
class BernsteinBound {
public:
    // Union over every feature-pattern pair of every snapshot.
    BernsteinBound(int samplePerFeature, double delta, int featureCount, int maxPatternSize, int snapshots);
    // Union over `events` feature-pattern pairs, e.g. the features of one pattern the user asks about.
    BernsteinBound(int samplePerFeature, double delta, double events);
    double operator()(double score) const;
    // Radius at the upper confidence value of an estimated score.
    double radiusAt(double estimate) const;
    double logTerm() const { return logTerm_; }

private:
    int samplePerFeature_;
    double logTerm_;
};

}  // namespace colo
