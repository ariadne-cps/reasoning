/***************************************************************************
 *            src/stl_orbit.cpp
 *
 *  Copyright  2026  Luca Geretti
 *
 ****************************************************************************/

/*
 *  This file is part of Ariadne Reasoning.
 *
 *  Ariadne Reasoning is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  Ariadne Reasoning is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with Ariadne Reasoning. If not, see <https://www.gnu.org/licenses/>.
 */

/** @file src/stl_orbit.cpp
 *  @brief Finite orbit monitoring adapters.
 */

#include "reasoning/stl_orbit.hpp"
#include "stl_orbit_native.hpp"

#include <algorithm>
#include <optional>
#include <stdexcept>

#include "evolution/continuous_trajectory_evidence.hpp"
#include "evolution/hybrid_continuous_trajectory_evidence.hpp"
#include "evolution/hybrid_discrete_trajectory_evidence.hpp"
#include "function/functional.hpp"
#include "function/taylor_model.hpp"

namespace Ariadne {
namespace {

ApproximateSTLSampledSignal snapshot(const InterpolatedCurve& curve, const RealSpace& space) {
    ApproximateSTLSampledSignal signal(space);
    // InterpolatedCurve::end() denotes its last point, not a past-the-end
    // iterator. Traverse by the number of stored points instead.
    auto it = curve.begin();
    for (SizeType i = 0; i < curve.size(); ++i, ++it) {
        signal.append_point(Rational(it->first), it->second);
    }
    return signal;
}

FloatDPApproximationPoint interpolated_value(const ApproximateSTLSampledSignal& signal, const Rational& t) {
    SizeType lo = 0;
    SizeType hi = signal.size() - 1;
    while (lo < hi) {
        const SizeType mid = lo + (hi - lo) / 2;
        if (signal.time(mid) < t) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    const Rational right = signal.time(lo);
    if (right == t) {
        return signal.value(lo);
    }
    // FunctionalContinuousTimeSignal checks the domain before invoking this
    // callback, so a non-exact query always has a left and a right neighbour.
    const Rational left = signal.time(lo - 1);
    const auto p = signal.value(lo - 1);
    const auto q = signal.value(lo);
    const FloatDPApproximation w((t - left) / (right - left), dp);
    const FloatDPApproximation complement((right - t) / (right - left), dp);
    Vector<FloatDPApproximation> result(signal.dimension(), FloatDPApproximation(0, dp));
    for (SizeType i = 0; i < signal.dimension(); ++i) {
        result.set(i, complement * p[i] + w * q[i]);
    }
    return FloatDPApproximationPoint(result);
}

} // namespace

ApproximateSTLSampledSignal make_sampled_stl_signal(const Orbit<FloatDPApproximationPoint>& orbit, const RealSpace& space) {
    return snapshot(orbit.curve(), space);
}
ApproximateSTLSampledSignal make_sampled_stl_signal(const Orbit<LabelledPoint<FloatDPApproximation>>& orbit) {
    const auto& curve = orbit.curves();
    return snapshot(curve, curve.space());
}
ApproximateSTLSampledSignal make_sampled_stl_signal(STLApproximateOrbit& orbit, SizeType trajectory) {
    // Evolution currently exposes curve(i) only on a non-const collection.
    // The adapter reads the curve without changing the orbit.
    if (trajectory >= orbit.curves().size()) {
        throw std::out_of_range("STL orbit trajectory index outside the collection");
    }
    const auto& curve = orbit.curve(trajectory);
    return snapshot(curve, curve.space());
}
FunctionalContinuousTimeSignal<ApproximateTag> make_continuous_stl_signal(const ApproximateSTLSampledSignal& signal) {
    if (signal.empty()) {
        throw std::invalid_argument("Cannot interpolate an empty STL signal");
    }
    const RationalInterval domain(signal.time(0), signal.time(signal.size() - 1));
    return FunctionalContinuousTimeSignal<ApproximateTag>(signal.space(), domain, [signal](const Rational& t) {
        return interpolated_value(signal, t);
    });
}
FunctionalContinuousTimeSignal<ApproximateTag> make_continuous_stl_signal(STLApproximateOrbit& orbit, SizeType trajectory) {
    return make_continuous_stl_signal(make_sampled_stl_signal(orbit, trajectory));
}
Bool satisfies(const STLFormula& formula, const Orbit<LabelledPoint<FloatDPApproximation>>& orbit, const Rational& time) {
    return satisfies(formula, make_sampled_stl_signal(orbit), time);
}
namespace {

bool approximate_continuous(const STLApproximateOrbit& orbit) {
    switch (orbit.time_domain_type()) {
        case TimeDomainType::CONTINUOUS:
            return true;
        case TimeDomainType::DISCRETE:
        case TimeDomainType::UNSPECIFIED:
            return false;
        default:
            throw std::invalid_argument("Unknown approximate STL orbit time domain");
    }
}

bool validated_continuous(const Orbit<LabelledEnclosure>& orbit) {
    switch (orbit.time_domain_type()) {
        case TimeDomainType::CONTINUOUS:
            return true;
        case TimeDomainType::DISCRETE:
            return false;
        case TimeDomainType::UNSPECIFIED:
        default:
            throw std::invalid_argument("STL monitoring requires a declared validated orbit time domain");
    }
}

void require_continuous_query(const Orbit<LabelledEnclosure>& orbit) {
    if (!validated_continuous(orbit)) {
        throw std::invalid_argument("A start-time interval requires a continuous STL orbit");
    }
}

} // namespace

Bool satisfies(const STLFormula& formula, STLApproximateOrbit& orbit, const Rational& time, SizeType trajectory,
               const STLContinuousMonitorOptions& options) {
    if (approximate_continuous(orbit)) {
        return satisfies(formula, make_continuous_stl_signal(orbit, trajectory), time, options);
    }
    return satisfies(formula, make_sampled_stl_signal(orbit, trajectory), time);
}
FloatDPApproximation robustness(const STLFormula& formula, const Orbit<LabelledPoint<FloatDPApproximation>>& orbit,
                                const Rational& time, const STLStandardSemantics& semantics) {
    return robustness(formula, make_sampled_stl_signal(orbit), time, semantics);
}
FloatDPApproximation robustness(const STLFormula& formula, const Orbit<LabelledPoint<FloatDPApproximation>>& orbit,
                                const Rational& time, const STLSmoothSemantics& semantics) {
    return robustness(formula, make_sampled_stl_signal(orbit), time, semantics);
}
FloatDPApproximation robustness(const STLFormula& formula, STLApproximateOrbit& orbit, const Rational& time,
                                SizeType trajectory, const STLStandardSemantics& semantics,
                                const STLContinuousMonitorOptions& options) {
    if (approximate_continuous(orbit)) {
        return robustness(formula, make_continuous_stl_signal(orbit, trajectory), time, semantics, options);
    }
    return robustness(formula, make_sampled_stl_signal(orbit, trajectory), time, semantics);
}
FloatDPApproximation robustness(const STLFormula& formula, STLApproximateOrbit& orbit, const Rational& time,
                                SizeType trajectory, const STLSmoothSemantics& semantics,
                                const STLContinuousMonitorOptions& options) {
    if (approximate_continuous(orbit)) {
        return robustness(formula, make_continuous_stl_signal(orbit, trajectory), time, semantics, options);
    }
    return robustness(formula, make_sampled_stl_signal(orbit, trajectory), time, semantics);
}

FloatDPApproximation robustness(const STLFormula& formula, STLApproximateOrbit& orbit, const Rational& time,
                                SizeType trajectory, const STLContinuousMonitorOptions& options) {
    return robustness(formula, orbit, time, trajectory, STLStandardSemantics(), options);
}

namespace {

/** Extract a certified singleton integer clock, without rounding it to a step. */
Integer discrete_clock(const LabelledEnclosure& enclosure) {
    const auto clock = enclosure.time_function().range();
    const auto lower = clock.lower_bound().raw();
    const auto upper = clock.upper_bound().raw();
    if (!is_finite(lower) || !is_finite(upper) || lower != upper) {
        throw std::invalid_argument("STL discrete orbit requires exact singleton clocks");
    }
    const Rational t(lower);
    if (t.get_den() != Integer(1)) {
        throw std::invalid_argument("STL discrete orbit requires integer clocks");
    }
    return t.get_num();
}

} // namespace

STLDiscreteOrbitSignal::STLDiscreteOrbitSignal(const Orbit<LabelledEnclosure>& orbit)
    : _space(orbit.initial().state_auxiliary_space()), _first(discrete_clock(orbit.initial())) {
    if (orbit.time_domain_type() == TimeDomainType::CONTINUOUS) {
        throw std::invalid_argument("Cannot adapt a declared continuous orbit as discrete");
    }
    if (definitely(orbit.initial().is_empty())) {
        throw std::invalid_argument("STL discrete orbit has an empty initial enclosure");
    }
    const auto add = [this](const LabelledEnclosure& enclosure) {
        if (enclosure.state_auxiliary_space() != _space) {
            throw std::invalid_argument("STL discrete orbit variable space mismatch");
        }
        const Integer k = discrete_clock(enclosure);
        if (k < _first) {
            throw std::invalid_argument("STL discrete orbit clock precedes its initial clock");
        }
        if (!definitely(enclosure.is_empty())) {
            _groups[k].push_back(enclosure);
        }
    };
    add(orbit.initial());
    for (const auto& enclosure: orbit.reach()) {
        add(enclosure);
    }
    std::optional<Integer> terminal;
    for (const auto& enclosure: orbit.final()) {
        if (definitely(enclosure.is_empty())) {
            continue;
        }
        const Integer k = discrete_clock(enclosure);
        if (terminal.has_value() && static_cast<bool>(k != *terminal)) {
            throw std::invalid_argument("STL discrete orbit has inconsistent final clocks");
        }
        terminal = k;
        add(enclosure);
    }
    if (!terminal) {
        throw std::invalid_argument("STL discrete orbit requires a nonempty final enclosure");
    }
    if (_groups.rbegin()->first != *terminal) {
        throw std::invalid_argument("STL discrete orbit extends beyond its final clock");
    }
    Integer expected = _first;
    for (const auto& entry: _groups) {
        if (entry.first != expected) {
            throw std::invalid_argument("STL discrete orbit has missing steps");
        }
        expected += Integer(1);
    }
}

STLDiscreteOrbitSignal::ValueType STLDiscreteOrbitSignal::evaluate(const Integer& k) const {
    const auto& group = _groups.at(k);
    std::vector<FloatDP> lower;
    std::vector<FloatDP> upper;
    for (const auto& enclosure: group) {
        const auto box = enclosure.state_auxiliary_set().bounding_box();
        for (SizeType i = 0; i < _space.dimension(); ++i) {
            const auto l = box[i].lower_bound().raw();
            const auto u = box[i].upper_bound().raw();
            if (!is_finite(l) || !is_finite(u) || l > u) {
                throw std::invalid_argument("STL discrete orbit requires bounded nonempty state boxes");
            }
            if (lower.size() <= i) {
                lower.push_back(l);
                upper.push_back(u);
            } else {
                lower[i] = min(lower[i], l);
                upper[i] = max(upper[i], u);
            }
        }
    }
    FloatDPExactBox hull(_space.dimension());
    for (SizeType i = 0; i < _space.dimension(); ++i) {
        hull[i] = FloatDPExactInterval(lower[i], upper[i]);
    }
    return stl_compact_set(hull);
}

namespace {

/** @brief Check availability of a named observation space in one chart. */
bool contains_observation_space(const RealSpace& local, const RealSpace& observed) {
    for (const auto& variable: observed.variables())
        if (!local.contains(variable))
            return false;
    return true;
}

/** @brief Express a scalar observation in the chart's own coordinate order. */
EffectiveScalarMultivariateFunction local_observation_function(
    const EffectiveScalarMultivariateFunction& f, const RealSpace& observed, const RealSpace& local) {
    if (f.argument_size() != observed.dimension() || !contains_observation_space(local, observed))
        throw std::invalid_argument("STL orbit observation space mismatch");
    if (local == observed)
        return f;
    EffectiveVectorMultivariateFunction projection(observed.dimension(), local.dimension());
    for (SizeType i = 0u; i != observed.dimension(); ++i)
        projection.set(i, EffectiveScalarMultivariateFunction::coordinate(local.dimension(), local.index(observed[i])));
    return compose(f, projection);
}

bool has_positional_stl_atom(const STLFormula& formula) {
    if (formula.kind() == STLFormulaKind::Atom)
        return !formula.atomic_predicate().is_symbolic();
    for (SizeType i = 0u; i != formula.arity(); ++i)
        if (has_positional_stl_atom(formula.child(i)))
            return true;
    return false;
}

/** @brief Named formulas require their variables; positional ones retain the full initial ordering. */
struct HybridObservationSpace {
    RealSpace space;
    bool positional;

