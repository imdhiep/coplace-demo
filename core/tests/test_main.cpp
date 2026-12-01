// Unit tests: every component is checked against a brute-force reference.
#include <cmath>
#include <cstdio>
#include <functional>
#include <map>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "colo/ChangeAttributor.hpp"
#include "colo/CliqueEnumerator.hpp"
#include "colo/Dataset.hpp"
#include "colo/ExactMiner.hpp"
#include "colo/SampleEstimator.hpp"
#include "colo/ThresholdSampler.hpp"
#include "colo/NewPlaceEvaluator.hpp"

using namespace colo;

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        ++failures;
        std::printf("FAIL: %s\n", what.c_str());
    }
}
bool near(double a, double b, double tol = 1e-9) { return std::fabs(a - b) <= tol * (1.0 + std::fabs(b)); }

constexpr double kDistance = 10.0;
constexpr int kFeatures = 5;

std::vector<Instance> randomInstances(int n, std::mt19937& rng, int firstId = 0) {
    std::uniform_real_distribution<double> pos(0.0, 60.0), util(0.5, 20.0);
    std::uniform_int_distribution<int> feat(0, kFeatures - 1);
    std::vector<Instance> out;
    for (int i = 0; i < n; ++i) out.push_back(Instance{firstId + i, feat(rng), {pos(rng), pos(rng)}, util(rng)});
    return out;
}

bool close(const Instance& a, const Instance& b) {
    return squaredDistance(a.location, b.location) <= kDistance * kDistance;
}

// Brute force: patterns of size 2 and 3 that instance i takes part in.
std::set<PatternKey> bruteParticipation(const Snapshot& s, int i) {
    std::set<PatternKey> out;
    const Instance& o = s.at(i);
    for (int a = 0; a < s.size(); ++a) {
        if (a == i || s.at(a).feature == o.feature || !close(o, s.at(a))) continue;
        out.insert(Pattern::encode({o.feature, s.at(a).feature}));
        for (int b = 0; b < s.size(); ++b) {
            if (b == i || b == a) continue;
            const int fb = s.at(b).feature;
            if (fb == o.feature || fb == s.at(a).feature) continue;
            if (close(o, s.at(b)) && close(s.at(a), s.at(b)))
                out.insert(Pattern::encode({o.feature, s.at(a).feature, fb}));
        }
    }
    return out;
}

double bruteScore(const Snapshot& s, PatternKey c) {
    double num = 0.0;
    for (int i = 0; i < s.size(); ++i)
        if (Pattern::contains(c, s.at(i).feature) && bruteParticipation(s, i).count(c)) num += s.at(i).utility;
    return num / ScoreTable::denominator(c, s);
}

void testPattern() {
    const PatternKey c = Pattern::encode({7, 2, 5});
    check(Pattern::decode(c) == std::vector<int>({2, 5, 7}), "decode sorts features");
    check(Pattern::contains(c, 5) && !Pattern::contains(c, 3), "contains");
    check(Pattern::encode({0, 1}) != Pattern::encode({0, 1, 2}), "distinct sizes");
}

void testParticipation(std::mt19937& rng) {
    Snapshot s(randomInstances(250, rng), kFeatures);
    GridIndex grid(s, kDistance);
    CliqueEnumerator en(s, grid, kDistance, 3);
    for (int i = 0; i < s.size(); ++i) {
        std::vector<PatternKey> got = en.participation(i);
        std::set<PatternKey> want = bruteParticipation(s, i);
        check(std::set<PatternKey>(got.begin(), got.end()) == want, "participation of instance " + std::to_string(i));
    }
}

void testRowInstancesWith(std::mt19937& rng) {
    Snapshot s(randomInstances(250, rng), kFeatures);
    GridIndex grid(s, kDistance);
    CliqueEnumerator en(s, grid, kDistance, 3);
    std::uniform_real_distribution<double> pos(0.0, 60.0);
    for (int trial = 0; trial < 50; ++trial) {
        const Point p{pos(rng), pos(rng)};
        const int g = trial % kFeatures;
        auto rows = en.rowInstancesWith(p, g);
        // Brute force: add q and read the members of its row instances.
        std::map<PatternKey, std::set<int>> want;
        Instance q{-1, g, p, 1.0};
        for (int a = 0; a < s.size(); ++a) {
            if (s.at(a).feature == g || !close(q, s.at(a))) continue;
            want[Pattern::encode({g, s.at(a).feature})].insert(a);
            for (int b = 0; b < s.size(); ++b) {
                const int fb = s.at(b).feature;
                if (b == a || fb == g || fb == s.at(a).feature) continue;
                if (close(q, s.at(b)) && close(s.at(a), s.at(b))) {
                    auto& set = want[Pattern::encode({g, s.at(a).feature, fb})];
                    set.insert(a);
                    set.insert(b);
                }
            }
        }
        check(rows.size() == want.size(), "row-instance pattern count");
        for (auto& [c, members] : want) {
            auto it = rows.find(c);
            check(it != rows.end() && std::set<int>(it->second.begin(), it->second.end()) == members,
                  "row-instance members");
        }
    }
}

