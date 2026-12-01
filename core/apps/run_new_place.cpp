// Experiment: gain of opening one new place, exact vs. sampled state.
// usage: run_new_place DATA_DIR OUT_DIR t d k feature[,feature...] m[,m...] seeds patternsPerFeature
#include <chrono>
#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "Metrics.hpp"
#include "colo/ErrorBound.hpp"
#include "colo/ExactMiner.hpp"
#include "colo/GainBound.hpp"
#include "colo/SampleEstimator.hpp"
#include "colo/NewPlaceEvaluator.hpp"

using namespace colo;
using Clock = std::chrono::steady_clock;

namespace {

std::vector<int> parseList(const std::string& s) {
    std::vector<int> out;
    std::stringstream ss(s);
    for (std::string item; std::getline(ss, item, ',');) out.push_back(std::stoi(item));
    return out;
}

double seconds(Clock::time_point a, Clock::time_point b) { return std::chrono::duration<double>(b - a).count(); }

// Candidate locations: grid points with at least one instance within distance d.
std::vector<Point> candidateGrid(const Snapshot& s, const GridIndex& grid, double d, double spacing) {
    double minX = 1e18, maxX = -1e18, minY = 1e18, maxY = -1e18;
    for (const Instance& o : s.instances()) {
        minX = std::min(minX, o.location.x); maxX = std::max(maxX, o.location.x);
        minY = std::min(minY, o.location.y); maxY = std::max(maxY, o.location.y);
    }
    std::vector<Point> out;
    for (double x = minX; x <= maxX; x += spacing)
        for (double y = minY; y <= maxY; y += spacing) {
            bool any = false;
            grid.forEachWithin({x, y}, d, [&](int) { any = true; });
            if (any) out.push_back({x, y});
        }
    return out;
}

// The patterns containing g with the highest exact score.
std::vector<PatternKey> topPatterns(const PatternState& exact, int g, int count) {
    std::vector<std::pair<double, PatternKey>> scored;
    for (const auto& [c, num] : exact.table().numerators())
        if (Pattern::contains(c, g)) scored.emplace_back(exact.table().score(c, exact.snapshot()), c);
    std::sort(scored.rbegin(), scored.rend());
    std::vector<PatternKey> out;
    for (int i = 0; i < count && i < static_cast<int>(scored.size()); ++i) out.push_back(scored[i].second);
    return out;
}

double medianUtility(const Snapshot& s, int g) {
    std::vector<double> u;
    for (const Instance& o : s.instances())
        if (o.feature == g) u.push_back(o.utility);
    std::nth_element(u.begin(), u.begin() + u.size() / 2, u.end());
    return u[u.size() / 2];
}

std::string patternName(PatternKey c) {
    std::string out;
    for (int f : Pattern::decode(c)) out += (out.empty() ? "" : "+") + std::to_string(f);
    return out;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 10) {
        std::fprintf(stderr, "usage: run_new_place DATA OUT t d k features ms seeds patternsPerFeature\n");
        return 2;
    }
    const std::string data = argv[1], out = argv[2];
    const int t = std::stoi(argv[3]);
    const double d = std::stod(argv[4]);
    const int k = std::stoi(argv[5]);
    const std::vector<int> features = parseList(argv[6]), ms = parseList(argv[7]);
    const int seeds = std::stoi(argv[8]), patternsPerFeature = std::stoi(argv[9]);

    SnapshotLoader loader(data + "/venues.tsv", data + "/snapshots.tsv", readFeatureCount(data + "/features.tsv"));
    const Snapshot s = loader.snapshot(t);
    GridIndex grid(s, d);
    CliqueEnumerator enumerator(s, grid, d, k);

    auto t0 = Clock::now();
    const PatternState exact = ExactMiner(enumerator).mine(s);
    const double exactMineTime = seconds(t0, Clock::now());
    const std::vector<Point> candidates = candidateGrid(s, grid, d, d);
    std::printf("instances %d, candidates %zu, exact mining %.3f s\n", s.size(), candidates.size(), exactMineTime);
    std::fflush(stdout);

    std::ofstream summary(out + "/new_place_summary.csv");
    summary << "feature,pattern,mode,exact_score,m,seed,known,mae,max_err,spearman,top10_precision,regret,coverage,mean_bound,best_gain,best_bound\n";
    std::ofstream timing(out + "/new_place_timing.csv");
    timing << "feature,method,m,seed,state_seconds,eval_seconds,candidates,known\n";
    std::ofstream raw(out + "/new_place_raw_m300_seed0.csv");
    raw << "feature,pattern,x,y,exact_gain,est_gain\n";