    bool accepts(const RealSpace& local) const {
        if (positional)
            return local == space;
        return contains_observation_space(local, space);
    }
};

HybridObservationSpace hybrid_observation_space(const STLFormula& formula, const RealSpace& initial) {
    if (has_positional_stl_atom(formula))
        return {initial, true};
    RealSpace observed;
    for (const auto& name: formula.variables())
        observed.insert(RealVariable(name));
    return {observed, false};
}

FloatDPBounds enclosure_observation_hull(const EffectiveScalarMultivariateFunction& f, const RealSpace& space,
                                         const std::vector<LabelledEnclosure>& pieces, bool allow_missing = false) {
    if (f.argument_size() != space.dimension()) {
        throw std::invalid_argument("STL orbit observation dimension mismatch");
    }
    std::optional<FloatDPBounds> hull;
    for (const auto& enclosure: pieces) {
        const auto local = local_observation_function(f, space, enclosure.state_auxiliary_space());
        const auto range = enclosure.range_of(local, EnclosureFunctionArguments::STATE_AUXILIARY);
        if (definitely(range.is_empty())) {
            continue;
        }
        const auto l = range.lower_bound().raw();
        const auto u = range.upper_bound().raw();
        if (is_nan(l) || is_nan(u) || l > u) {
            throw std::invalid_argument("Invalid STL orbit observation range");
        }
        hull = hull ? FloatDPBounds(min(hull->lower_raw(), l), max(hull->upper_raw(), u))
                    : FloatDPBounds(l, u);
    }
    if (!hull) {
        if (allow_missing)
            return FloatDPBounds(-FloatDP::inf(dp), FloatDP::inf(dp));
        throw std::invalid_argument("STL orbit observation has no nonempty enclosure");
    }
    return *hull;
}

} // namespace

FloatDPBounds STLDiscreteOrbitSignal::evaluate_range(const EffectiveScalarMultivariateFunction& f, SizeType i) const {
    return enclosure_observation_hull(f, _space, _groups.at(step(i)));
}

namespace {

/** @brief Read-only signal on prefixes of a single certified terminal box. */
class DiscreteWitnessSignal final : public DiscreteTimeSignalInterface<ValidatedTag> {
    const DiscreteEvolutionRun& _run;
    DiscreteWitnessCandidate _candidate;
    std::vector<ExactBoxType> _boxes;
    Integer _first;
    RealSpace _space;

    const LabelledEnclosure& enclosure(SizeType i) const {
        return _run.history.object(_candidate.seed.trajectory).entries.at(i).work.enclosure;
    }

  public:
    DiscreteWitnessSignal(const DiscreteEvolutionRun& run, const DiscreteWitnessCandidate& candidate,
                          std::vector<ExactBoxType> boxes, const Integer& first)
        : _run(run), _candidate(candidate), _boxes(std::move(boxes)), _first(first),
          _space(enclosure(0u).state_auxiliary_space()) {}

    const RealSpace& space() const override { return _space; }
    SizeType size() const override { return _boxes.size(); }
    Integer first_step() const override { return _first; }

    ValueType evaluate(const Integer& k) const override {
        const auto i = index(Rational(k));
        const auto map = enclosure(i).state_auxiliary_function();
        const auto& box = _boxes.at(i);
        const UpperBoxType range = box.dimension() == 0u ? UpperBoxType(map.range())
                                                         : UpperBoxType(Ariadne::apply(map, box));
        return stl_compact_set(cast_exact_box(range));
    }

    using SampledSignalInterface<ValidatedTag>::evaluate_range;
    FloatDPBounds evaluate_range(const EffectiveScalarMultivariateFunction& f, SizeType i) const override {
        if (f.argument_size() != _space.dimension())
            throw std::invalid_argument("STL witness observation dimension mismatch");
        const auto map = compose(f, enclosure(i).state_auxiliary_function());
        const auto& box = _boxes.at(i);
        const UpperIntervalType range = box.dimension() == 0u ? map.range() : Ariadne::apply(map, box);
        const auto l = range.lower_bound().raw();
        const auto u = range.upper_bound().raw();
        if (is_nan(l) || is_nan(u) || l > u)
            throw std::invalid_argument("Invalid STL witness observation range");
        return FloatDPBounds(l, u);
    }
};

/** @brief Numerical candidate; STL owns the generic search and its budgets. */
class NativeDiscreteWitnessCandidate final : public DiscreteTimeSignalFamilyInterface::WitnessCandidate {
    const DiscreteEvolutionRun& _run;
    Integer _horizon;
    Integer _first;
    DiscreteWitnessCandidate _candidate;
    ExactBoxType _box;

  public:
    NativeDiscreteWitnessCandidate(const DiscreteEvolutionRun& run, const Integer& horizon, const Integer& first,
                                   const DiscreteWitnessCandidate& candidate, ExactBoxType box)
        : _run(run), _horizon(horizon), _first(first), _candidate(candidate), _box(std::move(box)) {}

    SignalHandle certify() const override {
        auto boxes = discrete_witness_parameter_boxes(_run, _horizon, _candidate, _box);
        if (!boxes) {
            return {};
        }
        return std::make_shared<DiscreteWitnessSignal>(_run, _candidate, std::move(*boxes), _first);
    }

    std::vector<Handle> refine() const override {
        for (SizeType i = 0u; i != _box.dimension(); ++i) {
            if (_box[i].lower_bound() < _box[i].upper_bound()) {
                const auto children = _box.split();
                std::vector<Handle> result;
                if (!same(children.first, _box) && !children.first.is_empty()) {
                    result.push_back(std::make_shared<NativeDiscreteWitnessCandidate>(
                        _run, _horizon, _first, _candidate, children.first));
                }
                if (!same(children.second, _box) && !children.second.is_empty()) {
                    result.push_back(std::make_shared<NativeDiscreteWitnessCandidate>(
                        _run, _horizon, _first, _candidate, children.second));
                }
                return result;
            }
        }
        return {};
    }

    STLDiscreteWitness witness() const { return {_candidate, _box}; }
};

/** @brief Borrow one chronological sequence of outer checkpoint enclosures. */
class DiscreteCoverSignal final : public DiscreteTimeSignalInterface<ValidatedTag> {
    RealSpace _space;
    Integer _first;
    std::vector<const LabelledEnclosure*> _pieces;

  public:
    DiscreteCoverSignal(const RealSpace& space, const Integer& first,
                        const std::vector<const LabelledEnclosure*>& reverse_pieces)
        : _space(space), _first(first), _pieces(reverse_pieces.rbegin(), reverse_pieces.rend()) {}

    const RealSpace& space() const override { return _space; }
    SizeType size() const override { return _pieces.size(); }
    Integer first_step() const override { return _first; }

    ValueType evaluate(const Integer& k) const override {
        const auto& enclosure = *_pieces.at(index(Rational(k)));
        return stl_compact_set(cast_exact_box(enclosure.state_auxiliary_set().bounding_box()));
    }

    using SampledSignalInterface<ValidatedTag>::evaluate_range;
    FloatDPBounds evaluate_range(const EffectiveScalarMultivariateFunction& f, SizeType i) const override {
        if (f.argument_size() != _space.dimension()) {
            throw std::invalid_argument("STL cover observation dimension mismatch");
        }
        const auto range = _pieces.at(i)->range_of(f, EnclosureFunctionArguments::STATE_AUXILIARY);
        const auto l = range.lower_bound().raw();
        const auto u = range.upper_bound().raw();
        if (is_nan(l) || is_nan(u) || l > u) {
            throw std::invalid_argument("Invalid STL cover observation range");
        }
        return FloatDPBounds(l, u);
    }
};

/** @brief Present native UPPER covers or LOWER candidates to the generic STL monitor. */
class NativeDiscreteSignalFamily final : public DiscreteTimeSignalFamilyInterface {
    const DiscreteEvolutionRun& _run;
    Integer _horizon;
    Integer _first;
    RealSpace _space;
    DiscreteHorizonEvidence _evidence;

  public:
    NativeDiscreteSignalFamily(const DiscreteEvolutionRun& run, const Integer& horizon, const Integer& first,
                               const RealSpace& space, const DiscreteHorizonEvidence& evidence)
        : _run(run), _horizon(horizon), _first(first), _space(space), _evidence(evidence) {}

    bool visit_cover(const CoverVisitor& visit) const override {
        if (!_evidence.upper_coverage_under_source_contract) {
            return false;
        }
        const auto& history = _run.history;
        const auto root = history.root();
        if (!root) {
            return false;
        }
        // Validate observation labels and absolute clocks before claiming
        // coverage. Native horizon evidence audits relative ticks only.
        std::vector<DerivationTreeNodeId> nodes{*root};
        std::vector<EvolutionCheckpointId> terminals;
        for (std::size_t n = 0u; n != nodes.size(); ++n) {
            const auto node = nodes[n];
            const auto children = history.children(node);
            nodes.insert(nodes.end(), children.begin(), children.end());
            const auto& entries = history.object(node).entries;
            for (std::size_t i = 0u; i != entries.size(); ++i) {
                const auto& entry = entries[i];
                if (entry.work.enclosure.state_auxiliary_space() != _space ||
                    discrete_clock(entry.work.enclosure) != _first + entry.work.tick) {
                    return false;
                }
                if (entry.result && entry.result->kind == DiscreteEvolutionStepKind::HORIZON) {
                    terminals.push_back({node, i});
                }
            }
        }
        // Enumerate paths lazily from each terminal back to a tick-zero
        // admitted chart. At a recombination follow every recorded source,
        // keeping its own observation at the shared tick (not two ticks).
        // A shared suffix may overapproximate each source independently.
        std::vector<const LabelledEnclosure*> reverse_pieces;
        const auto traverse = [&](const auto& self, EvolutionCheckpointId id) -> bool {
            const auto saved = reverse_pieces.size();
            const auto& entries = history.object(id.trajectory).entries;
            const auto& sources = history.metadata(id.trajectory).recombined_checkpoints;
            const std::size_t first = sources.empty() ? 0u : 1u;
            for (std::size_t i = id.entry + 1u; i > first; --i) {
                reverse_pieces.push_back(&entries.at(i - 1u).work.enclosure);
            }
            bool completed = true;
            if (sources.empty()) {
                // Initial subdivision ancestors are not extra time steps.
                if (entries.front().work.tick != Integer(0) ||
                    Integer(reverse_pieces.size()) != _horizon + Integer(1)) {
                    completed = false;
                } else {
                    bool empty = false;
                    for (const auto* piece: reverse_pieces) {
                        if (definitely(piece->is_empty())) {
                            empty = true;
                            break;
                        }
                    }
                    if (!empty) {
                        const DiscreteCoverSignal signal(_space, _first, reverse_pieces);
                        completed = visit(signal);
                    }
                }
            } else {
                for (const auto source: sources) {
                    if (!self(self, source)) {
                        completed = false;
                        break;
                    }
                }
            }
            reverse_pieces.resize(saved);
            return completed;
        };
        for (const auto terminal: terminals) {
            if (!traverse(traverse, terminal)) {
                return false;
            }
        }
        // No terminal is not an emptiness certificate.
        return !terminals.empty();
    }

