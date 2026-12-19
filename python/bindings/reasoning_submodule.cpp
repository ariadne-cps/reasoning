/***************************************************************************
 *            reasoning_submodule.cpp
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

/** @file python/bindings/reasoning_submodule.cpp
 *  @brief Expose reachability analysers and paving orbits to Python.
 */

#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>

#include "evolution/continuous_time_validated_evolver.hpp"
#include "evolution/hybrid_bounded_constraint_set.hpp"
#include "evolution/hybrid_continuous_time_validated_evolver.hpp"
#include "paving/augmented_paving.hpp"
#include "pybind11.hpp"
#include "reasoning/hybrid_augmented_paving_value.hpp"
#include "reasoning/hybrid_reachability_analyser.hpp"
#include "reasoning/labelled_paving_value.hpp"
#include "reasoning/reachability_analyser.hpp"
#include "reasoning/stl_orbit.hpp"
#include "system/continuous_time_hybrid_automaton.hpp"

#include "function-utilities.hpp"

using namespace Ariadne;

// Export the representation-independent alternatives without removing the
// existing Python names for legacy labelled paving subclasses.
Void export_labelled_paving_values(pybind11::module& module) {
    pybind11::class_<LabelledValue<Grid>> grid_value_class(module, "LabelledGrid");
    grid_value_class.def(pybind11::init([](const Grid& grid, const RealSpace& space) {
                             return make_labelled_grid(grid, space);
                         }),
                         pybind11::arg("grid"), pybind11::arg("space"));
    grid_value_class.def("space", [](const LabelledValue<Grid>& value) {
        return value.space();
    });
    grid_value_class.def("value", [](LabelledValue<Grid>& value) -> Grid& { return value.value(); }, pybind11::return_value_policy::reference_internal);

    pybind11::class_<LabelledValue<Paving>> paving_value_class(module, "LabelledPaving");
    paving_value_class.def(pybind11::init([](const Paving& paving, const RealSpace& space) {
                               return make_labelled_paving(paving, space);
                           }),
                           pybind11::arg("paving"), pybind11::arg("space"));
    paving_value_class.def("space", [](const LabelledValue<Paving>& value) {
        return value.space();
    });
    paving_value_class.def("value", [](LabelledValue<Paving>& value) -> Paving& { return value.value(); }, pybind11::return_value_policy::reference_internal);

    // Generic, owning snapshots returned by continuous safety certificates.
    pybind11::class_<LabelledAugmentedPaving> augmented_value_class(
        module, "LabelledAugmentedPaving");
    augmented_value_class.def("state_space", [](const LabelledAugmentedPaving& paving) {
        return state_space(paving);
    });
    augmented_value_class.def("auxiliary_space", [](const LabelledAugmentedPaving& paving) {
        return auxiliary_space(paving);
    });
    augmented_value_class.def("state_auxiliary_space", [](const LabelledAugmentedPaving& paving) {
        return state_auxiliary_space(paving);
    });
    augmented_value_class.def("size", [](const LabelledAugmentedPaving& paving) {
        return paving.value().size();
    });
    augmented_value_class.def("is_empty", [](const LabelledAugmentedPaving& paving) {
        return paving.value().is_empty();
    });
    augmented_value_class.def("clear", [](LabelledAugmentedPaving& paving) {
        paving.value().clear();
    });
    augmented_value_class.def("state_paving", [](LabelledAugmentedPaving& paving) -> Paving& { return paving.value().state_paving(); }, pybind11::return_value_policy::reference_internal);

    module.def("make_labelled_grid", &make_labelled_grid,
               pybind11::arg("grid"), pybind11::arg("space"));
    module.def("make_labelled_paving", &make_labelled_paving,
               pybind11::arg("paving"), pybind11::arg("space"));
}

// Generic, owning location-indexed snapshots returned by hybrid analyses.
Void export_hybrid_augmented_paving_value(pybind11::module& module) {
    pybind11::class_<HybridAugmentedPaving> value_class(module, "HybridAugmentedPaving");
    value_class.def("size", &HybridAugmentedPaving::size);
    value_class.def("__len__", &HybridAugmentedPaving::size);
    value_class.def("has_value", &HybridAugmentedPaving::has_value);
    value_class.def("__getitem__", [](const HybridAugmentedPaving& value, const DiscreteLocation& location) -> const AugmentedPaving& { return value[location]; }, pybind11::return_value_policy::reference_internal);
}

