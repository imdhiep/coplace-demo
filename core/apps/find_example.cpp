// Lists exact change attributions where the neighborhood part dominates, with
// the instances that contribute most and the insertions/deletions near them.
// usage: find_example DATA d k patternsPerUpdate
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include "colo/ChangeAttributor.hpp"
#include "colo/ExactMiner.hpp"

using namespace colo;

int main(int argc, char** argv) {
    if (argc != 5) return 2;
    const std::string data = argv[1];
    const double d = std::stod(argv[2]);
    const int k = std::stoi(argv[3]), perUpdate = std::stoi(argv[4]);
    SnapshotLoader loader(data + "/venues.tsv", data + "/snapshots.tsv", readFeatureCount(data + "/features.tsv"));
    std::vector<Snapshot> snaps;
    for (int t = 0; t < loader.snapshotCount(); ++t) snaps.push_back(loader.snapshot(t));
    const ChangeAttributor attributor;
    for (int t = 0; t + 1 < static_cast<int>(snaps.size()); ++t) {
        GridIndex gb(snaps[t], d), ga(snaps[t + 1], d);
        CliqueEnumerator eb(snaps[t], gb, d, k), ea(snaps[t + 1], ga, d, k);
        const PatternState xb = ExactMiner(eb).mine(snaps[t]), xa = ExactMiner(ea).mine(snaps[t + 1]);
        std::vector<std::pair<double, PatternKey>> top;
        for (const auto& [c, n] : xb.table().numerators())
            if (Pattern::decode(c).size() == 2) top.emplace_back(xb.table().score(c, snaps[t]), c);
        std::sort(top.rbegin(), top.rend());
        for (int r = 0; r < perUpdate && r < static_cast<int>(top.size()); ++r) {
            const PatternKey c = top[r].second;
            const Attribution a = attributor.attribute(c, xb, xa);
            const double nb = a.byCause[static_cast<int>(Cause::Neighborhood)];
            if (std::fabs(nb) < 0.8 * std::fabs(a.deltaScore) || std::fabs(a.deltaScore) < 0.01) continue;
            std::vector<Contribution> cs = attributor.contributions(c, xb, xa);
            std::sort(cs.begin(), cs.end(), [](const Contribution& x, const Contribution& y) {
                return std::fabs(x.value) > std::fabs(y.value);
            });
            const auto fs = Pattern::decode(c);
            std::printf("t=%d pattern=%d+%d score %.4f -> %.4f delta %.4f parts ins %.4f del %.4f util %.4f nb %.4f\n", t,
                        fs[0], fs[1], xb.table().score(c, snaps[t]), xa.table().score(c, snaps[t + 1]), a.deltaScore,
                        a.byCause[0], a.byCause[1], a.byCause[2], a.byCause[3]);
            for (int i = 0; i < 3 && i < static_cast<int>(cs.size()); ++i) {
                const Contribution& x = cs[i];
                const int ia = snaps[t + 1].indexOfId(x.id), ib = snaps[t].indexOfId(x.id);
                const Instance& o = ia >= 0 ? snaps[t + 1].at(ia) : snaps[t].at(ib);
                std::printf("   id %d feat %d u %.0f cause %d value %.4f at (%.0f,%.0f)\n", x.id, o.feature, o.utility,
                            static_cast<int>(x.cause), x.value, o.location.x, o.location.y);
            }
        }
    }
    return 0;
}