    void visit_witness_candidates(const WitnessVisitor& visit) const override {
        for (const auto& candidate: _evidence.lower_candidates) {
            const auto& entries = _run.history.object(candidate.seed.trajectory).entries;
            bool compatible = true;
            for (const auto& entry: entries) {
                if (entry.work.enclosure.state_auxiliary_space() != _space ||
                    discrete_clock(entry.work.enclosure) != _first + entry.work.tick) {
                    compatible = false;
                    break;
                }
            }
            if (!compatible) {
                continue;
            }
            auto box = entries.at(candidate.terminal.entry).work.enclosure.reduced_domain();
            if (!box.is_empty() && definitely(box.is_bounded())) {
                if (!visit(std::make_shared<NativeDiscreteWitnessCandidate>(
                        _run, _horizon, _first, candidate, std::move(box)))) {
                    return;
                }
            }
        }
    }
};

} // namespace

std::optional<STLDiscreteWitness> find_discrete_stl_witness(
    const STLFormula& formula, const DiscreteEvolutionRun& run, const Integer& horizon,
    const Integer& time, const STLDiscreteWitnessSearchOptions& options) {
    const auto evidence = discrete_horizon_evidence(run, horizon);
    const auto root = run.history.root();
    if (!root || run.semantics != Semantics::LOWER) {
        return std::nullopt;
    }
    const auto& seed = run.history.object(*root).entries.front().work.enclosure;
    const Integer first = discrete_clock(seed);
    if (time < first || Rational(time) + formula.horizon() > Rational(first + horizon)) {
        return std::nullopt;
    }
    const NativeDiscreteSignalFamily family(run, horizon, first, seed.state_auxiliary_space(), evidence);
    const STLSignalFamilyMonitorOptions search_options{0u, options.maximum_boxes, options.maximum_depth};
    const auto candidate = find_signal_witness(formula, family, Rational(time), search_options);
    if (!candidate) {
        return std::nullopt;
    }
    return static_cast<const NativeDiscreteWitnessCandidate&>(*candidate).witness();
}

namespace {

std::unique_ptr<DiscreteTimeSignalFamilyInterface> make_discrete_run_family(const STLFormula& formula, const DiscreteEvolutionRun& run,
                                                                            const Integer& horizon, const Integer& time) {
    const auto evidence = discrete_horizon_evidence(run, horizon);
    const auto root = run.history.root();
    if (!root) {
        return {};
    }
    const auto& seed = run.history.object(*root).entries.front().work.enclosure;
    const auto first = discrete_clock(seed);
    if (time < first || Rational(time) + formula.horizon() > Rational(first + horizon)) {
        return {};
    }
    return std::make_unique<NativeDiscreteSignalFamily>(run, horizon, first, seed.state_auxiliary_space(), evidence);
}

ValidatedKleenean quantify_discrete_run(const STLFormula& formula, const DiscreteEvolutionRun& run,
                                        const Integer& horizon, const Integer& time,
                                        const STLSignalFamilyMonitorOptions& options, bool universal) {
    const auto family = make_discrete_run_family(formula, run, horizon, time);
    if (!family)
        return ValidatedKleenean(LogicalValue::INDETERMINATE);
    return universal ? all(formula, *family, Rational(time), options)
                     : exists(formula, *family, Rational(time), options);
}
} // namespace

ValidatedKleenean all(const STLFormula& formula, const DiscreteEvolutionRun& run, const Integer& horizon,
                      const Integer& time, const STLSignalFamilyMonitorOptions& options) {
    return quantify_discrete_run(formula, run, horizon, time, options, true);
}

ValidatedKleenean exists(const STLFormula& formula, const DiscreteEvolutionRun& run, const Integer& horizon,
                         const Integer& time, const STLSignalFamilyMonitorOptions& options) {
    return quantify_discrete_run(formula, run, horizon, time, options, false);
}

namespace {

/** @brief A hybrid path observed in one common ordered real space. */
class HybridDiscretePathSignal final : public DiscreteTimeSignalInterface<ValidatedTag> {
    const HybridDiscreteEvolutionRun& _run;
    HybridDiscretePath _path;
    RealSpace _space;
    Integer _first;

    const HybridDiscreteEvolutionCheckpoint& work(SizeType i) const {
        const auto id = _path.at(i);
        return _run.history.object(id.trajectory).entries.at(id.entry).work;
    }

  public:
    HybridDiscretePathSignal(const HybridDiscreteEvolutionRun& run, const HybridDiscretePath& path,
                             const RealSpace& space, const Integer& first)
        : _run(run), _path(path), _space(space), _first(first) {}

    const RealSpace& space() const override { return _space; }
    SizeType size() const override { return _path.size(); }
    Integer first_step() const override { return _first; }

    ValueType evaluate(const Integer& k) const override {
        const auto& enclosure = work(index(Rational(k))).enclosure;
        const auto local = enclosure.state_auxiliary_space();
        const auto full = cast_exact_box(enclosure.continuous_set().state_auxiliary_set().bounding_box());
        FloatDPExactBox projected(_space.dimension());
        for (SizeType i = 0u; i != _space.dimension(); ++i)
            projected[i] = full[local.index(_space[i])];
        return stl_compact_set(projected);
    }

    using SampledSignalInterface<ValidatedTag>::evaluate_range;
    FloatDPBounds evaluate_range(const EffectiveScalarMultivariateFunction& f, SizeType i) const override {
        if (f.argument_size() != _space.dimension())
            throw std::invalid_argument("STL hybrid observation dimension mismatch");
        const auto& enclosure = work(i).enclosure;
        const auto local = local_observation_function(f, _space, enclosure.state_auxiliary_space());
        const auto range = enclosure.range_of(local, EnclosureFunctionArguments::STATE_AUXILIARY);
        const auto l = range.lower_bound().raw();
        const auto u = range.upper_bound().raw();
        if (is_nan(l) || is_nan(u) || l > u)
            throw std::invalid_argument("Invalid STL hybrid observation range");
        return FloatDPBounds(l, u);
    }
};

bool hybrid_path_has_space(const HybridDiscreteEvolutionRun& run, const HybridDiscretePath& path,
                           const HybridObservationSpace& observation) {
    for (const auto id: path)
        if (!observation.accepts(run.history.object(id.trajectory).entries.at(id.entry).work.enclosure.state_auxiliary_space()))
            return false;
    return true;
}

class HybridDiscreteSTLWitness final : public DiscreteTimeSignalFamilyInterface::WitnessCandidate {
    const HybridDiscreteEvolutionRun& _run;
    HybridDiscretePath _path;
    Integer _terminal;
    Integer _first;
    RealSpace _space;
    ExactBoxType _box;

  public:
    HybridDiscreteSTLWitness(const HybridDiscreteEvolutionRun& run, HybridDiscretePath path,
                             const Integer& terminal, const Integer& first, const RealSpace& space,
                             ExactBoxType box)
        : _run(run), _path(std::move(path)), _terminal(terminal), _first(first), _space(space), _box(std::move(box)) {}

    SignalHandle certify() const override {
        if (!hybrid_discrete_witness_seed_feasible(_run, _terminal, _path, _box))
            return {};
        return std::make_shared<HybridDiscretePathSignal>(_run, _path, _space, _first);
    }

    std::vector<Handle> refine() const override {
        if (hybrid_discrete_witness_seed_feasible(_run, _terminal, _path, _box))
            return {};
        for (SizeType i = 0u; i != _box.dimension(); ++i) {
            if (_box[i].lower_bound() < _box[i].upper_bound()) {
                const auto children = _box.split();
                std::vector<Handle> result;
                if (!same(children.first, _box) && !children.first.is_empty())
                    result.push_back(std::make_shared<HybridDiscreteSTLWitness>(_run, _path, _terminal, _first, _space, children.first));
                if (!same(children.second, _box) && !children.second.is_empty())
                    result.push_back(std::make_shared<HybridDiscreteSTLWitness>(_run, _path, _terminal, _first, _space, children.second));
                return result;
            }
        }
        return {};
    }
};

class HybridDiscreteSTLFamily final : public DiscreteTimeSignalFamilyInterface {
    const HybridDiscreteEvolutionRun& _run;
    Integer _terminal;
    Integer _first;
    HybridObservationSpace _observation;

  public:
    HybridDiscreteSTLFamily(const HybridDiscreteEvolutionRun& run, const Integer& terminal,
                            const Integer& first, const HybridObservationSpace& observation)
        : _run(run), _terminal(terminal), _first(first), _observation(observation) {}

    bool visit_cover(const CoverVisitor& visit) const override {
        if (_run.semantics != Semantics::UPPER)
            return false;
        return visit_hybrid_discrete_paths(_run, _terminal, [&](const HybridDiscretePath& path) {
            if (!hybrid_path_has_space(_run, path, _observation))
                return false;
            const HybridDiscretePathSignal signal(_run, path, _observation.space, _first);
            return visit(signal);
        });
    }