Void export_augmented_paving(pybind11::module& module) {
    pybind11::class_<AugmentedPaving> storage_class(module, "AugmentedPaving");
}

template<class RA>
Void export_safety_certificate(pybind11::module& module, const char* name) {
    typedef typename RA::StorageType StorageType;
    typedef typename RA::StateSpaceType StateSpaceType;
    typedef SafetyCertificate<StateSpaceType> SafetyCertificateType;

    pybind11::class_<SafetyCertificateType> safety_certificate_class(module, name);
    safety_certificate_class.def(pybind11::init<ValidatedSierpinskian, StorageType, StorageType>());
    safety_certificate_class.def_readonly("is_safe", &SafetyCertificateType::is_safe);
    // Sierpinskian safety is three-valued: an indeterminate result is not
    // a proof.  Provide an explicit Python bool for certified safety.
    safety_certificate_class.def("proved_safe", [](const SafetyCertificateType& certificate) {
        return definitely(certificate.is_safe);
    });
    safety_certificate_class.def("chain_reach_size", [](const SafetyCertificateType& certificate) {
        if constexpr (std::is_same_v<StateSpaceType, EuclideanSpace>)
            return certificate.chain_reach_set.value().size();
        else
            return certificate.chain_reach_set.size();
    });
    safety_certificate_class.def_readonly("chain_reach_set", &SafetyCertificateType::chain_reach_set);
    safety_certificate_class.def_readonly("safe_set", &SafetyCertificateType::safe_set);
    if constexpr (std::is_same_v<StateSpaceType, HybridSpace>) {
        safety_certificate_class.def("chain_reach_value", &SafetyCertificateType::chain_reach_value);
        safety_certificate_class.def("safe_value", &SafetyCertificateType::safe_value);
    }
}

template<class RA, class... Params>
Void export_reachability_analyser(pybind11::module& module, const char* name) {
    typedef typename RA::ConfigurationType Configuration;
    typedef typename RA::StorageType StorageType;
    typedef typename RA::OvertSetInterfaceType OvertSetType;
    typedef typename RA::OpenSetInterfaceType OpenSetType;
    typedef typename RA::CompactSetInterfaceType CompactSetType;
    typedef typename RA::SafetyCertificateType SafetyCertificateType;
    typedef typename RA::TimeType TimeType;

    const auto& reference_internal = pybind11::return_value_policy::reference_internal;

    pybind11::class_<RA> reachability_analyser_class(module, name);
    reachability_analyser_class.def(pybind11::init<Params...>());
    reachability_analyser_class.def("configuration", (Configuration & (RA::*)()) & RA::configuration, reference_internal);
    reachability_analyser_class.def("evolver", &RA::evolver, reference_internal);
    reachability_analyser_class.def("lower_reach", (StorageType (RA::*)(const OvertSetType&, const TimeType&) const) & RA::lower_reach);
    reachability_analyser_class.def("upper_reach", (StorageType (RA::*)(const CompactSetType&, const TimeType&) const) & RA::upper_reach);
    reachability_analyser_class.def("outer_chain_reach", (StorageType (RA::*)(const CompactSetType&) const) & RA::outer_chain_reach);
    reachability_analyser_class.def("verify_safety", (SafetyCertificateType (RA::*)(const CompactSetType&, const OpenSetType&) const) & RA::verify_safety);

    if constexpr (std::is_same_v<typename RA::StateSpaceType, EuclideanSpace>) {
        reachability_analyser_class.def("lower_evolve_value",
                                        [](const RA& a, const OvertSetType& s, const TimeType& t) {
                                            return a.lower_evolve(s, t);
                                        });
        reachability_analyser_class.def("lower_reach_evolve_values",
                                        [](const RA& a, const OvertSetType& s, const TimeType& t) {
                                            return a.lower_reach_evolve(s, t);
                                        });
        reachability_analyser_class.def("lower_reach_value",
                                        [](const RA& a, const OvertSetType& s, const TimeType& t) {
                                            return a.lower_reach(s, t);
                                        });
        reachability_analyser_class.def("lower_reach_value",
                                        [](const RA& a, const OvertSetType& s) {
                                            return a.lower_reach(s);
                                        });
        reachability_analyser_class.def("upper_evolve_value",
                                        [](const RA& a, const CompactSetType& s, const TimeType& t) {
                                            return a.upper_evolve(s, t);
                                        });
        reachability_analyser_class.def("upper_reach_evolve_values",
                                        [](const RA& a, const CompactSetType& s, const TimeType& t) {
                                            return a.upper_reach_evolve(s, t);
                                        });
        reachability_analyser_class.def("upper_reach_value",
                                        [](const RA& a, const CompactSetType& s, const TimeType& t) {
                                            return a.upper_reach(s, t);
                                        });
        reachability_analyser_class.def("outer_chain_reach_value",
                                        [](const RA& a, const CompactSetType& s) {
                                            return a.outer_chain_reach(s);
                                        });
    }

    pybind11::class_<Configuration> reachability_analyser_configuration_class(module, "ReachabilityAnalyserConfiguration");
    reachability_analyser_configuration_class.def("set_transient_time", &Configuration::set_transient_time);
    reachability_analyser_configuration_class.def("set_maximum_grid_fineness", &Configuration::set_maximum_grid_fineness);
    reachability_analyser_configuration_class.def("set_lock_to_grid_time", &Configuration::set_lock_to_grid_time);
    reachability_analyser_configuration_class.def("set_maximum_grid_extent", &Configuration::set_maximum_grid_extent);
    reachability_analyser_configuration_class.def("set_bounding_domain", &Configuration::set_bounding_domain);
    reachability_analyser_configuration_class.def("__repr__", &__cstr__<Configuration>);
}