void testExactMiner(std::mt19937& rng) {
    Snapshot s(randomInstances(200, rng), kFeatures);
    GridIndex grid(s, kDistance);
    CliqueEnumerator en(s, grid, kDistance, 3);
    PatternState exact = ExactMiner(en).mine(s);
    for (const auto& [c, num] : exact.table().numerators()) {
        (void)num;
        check(near(exact.table().score(c, s), bruteScore(s, c)), "exact score equals brute force");
    }
}

// The exact gain of opening a place equals re-mining the snapshot with the new instance.
void testNewPlaceExact(std::mt19937& rng) {
    std::vector<Instance> base = randomInstances(200, rng);
    Snapshot s(base, kFeatures);
    GridIndex grid(s, kDistance);
    CliqueEnumerator en(s, grid, kDistance, 3);
    PatternState exact = ExactMiner(en).mine(s);
    NewPlaceEvaluator openPlace(exact, en);
    std::uniform_real_distribution<double> pos(0.0, 60.0);
    for (int trial = 0; trial < 30; ++trial) {
        const Point p{pos(rng), pos(rng)};
        const int g = trial % kFeatures;
        const double uq = 3.0;
        std::vector<PatternKey> targets;
        for (int f = 0; f < kFeatures; ++f) {
            if (f == g) continue;
            targets.push_back(Pattern::encode({g, f}));
            for (int h = f + 1; h < kFeatures; ++h)
                if (h != g) targets.push_back(Pattern::encode({g, f, h}));
        }
        std::vector<Instance> withQ = base;
        withQ.push_back(Instance{100000, g, p, uq});
        Snapshot s2(withQ, kFeatures);
        GridIndex grid2(s2, kDistance);
        CliqueEnumerator en2(s2, grid2, kDistance, 3);
        PatternState exact2 = ExactMiner(en2).mine(s2);
        for (const GainEstimate& e : openPlace.evaluate(p, g, uq, targets)) {
            check(near(e.before, exact.table().score(e.pattern, s)), "gain: score before");
            check(near(e.after, exact2.table().score(e.pattern, s2)), "gain: score after equals re-mining");
        }
    }
}

// With an exact local change, a sampled state gives the exact change of the
// numerator; only the score before the insertion is estimated.
void testNewPlaceExactLocal(std::mt19937& rng) {
    Snapshot s(randomInstances(250, rng), kFeatures);
    GridIndex grid(s, kDistance);
    CliqueEnumerator en(s, grid, kDistance, 3);
    PatternState exact = ExactMiner(en).mine(s);
    PatternState est = SampleEstimator(en).estimate(s, ThresholdSampler(8, SeedFunction(3)).draw(s));
    NewPlaceEvaluator exactEvaluator(exact, en), localEvaluator(est, en, LocalChange::ExactLocal);
    std::uniform_real_distribution<double> pos(0.0, 60.0);
    for (int trial = 0; trial < 40; ++trial) {
        const Point p{pos(rng), pos(rng)};
        const int g = trial % kFeatures;
        std::vector<PatternKey> targets;
        for (int f = 0; f < kFeatures; ++f)
            if (f != g) targets.push_back(Pattern::encode({g, f}));
        auto a = exactEvaluator.evaluate(p, g, 2.0, targets);
        auto b = localEvaluator.evaluate(p, g, 2.0, targets);
        for (std::size_t i = 0; i < targets.size(); ++i) {
            const double d = ScoreTable::denominator(targets[i], s);
            check(near(a[i].after * (d + 2.0) - a[i].before * d, b[i].after * (d + 2.0) - b[i].before * d),
                  "exact local change on a sampled state");
        }
    }
}

void testSamplerAndEstimator(std::mt19937& rng) {
    Snapshot s(randomInstances(300, rng), kFeatures);
    GridIndex grid(s, kDistance);
    CliqueEnumerator en(s, grid, kDistance, 3);
    PatternState exact = ExactMiner(en).mine(s);
    // A very large m keeps every instance with probability 1.
    PatternState all = SampleEstimator(en).estimate(s, ThresholdSampler(1000000, SeedFunction(1)).draw(s));
    check(all.knownCount() == s.size(), "huge m keeps all instances");
    for (const auto& [c, num] : exact.table().numerators())
        check(near(all.table().numerator(c), num), "huge m gives exact numerators");
    // Unbiasedness: average over many seeds is close to the exact value.
    std::map<PatternKey, double> mean;
    const int runs = 3000;
    for (int r = 0; r < runs; ++r) {
        PatternState est = SampleEstimator(en).estimate(s, ThresholdSampler(10, SeedFunction(1000 + r)).draw(s));
        for (const auto& [c, num] : exact.table().numerators()) mean[c] += est.table().numerator(c) / runs;
    }
    double worst = 0.0;
    for (const auto& [c, num] : exact.table().numerators())
        worst = std::max(worst, std::fabs(mean[c] - num) / ScoreTable::denominator(c, s));
    check(worst < 0.02, "Horvitz-Thompson mean close to exact (worst " + std::to_string(worst) + ")");
    // Seeds are persistent: the same id gets the same number in any snapshot.
    SeedFunction seed(42);
    check(seed(17) == seed(17) && seed(17) > 0.0 && seed(17) < 1.0, "seed in (0,1) and fixed");
}