    void visit_witness_candidates(const WitnessVisitor& visit) const override {
        if (_run.semantics != Semantics::LOWER)
            return;
        visit_hybrid_discrete_paths(_run, _terminal, [&](const HybridDiscretePath& path) {
            if (!hybrid_path_has_space(_run, path, _observation))
                return true;
            const auto id = path.front();
            auto box = _run.history.object(id.trajectory).entries.at(id.entry).work.enclosure.continuous_set().reduced_domain();
            if (box.is_empty() || !definitely(box.is_bounded()))
                return true;
            return visit(std::make_shared<HybridDiscreteSTLWitness>(_run, path, _terminal, _first, _observation.space, std::move(box)));
        });
    }
};

std::unique_ptr<DiscreteTimeSignalFamilyInterface> make_hybrid_discrete_family(const STLFormula& formula, const OrbitHistory& history,
                                                                               const Integer& horizon, const Integer& time) {
    if (horizon < Integer(0))
        throw std::invalid_argument("Negative hybrid discrete STL horizon");
    const auto run = history.get<HybridDiscreteEvolutionRun>();
    if (!run || run->semantics != history.semantics() ||
        (run->semantics != Semantics::UPPER && run->semantics != Semantics::LOWER))
        return {};
    validate_evolution_history(run->history);
    const auto root = run->history.root();
    if (!root)
        return {};
    const auto& initial = run->history.object(*root).entries.front().work;
    const auto first = initial.index;
    const auto terminal = first + horizon;
    if (time < first || Rational(time) + formula.horizon() > Rational(terminal))
        return {};
    return std::make_unique<HybridDiscreteSTLFamily>(*run, terminal, first, hybrid_observation_space(formula, initial.enclosure.state_auxiliary_space()));
}

ValidatedKleenean quantify_hybrid_discrete(const STLFormula& formula, const Orbit<HybridEnclosure>& orbit,
                                           const Integer& horizon, const Integer& time,
                                           const STLSignalFamilyMonitorOptions& options, bool universal) {
    const auto family = make_hybrid_discrete_family(formula, orbit.history(), horizon, time);
    if (!family)
        return ValidatedKleenean(LogicalValue::INDETERMINATE);
    return universal ? all(formula, *family, Rational(time), options)
                     : exists(formula, *family, Rational(time), options);
}
} // namespace

ValidatedKleenean all(const STLFormula& formula, const Orbit<HybridEnclosure>& orbit,
                      const Integer& horizon, const Integer& time, const STLSignalFamilyMonitorOptions& options) {
    return quantify_hybrid_discrete(formula, orbit, horizon, time, options, true);
}

ValidatedKleenean exists(const STLFormula& formula, const Orbit<HybridEnclosure>& orbit,
                         const Integer& horizon, const Integer& time, const STLSignalFamilyMonitorOptions& options) {
    return quantify_hybrid_discrete(formula, orbit, horizon, time, options, false);
}

STLDiscreteOrbitSignal make_discrete_stl_signal(const Orbit<LabelledEnclosure>& orbit) {
    return STLDiscreteOrbitSignal(orbit);
}
ValidatedKleenean satisfies(const STLFormula& formula, const Orbit<LabelledEnclosure>& orbit, const Rational& time) {
    return satisfies(formula, orbit, time, STLContinuousMonitorOptions());
}
FloatDPBounds robustness(const STLFormula& formula, const Orbit<LabelledEnclosure>& orbit, const Rational& time,
                         const STLStandardSemantics& semantics) {
    return robustness(formula, orbit, time, semantics, STLContinuousMonitorOptions());
}
FloatDPBounds robustness(const STLFormula& formula, const Orbit<LabelledEnclosure>& orbit, const Rational& time,
                         const STLSmoothSemantics& semantics) {
    return robustness(formula, orbit, time, semantics, STLContinuousMonitorOptions());
}

namespace {

RationalInterval enclosure_clock_range(const LabelledEnclosure& enclosure) {
    const auto clock = enclosure.time_function().range();
    const auto l = clock.lower_bound().raw();
    const auto u = clock.upper_bound().raw();
    if (!is_finite(l) || !is_finite(u) || l > u) {
        throw std::invalid_argument("STL continuous orbit requires finite nonempty clock ranges");
    }
    return RationalInterval(Rational(l), Rational(u));
}

// Native relative durations certify a common physical interval even if the
// numerical enclosure of the final clock is not a singleton.
std::optional<RationalInterval> common_continuous_domain(const RationalInterval& initial, const Rational& duration) {
    const Rational first = initial.upper_bound();
    const Rational last = initial.lower_bound() + duration;
    if (last < first)
        return std::nullopt;
    return RationalInterval(first, last);
}

std::optional<RationalInterval> intersect_clock_ranges(const RationalInterval& a, const RationalInterval& b) {
    const Rational first = a.lower_bound() < b.lower_bound() ? b.lower_bound() : a.lower_bound();
    const Rational last = a.upper_bound() < b.upper_bound() ? a.upper_bound() : b.upper_bound();
    if (last < first)
        return std::nullopt;
    return RationalInterval(first, last);
}

bool contains_time_window(const RationalInterval& domain, const RationalInterval& query) {
    return domain.lower_bound() <= query.lower_bound() && query.upper_bound() <= domain.upper_bound();
}

} // namespace

STLContinuousOrbitSignal::STLContinuousOrbitSignal(const Orbit<LabelledEnclosure>& orbit)
    : STLContinuousOrbitSignal(orbit, orbit.initial().state_auxiliary_space(), true) {}

STLContinuousOrbitSignal::STLContinuousOrbitSignal(const Orbit<LabelledEnclosure>& orbit, const RealSpace& observed)
    : STLContinuousOrbitSignal(orbit, observed, false) {}

STLContinuousOrbitSignal::STLContinuousOrbitSignal(const Orbit<LabelledEnclosure>& orbit, const RationalInterval& certified_domain)
    : STLContinuousOrbitSignal(orbit, orbit.initial().state_auxiliary_space(), true, certified_domain) {}

STLContinuousOrbitSignal::STLContinuousOrbitSignal(const Orbit<LabelledEnclosure>& orbit, const RealSpace& observed,
                                                   const RationalInterval& origin, const Rational& duration)
    : STLContinuousOrbitSignal(orbit, observed, false, RationalInterval(Rational(0), duration), origin) {}

STLContinuousOrbitSignal::STLContinuousOrbitSignal(const Orbit<LabelledEnclosure>& orbit, const RealSpace& observed,
                                                   bool exact_space, const std::optional<RationalInterval>& certified_domain,
                                                   const std::optional<RationalInterval>& relative_origin)
    : _space(observed), _domain(Rational(0), Rational(0)), _observation_domain(Rational(0), Rational(0)), _relative_origin(relative_origin) {
    if (orbit.time_domain_type() == TimeDomainType::DISCRETE) {
        throw std::invalid_argument("Cannot adapt a declared discrete orbit as continuous");
    }
    auto initial = orbit.initial();
    if (definitely(initial.is_empty())) {
        throw std::invalid_argument("STL continuous orbit has an empty initial enclosure");
    }
    const auto initial_clock = enclosure_clock_range(initial);
    const auto add = [this, exact_space](const LabelledEnclosure& enclosure) {
        const auto local = enclosure.state_auxiliary_space();
        if ((exact_space && local != _space) || !contains_observation_space(local, _space)) {
            throw std::invalid_argument("STL continuous orbit variable space mismatch");
        }
        auto copy = enclosure;
        if (!definitely(copy.is_empty())) {
            _pieces.push_back({enclosure_clock_range(copy), std::move(copy)});
        }
    };
    add(orbit.initial());
    for (const auto& enclosure: orbit.reach()) {
        add(enclosure);
    }
    std::optional<Rational> earliest_final;
    std::optional<Rational> common_final_lower;
    std::optional<Rational> common_final_upper;
    for (const auto& enclosure: orbit.final()) {
        if (definitely(enclosure.is_empty()))
            continue;
        const auto clock = enclosure_clock_range(enclosure);
        const Rational l = clock.lower_bound(), u = clock.upper_bound();
        // Rational comparisons return Ariadne::Boolean, whose overloaded
        // logical operators do not short-circuit. Initialize before comparing.
        if (!earliest_final) {
            earliest_final = l;
            common_final_lower = l;
            common_final_upper = u;
        } else {
            if (l < *earliest_final)
                earliest_final = l;
            if (l > *common_final_lower)
                common_final_lower = l;
            if (u < *common_final_upper)
                common_final_upper = u;
        }
        add(enclosure);
    }
    if (!earliest_final || static_cast<bool>(*common_final_upper < *common_final_lower))
        throw std::invalid_argument("STL continuous orbit requires compatible final clocks");
    if (certified_domain) {
        _domain = *certified_domain;
    } else {
        // With only outer endpoint ranges, advertise only the times known
        // to lie between every possible start and final clock.
        if (*earliest_final < initial_clock.upper_bound())
            throw std::invalid_argument("STL continuous orbit has no common physical-time domain");
        _domain = RationalInterval(initial_clock.upper_bound(), *earliest_final);
    }
    const Rational start = _relative_origin ? _relative_origin->lower_bound() + _domain.lower_bound() : _domain.lower_bound();
    const Rational terminal = _relative_origin ? _relative_origin->upper_bound() + _domain.upper_bound() : _domain.upper_bound();
    if (!is_finite(start) || !is_finite(terminal) || terminal < start)
        throw std::invalid_argument("Invalid STL continuous orbit domain");
    std::sort(_pieces.begin(), _pieces.end(), [](const Piece& lhs, const Piece& rhs) {
        return lhs.clock.lower_bound() < rhs.clock.lower_bound();
    });
    // Record the outer hull separately: it bounds possible observations,
    // but does not guarantee their existence or continuous coverage.
    Rational observation_end = _pieces.front().clock.upper_bound();
    for (const auto& piece: _pieces) {
        if (piece.clock.upper_bound() > observation_end)
            observation_end = piece.clock.upper_bound();
    }
    _observation_domain = RationalInterval(_pieces.front().clock.lower_bound(), observation_end);
    // The union of outer clock ranges must at least cover the advertised
    // domain. This is necessary, not sufficient, for full trajectory coverage.
    Rational covered = start;
    bool started = false;
    for (const auto& piece: _pieces) {
        if (piece.clock.lower_bound() > covered) {
            break;
        }
        if (piece.clock.upper_bound() >= covered) {
            started = true;
            covered = piece.clock.upper_bound();
        }
        if (started && covered >= terminal) {
            break;
        }
    }
    if (!started || covered < terminal) {
        throw std::invalid_argument("STL continuous orbit has a gap in its clock ranges");
    }
}

std::vector<LabelledEnclosure> STLContinuousOrbitSignal::sections(const RationalInterval& time) const {
    if (!is_finite(time.lower_bound()) || !is_finite(time.upper_bound()) || time.lower_bound() > time.upper_bound())
        throw std::invalid_argument("STL continuous orbit requires a finite nonempty time query");
    if (time.lower_bound() < _domain.lower_bound() || time.upper_bound() > _domain.upper_bound())
        throw std::out_of_range("STL continuous orbit time outside its domain");
    // All possible absolute observations of this elapsed-time window.
    // Forgetting the start/clock correlation widens the result; it never
    // selects a particular physical start or invents a LOWER witness.
    const Rational l = _relative_origin ? _relative_origin->lower_bound() + time.lower_bound() : time.lower_bound();
    const Rational u = _relative_origin ? _relative_origin->upper_bound() + time.upper_bound() : time.upper_bound();
    // A non-dyadic rational is enclosed by directed rounding, never
    // replaced by a rounded singleton which could omit the requested time.
    const FloatDPBounds window(l, u, dp);
    std::vector<LabelledEnclosure> result;
    for (const auto& piece: _pieces) {
        if (piece.clock.lower_bound() > u) {
            break;
        }
        if (piece.clock.upper_bound() < l) {
            continue;
        }
        auto section = piece.enclosure;
        if (piece.clock.lower_bound() < l || piece.clock.upper_bound() > u) {
            const SizeType n = section.state_dimension();
            const auto clock = EffectiveScalarMultivariateFunction::coordinate(n + 1u, n);
            section.new_state_time_constraint(ValidatedConstraint(
                ExactNumber(window.lower_raw()), clock, ExactNumber(window.upper_raw())));
        }
        // is_empty contracts the parameter box with all constraints. Only
        // certified empty sections may be dropped; unknown ones are retained.
        if (!definitely(section.is_empty())) {
            result.push_back(std::move(section));
        }
    }
    return result;
}

STLContinuousOrbitSignal::ValueType STLContinuousOrbitSignal::evaluate(const Rational& time) const {
    return range(RationalInterval(time, time));
}
STLContinuousOrbitSignal::ValueType STLContinuousOrbitSignal::range(const RationalInterval& time) const {
    const auto pieces = sections(time);
    FloatDPExactBox box(_space.dimension());
    for (SizeType i = 0; i < _space.dimension(); ++i) {
        const auto coordinate = EffectiveScalarMultivariateFunction::coordinate(_space.dimension(), i);
        const auto bounds = enclosure_observation_hull(coordinate, _space, pieces);
        if (!is_finite(bounds.lower_raw()) || !is_finite(bounds.upper_raw())) {
            throw std::invalid_argument("STL continuous orbit requires bounded state boxes");
        }
        box[i] = FloatDPExactInterval(bounds.lower_raw(), bounds.upper_raw());
    }
    return stl_compact_set(box);
}
FloatDPBounds STLContinuousOrbitSignal::evaluate_range(const EffectiveScalarMultivariateFunction& f, const Rational& time) const {
    return evaluate_range(f, RationalInterval(time, time));
}
FloatDPBounds STLContinuousOrbitSignal::evaluate_range(const EffectiveScalarMultivariateFunction& f, const RationalInterval& time) const {
    return enclosure_observation_hull(f, _space, sections(time), true);
}

STLContinuousOrbitSignal make_continuous_stl_signal(const Orbit<LabelledEnclosure>& orbit) {
    return STLContinuousOrbitSignal(orbit);
}
namespace {

using NativeContinuousRun = ContinuousTimeEvolver<ValidatedTag>::EvolutionRun;
using ContinuousStepKind = ContinuousTimeEvolver<ValidatedTag>::StepKind;

// A path can have a tighter clock than the root chart. Check its native
// endpoints against that clock, including shared suffixes after recombination.
using ContinuousPathClocks = std::vector<std::pair<const LabelledEnclosure*, Rational>>;

template<class Entries>
void append_continuous_path_clocks(ContinuousPathClocks& clocks, const Entries& entries, std::size_t last) {
    for (std::size_t i = 0u; i <= last; ++i) {
        const auto& entry = entries[i];
        const Rational tick(entry.work.first);
        clocks.emplace_back(&entry.work.second, tick);
        if (!entry.result)
            continue;
        for (const auto& contribution: entry.result->contributions) {
            if (contribution.kind == EvolutionSetKind::FINAL)
                clocks.emplace_back(&contribution.enclosure, tick);
            else if (contribution.kind == EvolutionSetKind::INTERMEDIATE && i + 1u < entries.size())
                clocks.emplace_back(&contribution.enclosure, Rational(entries[i + 1u].work.first));
        }
    }
}

bool continuous_path_clocks_compatible(const ContinuousPathClocks& clocks, const RationalInterval& initial) {
    return std::all_of(clocks.begin(), clocks.end(), [&](const auto& clock) {
        return EvolutionDetail::continuous_evidence_at(*clock.first, initial, clock.second);
    });
}

/** @brief A whole native LOWER path, with constructive source feasibility. */
class NativeContinuousWitnessCandidate final : public ContinuousTimeSignalFamilyInterface::WitnessCandidate {
    const NativeContinuousRun& _run;
    Rational _horizon;
    ContinuousWitnessCandidate _candidate;
    ExactBoxType _box;
    RationalInterval _query;
    bool _relative;

    // Evaluate the physical initial clock on a source parameter box.
    // These are the admitted coordinates, not those of any reached chart.
    std::optional<RationalInterval> source_clock(const ExactBoxType& box) const {
        const auto initial = EvolutionDetail::continuous_evidence_clock_range(_run.initial());
        const auto& seed = _run.history.object(_candidate.seed.trajectory).entries.at(_candidate.seed.entry).work.second;
        const auto local = EvolutionDetail::continuous_evidence_clock_range(seed);
        if (!initial || !local)
            return {};
        const auto admitted = intersect_clock_ranges(*initial, *local);
        if (!admitted)
            return {};
        UpperIntervalType range = seed.time_function().range();
        if (seed.number_of_parameters() != 0u)
            range = Ariadne::apply(seed.time_function(), box);
        const auto l = range.lower_bound().raw(), u = range.upper_bound().raw();
        if (!is_finite(l) || !is_finite(u) || u < l)
            return {};
        return intersect_clock_ranges(*admitted, RationalInterval(Rational(l), Rational(u)));
    }

    // A trajectory starting at t0 covers [q0,q1] for duration h exactly
    // when q1-h <= t0 <= q0. A bound disjoint from this window is useless.
    std::optional<RationalInterval> admissible_start() const {
        const Rational first = _query.upper_bound() - _horizon;
        const Rational last = _query.lower_bound();
        if (last < first)
            return {};
        return RationalInterval(first, last);
    }

    static bool better_clock_score(const Rational& excess, const Rational& width, const Rational& other_excess, const Rational& other_width) {
        if (excess != other_excess)
            return excess < other_excess;
        return width < other_width;
    }

