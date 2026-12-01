#pragma once
#include <unordered_map>
#include <vector>

#include "colo/Dataset.hpp"
#include "colo/GridIndex.hpp"
#include "colo/Pattern.hpp"

namespace colo {

// Finds the row instances (cliques of neighbors with distinct features) around
// one instance or around a hypothetical instance at a given point.
class CliqueEnumerator {
public:
    CliqueEnumerator(const Snapshot& snapshot, const GridIndex& grid, double distance, int maxPatternSize);

    // Sorted, distinct patterns (size >= 2) that instance `index` takes part in.
    std::vector<PatternKey> participation(int index) const;

    // For a hypothetical instance of `feature` at p: for each pattern it would
    // take part in, the sorted, distinct indices of the instances that share a
    // row instance with it.
    std::unordered_map<PatternKey, std::vector<int>> rowInstancesWith(const Point& p, int feature) const;

private:
    std::vector<int> neighborsOf(const Point& p, int feature, int self) const;
    bool adjacent(int a, int b) const;
    // Depth-first extension of a clique whose anchor has feature `anchorFeature`.
    template <class OnClique>
    void extend(const std::vector<int>& candidates, std::size_t from, std::vector<int>& members,
                std::vector<int>& features, OnClique&& onClique) const;

    const Snapshot& snapshot_;
    const GridIndex& grid_;
    double distance_;
    int maxPatternSize_;
};

}  // namespace colo
