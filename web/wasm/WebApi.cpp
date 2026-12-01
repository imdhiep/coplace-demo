#include "WebApi.hpp"

#include <sstream>

#include "colo/Dataset.hpp"

namespace colo::web {

int WebApi::load(const std::string& venues, const std::string& snapshots, int featureCount,
                 const SessionConfig& config) {
    std::istringstream venueStream(venues);
    std::istringstream snapshotStream(snapshots);
    const SnapshotLoader loader(venueStream, snapshotStream, featureCount);
    session_ = std::make_unique<DemoSession>(loader, config);
    return session_->snapshotCount();
}

void WebApi::writePattern(const PatternView& v) {
    json_.beginObject();
    json_.key("features").values(v.features);
    json_.key("estimate").value(v.estimate);
    json_.key("bound").value(v.bound);
    json_.key("list_bound").value(v.listBound);
    json_.key("exact").value(v.exact);
    json_.key("feature_total").values(v.featureTotal);
    json_.key("feature_share").values(v.featureShare);
    json_.endObject();
}

const std::string& WebApi::instances(int t, const std::vector<int>& pattern) {
    json_.clear();
    json_.beginArray();
    for (int feature : pattern)
        for (const InstanceView& o : session_->instances(t, feature, pattern)) {
            json_.beginObject();
            json_.key("id").value(o.id);
            json_.key("f").value(o.feature);
            json_.key("x").value(o.x);
            json_.key("y").value(o.y);
            json_.key("u").value(o.utility);
            json_.key("s").value(o.sampled);
            json_.key("p").value(o.participates);
            json_.endObject();
        }
    json_.endArray();
    return json_.text();
}

const std::string& WebApi::pattern(int t, const std::vector<int>& pattern) {
    json_.clear();
    writePattern(session_->pattern(t, pattern));
    return json_.text();
}

const std::string& WebApi::topPatterns(int t, int feature, int count) {
    json_.clear();
    json_.beginArray();
    for (const PatternView& v : session_->topPatterns(t, feature, count)) writePattern(v);
    json_.endArray();
    return json_.text();
}

const std::string& WebApi::openPlace(int t, const std::vector<int>& pattern, int feature, double x, double y,
                                     double utility) {
    const GainView g = session_->openPlace(t, feature, x, y, utility, pattern);
    json_.clear();
    json_.beginObject();
    json_.key("before").value(g.before);
    json_.key("after").value(g.after);
    json_.key("gain").value(g.gain);
    json_.key("bound").value(g.bound);
    json_.key("exact_gain").value(g.exactGain);
    json_.key("joins").value(g.joins);
    json_.endObject();
    return json_.text();
}

const std::string& WebApi::gainMap(int t, const std::vector<int>& pattern, int feature, double utility,
                                   double spacing) {
    json_.clear();
    json_.beginArray();
    for (const CellGain& c : session_->gainMap(t, feature, utility, pattern, spacing)) {
        json_.beginObject();
        json_.key("x").value(c.x);
        json_.key("y").value(c.y);
        json_.key("gain").value(c.gain);
        json_.endObject();
    }
    json_.endArray();
    return json_.text();
}

const std::string& WebApi::change(int t, const std::vector<int>& pattern, int topCount) {
    const ChangeView v = session_->change(t, pattern, topCount);
    json_.clear();
    json_.beginObject();
    json_.key("before").value(v.before);
    json_.key("after").value(v.after);
    json_.key("delta").value(v.delta);
    json_.key("parts").values(v.parts);
    json_.key("exact_parts");
    if (v.exactParts.empty())
        json_.null();
    else
        json_.values(v.exactParts);
    json_.key("top").beginArray();
    for (const ContributionView& c : v.top) {
        json_.beginObject();
        json_.key("id").value(c.id);
        json_.key("feature").value(c.feature);
        json_.key("checkins").value(c.utility);
        json_.key("cause").value(c.cause);
        json_.key("value").value(c.value);
        json_.key("x").value(c.x);
        json_.key("y").value(c.y);
        json_.endObject();
    }
    json_.endArray();
    json_.endObject();
    return json_.text();
}

}  // namespace colo::web