    static Rational temporal_excess(const RationalInterval& clock, const RationalInterval& allowed) {
        Rational excess(0);
        if (clock.lower_bound() < allowed.lower_bound())
            excess += allowed.lower_bound() - clock.lower_bound();
        if (clock.upper_bound() > allowed.upper_bound())
            excess += clock.upper_bound() - allowed.upper_bound();
        return excess;
    }

  public:
    NativeContinuousWitnessCandidate(const NativeContinuousRun& run, const Rational& horizon,
                                     const ContinuousWitnessCandidate& candidate, ExactBoxType box,
                                     const RationalInterval& query, bool relative)
        : _run(run), _horizon(horizon), _candidate(candidate), _box(std::move(box)), _query(query), _relative(relative) {}

    SignalHandle certify() const override {
        if (!continuous_witness_seed_feasible(_run, _horizon, _candidate, _box))
            return {};
        const auto& entries = _run.history.object(_candidate.seed.trajectory).entries;
        Orbit<LabelledEnclosure> path(entries.front().work.second, TimeDomainType::CONTINUOUS, Semantics::NONE);
        for (const auto& entry: entries) {
            for (const auto& contribution: entry.result->contributions) {
                if (contribution.kind == EvolutionSetKind::REACH)
                    path.adjoin_reach(contribution.enclosure);
                else if (contribution.kind == EvolutionSetKind::FINAL)
                    path.adjoin_final(contribution.enclosure);
            }
        }
        const auto first = source_clock(_box);
        if (!first)
            return {};
        ContinuousPathClocks clocks;
        append_continuous_path_clocks(clocks, entries, entries.size() - 1u);
        if (!continuous_path_clocks_compatible(clocks, *first))
            return {};
        const auto domain = _relative ? std::optional<RationalInterval>(RationalInterval(Rational(0), _horizon)) : common_continuous_domain(*first, _horizon);
        if (!domain || !contains_time_window(*domain, _query))
            return {};
        try {
            if (_relative)
                return std::make_shared<STLContinuousOrbitSignal>(path, path.initial().state_auxiliary_space(), *first, _horizon);
            return std::make_shared<STLContinuousOrbitSignal>(path, *domain);
        } catch (const std::invalid_argument&) {
            return {};
        }
    }

    std::vector<Handle> refine() const override {
        const auto current = source_clock(_box);
        const auto allowed = _relative ? current : admissible_start();
        if (!allowed || !current || !intersect_clock_ranges(*allowed, *current))
            return {};

        const auto child_handle = [&](const ExactBoxType& box) -> Handle {
            return std::make_shared<NativeContinuousWitnessCandidate>(_run, _horizon, _candidate, box, _query, _relative);
        };
        const auto smaller = [&](const ExactBoxType& box) {
            return !box.is_empty() && !same(box, _box);
        };

        // Preserve the existing feasibility search, pruning only boxes
        // whose initial clock cannot possibly cover the requested window.
        if (!continuous_witness_seed_feasible(_run, _horizon, _candidate, _box)) {
            for (SizeType i = 0u; i != _box.dimension(); ++i) {
                if (_box[i].lower_bound() < _box[i].upper_bound()) {
                    const auto children = _box.split();
                    std::vector<Handle> result;
                    for (const auto* child: {&children.first, &children.second}) {
                        if (smaller(*child)) {
                            const auto clock = source_clock(*child);
                            if (clock && intersect_clock_ranges(*allowed, *clock))
                                result.push_back(child_handle(*child));
                        }
                    }
                    return result;
                }
            }
            return {};
        }

        // Feasibility alone is not enough: a feasible candidate may
        // still fail the temporal certificate. In relative mode a
        // narrower feasible source clock can narrow the observation time
        // window, without restricting any reached chart.
        if (!_relative && contains_time_window(*allowed, *current))
            return {};
        const Rational excess = temporal_excess(*current, *allowed);
        const Rational width = current->upper_bound() - current->lower_bound();
        std::optional<Rational> best_excess;
        std::optional<Rational> best_width;
        std::vector<Handle> best;

        // Test each parameter direction, rather than bisecting the
        // geometrically widest but possibly clock-independent variable.
        // Require strict progress to avoid an unbounded search on a
        // constant clock with irreducible numerical error.
        for (SizeType i = 0u; i != _box.dimension(); ++i) {
            if (_box[i].lower_bound() >= _box[i].upper_bound())
                continue;
            const auto children = _box.split(i);
            std::vector<Handle> promising;
            std::optional<Rational> split_excess;
            std::optional<Rational> split_width;
            for (const auto* child: {&children.first, &children.second}) {
                if (!smaller(*child))
                    continue;
                const auto clock = source_clock(*child);
                if (!clock || !intersect_clock_ranges(*allowed, *clock))
                    continue;
                const Rational e = temporal_excess(*clock, *allowed);
                const Rational w = clock->upper_bound() - clock->lower_bound();
                if (e > excess || (e == excess && w >= width))
                    continue;
                promising.push_back(child_handle(*child));
                if (!split_excess || better_clock_score(e, w, *split_excess, *split_width)) {
                    split_excess = e;
                    split_width = w;
                }
            }
            if (split_excess && (!best_excess || better_clock_score(*split_excess, *split_width, *best_excess, *best_width))) {
                best = std::move(promising);
                best_excess = split_excess;
                best_width = split_width;
            }
        }
        // No improvement is unresolved evidence, never absence of a witness.
        return best;
    }
};

/** @brief Adapt native continuous covers and witness candidates. */
class NativeContinuousSignalFamily final : public ContinuousTimeSignalFamilyInterface {
    const NativeContinuousRun& _run;
    Rational _horizon;
    RationalInterval _first;
    RealSpace _space;
    RationalInterval _query;
    bool _relative;

  public:
    NativeContinuousSignalFamily(const NativeContinuousRun& run, const Rational& horizon,
                                 const RationalInterval& first, const RealSpace& space, const RationalInterval& query, bool relative)
        : _run(run), _horizon(horizon), _first(first), _space(space), _query(query), _relative(relative) {}

    void visit_witness_candidates(const WitnessVisitor& visit) const override {
        if (_run.semantics != Semantics::LOWER)
            return;
        for (const auto& candidate: continuous_lower_witness_candidates(_run, _horizon)) {
            const auto& seed = _run.history.object(candidate.seed.trajectory).entries.at(candidate.seed.entry).work.second;
            auto box = seed.reduced_domain();
            if (box.is_empty() || !definitely(box.is_bounded()))
                continue;
            if (!visit(std::make_shared<NativeContinuousWitnessCandidate>(_run, _horizon, candidate, std::move(box), _query, _relative)))
                return;
        }
    }

