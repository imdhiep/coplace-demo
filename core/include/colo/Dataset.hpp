#pragma once
#include <istream>
#include <string>
#include <vector>

namespace colo {

struct Point {
    double x;
    double y;
};

inline double squaredDistance(const Point& a, const Point& b) {
    const double dx = a.x - b.x;
    const double dy = a.y - b.y;
    return dx * dx + dy * dy;
}

// One spatial instance (a place) at one snapshot.
struct Instance {
    int id;          // persistent identifier, the same in every snapshot
    int feature;     // feature (category) index in [0, featureCount)
    Point location;  // metric coordinates in meters
    double utility;  // utility at this snapshot, > 0
};

// The set of instances present at one time, with per-feature utility totals.
class Snapshot {
public:
    Snapshot(std::vector<Instance> instances, int featureCount);

    int size() const { return static_cast<int>(instances_.size()); }
    int featureCount() const { return featureCount_; }
    const Instance& at(int index) const { return instances_[index]; }
    const std::vector<Instance>& instances() const { return instances_; }
    double totalUtility(int feature) const { return totalUtility_[feature]; }
    // Position of the instance with this id, or -1 if it is absent.
    int indexOfId(int id) const;

private:
    std::vector<Instance> instances_;
    int featureCount_;
    std::vector<double> totalUtility_;
    std::vector<int> indexById_;
};

// Reads the files written by prep/prepare_nyc.py: venues (id, feature, x, y)
// and snapshots (t, id, utility), one record per line.
class SnapshotLoader {
public:
    SnapshotLoader(const std::string& venuesPath, const std::string& snapshotsPath, int featureCount);
    // Same, from text already in memory (used by the WebAssembly build, which has no files).
    SnapshotLoader(std::istream& venues, std::istream& snapshots, int featureCount);

    int snapshotCount() const { return static_cast<int>(utilities_.size()); }
    int featureCount() const { return featureCount_; }
    Snapshot snapshot(int t) const;

private:
    void read(std::istream& venues, std::istream& snapshots);

    struct Venue {
        int feature;
        Point location;
    };
    std::vector<Venue> venues_;                                // indexed by venue id
    std::vector<std::vector<std::pair<int, double>>> utilities_;  // per t: (id, utility)
    int featureCount_;
};

// Number of features listed in features.tsv (one "index<TAB>name" line per feature).
int readFeatureCount(const std::string& featuresPath);

}  // namespace colo