void testAttribution(std::mt19937& rng) {
    std::vector<Instance> a = randomInstances(250, rng);
    std::vector<Instance> b;
    std::uniform_real_distribution<double> unit(0.0, 1.0);
    for (const Instance& o : a) {
        if (unit(rng) < 0.15) continue;  // deleted
        Instance o2 = o;
        if (unit(rng) < 0.3) o2.utility += 5.0 * unit(rng);  // utility change
        b.push_back(o2);
    }
    for (const Instance& o : randomInstances(40, rng, 5000)) b.push_back(o);  // inserted
    Snapshot sa(a, kFeatures), sb(b, kFeatures);
    GridIndex ga(sa, kDistance), gb(sb, kDistance);
    CliqueEnumerator ea(sa, ga, kDistance, 3), eb(sb, gb, kDistance, 3);
    PatternState xa = ExactMiner(ea).mine(sa), xb = ExactMiner(eb).mine(sb);
    ChangeAttributor attributor;
    for (int f = 0; f < kFeatures; ++f)
        for (int g = f + 1; g < kFeatures; ++g) {
            const PatternKey c = Pattern::encode({f, g});
            Attribution r = attributor.attribute(c, xa, xb);
            check(near(r.deltaScore, xb.table().score(c, sb) - xa.table().score(c, sa), 1e-9), "exact delta");
            double sum = 0.0;
            for (double x : r.byCause) sum += x;
            check(near(sum, r.deltaScore), "parts sum to delta");
        }
    // Sampled attribution: with a fixed score_before, each part is unbiased. We
    // check the neighborhood part (the one with a joint inclusion probability)
    // by averaging over many seeds, for persistent and for independent seeds.
    const PatternKey c = Pattern::encode({0, 1});
    const double exactNeighborhood = attributor.attribute(c, xa, xb).byCause[static_cast<int>(Cause::Neighborhood)];
    for (SeedCoordination mode : {SeedCoordination::Persistent, SeedCoordination::Independent}) {
        ChangeAttributor sampledAttributor(mode);
        double mean = 0.0;
        const int runs = 4000;
        for (int r = 0; r < runs; ++r) {
            ThresholdSampler first(15, SeedFunction(r));
            ThresholdSampler second(15, SeedFunction(mode == SeedCoordination::Persistent ? r : r + 777777));
            PatternState pa = SampleEstimator(ea).estimate(sa, first.draw(sa));
            PatternState pb = SampleEstimator(eb).estimate(sb, second.draw(sb));
            mean += sampledAttributor.attribute(c, pa, pb).byCause[static_cast<int>(Cause::Neighborhood)] / runs;
        }
        check(std::fabs(mean - exactNeighborhood) < 0.01,
              "neighborhood part unbiased (mean " + std::to_string(mean) + ", exact " +
                  std::to_string(exactNeighborhood) + ")");
    }
}

// Records of one venue that is open in snapshots 0 and 1 and of one that opens in snapshot 1.
void testSnapshotLoader() {
    std::istringstream venues("0\t1\t10.5\t-3.0\n1\t0\t0.0\t2.0\n");
    std::istringstream snapshots("0\t0\t4\n1\t0\t6\n1\t1\t2\n");
    const SnapshotLoader loader(venues, snapshots, 2);
    check(loader.snapshotCount() == 2 && loader.featureCount() == 2, "loader counts");
    const Snapshot first = loader.snapshot(0), second = loader.snapshot(1);
    check(first.size() == 1 && second.size() == 2, "snapshot sizes");
    check(first.at(0).feature == 1 && near(first.at(0).location.x, 10.5) && near(first.at(0).utility, 4.0),
          "venue fields");
    check(near(second.totalUtility(0), 2.0) && near(second.totalUtility(1), 6.0), "utility totals");
    check(second.indexOfId(1) >= 0 && first.indexOfId(1) == -1, "venue absent before it opens");
}

}  // namespace

int main() {
    testSnapshotLoader();
    std::mt19937 rng(12345);
    testPattern();
    testParticipation(rng);
    testRowInstancesWith(rng);
    testExactMiner(rng);
    testNewPlaceExact(rng);
    testNewPlaceExactLocal(rng);
    testSamplerAndEstimator(rng);
    testAttribution(rng);
    if (failures == 0) std::printf("all tests passed\n");
    return failures == 0 ? 0 : 1;
}