    bool visit_cover(const CoverVisitor& visit) const override {
        const auto& history = _run.history;
        const auto root = history.root();
        if (!root || _run.semantics != Semantics::UPPER) {
            return false;
        }
        const auto& initial = history.object(*root).entries.front().work;
        if (Rational(initial.first) != Rational(0)) {
            return false;
        }
        const auto entry_at = [&](EvolutionCheckpointId id) -> const auto& {
            return history.object(id.trajectory).entries.at(id.entry);
        };
        std::vector<DerivationTreeNodeId> nodes{*root};
        std::vector<EvolutionCheckpointId> terminals;
        for (std::size_t n = 0u; n != nodes.size(); ++n) {
            const auto node = nodes[n];
            const auto children = history.children(node);
            nodes.insert(nodes.end(), children.begin(), children.end());
            const auto& trajectory = history.object(node);
            const auto& entries = trajectory.entries;
            const auto& sources = history.metadata(node).recombined_checkpoints;
            const Rational seed_time(entries.front().work.first);
            for (const auto source: sources) {
                if (Rational(entry_at(source).work.first) != seed_time || seed_time <= Rational(0)) {
                    return false;
                }
            }
            for (std::size_t i = 0u; i != entries.size(); ++i) {
                const auto& entry = entries[i];
                const Rational tick(entry.work.first);
                if (tick < Rational(0) || entry.work.second.state_auxiliary_space() != _space ||
                    !EvolutionDetail::continuous_evidence_at(entry.work.second, _first, tick)) {
                    return false;
                }
                if (!entry.result) {
                    const bool retired = std::find(trajectory.retired_entries.begin(), trajectory.retired_entries.end(), i) != trajectory.retired_entries.end();
                    if (!retired || tick <= Rational(0) || i + 1u != entries.size()) {
                        return false;
                    }
                    continue;
                }
                const auto& result = *entry.result;
                switch (result.kind) {
                    case ContinuousStepKind::INITIAL_SUBDIVISION:
                        if (i != 0u || tick != Rational(0) || !sources.empty() ||
                            result.successors.empty() || !result.contributions.empty()) {
                            return false;
                        }
                        for (const auto next: result.successors) {
                            if (next.trajectory == node || next.entry != 0u ||
                                Rational(entry_at(next).work.first) != tick) {
                                return false;
                            }
                        }
                        break;
                    case ContinuousStepKind::RECONDITIONING:
                    case ContinuousStepKind::ADVANCE: {
                        if (result.successors.size() != 1u) {
                            return false;
                        }
                        const auto next = result.successors.front();
                        if (next.trajectory != node || next.entry != i + 1u) {
                            return false;
                        }
                        const Rational end(entry_at(next).work.first);
                        if (result.kind == ContinuousStepKind::RECONDITIONING) {
                            if (end != tick || !result.contributions.empty()) {
                                return false;
                            }
                            break;
                        }
                        if (end <= tick) {
                            return false;
                        }
                        // Necessary clock coverage of this accepted flow
                        // step, not a proof of the numerical tube contract.
                        std::vector<RationalInterval> clocks;
                        SizeType endpoints = 0u;
                        for (const auto& contribution: result.contributions) {
                            const auto& enclosure = contribution.enclosure;
                            if (enclosure.state_auxiliary_space() != _space) {
                                return false;
                            }
                            if (contribution.kind == EvolutionSetKind::REACH) {
                                if (!definitely(enclosure.is_empty())) {
                                    const auto clock = EvolutionDetail::continuous_evidence_clock_range(enclosure);
                                    if (!clock)
                                        return false;
                                    clocks.push_back(*clock);
                                }
                            } else if (contribution.kind == EvolutionSetKind::INTERMEDIATE &&
                                       EvolutionDetail::continuous_evidence_at(enclosure, _first, end)) {
                                ++endpoints;
                            } else {
                                return false;
                            }
                        }
                        if (endpoints != 1u ||
                            !EvolutionDetail::continuous_evidence_step_covered(std::move(clocks), _first, tick, end)) {
                            return false;
                        }
                        break;
                    }
                    case ContinuousStepKind::HORIZON:
                        if (static_cast<bool>(tick < _horizon) || !result.successors.empty() ||
                            result.contributions.size() != 1u ||
                            result.contributions.front().kind != EvolutionSetKind::FINAL ||
                            result.contributions.front().enclosure.state_auxiliary_space() != _space ||
                            !EvolutionDetail::continuous_evidence_at(result.contributions.front().enclosure, _first, tick) ||
                            i + 1u != entries.size()) {
                            return false;
                        }
                        terminals.push_back({node, i});
                        break;
                    default:
                        return false;
                }
            }
        }
        // Keep only reach contributions on one provenance path at a time.
        // Replacement branches share the suffix but retain their own prefix.
        std::vector<const LabelledEnclosure*> reach;
        ContinuousPathClocks clocks;
        const auto traverse = [&](const auto& self, EvolutionCheckpointId id,
                                  const LabelledEnclosure& terminal) -> bool {
            const auto saved = reach.size();
            const auto saved_clocks = clocks.size();
            const auto& entries = history.object(id.trajectory).entries;
            append_continuous_path_clocks(clocks, entries, id.entry);
            for (std::size_t i = 0u; i <= id.entry; ++i) {
                if (entries[i].result) {
                    for (const auto& contribution: entries[i].result->contributions) {
                        if (contribution.kind == EvolutionSetKind::REACH) {
                            reach.push_back(&contribution.enclosure);
                        }
                    }
                }
            }
            bool completed = true;
            const auto& sources = history.metadata(id.trajectory).recombined_checkpoints;
            if (sources.empty()) {
                const auto& seed = entries.front().work.second;
                if (Rational(entries.front().work.first) != Rational(0)) {
                    completed = false;
                } else if (!definitely(seed.is_empty())) {
                    // A narrower admitted source can certify a larger
                    // common domain than the root, but every cover path
                    // must establish the complete requested query.
                    const auto local = EvolutionDetail::continuous_evidence_clock_range(seed);
                    const auto first = local ? intersect_clock_ranges(_first, *local) : std::nullopt;
                    const auto domain = _relative ? std::optional<RationalInterval>(RationalInterval(Rational(0), _horizon))
                                                  : (first ? common_continuous_domain(*first, _horizon) : std::nullopt);
                    if (!first || !domain || !contains_time_window(*domain, _query) ||
                        !continuous_path_clocks_compatible(clocks, *first)) {
                        reach.resize(saved);
                        clocks.resize(saved_clocks);
                        return false;
                    }
                    // Reuse the established continuous observation adapter
                    // for this path only, never the flattened entire run.
                    Orbit<LabelledEnclosure> path(seed, TimeDomainType::CONTINUOUS, Semantics::NONE);
                    for (const auto* piece: reach) {
                        path.adjoin_reach(*piece);
                    }
                    path.adjoin_final(terminal);
                    std::optional<STLContinuousOrbitSignal> signal;
                    try {
                        if (_relative)
                            signal.emplace(path, _space, *first, _horizon);
                        else
                            signal.emplace(path, *domain);
                    } catch (const std::invalid_argument&) {
                        completed = false;
                    }
                    if (signal) {
                        completed = visit(*signal);
                    }
                }
            } else {
                for (const auto source: sources) {
                    if (!self(self, source, terminal)) {
                        completed = false;
                        break;
                    }
                }
            }
            reach.resize(saved);
            clocks.resize(saved_clocks);
            return completed;
        };
        for (const auto terminal: terminals) {
            const auto& entry = entry_at(terminal);
            const auto& final = entry.result->contributions.front().enclosure;
            if (!traverse(traverse, terminal, final)) {
                return false;
            }
        }
        return !terminals.empty();
    }
};

std::unique_ptr<ContinuousTimeSignalFamilyInterface> make_continuous_run_family(const STLFormula& formula, const NativeContinuousRun& run,
                                                                                const Rational& horizon, const Rational& time, bool relative = false) {
    if (!is_finite(horizon) || horizon < Rational(0) || !is_finite(time)) {
        throw std::invalid_argument("Invalid native continuous STL query");
    }
    validate_evolution_history(run.history);
    const auto root = run.history.root();
    if (!root || (run.semantics != Semantics::UPPER && run.semantics != Semantics::LOWER)) {
        return {};
    }
    const auto& seed = run.history.object(*root).entries.front().work.second;
    const auto first = EvolutionDetail::continuous_evidence_clock_range(seed);
    if (!first)
        return {};
    // The root supplies only a necessary outer time bound. Requiring its
    // common domain here would discard valid path-local certificates.
    const RationalInterval possible = relative ? RationalInterval(Rational(0), horizon)
                                               : RationalInterval(first->lower_bound(), first->upper_bound() + horizon);
    const RationalInterval query(time, time + formula.horizon());
    if (!contains_time_window(possible, query))
        return {};
    return std::make_unique<NativeContinuousSignalFamily>(run, horizon, *first, seed.state_auxiliary_space(), query, relative);
}

ValidatedKleenean quantify_continuous_run(const STLFormula& formula, const NativeContinuousRun& run,
                                          const Rational& horizon, const Rational& time,
                                          const STLSignalFamilyMonitorOptions& family_options,
                                          const STLContinuousMonitorOptions& continuous, bool universal) {
    const auto family = make_continuous_run_family(formula, run, horizon, time);
    if (!family)
        return ValidatedKleenean(LogicalValue::INDETERMINATE);
    return universal ? all(formula, *family, time, family_options, continuous)
                     : exists(formula, *family, time, family_options, continuous);
}
} // namespace

namespace {

LabelledEnclosure hybrid_continuous_observation(const HybridEnclosure& enclosure) {
    return LabelledEnclosure(enclosure.continuous_set(), enclosure.state_space(), enclosure.auxiliary_space());
}

/** @brief Build the same conservative observation oracle for either semantics. */
std::shared_ptr<STLContinuousOrbitSignal> hybrid_continuous_path_signal(
    const HybridContinuousEvolutionRun& run, const HybridContinuousPath& path, const HybridObservationSpace& observation,
    const std::optional<Real>& relative_target = std::nullopt) {
    const auto& history = *run.history;
    const auto entry_at = [&](EvolutionCheckpointId id) -> const HybridEvolutionEntry& {
        return history.object(id.trajectory).entries.at(id.entry);
    };
    const auto& seed = entry_at(path.checkpoints.front()).work.enclosure;
    if (!observation.accepts(seed.state_auxiliary_space()))
        return {};
    Orbit<LabelledEnclosure> observations(hybrid_continuous_observation(seed), TimeDomainType::CONTINUOUS, Semantics::NONE);
    const auto add = [&](const HybridEnclosure& enclosure) {
        if (!observation.accepts(enclosure.state_auxiliary_space()))
            return false;
        observations.adjoin_reach(hybrid_continuous_observation(enclosure));
        return true;
    };
    for (const auto id: path.checkpoints) {
        const auto& entry = entry_at(id);
        // Retain both sides of resets and the original source of a
        // recombination, at their own physical clocks. Shared outer
        // contributions may widen the observation, never narrow it.
        if (!add(entry.work.enclosure))
            return {};
        if (entry.result) {
            for (const auto& contribution: entry.result->contributions) {
                if (contribution.kind == EvolutionSetKind::REACH && !add(contribution.enclosure))
                    return {};
            }
        }
    }
    const auto& final = entry_at(path.checkpoints.back()).result->contributions.at(path.final_ordinal).enclosure;
    if (!observation.accepts(final.state_auxiliary_space()))
        return {};
    observations.adjoin_final(hybrid_continuous_observation(final));
    try {
        if (relative_target) {
            const auto local_origin = EvolutionDetail::hybrid_continuous_evidence_clock(seed);
            const auto root_origin = EvolutionDetail::hybrid_continuous_evidence_clock(run.initial());
            if (!local_origin || !root_origin)
                return {};
            const auto origin = intersect_clock_ranges(*local_origin, *root_origin);
            const auto bounds = relative_target->get(dp);
            if (!origin || !is_finite(bounds.lower_raw()))
                return {};
            const Rational duration = Rational(bounds.lower_raw()) - origin->upper_bound();
            if (duration < Rational(0))
                return {};
            return std::make_shared<STLContinuousOrbitSignal>(observations, observation.space, *origin, duration);
        }
        return std::make_shared<STLContinuousOrbitSignal>(observations, observation.space);
    } catch (const std::invalid_argument&) {
        return {};
    }
}

/** @brief A native LOWER path, certified by Evolution before observation. */
class HybridContinuousSTLWitness final : public ContinuousTimeSignalFamilyInterface::WitnessCandidate {
    const HybridContinuousEvolutionRun& _run;
    HybridContinuousPath _path;
    Real _terminal;
    HybridObservationSpace _observation;
    ExactBoxType _box;
    bool _relative;

  public:
    HybridContinuousSTLWitness(const HybridContinuousEvolutionRun& run, HybridContinuousPath path,
                               const Real& terminal, const HybridObservationSpace& observation, ExactBoxType box, bool relative)
        : _run(run), _path(std::move(path)), _terminal(terminal), _observation(observation), _box(std::move(box)), _relative(relative) {}

    SignalHandle certify() const override {
        if (!hybrid_continuous_witness_seed_feasible(_run, _terminal, _path, _box))
            return {};
        return hybrid_continuous_path_signal(_run, _path, _observation, _relative ? std::optional<Real>(_terminal) : std::nullopt);
    }

    std::vector<Handle> refine() const override {
        // Refinement proves only source feasibility. It does not restrict
        // subsequent numerical charts or select independent reached points.
        if (hybrid_continuous_witness_seed_feasible(_run, _terminal, _path, _box))
            return {};
        for (SizeType i = 0u; i != _box.dimension(); ++i) {
            if (_box[i].lower_bound() < _box[i].upper_bound()) {
                const auto children = _box.split();
                std::vector<Handle> result;
                if (!same(children.first, _box) && !children.first.is_empty())
                    result.push_back(std::make_shared<HybridContinuousSTLWitness>(_run, _path, _terminal, _observation, children.first, _relative));
                if (!same(children.second, _box) && !children.second.is_empty())
                    result.push_back(std::make_shared<HybridContinuousSTLWitness>(_run, _path, _terminal, _observation, children.second, _relative));
                return result;
            }
        }
        return {};
    }
};

/** @brief Present complete native continuous hybrid covers and witnesses to STL. */
class HybridContinuousSTLFamily final : public ContinuousTimeSignalFamilyInterface {
    const HybridContinuousEvolutionRun& _run;
    Real _terminal;
    HybridObservationSpace _observation;
    bool _relative;

  public:
    HybridContinuousSTLFamily(const HybridContinuousEvolutionRun& run, const Real& terminal, const HybridObservationSpace& observation, bool relative = false)
        : _run(run), _terminal(terminal), _observation(observation), _relative(relative) {}

    bool visit_cover(const CoverVisitor& visit) const override {
        return visit_hybrid_continuous_upper_paths(_run, _terminal, [&](const HybridContinuousPath& path) {
            const auto signal = hybrid_continuous_path_signal(_run, path, _observation, _relative ? std::optional<Real>(_terminal) : std::nullopt);
            return signal && visit(*signal);
        });
    }

    void visit_witness_candidates(const WitnessVisitor& visit) const override {
        visit_hybrid_continuous_lower_paths(_run, _terminal, [&](const HybridContinuousPath& path) {
            const auto id = path.checkpoints.front();
            const auto& seed = _run.history->object(id.trajectory).entries.at(id.entry).work.enclosure;
            if (!_observation.accepts(seed.state_auxiliary_space()))
                return true;
            auto box = seed.continuous_set().reduced_domain();
            if (box.is_empty() || !definitely(box.is_bounded()))
                return true;
            return visit(std::make_shared<HybridContinuousSTLWitness>(_run, path, _terminal, _observation, std::move(box), _relative));
        });
    }
};

std::unique_ptr<ContinuousTimeSignalFamilyInterface> make_hybrid_continuous_family(const STLFormula& formula, const Orbit<HybridEnclosure>& orbit,
                                                                                   const Rational& horizon, const Rational& time) {
    if (!is_finite(horizon) || horizon < Rational(0) || !is_finite(time))
        throw std::invalid_argument("Invalid hybrid continuous STL query");
    const auto run = orbit.history().get<HybridContinuousEvolutionRun>();
    if (!run || !run->history || run->semantics != orbit.semantics() ||
        (run->semantics != Semantics::UPPER && run->semantics != Semantics::LOWER))
        return {};
    validate_evolution_history(*run->history);
    const auto root = run->history->root();
    if (!root)
        return {};
    const auto& seed = run->initial();
    const auto clock = EvolutionDetail::hybrid_continuous_evidence_clock(seed);
    if (!clock || static_cast<bool>(clock->lower_bound() != clock->upper_bound()))
        return {};
    const Rational first = clock->lower_bound();
    if (time < first || time + formula.horizon() > first + horizon)
        return {};
    return std::make_unique<HybridContinuousSTLFamily>(*run, first + horizon, hybrid_observation_space(formula, seed.state_auxiliary_space()));
}

ValidatedKleenean quantify_hybrid_continuous(const STLFormula& formula, const Orbit<HybridEnclosure>& orbit,
                                             const Rational& horizon, const Rational& time,
                                             const STLSignalFamilyMonitorOptions& family_options,
                                             const STLContinuousMonitorOptions& continuous, bool universal) {
    const auto family = make_hybrid_continuous_family(formula, orbit, horizon, time);
    if (!family)
        return ValidatedKleenean(LogicalValue::INDETERMINATE);
    return universal ? all(formula, *family, time, family_options, continuous)
                     : exists(formula, *family, time, family_options, continuous);
}
} // namespace

ValidatedKleenean all(const STLFormula& formula, const Orbit<HybridEnclosure>& orbit,
                      const Rational& horizon, const Rational& time,
                      const STLSignalFamilyMonitorOptions& family, const STLContinuousMonitorOptions& continuous) {
    return quantify_hybrid_continuous(formula, orbit, horizon, time, family, continuous, true);
}

ValidatedKleenean exists(const STLFormula& formula, const Orbit<HybridEnclosure>& orbit,
                         const Rational& horizon, const Rational& time,
                         const STLSignalFamilyMonitorOptions& family, const STLContinuousMonitorOptions& continuous) {
    return quantify_hybrid_continuous(formula, orbit, horizon, time, family, continuous, false);
}

ValidatedKleenean all(const STLFormula& formula, const NativeContinuousRun& run,
                      const Rational& horizon, const Rational& time,
                      const STLSignalFamilyMonitorOptions& family, const STLContinuousMonitorOptions& continuous) {
    return quantify_continuous_run(formula, run, horizon, time, family, continuous, true);
}

ValidatedKleenean exists(const STLFormula& formula, const NativeContinuousRun& run,
                         const Rational& horizon, const Rational& time,
                         const STLSignalFamilyMonitorOptions& family, const STLContinuousMonitorOptions& continuous) {
    return quantify_continuous_run(formula, run, horizon, time, family, continuous, false);
}

namespace {

/** @brief Check the roles, without introducing any second producer semantics. */
void require_paired_semantics(Semantics upper, Semantics lower) {
    if (upper != Semantics::UPPER || lower != Semantics::LOWER)
        throw std::invalid_argument("STL paired evidence requires UPPER followed by LOWER");
}

void require_paired_initials(const LabelledEnclosure& upper, const LabelledEnclosure& lower) {
    if (upper.state_auxiliary_space() != lower.state_auxiliary_space() ||
        discrete_clock(upper) != discrete_clock(lower))
        throw std::invalid_argument("STL paired evidence has incompatible initial clocks or spaces");
}

void require_paired_continuous_initials(const LabelledEnclosure& upper, const LabelledEnclosure& lower) {
    const auto a = enclosure_clock_range(upper);
    const auto b = enclosure_clock_range(lower);
    if (upper.state_auxiliary_space() != lower.state_auxiliary_space() ||
        a.lower_bound() != b.lower_bound() || a.upper_bound() != b.upper_bound())
        throw std::invalid_argument("STL paired evidence has incompatible initial clocks or spaces");
}

void require_paired_initials(const HybridEnclosure& upper, const HybridEnclosure& lower) {
    const auto a = EvolutionDetail::hybrid_continuous_evidence_clock(upper);
    const auto b = EvolutionDetail::hybrid_continuous_evidence_clock(lower);
    if (upper.location() != lower.location() || upper.state_auxiliary_space() != lower.state_auxiliary_space() ||
        !a || !b || static_cast<bool>(a->lower_bound() != b->lower_bound() || a->upper_bound() != b->upper_bound()))
        throw std::invalid_argument("STL paired hybrid evidence has incompatible initial metadata");
}

/** @brief Route the two evidence channels to their providers, without evaluating formulas. */
template<class Family>
class PairedSignalFamily final : public Family {
    const Family* _upper;
    const Family* _lower;

