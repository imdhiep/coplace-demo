#include "colo/CliqueEnumerator.hpp"

#include <algorithm>
#include <stdexcept>

#include "colo/Check.hpp"

namespace colo {

CliqueEnumerator::CliqueEnumerator(const Snapshot& snapshot, const GridIndex& grid, double distance,
                                   int maxPatternSize)
    : snapshot_(snapshot), grid_(grid), distance_(distance), maxPatternSize_(maxPatternSize) {
    if (maxPatternSize < 2 || maxPatternSize > kMaxPatternSize) fail<std::invalid_argument>("pattern size");
    if (distance > grid.cellSize()) fail<std::invalid_argument>("distance exceeds grid cell size");
}

std::vector<int> CliqueEnumerator::neighborsOf(const Point& p, int feature, int self) const {
    std::vector<int> out;
    grid_.forEachWithin(p, distance_, [&](int j) {
        if (j != self && snapshot_.at(j).feature != feature) out.push_back(j);
    });
    std::sort(out.begin(), out.end());
    return out;
}

bool CliqueEnumerator::adjacent(int a, int b) const {
    return squaredDistance(snapshot_.at(a).location, snapshot_.at(b).location) <= distance_ * distance_;
}

template <class OnClique>
void CliqueEnumerator::extend(const std::vector<int>& candidates, std::size_t from, std::vector<int>& members,
                              std::vector<int>& features, OnClique&& onClique) const {
    for (std::size_t i = from; i < candidates.size(); ++i) {
        const int v = candidates[i];
        const int fv = snapshot_.at(v).feature;
        if (std::find(features.begin(), features.end(), fv) != features.end()) continue;
        bool clique = true;
        for (int w : members)
            if (!adjacent(v, w)) { clique = false; break; }
        if (!clique) continue;
        members.push_back(v);
        features.push_back(fv);
        onClique(members, features);
        if (static_cast<int>(features.size()) < maxPatternSize_) extend(candidates, i + 1, members, features, onClique);
        members.pop_back();
        features.pop_back();
    }
}

std::vector<PatternKey> CliqueEnumerator::participation(int index) const {
    const Instance& o = snapshot_.at(index);
    const std::vector<int> candidates = neighborsOf(o.location, o.feature, index);
    std::vector<PatternKey> patterns;
    std::vector<int> members;
    std::vector<int> features{o.feature};
    extend(candidates, 0, members, features,
           [&](const std::vector<int>&, const std::vector<int>& fs) { patterns.push_back(Pattern::encode(fs)); });
    std::sort(patterns.begin(), patterns.end());
    patterns.erase(std::unique(patterns.begin(), patterns.end()), patterns.end());
    return patterns;
}

std::unordered_map<PatternKey, std::vector<int>> CliqueEnumerator::rowInstancesWith(const Point& p,
                                                                                    int feature) const {
    const std::vector<int> candidates = neighborsOf(p, feature, -1);
    std::unordered_map<PatternKey, std::vector<int>> result;
    std::vector<int> members;
    std::vector<int> features{feature};
    extend(candidates, 0, members, features, [&](const std::vector<int>& ms, const std::vector<int>& fs) {
        std::vector<int>& list = result[Pattern::encode(fs)];
        list.insert(list.end(), ms.begin(), ms.end());
    });
    for (auto& [key, list] : result) {
        std::sort(list.begin(), list.end());
        list.erase(std::unique(list.begin(), list.end()), list.end());
    }
    return result;
}

}  // namespace colo