    for (int g : features) {
        const std::vector<PatternKey> targets = topPatterns(exact, g, patternsPerFeature);
        const double uq = medianUtility(s, g);
        NewPlaceEvaluator exactEvaluator(exact, enumerator);
        std::vector<std::vector<double>> exactGain(targets.size(), std::vector<double>(candidates.size()));
        t0 = Clock::now();
        for (std::size_t j = 0; j < candidates.size(); ++j) {
            auto gains = exactEvaluator.evaluate(candidates[j], g, uq, targets);
            for (std::size_t i = 0; i < targets.size(); ++i) exactGain[i][j] = gains[i].gain;
        }
        timing << g << ",exact,0,0," << exactMineTime << "," << seconds(t0, Clock::now()) << ","
               << candidates.size() << "," << s.size() << "\n";

        // Existing approach: insert the place and re-mine the snapshot, for a few candidates.
        const int remineCount = 20;
        int newId = 0;
        for (const Instance& o : s.instances()) newId = std::max(newId, o.id + 1);
        t0 = Clock::now();
        for (int j = 0; j < remineCount; ++j) {
            std::vector<Instance> withQ = s.instances();
            withQ.push_back(Instance{newId, g, candidates[j * candidates.size() / remineCount], uq});
            Snapshot s2(withQ, s.featureCount());
            GridIndex grid2(s2, d);
            CliqueEnumerator en2(s2, grid2, d, k);
            PatternState again = ExactMiner(en2).mine(s2);
            (void)again;
        }
        timing << g << ",remine_per_candidate,0,0,0," << seconds(t0, Clock::now()) / remineCount << ",1,"
               << s.size() << "\n";

        for (int m : ms)
            for (int seed = 0; seed < seeds; ++seed) {
                t0 = Clock::now();
                const PatternState est =
                    SampleEstimator(enumerator).estimate(s, ThresholdSampler(m, SeedFunction(seed)).draw(s));
                const double stateTime = seconds(t0, Clock::now());
                for (LocalChange mode : {LocalChange::Sampled, LocalChange::ExactLocal}) {
                const char* modeName = mode == LocalChange::Sampled ? "sampled" : "exact_local";
                NewPlaceEvaluator sampledEvaluator(est, enumerator, mode);
                std::vector<std::vector<double>> estGain(targets.size(), std::vector<double>(candidates.size()));
                t0 = Clock::now();
                std::vector<std::vector<GainEstimate>> estimates(candidates.size());
                for (std::size_t j = 0; j < candidates.size(); ++j) {
                    estimates[j] = sampledEvaluator.evaluate(candidates[j], g, uq, targets);
                    for (std::size_t i = 0; i < targets.size(); ++i) estGain[i][j] = estimates[j][i].gain;
                }
                const double evalTime = seconds(t0, Clock::now());
                const BernsteinBound scoreBound(m, 0.1, s.featureCount(), k, 1);
                const GainBound gainBound(scoreBound, m, 0.1,
                                          static_cast<double>(candidates.size()) * targets.size() * (k - 1));
                std::vector<std::vector<double>> bound(targets.size(), std::vector<double>(candidates.size()));
                for (std::size_t j = 0; j < candidates.size(); ++j)
                    for (std::size_t i = 0; i < targets.size(); ++i)
                        bound[i][j] = gainBound(estimates[j][i], s, g, uq);
                timing << g << "," << modeName << "," << m << "," << seed << "," << stateTime << "," << evalTime << ","
                       << candidates.size() << "," << est.knownCount() << "\n";
                for (std::size_t i = 0; i < targets.size(); ++i) {
                    double mae = 0, maxErr = 0, covered = 0, meanBound = 0;
                    for (std::size_t j = 0; j < candidates.size(); ++j) {
                        const double e = std::fabs(estGain[i][j] - exactGain[i][j]);
                        mae += e / candidates.size();
                        maxErr = std::max(maxErr, e);
                        covered += (e <= bound[i][j]) / static_cast<double>(candidates.size());
                        meanBound += bound[i][j] / candidates.size();
                    }
                    const int bestExact = eval::topIndices(exactGain[i], 1)[0];
                    const int bestEst = eval::topIndices(estGain[i], 1)[0];
                    const double regret = exactGain[i][bestExact] - exactGain[i][bestEst];
                    summary << g << "," << patternName(targets[i]) << "," << modeName << ","
                            << exact.table().score(targets[i], s) << ","
                            << m << "," << seed << "," << est.knownCount() << "," << mae << "," << maxErr << ","
                            << eval::spearman(exactGain[i], estGain[i]) << ","
                            << eval::topKPrecision(exactGain[i], estGain[i], 10) << "," << regret << "," << covered
                            << "," << meanBound << "," << exactGain[i][bestExact] << "," << bound[i][bestEst] << "\n";
                    if (m == 300 && seed == 0 && mode == LocalChange::Sampled)
                        for (std::size_t j = 0; j < candidates.size(); ++j)
                            raw << g << "," << patternName(targets[i]) << "," << candidates[j].x << ","
                                << candidates[j].y << "," << exactGain[i][j] << "," << estGain[i][j] << "\n";
                }
                }  // modes
            }
        std::printf("feature %d done\n", g);
        std::fflush(stdout);
    }
    return 0;
}
