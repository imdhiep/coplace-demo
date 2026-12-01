// Prints the instances of a pattern's features around one place, with their exact
// participation, for drawing the example figure.
// usage: dump_region DATA t d k f1,f2[,f3] centerId radius
#include <cstdio>
#include <sstream>
#include <string>
#include <vector>

#include "colo/ExactMiner.hpp"

using namespace colo;

int main(int argc, char** argv) {
    if (argc != 8) return 2;
    const std::string data = argv[1];
    const int t = std::stoi(argv[2]);
    const double d = std::stod(argv[3]);
    const int k = std::stoi(argv[4]);
    std::vector<int> fs;
    std::stringstream ss(argv[5]);
    for (std::string x; std::getline(ss, x, ',');) fs.push_back(std::stoi(x));
    const int center = std::stoi(argv[6]);
    const double radius = std::stod(argv[7]);
    SnapshotLoader loader(data + "/venues.tsv", data + "/snapshots.tsv", readFeatureCount(data + "/features.tsv"));
    const Snapshot s = loader.snapshot(t);
    GridIndex grid(s, d);
    CliqueEnumerator en(s, grid, d, k);
    const PatternKey c = Pattern::encode(fs);
    const int ci = s.indexOfId(center);
    if (ci < 0) { std::printf("center absent at t=%d\n", t); return 1; }
    const Point p = s.at(ci).location;
    const PatternState exact = ExactMiner(en).mine(s);
    std::printf("t=%d score=%.4f\n", t, exact.table().score(c, s));
    for (int f : fs) {
        double part = 0.0;
        for (int i = 0; i < s.size(); ++i)
            if (s.at(i).feature == f && exact.participates(i, c)) part += s.at(i).utility;
        std::printf("feature %d participating %.0f total %.0f share %.4f\n", f, part, s.totalUtility(f),
                    part / s.totalUtility(f));
    }
    for (int i = 0; i < s.size(); ++i) {
        const Instance& o = s.at(i);
        if (!Pattern::contains(c, o.feature) || squaredDistance(o.location, p) > radius * radius) continue;
        std::printf("%d\t%d\t%.1f\t%.1f\t%.0f\t%d\n", o.id, o.feature, o.location.x, o.location.y, o.utility,
                    static_cast<int>(exact.participates(i, c)));
    }
    return 0;
}
