#include "colo/GridIndex.hpp"

#include <stdexcept>

#include "colo/Check.hpp"

namespace colo {

GridIndex::GridIndex(const Snapshot& snapshot, double cellSize) : snapshot_(snapshot), cellSize_(cellSize) {
    if (!(cellSize > 0.0)) fail<std::invalid_argument>("cell size must be positive");
    for (int i = 0; i < snapshot.size(); ++i) {
        const Point& p = snapshot.at(i).location;
        cells_[cellKey(cellCoordinate(p.x), cellCoordinate(p.y))].push_back(i);
    }
}

}  // namespace colo
