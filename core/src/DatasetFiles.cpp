// File reading for SnapshotLoader. Kept apart from Dataset.cpp because the
// WebAssembly build has no file system and leaves this file out.
#include <fstream>
#include <stdexcept>

#include "colo/Check.hpp"
#include "colo/Dataset.hpp"

namespace colo {

SnapshotLoader::SnapshotLoader(const std::string& venuesPath, const std::string& snapshotsPath, int featureCount)
    : featureCount_(featureCount) {
    std::ifstream venues(venuesPath);
    if (!venues) fail<std::runtime_error>("cannot open " + venuesPath);
    std::ifstream snaps(snapshotsPath);
    if (!snaps) fail<std::runtime_error>("cannot open " + snapshotsPath);
    read(venues, snaps);
}

int readFeatureCount(const std::string& featuresPath) {
    std::ifstream in(featuresPath);
    if (!in) fail<std::runtime_error>("cannot open " + featuresPath);
    int count = 0;
    std::string line;
    while (std::getline(in, line))
        if (!line.empty()) ++count;
    return count;
}

}  // namespace colo
