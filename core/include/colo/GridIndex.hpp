#pragma once
#include <cmath>
#include <cstdint>
#include <unordered_map>
#include <vector>

#include "colo/Dataset.hpp"

namespace colo {

// Uniform grid over the instances of one snapshot, cell side = neighbor distance.
class GridIndex {
public:
    GridIndex(const Snapshot& snapshot, double cellSize);

    // Calls visit(index) for every instance within `radius` of p (radius <= cell size).
    template <class Visitor>
    void forEachWithin(const Point& p, double radius, Visitor&& visit) const {
        const double r2 = radius * radius;
        const std::int64_t cx = cellCoordinate(p.x), cy = cellCoordinate(p.y);
        for (std::int64_t dx = -1; dx <= 1; ++dx)
            for (std::int64_t dy = -1; dy <= 1; ++dy) {
                auto it = cells_.find(cellKey(cx + dx, cy + dy));
                if (it == cells_.end()) continue;
                for (int index : it->second)
                    if (squaredDistance(snapshot_.at(index).location, p) <= r2) visit(index);
            }
    }

    double cellSize() const { return cellSize_; }

private:
    std::int64_t cellCoordinate(double v) const { return static_cast<std::int64_t>(std::floor(v / cellSize_)); }
    static std::uint64_t cellKey(std::int64_t cx, std::int64_t cy) {
        return (static_cast<std::uint64_t>(cx) << 32) ^ (static_cast<std::uint64_t>(cy) & 0xffffffffULL);
    }

    const Snapshot& snapshot_;
    double cellSize_;
    std::unordered_map<std::uint64_t, std::vector<int>> cells_;
};

}  // namespace colo