  public:
    PairedSignalFamily(const Family* upper, const Family* lower)
        : _upper(upper), _lower(lower) {}

    bool visit_cover(const typename Family::CoverVisitor& visit) const override {
        return _upper && _upper->visit_cover(visit);
    }

    void visit_witness_candidates(const typename Family::WitnessVisitor& visit) const override {
        if (_lower)
            _lower->visit_witness_candidates(visit);
    }
};

} // namespace

ValidatedKleenean all(const STLFormula& formula, const DiscreteEvolutionRun& upper, const DiscreteEvolutionRun& lower,
                      const Integer& horizon, const Integer& time,
                      const STLSignalFamilyMonitorOptions& family) {
    require_paired_semantics(upper.semantics, lower.semantics);
    if (upper.history.root() && lower.history.root())
        require_paired_initials(upper.initial(), lower.initial());
    const auto outer = make_discrete_run_family(formula, upper, horizon, time);
    const auto inner = make_discrete_run_family(formula, lower, horizon, time);
    const PairedSignalFamily<DiscreteTimeSignalFamilyInterface> combined(outer.get(), inner.get());
    return all(formula, combined, Rational(time), family);
}

ValidatedKleenean exists(const STLFormula& formula, const DiscreteEvolutionRun& upper, const DiscreteEvolutionRun& lower,
                         const Integer& horizon, const Integer& time,
                         const STLSignalFamilyMonitorOptions& family) {
    require_paired_semantics(upper.semantics, lower.semantics);
    if (upper.history.root() && lower.history.root())
        require_paired_initials(upper.initial(), lower.initial());
    const auto outer = make_discrete_run_family(formula, upper, horizon, time);
    const auto inner = make_discrete_run_family(formula, lower, horizon, time);
    const PairedSignalFamily<DiscreteTimeSignalFamilyInterface> combined(outer.get(), inner.get());
    return exists(formula, combined, Rational(time), family);
}

ValidatedKleenean all(const STLFormula& formula, const ContinuousTimeEvolver<ValidatedTag>::EvolutionRun& upper, const ContinuousTimeEvolver<ValidatedTag>::EvolutionRun& lower,
                      const Rational& horizon, const Rational& time,
                      const STLSignalFamilyMonitorOptions& family, const STLContinuousMonitorOptions& continuous) {
    require_paired_semantics(upper.semantics, lower.semantics);
    if (upper.history.root() && lower.history.root())
        require_paired_continuous_initials(upper.initial(), lower.initial());
    const auto outer = make_continuous_run_family(formula, upper, horizon, time);
    const auto inner = make_continuous_run_family(formula, lower, horizon, time);
    const PairedSignalFamily<ContinuousTimeSignalFamilyInterface> combined(outer.get(), inner.get());
    return all(formula, combined, time, family, continuous);
}

ValidatedKleenean exists(const STLFormula& formula, const ContinuousTimeEvolver<ValidatedTag>::EvolutionRun& upper, const ContinuousTimeEvolver<ValidatedTag>::EvolutionRun& lower,
                         const Rational& horizon, const Rational& time,
                         const STLSignalFamilyMonitorOptions& family, const STLContinuousMonitorOptions& continuous) {
    require_paired_semantics(upper.semantics, lower.semantics);
    if (upper.history.root() && lower.history.root())
        require_paired_continuous_initials(upper.initial(), lower.initial());
    const auto outer = make_continuous_run_family(formula, upper, horizon, time);
    const auto inner = make_continuous_run_family(formula, lower, horizon, time);
    const PairedSignalFamily<ContinuousTimeSignalFamilyInterface> combined(outer.get(), inner.get());
    return exists(formula, combined, time, family, continuous);
}

ValidatedKleenean all(const STLFormula& formula, const Orbit<HybridEnclosure>& upper, const Orbit<HybridEnclosure>& lower,
                      const Integer& horizon, const Integer& time,
                      const STLSignalFamilyMonitorOptions& family) {
    require_paired_semantics(upper.semantics(), lower.semantics());
    if (upper.time_domain_type() != TimeDomainType::DISCRETE ||
        lower.time_domain_type() != TimeDomainType::DISCRETE)
        throw std::invalid_argument("STL paired hybrid evidence has incompatible time domains");
    require_paired_initials(upper.initial(), lower.initial());
    const auto outer = make_hybrid_discrete_family(formula, upper.history(), horizon, time);
    const auto inner = make_hybrid_discrete_family(formula, lower.history(), horizon, time);
    const PairedSignalFamily<DiscreteTimeSignalFamilyInterface> combined(outer.get(), inner.get());
    return all(formula, combined, Rational(time), family);
}

ValidatedKleenean exists(const STLFormula& formula, const Orbit<HybridEnclosure>& upper, const Orbit<HybridEnclosure>& lower,
                         const Integer& horizon, const Integer& time,
                         const STLSignalFamilyMonitorOptions& family) {
    require_paired_semantics(upper.semantics(), lower.semantics());
    if (upper.time_domain_type() != TimeDomainType::DISCRETE ||
        lower.time_domain_type() != TimeDomainType::DISCRETE)
        throw std::invalid_argument("STL paired hybrid evidence has incompatible time domains");
    require_paired_initials(upper.initial(), lower.initial());
    const auto outer = make_hybrid_discrete_family(formula, upper.history(), horizon, time);
    const auto inner = make_hybrid_discrete_family(formula, lower.history(), horizon, time);
    const PairedSignalFamily<DiscreteTimeSignalFamilyInterface> combined(outer.get(), inner.get());
    return exists(formula, combined, Rational(time), family);
}

ValidatedKleenean all(const STLFormula& formula, const Orbit<HybridEnclosure>& upper, const Orbit<HybridEnclosure>& lower,
                      const Rational& horizon, const Rational& time,
                      const STLSignalFamilyMonitorOptions& family, const STLContinuousMonitorOptions& continuous) {
    require_paired_semantics(upper.semantics(), lower.semantics());
    if (upper.time_domain_type() != TimeDomainType::CONTINUOUS ||
        lower.time_domain_type() != TimeDomainType::CONTINUOUS)
        throw std::invalid_argument("STL paired hybrid evidence has incompatible time domains");
    require_paired_initials(upper.initial(), lower.initial());
    const auto outer = make_hybrid_continuous_family(formula, upper, horizon, time);
    const auto inner = make_hybrid_continuous_family(formula, lower, horizon, time);
    const PairedSignalFamily<ContinuousTimeSignalFamilyInterface> combined(outer.get(), inner.get());
    return all(formula, combined, time, family, continuous);
}

ValidatedKleenean exists(const STLFormula& formula, const Orbit<HybridEnclosure>& upper, const Orbit<HybridEnclosure>& lower,
                         const Rational& horizon, const Rational& time,
                         const STLSignalFamilyMonitorOptions& family, const STLContinuousMonitorOptions& continuous) {
    require_paired_semantics(upper.semantics(), lower.semantics());
    if (upper.time_domain_type() != TimeDomainType::CONTINUOUS ||
        lower.time_domain_type() != TimeDomainType::CONTINUOUS)
        throw std::invalid_argument("STL paired hybrid evidence has incompatible time domains");
    require_paired_initials(upper.initial(), lower.initial());
    const auto outer = make_hybrid_continuous_family(formula, upper, horizon, time);
    const auto inner = make_hybrid_continuous_family(formula, lower, horizon, time);
    const PairedSignalFamily<ContinuousTimeSignalFamilyInterface> combined(outer.get(), inner.get());
    return exists(formula, combined, time, family, continuous);
}

namespace {

std::unique_ptr<ContinuousTimeSignalFamilyInterface> relative_continuous_family(const STLFormula& formula, const OrbitHistory& history) {
    if (const auto run = history.get<NativeContinuousRun>()) {
        if (!run->requested_duration)
            return {};
        const auto bounds = run->requested_duration->get(dp);
        if (!is_finite(bounds.lower_raw()) || bounds.lower_raw() < FloatDP(0, dp))
            return {};
        const Rational duration(bounds.lower_raw());
        return make_continuous_run_family(formula, *run, duration, Rational(0), true);
    }
    if (const auto run = history.get<HybridContinuousEvolutionRun>()) {
        if (!run->requested_termination || !run->history || !run->history->root())
            return {};
        const auto& target = run->requested_termination->maximum_time();
        return std::make_unique<HybridContinuousSTLFamily>(*run, target, hybrid_observation_space(formula, run->initial().state_auxiliary_space()), true);
    }
    return {};
}

struct DiscreteHistoryFamily {
    std::unique_ptr<DiscreteTimeSignalFamilyInterface> family;
    Integer origin;
};

DiscreteHistoryFamily relative_discrete_family(const STLFormula& formula, const OrbitHistory& history) {
    if (const auto run = history.get<DiscreteEvolutionRun>()) {
        if (!run->requested_duration || !run->history.root())
            return {{}, Integer(0)};
        const auto origin = discrete_clock(run->initial());
        return {make_discrete_run_family(formula, *run, *run->requested_duration, origin), origin};
    }
    if (const auto run = history.get<HybridDiscreteEvolutionRun>()) {
        const auto root = run->history.root();
        if (!run->requested_termination_index || !root)
            return {{}, Integer(0)};
        const auto origin = run->history.object(*root).entries.front().work.index;
        return {make_hybrid_discrete_family(formula, history, *run->requested_termination_index - origin, origin), origin};
    }
    return {{}, Integer(0)};
}

// Distinct effective targets can be disproved, but overlapping numerical
// bounds never prove equality. The same-target contract remains the caller's.
void require_compatible_targets(const Real& upper, const Real& lower) {
    const auto a = upper.get(dp);
    const auto b = lower.get(dp);
    if (a.upper_raw() < b.lower_raw() || b.upper_raw() < a.lower_raw())
        throw std::invalid_argument("STL paired histories have incompatible termination times");
}

void require_paired_histories(const OrbitHistory& upper, const OrbitHistory& lower) {
    require_paired_semantics(upper.semantics(), lower.semantics());
    if (upper.time_domain_type() != lower.time_domain_type())
        throw std::invalid_argument("STL paired histories have incompatible time domains");
    if (const auto a = upper.get<DiscreteEvolutionRun>()) {
        const auto b = lower.get<DiscreteEvolutionRun>();
        if (!b)
            throw std::invalid_argument("STL paired histories have incompatible native types");
        if (a->history.root() && b->history.root())
            require_paired_initials(a->initial(), b->initial());
        if (a->requested_duration && b->requested_duration) {
            if (*a->requested_duration != *b->requested_duration)
                throw std::invalid_argument("STL paired histories have incompatible termination indices");
        }
        return;
    }
    if (const auto a = upper.get<NativeContinuousRun>()) {
        const auto b = lower.get<NativeContinuousRun>();
        if (!b)
            throw std::invalid_argument("STL paired histories have incompatible native types");
        if (a->history.root() && b->history.root())
            require_paired_continuous_initials(a->initial(), b->initial());
        if (a->requested_duration && b->requested_duration)
            require_compatible_targets(*a->requested_duration, *b->requested_duration);
        return;
    }
    if (const auto a = upper.get<HybridDiscreteEvolutionRun>()) {
        const auto b = lower.get<HybridDiscreteEvolutionRun>();
        if (!b)
            throw std::invalid_argument("STL paired histories have incompatible native types");
        if (a->history.root() && b->history.root())
            require_paired_initials(a->initial(), b->initial());
        if (a->requested_termination_index && b->requested_termination_index) {
            if (*a->requested_termination_index != *b->requested_termination_index)
                throw std::invalid_argument("STL paired histories have incompatible termination indices");
        }
        return;
    }
    if (const auto a = upper.get<HybridContinuousEvolutionRun>()) {
        const auto b = lower.get<HybridContinuousEvolutionRun>();
        if (!b)
            throw std::invalid_argument("STL paired histories have incompatible native types");
        if (a->history && b->history && a->history->root() && b->history->root())
            require_paired_initials(a->initial(), b->initial());
        if (a->requested_termination && b->requested_termination) {
            const auto& first = *a->requested_termination;
            const auto& second = *b->requested_termination;
            require_compatible_targets(first.maximum_time(), second.maximum_time());
            if (first.maximum_steps() != second.maximum_steps() || first.terminating_events() != second.terminating_events())
                throw std::invalid_argument("STL paired histories have incompatible hybrid termination criteria");
        }
    }
}

ValidatedKleenean quantify_history(const STLFormula& formula, const OrbitHistory& history, const OrbitHistory* lower,
                                   const STLSignalFamilyMonitorOptions& options, const STLContinuousMonitorOptions& continuous,
                                   bool universal) {
    if (!history || (lower && !*lower))
        return ValidatedKleenean(LogicalValue::INDETERMINATE);
    if (lower)
        require_paired_histories(history, *lower);
    if (history.time_domain_type() == TimeDomainType::DISCRETE) {
        const auto first = relative_discrete_family(formula, history);
        if (!lower) {
            if (!first.family)
                return ValidatedKleenean(LogicalValue::INDETERMINATE);
            return universal ? all(formula, *first.family, Rational(first.origin), options)
                             : exists(formula, *first.family, Rational(first.origin), options);
        }
        const auto second = relative_discrete_family(formula, *lower);
        if (first.family && second.family && first.origin != second.origin)
            throw std::invalid_argument("STL paired histories have incompatible initial indices");
        const auto& origin = first.family ? first.origin : second.origin;
        const PairedSignalFamily<DiscreteTimeSignalFamilyInterface> combined(first.family.get(), second.family.get());
        return universal ? all(formula, combined, Rational(origin), options)
                         : exists(formula, combined, Rational(origin), options);
    }
    if (history.time_domain_type() == TimeDomainType::CONTINUOUS) {
        const auto first = relative_continuous_family(formula, history);
        if (!lower) {
            if (!first)
                return ValidatedKleenean(LogicalValue::INDETERMINATE);
            return universal ? all(formula, *first, Rational(0), options, continuous)
                             : exists(formula, *first, Rational(0), options, continuous);
        }
        const auto second = relative_continuous_family(formula, *lower);
        const PairedSignalFamily<ContinuousTimeSignalFamilyInterface> combined(first.get(), second.get());
        return universal ? all(formula, combined, Rational(0), options, continuous)
                         : exists(formula, combined, Rational(0), options, continuous);
    }
    return ValidatedKleenean(LogicalValue::INDETERMINATE);
}

} // namespace

ValidatedKleenean all(const STLFormula& formula, const OrbitHistory& history,
                      const STLSignalFamilyMonitorOptions& family, const STLContinuousMonitorOptions& continuous) {
    return quantify_history(formula, history, nullptr, family, continuous, true);
}

ValidatedKleenean exists(const STLFormula& formula, const OrbitHistory& history,
                         const STLSignalFamilyMonitorOptions& family, const STLContinuousMonitorOptions& continuous) {
    return quantify_history(formula, history, nullptr, family, continuous, false);
}

ValidatedKleenean all(const STLFormula& formula, const OrbitHistory& upper, const OrbitHistory& lower,
                      const STLSignalFamilyMonitorOptions& family, const STLContinuousMonitorOptions& continuous) {
    return quantify_history(formula, upper, &lower, family, continuous, true);
}

ValidatedKleenean exists(const STLFormula& formula, const OrbitHistory& upper, const OrbitHistory& lower,
                         const STLSignalFamilyMonitorOptions& family, const STLContinuousMonitorOptions& continuous) {
    return quantify_history(formula, upper, &lower, family, continuous, false);
}

namespace {

// Only state formulae can be evaluated on one witness without stitching
// together independently certified enclosures at different times.
bool is_state_formula(const STLFormula& formula) {
    switch (formula.kind()) {
        case STLFormulaKind::TrueConstant:
        case STLFormulaKind::FalseConstant:
        case STLFormulaKind::Atom:
            return true;
        case STLFormulaKind::Not:
            return is_state_formula(formula.child(0));
        case STLFormulaKind::And:
        case STLFormulaKind::Or:
            return is_state_formula(formula.child(0)) && is_state_formula(formula.child(1));
        default:
            return false;
    }
}

// A LOWER terminal enclosure retains a reachable witness at its absolute
// singleton clock. Unlike a reach piece, it also witnesses continuation
// through the orbit's advertised final time. Never narrow such an
// enclosure to another time: that could discard its existence witness.
bool lower_terminal_refutes(const STLFormula& formula, const Orbit<LabelledEnclosure>& orbit,
                            const Rational& time, const Rational& terminal,
                            const STLContinuousMonitorOptions& options) {
    const STLFormula* state = &formula;
    if (formula.kind() == STLFormulaKind::Always) {
        if (!formula.interval().contains(terminal - time)) {
            return false;
        }
        state = &formula.child(0);
    } else if (terminal != time) {
        return false;
    }
    if (!is_state_formula(*state)) {
        return false;
    }
    for (const auto& enclosure: orbit.final()) {
        if (definitely(enclosure.is_empty())) {
            continue;
        }
        const auto clock = enclosure_clock_range(enclosure);
        if (clock.lower_bound() != terminal || clock.upper_bound() != terminal)
            continue;
        Orbit<LabelledEnclosure> witness(enclosure, orbit.time_domain_type(), Semantics::NONE);
        witness.adjoin_final(enclosure);
        // Explicit signal adapters evaluate the whole witness enclosure.
        // No claim about membership of an arbitrary point in it is made.
        const auto evidence = validated_continuous(orbit)
                                ? satisfies(*state, make_continuous_stl_signal(witness), terminal, options)
                                : satisfies(*state, make_discrete_stl_signal(witness), terminal);
        if (!possibly(evidence)) {
            return true;
        }
    }
    return false;
}

ValidatedKleenean interpret_orbit_satisfaction(const STLFormula& formula, const Orbit<LabelledEnclosure>& orbit,
                                               const RationalInterval& time, const Rational& start, const Rational& terminal,
                                               const STLContinuousMonitorOptions& options,
                                               const ValidatedKleenean& envelope_evidence) {
    switch (orbit.semantics()) {
        case Semantics::UPPER:
            // Coverage of the observed prefix and a nonempty target family
            // remain caller preconditions. The STL monitor propagates missing
            // temporal observations as unknown. Uniform falsity is stronger
            // than a single possibly spurious violating piece.
            return envelope_evidence;
        case Semantics::LOWER:
            // A terminal witness does not certify extension beyond its
            // final clock, nor its history before the initial clock.
            if (time.lower_bound() == time.upper_bound() &&
                time.lower_bound() >= start && time.upper_bound() + formula.horizon() <= terminal &&
                lower_terminal_refutes(formula, orbit, time.lower_bound(), terminal, options)) {
                return ValidatedKleenean(false);
            }
            break;
        case Semantics::NONE:
            break;
        default:
            throw std::invalid_argument("Unknown validated STL orbit semantics");
    }
    return ValidatedKleenean(LogicalValue::INDETERMINATE);
}

FloatDPBounds interpret_orbit_robustness(const Orbit<LabelledEnclosure>& orbit, const FloatDPBounds& envelope) {
    switch (orbit.semantics()) {
        case Semantics::UPPER:
            return envelope;
        case Semantics::LOWER:
        case Semantics::NONE:
            // No enclosure of all target trajectories can be inferred.
            return FloatDPBounds(-FloatDP::inf(dp), FloatDP::inf(dp));
        default:
            throw std::invalid_argument("Unknown validated STL orbit semantics");
    }
}

} // namespace

ValidatedKleenean satisfies(const STLFormula& formula, const Orbit<LabelledEnclosure>& orbit, const Rational& time,
                            const STLContinuousMonitorOptions& options) {
    if (!validated_continuous(orbit)) {
        const auto signal = make_discrete_stl_signal(orbit);
        const auto evidence = satisfies(formula, signal, time);
        return interpret_orbit_satisfaction(formula, orbit, RationalInterval(time, time),
                                            signal.time(0), signal.time(signal.size() - 1), options, evidence);
    }
    return satisfies(formula, orbit, RationalInterval(time, time), options);
}
ValidatedKleenean satisfies(const STLFormula& formula, const Orbit<LabelledEnclosure>& orbit, const RationalInterval& time,
                            const STLContinuousMonitorOptions& options) {
    require_continuous_query(orbit);
    const auto signal = make_continuous_stl_signal(orbit);
    const auto evidence = satisfies(formula, signal, time, options);
    return interpret_orbit_satisfaction(formula, orbit, time, signal.domain().lower_bound(),
                                        signal.domain().upper_bound(), options, evidence);
}
FloatDPBounds robustness(const STLFormula& formula, const Orbit<LabelledEnclosure>& orbit, const Rational& time,
                         const STLContinuousMonitorOptions& options) {
    return robustness(formula, orbit, time, STLStandardSemantics(), options);
}
FloatDPBounds robustness(const STLFormula& formula, const Orbit<LabelledEnclosure>& orbit, const RationalInterval& time,
                         const STLContinuousMonitorOptions& options) {
    return robustness(formula, orbit, time, STLStandardSemantics(), options);
}
FloatDPBounds robustness(const STLFormula& formula, const Orbit<LabelledEnclosure>& orbit, const Rational& time,
                         const STLStandardSemantics& semantics, const STLContinuousMonitorOptions& options) {
    if (!validated_continuous(orbit)) {
        return interpret_orbit_robustness(orbit, robustness(formula, make_discrete_stl_signal(orbit), time, semantics));
    }
    return interpret_orbit_robustness(orbit, robustness(formula, make_continuous_stl_signal(orbit), time, semantics, options));
}
FloatDPBounds robustness(const STLFormula& formula, const Orbit<LabelledEnclosure>& orbit, const RationalInterval& time,
                         const STLStandardSemantics& semantics, const STLContinuousMonitorOptions& options) {
    require_continuous_query(orbit);
    return interpret_orbit_robustness(orbit, robustness(formula, make_continuous_stl_signal(orbit), time, semantics, options));
}
FloatDPBounds robustness(const STLFormula& formula, const Orbit<LabelledEnclosure>& orbit, const Rational& time,
                         const STLSmoothSemantics& semantics, const STLContinuousMonitorOptions& options) {
    if (!validated_continuous(orbit)) {
        return interpret_orbit_robustness(orbit, robustness(formula, make_discrete_stl_signal(orbit), time, semantics));
    }
    return interpret_orbit_robustness(orbit, robustness(formula, make_continuous_stl_signal(orbit), time, semantics, options));
}
FloatDPBounds robustness(const STLFormula& formula, const Orbit<LabelledEnclosure>& orbit, const RationalInterval& time,
                         const STLSmoothSemantics& semantics, const STLContinuousMonitorOptions& options) {
    require_continuous_query(orbit);
    return interpret_orbit_robustness(orbit, robustness(formula, make_continuous_stl_signal(orbit), time, semantics, options));
}

} // namespace Ariadne
