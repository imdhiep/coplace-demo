// Scaling test on tiled data: time and state size of the exact and the sampled
// state, time per candidate location of a new place, and change attribution between two snapshots.
// usage: run_scale DATA label t d k m candidates patterns
#include <chrono>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "colo/ChangeAttributor.hpp"
#include "colo/ExactMiner.hpp"
#include "colo/SampleEstimator.hpp"
#include "colo/NewPlaceEvaluator.hpp"

using namespace colo;
using Clock = std::chrono::steady_clock;

namespace {
double seconds(Clock::time_point a) { return std::chrono::duration<double>(Clock::now() - a).count(); }

long entries(const PatternState& s) {
    long total = 0;
    for (int i = 0; i < s.snapshot().size(); ++i) total += static_cast<long>(s.patternsOf(i).size());
    return total;
}

std::vector<PatternKey> topPatterns(const PatternState& exact, int count) {
    std::vector<std::pair<double, PatternKey>> scored;
    for (const auto& [c, n] : exact.table().numerators()) scored.emplace_back(exact.table().score(c, exact.snapshot()), c);
    std::sort(scored.rbegin(), scored.rend());
    std::vector<PatternKey> out;
    for (int i = 0; i < count && i < static_cast<int>(scored.size()); ++i) out.push_back(scored[i].second);
    return out;
}
}  // namespace

int main(int argc, char** argv) {
    if (argc != 9) return 2;
    const std::string data = argv[1], label = argv[2];
    const int t = std::stoi(argv[3]);
    const double d = std::stod(argv[4]);
    const int k = std::stoi(argv[5]), m = std::stoi(argv[6]), nCand = std::stoi(argv[7]), nPat = std::stoi(argv[8]);
    SnapshotLoader loader(data + "/venues.tsv", data + "/snapshots.tsv", readFeatureCount(data + "/features.tsv"));
    const Snapshot before = loader.snapshot(t - 1), after = loader.snapshot(t);
    GridIndex gb(before, d), ga(after, d);
    CliqueEnumerator eb(before, gb, d, k), ea(after, ga, d, k);
    const ThresholdSampler sampler(m, SeedFunction(1));

    auto t0 = Clock::now();
    const PatternState exactAfter = ExactMiner(ea).mine(after);
    const double exactTime = seconds(t0);
    t0 = Clock::now();
    const PatternState sampledAfter = SampleEstimator(ea).estimate(after, sampler.draw(after));
    const double sampledTime = seconds(t0);

    // Opening a place: candidates are instances' locations in the first tile (shifted 50 m), feature 4.
    std::vector<Point> candidates;
    for (int i = 0; i < after.size() && static_cast<int>(candidates.size()) < nCand; i += 3)
        if (after.at(i).location.x < 100000.0) candidates.push_back({after.at(i).location.x + 50.0, after.at(i).location.y});
    std::vector<PatternKey> targets;
    for (PatternKey c : topPatterns(exactAfter, 200))
        if (Pattern::contains(c, 4) && targets.size() < 5) targets.push_back(c);
    const NewPlaceEvaluator exactEvaluator(exactAfter, ea), localEvaluator(sampledAfter, ea, LocalChange::ExactLocal);
    double maxErr = 0.0;
    t0 = Clock::now();
    std::vector<std::vector<GainEstimate>> local;
    for (const Point& p : candidates) local.push_back(localEvaluator.evaluate(p, 4, 3.0, targets));
    const double localPer = seconds(t0) / candidates.size();
    for (std::size_t j = 0; j < candidates.size(); ++j) {
        auto ex = exactEvaluator.evaluate(candidates[j], 4, 3.0, targets);
        for (std::size_t i = 0; i < targets.size(); ++i) maxErr = std::max(maxErr, std::fabs(ex[i].gain - local[j][i].gain));
    }

    // Change attribution between t-1 and t.
    t0 = Clock::now();
    const PatternState exactBefore = ExactMiner(eb).mine(before);
    const std::vector<PatternKey> pats = topPatterns(exactBefore, nPat);
    std::vector<Attribution> exactAttr;
    for (PatternKey c : pats) exactAttr.push_back(ChangeAttributor().attribute(c, exactBefore, exactAfter));
    const double exactAttrTime = seconds(t0) + exactTime;
    t0 = Clock::now();
    const PatternState sampledBefore = SampleEstimator(eb).estimate(before, sampler.draw(before));
    double nbErr = 0.0;
    for (std::size_t i = 0; i < pats.size(); ++i) {
        const Attribution a = ChangeAttributor().attribute(pats[i], sampledBefore, sampledAfter);
        nbErr += std::fabs(a.byCause[3] - exactAttr[i].byCause[3]) / pats.size();
    }
    const double sampledAttrTime = seconds(t0) + sampledTime;

    std::printf("%s,%d,%.4f,%ld,%.4f,%ld,%d,%.3e,%.3e,%.4f,%.4f,%.5f\n", label.c_str(), after.size(), exactTime,
                entries(exactAfter), sampledTime, entries(sampledAfter), sampledAfter.knownCount(), localPer, maxErr,
                exactAttrTime, sampledAttrTime, nbErr);
    return 0;
}
