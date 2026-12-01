#include "colo/Dataset.hpp"

#include <stdexcept>

#include "colo/Check.hpp"

namespace colo {

Snapshot::Snapshot(std::vector<Instance> instances, int featureCount)
    : instances_(std::move(instances)), featureCount_(featureCount), totalUtility_(featureCount, 0.0) {
    int maxId = -1;
    for (const Instance& o : instances_) {
        if (o.feature < 0 || o.feature >= featureCount_) fail<std::invalid_argument>("feature out of range");
        if (!(o.utility > 0.0)) fail<std::invalid_argument>("utility must be positive");
        totalUtility_[o.feature] += o.utility;
        if (o.id > maxId) maxId = o.id;
    }
    indexById_.assign(maxId + 1, -1);
    for (int i = 0; i < size(); ++i) indexById_[instances_[i].id] = i;
}

int Snapshot::indexOfId(int id) const {
    if (id < 0 || id >= static_cast<int>(indexById_.size())) return -1;
    return indexById_[id];
}

SnapshotLoader::SnapshotLoader(std::istream& venues, std::istream& snapshots, int featureCount)
    : featureCount_(featureCount) {
    read(venues, snapshots);
}

void SnapshotLoader::read(std::istream& venues, std::istream& snapshots) {
    int id, feature, t;
    double x, y, u;
    while (venues >> id >> feature >> x >> y) {
        if (id >= static_cast<int>(venues_.size())) venues_.resize(id + 1, Venue{-1, {0, 0}});
        venues_[id] = Venue{feature, {x, y}};
    }
    while (snapshots >> t >> id >> u) {
        if (t >= static_cast<int>(utilities_.size())) utilities_.resize(t + 1);
        utilities_[t].emplace_back(id, u);
    }
}

Snapshot SnapshotLoader::snapshot(int t) const {
    std::vector<Instance> instances;
    instances.reserve(utilities_.at(t).size());
    for (const auto& [id, u] : utilities_.at(t)) {
        const Venue& v = venues_.at(id);
        instances.push_back(Instance{id, v.feature, v.location, u});
    }
    return Snapshot(std::move(instances), featureCount_);
}

}  // namespace colo
