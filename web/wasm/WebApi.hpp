#pragma once
#include <memory>
#include <string>
#include <vector>

#include "JsonWriter.hpp"
#include "colo/DemoSession.hpp"

namespace colo::web {

// The questions the web page asks, answered by DemoSession and returned as JSON
// text. Coordinates stay in meters; the page converts them to latitude and longitude.
class WebApi {
public:
    // Builds the session from the text of venues.tsv and snapshots.tsv.
    int load(const std::string& venues, const std::string& snapshots, int featureCount, const SessionConfig& config);

    const std::string& instances(int t, const std::vector<int>& pattern);
    const std::string& pattern(int t, const std::vector<int>& pattern);
    const std::string& topPatterns(int t, int feature, int count);
    const std::string& openPlace(int t, const std::vector<int>& pattern, int feature, double x, double y,
                                 double utility);
    const std::string& gainMap(int t, const std::vector<int>& pattern, int feature, double utility, double spacing);
    const std::string& change(int t, const std::vector<int>& pattern, int topCount);

private:
    void writePattern(const PatternView& view);

    std::unique_ptr<DemoSession> session_;
    JsonWriter json_;
};

}  // namespace colo::web