Void export_hybrid_reasoning(pybind11::module& module) {
    using Analyser = HybridReachabilityAnalyser;
    using Configuration = HybridReachabilityAnalyserConfiguration;

    const auto reference_internal = pybind11::return_value_policy::reference_internal;

    // The returned storage and certificate must be inspectable from Python.
    export_safety_certificate<Analyser>(module, "HybridSafetyCertificate");

    pybind11::class_<Analyser> analyser_class(module, "HybridReachabilityAnalyser");
    analyser_class.def(pybind11::init([](const HybridContinuousTimeEvolver<ValidatedTag>& evolver) {
        return std::make_unique<Analyser>(static_cast<const HybridContinuousTimeEvolverInterface<ValidatedTag>&>(evolver));
    }));
    analyser_class.def("configuration", [](Analyser& analyser) -> Configuration& { return analyser.configuration(); }, reference_internal);

    // Accept concrete hybrid sets rather than unregistered abstract interface
    // types.  Each call delegates directly to the inherited C++ algorithm.
    analyser_class.def("upper_evolve", [](const Analyser& a, const HybridBoundedConstraintSet& s, const HybridTime& t) {
        return a.upper_evolve(s, t);
    });
    analyser_class.def("upper_reach_evolve", [](const Analyser& a, const HybridBoundedConstraintSet& s, const HybridTime& t) {
        return a.upper_reach_evolve(s, t);
    });
    analyser_class.def("upper_reach", [](const Analyser& a, const HybridBoundedConstraintSet& s, const HybridTime& t) {
        return a.upper_reach(s, t);
    });
    analyser_class.def("lower_evolve", [](const Analyser& a, const HybridBoundedConstraintSet& s, const HybridTime& t) {
        return a.lower_evolve(s, t);
    });
    analyser_class.def("lower_reach_evolve", [](const Analyser& a, const HybridBoundedConstraintSet& s, const HybridTime& t) {
        return a.lower_reach_evolve(s, t);
    });
    analyser_class.def("lower_reach", [](const Analyser& a, const HybridBoundedConstraintSet& s, const HybridTime& t) {
        return a.lower_reach(s, t);
    });
    analyser_class.def("lower_reach", [](const Analyser& a, const HybridBoundedConstraintSet& s) {
        return a.lower_reach(s);
    });
    analyser_class.def("outer_chain_reach", [](const Analyser& a, const HybridBoundedConstraintSet& s) {
        return a.outer_chain_reach(s);
    });
    analyser_class.def("verify_safety", [](const Analyser& a, const HybridBoundedConstraintSet& initial,
                                           const HybridBoundedConstraintSet& safe) {
        return a.verify_safety(initial, safe);
    });

    // Generic owning snapshots; the legacy storage methods above are unchanged.
    analyser_class.def("lower_evolve_value", [](const Analyser& a, const HybridBoundedConstraintSet& s, const HybridTime& t) {
        return a.lower_evolve_value(s, t);
    });
    analyser_class.def("lower_reach_evolve_values", [](const Analyser& a, const HybridBoundedConstraintSet& s, const HybridTime& t) {
        return a.lower_reach_evolve_values(s, t);
    });
    analyser_class.def("lower_reach_value", [](const Analyser& a, const HybridBoundedConstraintSet& s, const HybridTime& t) {
        return a.lower_reach_value(s, t);
    });
    analyser_class.def("lower_reach_value", [](const Analyser& a, const HybridBoundedConstraintSet& s) {
        return a.lower_reach_value(s);
    });
    analyser_class.def("upper_evolve_value", [](const Analyser& a, const HybridBoundedConstraintSet& s, const HybridTime& t) {
        return a.upper_evolve_value(s, t);
    });
    analyser_class.def("upper_reach_evolve_values", [](const Analyser& a, const HybridBoundedConstraintSet& s, const HybridTime& t) {
        return a.upper_reach_evolve_values(s, t);
    });
    analyser_class.def("upper_reach_value", [](const Analyser& a, const HybridBoundedConstraintSet& s, const HybridTime& t) {
        return a.upper_reach_value(s, t);
    });
    analyser_class.def("outer_chain_reach_value", [](const Analyser& a, const HybridBoundedConstraintSet& s) {
        return a.outer_chain_reach_value(s);
    });

    pybind11::class_<Configuration> configuration_class(module, "HybridReachabilityAnalyserConfiguration");
    configuration_class.def("set_transient_time", &Configuration::set_transient_time);
    configuration_class.def("set_transient_steps", &Configuration::set_transient_steps);
    configuration_class.def("set_lock_to_grid_time", &Configuration::set_lock_to_grid_time);
    configuration_class.def("set_lock_to_grid_steps", &Configuration::set_lock_to_grid_steps);
    configuration_class.def("set_maximum_grid_fineness", &Configuration::set_maximum_grid_fineness);
    configuration_class.def("set_maximum_grid_extent", &Configuration::set_maximum_grid_extent);
    configuration_class.def("__repr__", &__cstr__<Configuration>);
}

