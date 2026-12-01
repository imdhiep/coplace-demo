// Change attribution experiment: split the score change of a pattern between two
// monthly snapshots into causes; exact vs. sampled with persistent seeds vs.
// sampled with independent seeds.
// usage: run_change DATA OUT d k m[,m...] seeds patternsPerUpdate
#include <cstdio>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "colo/ChangeAttributor.hpp"
#include "colo/ExactMiner.hpp"
#include "colo/SampleEstimator.hpp"

using namespace colo;

namespace {

std::vector<int> parseList(const std::string& s) {
    std::vector<int> out;
    std::stringstream ss(s);
    for (std::string item; std::getline(ss, item, ',');) out.push_back(std::stoi(item));
    return out;
}

// One snapshot with its index structures (kept alive together).
struct Indexed {
    Snapshot snapshot;
    GridIndex grid;
    CliqueEnumerator enumerator;
    Indexed(Snapshot s, double d, int k) : snapshot(std::move(s)), grid(snapshot, d), enumerator(snapshot, grid, d, k) {}
};

std::vector<PatternKey> topPatterns(const PatternState& exact, int count) {
    std::vector<std::pair<double, PatternKey>> scored;
    for (const auto& [c, num] : exact.table().numerators())
        scored.emplace_back(exact.table().score(c, exact.snapshot()), c);
    std::sort(scored.rbegin(), scored.rend());
    std::vector<PatternKey> out;
    for (int i = 0; i < count && i < static_cast<int>(scored.size()); ++i) out.push_back(scored[i].second);
    return out;
}

std::string patternName(PatternKey c) {
    std::string out;
    for (int f : Pattern::decode(c)) out += (out.empty() ? "" : "+") + std::to_string(f);
    return out;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 8) {
        std::fprintf(stderr, "usage: run_change DATA OUT d k ms seeds patternsPerUpdate\n");
        return 2;
    }
    const std::string data = argv[1], out = argv[2];
    const double d = std::stod(argv[3]);
    const int k = std::stoi(argv[4]);
    const std::vector<int> ms = parseList(argv[5]);
    const int seeds = std::stoi(argv[6]), patternsPerUpdate = std::stoi(argv[7]);

    SnapshotLoader loader(data + "/venues.tsv", data + "/snapshots.tsv", readFeatureCount(data + "/features.tsv"));
    std::vector<std::unique_ptr<Indexed>> snaps;
    std::vector<std::unique_ptr<PatternState>> exact;
    for (int t = 0; t < loader.snapshotCount(); ++t) {
        snaps.push_back(std::make_unique<Indexed>(loader.snapshot(t), d, k));
        exact.push_back(std::make_unique<PatternState>(ExactMiner(snaps.back()->enumerator).mine(snaps.back()->snapshot)));
    }
    std::ofstream csv(out + "/change_attribution.csv");
    csv << "t,pattern,method,m,seed,delta,inserted,deleted,utility,neighborhood\n";
    const ChangeAttributor attributor(SeedCoordination::Persistent);
    const ChangeAttributor independentAttributor(SeedCoordination::Independent);
    auto write = [&](int t, PatternKey c, const char* method, int m, int seed, const Attribution& a) {
        csv << t << "," << patternName(c) << "," << method << "," << m << "," << seed << "," << a.deltaScore;
        for (double x : a.byCause) csv << "," << x;
        csv << "\n";
    };
    for (int t = 0; t + 1 < loader.snapshotCount(); ++t) {
        const std::vector<PatternKey> targets = topPatterns(*exact[t], patternsPerUpdate);
        for (PatternKey c : targets) write(t, c, "exact", 0, 0, attributor.attribute(c, *exact[t], *exact[t + 1]));
        for (int m : ms)
            for (int seed = 0; seed < seeds; ++seed) {
                const Snapshot& sb = snaps[t]->snapshot;
                const Snapshot& sa = snaps[t + 1]->snapshot;
                // Persistent seeds: the same seed function at both snapshots.
                const ThresholdSampler persistent(m, SeedFunction(seed));
                const PatternState pb = SampleEstimator(snaps[t]->enumerator).estimate(sb, persistent.draw(sb));
                const PatternState pa = SampleEstimator(snaps[t + 1]->enumerator).estimate(sa, persistent.draw(sa));
                // Independent resampling: a new seed function at the second snapshot.
                const ThresholdSampler fresh(m, SeedFunction(1000003ULL * (seed + 1) + t));
                const PatternState pi = SampleEstimator(snaps[t + 1]->enumerator).estimate(sa, fresh.draw(sa));
                for (PatternKey c : targets) {
                    write(t, c, "persistent", m, seed, attributor.attribute(c, pb, pa));
                    write(t, c, "independent", m, seed, independentAttributor.attribute(c, pb, pi));
                }
            }
        std::printf("update %d done\n", t);
        std::fflush(stdout);
    }
    return 0;
}
