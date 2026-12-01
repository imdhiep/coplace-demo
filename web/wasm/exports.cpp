// C entry points of the WebAssembly module. Each one forwards to the single
// WebApi of the page and returns NUL-terminated JSON text that stays valid
// until the next call. A pattern is passed as three feature indices, with -1
// for an unused slot.
#include <vector>

#include "WebApi.hpp"

namespace {

colo::web::WebApi& api() {
    static colo::web::WebApi instance;
    return instance;
}

std::vector<int> patternOf(int a, int b, int c) {
    std::vector<int> pattern;
    for (int f : {a, b, c})
        if (f >= 0) pattern.push_back(f);
    return pattern;
}

}  // namespace

#define COLO_EXPORT(name) __attribute__((export_name(#name)))

extern "C" {

// Memory for the text the page passes in. The page frees it with release().
COLO_EXPORT(allocate) char* allocate(int size) { return new char[size + 1](); }
COLO_EXPORT(release) void release(char* p) { delete[] p; }

COLO_EXPORT(load)
int load(const char* venues, const char* snapshots, int featureCount, double distance, int samplePerFeature,
         double delta) {
    colo::SessionConfig config;
    config.distance = distance;
    config.samplePerFeature = samplePerFeature;
    config.delta = delta;
    return api().load(venues, snapshots, featureCount, config);
}

COLO_EXPORT(instances) const char* instances(int t, int a, int b, int c) {
    return api().instances(t, patternOf(a, b, c)).c_str();
}

COLO_EXPORT(pattern) const char* pattern(int t, int a, int b, int c) {
    return api().pattern(t, patternOf(a, b, c)).c_str();
}

COLO_EXPORT(top_patterns) const char* top_patterns(int t, int feature, int count) {
    return api().topPatterns(t, feature, count).c_str();
}

COLO_EXPORT(open_place)
const char* open_place(int t, int a, int b, int c, int feature, double x, double y, double utility) {
    return api().openPlace(t, patternOf(a, b, c), feature, x, y, utility).c_str();
}

COLO_EXPORT(gain_map)
const char* gain_map(int t, int a, int b, int c, int feature, double utility, double spacing) {
    return api().gainMap(t, patternOf(a, b, c), feature, utility, spacing).c_str();
}

COLO_EXPORT(change) const char* change(int t, int a, int b, int c, int topCount) {
    return api().change(t, patternOf(a, b, c), topCount).c_str();
}

}  // extern "C"