namespace {
Rational stl_orbit_time(const pybind11::object& t) {
    if (pybind11::isinstance<pybind11::bool_>(t)) {
        throw pybind11::type_error("STL time must be an exact rational or integer");
    }
    if (pybind11::isinstance<pybind11::int_>(t)) {
        return Rational(Integer(pybind11::str(t).cast<std::string>()));
    }
    if (pybind11::isinstance<Integer>(t)) {
        return Rational(t.cast<Integer>());
    }
    return t.cast<Rational>();
}

RationalInterval stl_orbit_interval(const pybind11::object& time) {
    const auto sequence = time.cast<pybind11::sequence>();
    if (sequence.size() != 2u) {
        throw pybind11::value_error("STL start-time interval requires two endpoints");
    }
    return RationalInterval(stl_orbit_time(sequence[0]), stl_orbit_time(sequence[1]));
}

bool stl_orbit_has_interval(const pybind11::object& time) {
    return pybind11::isinstance<pybind11::tuple>(time) || pybind11::isinstance<pybind11::list>(time);
}

/** @brief Python discrete query indices are exact integers, not physical durations. */
Integer stl_orbit_step(const pybind11::object& value) {
    namespace py = pybind11;
    if (py::isinstance<py::bool_>(value))
        throw py::type_error("STL discrete horizon and time must be integers");
    if (py::isinstance<py::int_>(value))
        return Integer(py::str(value).cast<std::string>());
    if (py::isinstance<Integer>(value))
        return value.cast<Integer>();
    throw py::type_error("STL discrete horizon and time must be integers");
}

/** @brief Dispatch native orbit evidence to the corresponding existing monitor. */
template<class EnclosureType>
ValidatedKleenean quantify_stl_orbit(const STLFormula& formula, const Orbit<EnclosureType>& orbit,
                                     const Orbit<EnclosureType>* lower, const pybind11::object& horizon,
                                     const pybind11::object& time, const STLSignalFamilyMonitorOptions& options,
                                     const STLContinuousMonitorOptions& continuous, bool universal) {
    const auto domain = orbit.time_domain_type();
    if (lower && (orbit.semantics() != Semantics::UPPER || lower->semantics() != Semantics::LOWER ||
                  domain != lower->time_domain_type()))
        throw std::invalid_argument("STL paired orbits require UPPER and LOWER with the same time domain");

    if constexpr (std::is_same_v<EnclosureType, LabelledEnclosure>) {
        if (domain == TimeDomainType::DISCRETE) {
            const auto h = stl_orbit_step(horizon), t = stl_orbit_step(time);
            const auto run = orbit.history().template get<DiscreteEvolutionRun>();
            if (!run || run->semantics != orbit.semantics())
                return ValidatedKleenean(LogicalValue::INDETERMINATE);
            if (!lower)
                return universal ? all(formula, *run, h, t, options) : exists(formula, *run, h, t, options);
            const auto inner = lower->history().template get<DiscreteEvolutionRun>();
            if (!inner || inner->semantics != lower->semantics())
                return ValidatedKleenean(LogicalValue::INDETERMINATE);
            return universal ? all(formula, *run, *inner, h, t, options) : exists(formula, *run, *inner, h, t, options);
        }
        if (domain == TimeDomainType::CONTINUOUS) {
            using Run = ContinuousTimeEvolver<ValidatedTag>::EvolutionRun;
            const auto h = stl_orbit_time(horizon), t = stl_orbit_time(time);
            const auto run = orbit.history().template get<Run>();
            if (!run || run->semantics != orbit.semantics())
                return ValidatedKleenean(LogicalValue::INDETERMINATE);
            if (!lower)
                return universal ? all(formula, *run, h, t, options, continuous) : exists(formula, *run, h, t, options, continuous);
            const auto inner = lower->history().template get<Run>();
            if (!inner || inner->semantics != lower->semantics())
                return ValidatedKleenean(LogicalValue::INDETERMINATE);
            return universal ? all(formula, *run, *inner, h, t, options, continuous) : exists(formula, *run, *inner, h, t, options, continuous);
        }
    } else {
        static_assert(std::is_same_v<EnclosureType, HybridEnclosure>);
        if (domain == TimeDomainType::DISCRETE) {
            const auto h = stl_orbit_step(horizon), t = stl_orbit_step(time);
            if (!lower)
                return universal ? all(formula, orbit, h, t, options) : exists(formula, orbit, h, t, options);
            return universal ? all(formula, orbit, *lower, h, t, options) : exists(formula, orbit, *lower, h, t, options);
        }
        if (domain == TimeDomainType::CONTINUOUS) {
            const auto h = stl_orbit_time(horizon), t = stl_orbit_time(time);
            if (!lower)
                return universal ? all(formula, orbit, h, t, options, continuous) : exists(formula, orbit, h, t, options, continuous);
            return universal ? all(formula, orbit, *lower, h, t, options, continuous) : exists(formula, orbit, *lower, h, t, options, continuous);
        }
    }
    return ValidatedKleenean(LogicalValue::INDETERMINATE);
}

template<class EnclosureType>
void export_stl_quantifiers(pybind11::module& module) {
    namespace py = pybind11;
    using OrbitType = Orbit<EnclosureType>;
    for (const auto* name: {"all", "A", "exists", "E"}) {
        const bool universal = std::string(name) == "all" || std::string(name) == "A";
        module.def(name, [universal](const STLFormula& formula, const OrbitType& orbit,
                                      const py::object& horizon, const py::object& time,
                                      const STLSignalFamilyMonitorOptions& options, const STLContinuousMonitorOptions& continuous) {
            return quantify_stl_orbit<EnclosureType>(formula, orbit, nullptr, horizon, time, options, continuous, universal);
        }, py::arg("formula"), py::arg("orbit"), py::arg("horizon"), py::arg("time"),
           py::arg("options") = STLSignalFamilyMonitorOptions(), py::arg("continuous") = STLContinuousMonitorOptions());
        module.def(name, [universal](const STLFormula& formula, const OrbitType& upper, const OrbitType& lower,
                                      const py::object& horizon, const py::object& time,
                                      const STLSignalFamilyMonitorOptions& options, const STLContinuousMonitorOptions& continuous) {
            return quantify_stl_orbit(formula, upper, &lower, horizon, time, options, continuous, universal);
        }, py::arg("formula"), py::arg("upper"), py::arg("lower"), py::arg("horizon"), py::arg("time"),
           py::arg("options") = STLSignalFamilyMonitorOptions(), py::arg("continuous") = STLContinuousMonitorOptions());
    }
}

void export_discrete_stl_witness(pybind11::module& module) {
    namespace py = pybind11;
    py::class_<STLDiscreteWitnessSearchOptions>(module, "STLDiscreteWitnessSearchOptions")
        .def(py::init([](SizeType depth, SizeType boxes) { return STLDiscreteWitnessSearchOptions{depth, boxes}; }),
             py::arg("maximum_depth") = 8u, py::arg("maximum_boxes") = 256u)
        .def_readwrite("maximum_depth", &STLDiscreteWitnessSearchOptions::maximum_depth)
        .def_readwrite("maximum_boxes", &STLDiscreteWitnessSearchOptions::maximum_boxes);
    py::class_<STLDiscreteWitness>(module, "STLDiscreteWitness")
        .def_property_readonly("seed", [](const STLDiscreteWitness& witness) {
            return py::make_tuple(witness.candidate.seed.trajectory, witness.candidate.seed.entry);
        })
        .def_property_readonly("terminal", [](const STLDiscreteWitness& witness) {
            return py::make_tuple(witness.candidate.terminal.trajectory, witness.candidate.terminal.entry);
        })
        .def_property_readonly("terminal_parameters", [](const STLDiscreteWitness& witness) {
            return witness.terminal_parameters;
        });
    module.def("find_discrete_stl_witness", [](const STLFormula& formula, const Orbit<LabelledEnclosure>& orbit,
                                                const py::object& horizon, const py::object& time,
                                                const STLDiscreteWitnessSearchOptions& options) -> py::object {
        const auto h = stl_orbit_step(horizon), t = stl_orbit_step(time);
        const auto run = orbit.history().get<DiscreteEvolutionRun>();
        if (orbit.time_domain_type() != TimeDomainType::DISCRETE || orbit.semantics() != Semantics::LOWER ||
            !run || run->semantics != orbit.semantics())
            return py::none();
        const auto witness = find_discrete_stl_witness(formula, *run, h, t, options);
        if (!witness)
            return py::none();
        return py::cast(*witness);
    }, py::arg("formula"), py::arg("orbit"), py::arg("horizon"), py::arg("time"),
       py::arg("options") = STLDiscreteWitnessSearchOptions());
}

void export_stl_orbit(pybind11::module& module) {
    namespace py = pybind11;
    py::class_<STLContinuousOrbitSignal, ContinuousTimeSignalInterface<ValidatedTag>, std::shared_ptr<STLContinuousOrbitSignal>>(module, "STLContinuousOrbitSignal")
        .def(py::init<const Orbit<LabelledEnclosure>&>(), py::arg("orbit"))
        .def(py::init<const Orbit<LabelledEnclosure>&, const RealSpace&>(), py::arg("orbit"), py::arg("observed"));
    module.def("make_continuous_stl_signal", [](const Orbit<LabelledEnclosure>& orbit) {
        return make_continuous_stl_signal(orbit);
    }, py::arg("orbit"));
    module.def("satisfies", [](const STLFormula& formula, const Orbit<LabelledEnclosure>& orbit, const py::object& time, const STLContinuousMonitorOptions& options) {
        if (stl_orbit_has_interval(time)) {
            return satisfies(formula, orbit, stl_orbit_interval(time), options);
        }
        return satisfies(formula, orbit, stl_orbit_time(time), options);
    }, py::arg("formula"), py::arg("orbit"), py::arg("time"), py::arg("options") = STLContinuousMonitorOptions());
    module.def("robustness", [](const STLFormula& formula, const Orbit<LabelledEnclosure>& orbit, const py::object& time, const STLContinuousMonitorOptions& options) {
        if (stl_orbit_has_interval(time)) {
            return robustness(formula, orbit, stl_orbit_interval(time), options);
        }
        return robustness(formula, orbit, stl_orbit_time(time), options);
    }, py::arg("formula"), py::arg("orbit"), py::arg("time"), py::arg("options") = STLContinuousMonitorOptions());
    module.def("robustness", [](const STLFormula& formula, const Orbit<LabelledEnclosure>& orbit, const py::object& time, const STLStandardSemantics& semantics, const STLContinuousMonitorOptions& options) {
        if (stl_orbit_has_interval(time)) {
            return robustness(formula, orbit, stl_orbit_interval(time), semantics, options);
        }
        return robustness(formula, orbit, stl_orbit_time(time), semantics, options);
    }, py::arg("formula"), py::arg("orbit"), py::arg("time"), py::arg("semantics"), py::arg("options") = STLContinuousMonitorOptions());
    module.def("robustness", [](const STLFormula& formula, const Orbit<LabelledEnclosure>& orbit, const py::object& time, const STLSmoothSemantics& semantics, const STLContinuousMonitorOptions& options) {
        if (stl_orbit_has_interval(time)) {
            return robustness(formula, orbit, stl_orbit_interval(time), semantics, options);
        }
        return robustness(formula, orbit, stl_orbit_time(time), semantics, options);
    }, py::arg("formula"), py::arg("orbit"), py::arg("time"), py::arg("semantics"), py::arg("options") = STLContinuousMonitorOptions());
    py::class_<STLDiscreteOrbitSignal, DiscreteTimeSignalInterface<ValidatedTag>, std::shared_ptr<STLDiscreteOrbitSignal>>(module, "STLDiscreteOrbitSignal");
    module.def("make_discrete_stl_signal", &make_discrete_stl_signal, py::arg("orbit"));
    module.def("make_sampled_stl_signal", [](STLApproximateOrbit& orbit, SizeType trajectory) {
        return make_sampled_stl_signal(orbit, trajectory);
    }, py::arg("orbit"), py::arg("trajectory"));
    module.def("make_continuous_stl_signal", [](STLApproximateOrbit& orbit, SizeType trajectory) {
        return make_continuous_stl_signal(orbit, trajectory);
    }, py::arg("orbit"), py::arg("trajectory"));
    module.def("make_continuous_stl_signal", [](const ApproximateSTLSampledSignal& signal) {
        return make_continuous_stl_signal(signal);
    }, py::arg("signal"));
    module.def("satisfies", [](const STLFormula& formula, STLApproximateOrbit& orbit, const py::object& time, SizeType trajectory, const STLContinuousMonitorOptions& options) {
        return satisfies(formula, orbit, stl_orbit_time(time), trajectory, options);
    }, py::arg("formula"), py::arg("orbit"), py::arg("time"), py::arg("trajectory"), py::arg("options") = STLContinuousMonitorOptions());
    module.def("robustness", [](const STLFormula& formula, STLApproximateOrbit& orbit, const py::object& time, SizeType trajectory, const STLContinuousMonitorOptions& options) {
        return robustness(formula, orbit, stl_orbit_time(time), trajectory, options);
    }, py::arg("formula"), py::arg("orbit"), py::arg("time"), py::arg("trajectory"), py::arg("options") = STLContinuousMonitorOptions());
    module.def("robustness", [](const STLFormula& formula, STLApproximateOrbit& orbit, const py::object& time, SizeType trajectory, const STLStandardSemantics& semantics, const STLContinuousMonitorOptions& options) {
        return robustness(formula, orbit, stl_orbit_time(time), trajectory, semantics, options);
    }, py::arg("formula"), py::arg("orbit"), py::arg("time"), py::arg("trajectory"), py::arg("semantics"), py::arg("options") = STLContinuousMonitorOptions());
    module.def("robustness", [](const STLFormula& formula, STLApproximateOrbit& orbit, const py::object& time, SizeType trajectory, const STLSmoothSemantics& semantics, const STLContinuousMonitorOptions& options) {
        return robustness(formula, orbit, stl_orbit_time(time), trajectory, semantics, options);
    }, py::arg("formula"), py::arg("orbit"), py::arg("time"), py::arg("trajectory"), py::arg("semantics"), py::arg("options") = STLContinuousMonitorOptions());
}
} // namespace

void reasoning_submodule(pybind11::module& module) {
    export_stl_orbit(module);
    export_stl_quantifiers<LabelledEnclosure>(module);
    export_stl_quantifiers<HybridEnclosure>(module);
    export_discrete_stl_witness(module);
    export_labelled_paving_values(module);
    export_hybrid_augmented_paving_value(module);
    export_augmented_paving(module);
    export_hybrid_reasoning(module);
    export_safety_certificate<ContinuousReachabilityAnalyser>(module, "SafetyCertificate");
    export_reachability_analyser<ContinuousReachabilityAnalyser, ContinuousTimeEvolver<ValidatedTag>>(module, "ContinuousReachabilityAnalyser");
}
