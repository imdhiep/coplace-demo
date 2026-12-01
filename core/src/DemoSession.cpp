#include "colo/DemoSession.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "colo/Check.hpp"
#include "colo/ExactMiner.hpp"
#include "colo/GainBound.hpp"
#include "colo/SampleEstimator.hpp"
#include "colo/NewPlaceEvaluator.hpp"

namespace colo {

// One snapshot with its index, its sampled state and (optionally) its exact state.
struct DemoSession::Frame {
    Snapshot snapshot;
    GridIndex grid;
    CliqueEnumerator enumerator;
    PatternState sampled;
    std::unique_ptr<PatternState> exact;

    Frame(Snapshot s, const SessionConfig& c, const ThresholdSampler& sampler)
        : snapshot(std::move(s)),
          grid(snapshot, c.distance),
          enumerator(snapshot, grid, c.distance, c.maxPatternSize),
          sampled(SampleEstimator(enumerator).estimate(snapshot, sampler.draw(snapshot))) {
        if (c.keepExactReference) exact = std::make_unique<PatternState>(ExactMiner(enumerator).mine(snapshot));
    }
};

DemoSession::DemoSession(const SnapshotLoader& loader, SessionConfig config)
    : config_(config),
      bound_(config.samplePerFeature, config.delta, loader.featureCount(), config.maxPatternSize,
             loader.snapshotCount()) {
    const ThresholdSampler sampler(config.samplePerFeature, SeedFunction(config.seedSalt));
    for (int t = 0; t < loader.snapshotCount(); ++t)
        frames_.push_back(std::make_unique<Frame>(loader.snapshot(t), config_, sampler));
}

DemoSession::~DemoSession() = default;

int DemoSession::snapshotCount() const { return static_cast<int>(frames_.size()); }

const DemoSession::Frame& DemoSession::frame(int t) const {
    if (t < 0 || t >= snapshotCount()) fail<std::out_of_range>("snapshot index");
    return *frames_[t];
}

std::vector<InstanceView> DemoSession::instances(int t, int feature, const std::vector<int>& pattern) const {
    const Frame& f = frame(t);
    const PatternKey c = pattern.size() >= 2 ? Pattern::encode(pattern) : 0;
    std::vector<InstanceView> out;
    for (int i = 0; i < f.snapshot.size(); ++i) {
        const Instance& o = f.snapshot.at(i);
        if (feature >= 0 && o.feature != feature) continue;
        const bool part = c != 0 && f.sampled.known(i) && f.sampled.participates(i, c);
        out.push_back(InstanceView{o.id, o.feature, o.location.x, o.location.y, o.utility, f.sampled.known(i), part});
    }
    return out;
}

PatternView DemoSession::pattern(int t, const std::vector<int>& features) const {
    const Frame& f = frame(t);
    const PatternKey c = Pattern::encode(features);
    PatternView view;
    view.features = Pattern::decode(c);
    view.estimate = f.sampled.table().score(c, f.snapshot);
    const BernsteinBound onePattern(config_.samplePerFeature, config_.delta, static_cast<double>(view.features.size()));
    view.bound = onePattern.radiusAt(view.estimate);
    view.listBound = bound_.radiusAt(view.estimate);
    view.exact = f.exact ? f.exact->table().score(c, f.snapshot) : -1.0;
    // Per-feature shares from the sampled participants of each feature.
    std::vector<double> part(view.features.size(), 0.0);
    for (int i = 0; i < f.snapshot.size(); ++i) {
        if (!f.sampled.known(i) || !f.sampled.participates(i, c)) continue;
        const auto pos = std::find(view.features.begin(), view.features.end(), f.snapshot.at(i).feature);
        part[pos - view.features.begin()] += f.snapshot.at(i).utility / f.sampled.inclusionProbability(i);
    }
    for (std::size_t j = 0; j < view.features.size(); ++j) {
        const double total = f.snapshot.totalUtility(view.features[j]);
        view.featureTotal.push_back(total);
        view.featureShare.push_back(total > 0.0 ? part[j] / total : 0.0);
    }
    return view;
}

std::vector<PatternView> DemoSession::topPatterns(int t, int feature, int count) const {
    const Frame& f = frame(t);
    std::vector<std::pair<double, PatternKey>> scored;
    for (const auto& [c, n] : f.sampled.table().numerators())
        if (feature < 0 || Pattern::contains(c, feature)) scored.emplace_back(f.sampled.table().score(c, f.snapshot), c);
    std::sort(scored.rbegin(), scored.rend());
    std::vector<PatternView> out;
    for (int i = 0; i < count && i < static_cast<int>(scored.size()); ++i)
        out.push_back(pattern(t, Pattern::decode(scored[i].second)));
    return out;
}

GainView DemoSession::openPlace(int t, int feature, double x, double y, double utility,
                             const std::vector<int>& features) const {
    const Frame& f = frame(t);
    const PatternKey c = Pattern::encode(features);
    const NewPlaceEvaluator evaluator(f.sampled, f.enumerator, LocalChange::ExactLocal);
    const GainEstimate e = evaluator.evaluate({x, y}, feature, utility, {c}).front();
    const GainBound gainBound(bound_, config_.samplePerFeature, config_.delta, 1.0);
    double exactGain = e.gain;
    if (f.exact) exactGain = NewPlaceEvaluator(*f.exact, f.enumerator).evaluate({x, y}, feature, utility, {c}).front().gain;
    return GainView{e.before, e.after, e.gain, gainBound(e, f.snapshot, feature, utility), exactGain, e.joins};
}

std::vector<CellGain> DemoSession::gainMap(int t, int feature, double utility, const std::vector<int>& features,
                                           double spacing) const {
    const Frame& f = frame(t);
    const PatternKey c = Pattern::encode(features);
    const NewPlaceEvaluator evaluator(f.sampled, f.enumerator, LocalChange::ExactLocal);
    double minX = 1e18, maxX = -1e18, minY = 1e18, maxY = -1e18;
    for (const Instance& o : f.snapshot.instances()) {
        minX = std::min(minX, o.location.x); maxX = std::max(maxX, o.location.x);
        minY = std::min(minY, o.location.y); maxY = std::max(maxY, o.location.y);
    }
    std::vector<CellGain> out;
    for (double x = minX; x <= maxX; x += spacing)
        for (double y = minY; y <= maxY; y += spacing) {
            bool near = false;
            f.grid.forEachWithin({x, y}, config_.distance, [&](int) { near = true; });
            if (!near) continue;
            const GainEstimate e = evaluator.evaluate({x, y}, feature, utility, {c}).front();
            if (e.joins) out.push_back(CellGain{x, y, e.gain});
        }
    return out;
}

ChangeView DemoSession::change(int t, const std::vector<int>& features, int topCount) const {
    const Frame& b = frame(t);
    const Frame& a = frame(t + 1);
    const PatternKey c = Pattern::encode(features);
    const ChangeAttributor attributor(SeedCoordination::Persistent);
    ChangeView view;
    view.before = b.sampled.table().score(c, b.snapshot);
    view.after = a.sampled.table().score(c, a.snapshot);
    std::vector<Contribution> cs = attributor.contributions(c, b.sampled, a.sampled);
    view.parts.assign(kCauseCount, 0.0);
    view.delta = 0.0;
    for (const Contribution& x : cs) {
        view.parts[static_cast<int>(x.cause)] += x.value;
        view.delta += x.value;
    }
    if (b.exact && a.exact) {
        const Attribution e = ChangeAttributor().attribute(c, *b.exact, *a.exact);
        view.exactParts.assign(e.byCause.begin(), e.byCause.end());
    }
    std::sort(cs.begin(), cs.end(), [](const Contribution& p, const Contribution& q) {
        return std::fabs(p.value) > std::fabs(q.value);
    });
    for (int i = 0; i < topCount && i < static_cast<int>(cs.size()); ++i) {
        const int ia = a.snapshot.indexOfId(cs[i].id);
        const Instance& o = ia >= 0 ? a.snapshot.at(ia) : b.snapshot.at(b.snapshot.indexOfId(cs[i].id));
        view.top.push_back(ContributionView{cs[i].id, o.feature, o.utility, static_cast<int>(cs[i].cause),
                                            cs[i].value, o.location.x, o.location.y});
    }
    return view;
}

}  // namespace colo
