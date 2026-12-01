#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>

namespace colo {

// A co-location pattern of at most kMaxPatternSize features, encoded in one integer.
using PatternKey = std::uint64_t;
constexpr int kMaxPatternSize = 3;

class Pattern {
public:
    static constexpr int kBits = 21;

    static PatternKey encode(std::vector<int> features) {
        std::sort(features.begin(), features.end());
        PatternKey key = 0;
        for (int f : features) key = (key << kBits) | static_cast<PatternKey>(f + 1);
        return key;
    }

    static std::vector<int> decode(PatternKey key) {
        std::vector<int> features;
        while (key != 0) {
            features.push_back(static_cast<int>(key & kMask) - 1);
            key >>= kBits;
        }
        std::reverse(features.begin(), features.end());
        return features;
    }

    static bool contains(PatternKey key, int feature) {
        for (; key != 0; key >>= kBits)
            if (static_cast<int>(key & kMask) - 1 == feature) return true;
        return false;
    }

private:
    static constexpr PatternKey kMask = (PatternKey{1} << kBits) - 1;
};

}  // namespace colo
