#pragma once
// Evaluation helpers for the experiment programs (not part of the core library).
#include <algorithm>
#include <cmath>
#include <numeric>
#include <vector>

namespace eval {

inline std::vector<double> averageRanks(const std::vector<double>& v) {
    std::vector<int> order(v.size());
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(), [&](int a, int b) { return v[a] < v[b]; });
    std::vector<double> rank(v.size());
    for (std::size_t i = 0; i < order.size();) {
        std::size_t j = i;
        while (j + 1 < order.size() && v[order[j + 1]] == v[order[i]]) ++j;
        const double r = 0.5 * (i + j);
        for (std::size_t t = i; t <= j; ++t) rank[order[t]] = r;
        i = j + 1;
    }
    return rank;
}

inline double spearman(const std::vector<double>& a, const std::vector<double>& b) {
    const std::vector<double> ra = averageRanks(a), rb = averageRanks(b);
    const double ma = std::accumulate(ra.begin(), ra.end(), 0.0) / ra.size();
    const double mb = std::accumulate(rb.begin(), rb.end(), 0.0) / rb.size();
    double sab = 0, saa = 0, sbb = 0;
    for (std::size_t i = 0; i < ra.size(); ++i) {
        sab += (ra[i] - ma) * (rb[i] - mb);
        saa += (ra[i] - ma) * (ra[i] - ma);
        sbb += (rb[i] - mb) * (rb[i] - mb);
    }
    return saa > 0 && sbb > 0 ? sab / std::sqrt(saa * sbb) : 1.0;
}

inline std::vector<int> topIndices(const std::vector<double>& v, int k) {
    std::vector<int> idx(v.size());
    std::iota(idx.begin(), idx.end(), 0);
    std::stable_sort(idx.begin(), idx.end(), [&](int a, int b) { return v[a] > v[b]; });
    idx.resize(std::min<std::size_t>(k, idx.size()));
    return idx;
}

// Share of the estimated top-k that is in the exact top-k.
inline double topKPrecision(const std::vector<double>& exact, const std::vector<double>& est, int k) {
    std::vector<int> te = topIndices(exact, k), ts = topIndices(est, k);
    std::sort(te.begin(), te.end());
    int hit = 0;
    for (int i : ts) hit += std::binary_search(te.begin(), te.end(), i);
    return static_cast<double>(hit) / ts.size();
}

}  // namespace eval
