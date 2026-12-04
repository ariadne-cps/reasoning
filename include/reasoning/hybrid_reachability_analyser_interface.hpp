/***************************************************************************
 *            reasoning/hybrid_reachability_analyser_interface.hpp
 *
 *  Copyright  2011-20  Luca Geretti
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
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with Ariadne Reasoning.  If not, see <https://www.gnu.org/licenses/>.
 */

/** @file reasoning/hybrid_reachability_analyser_interface.hpp
 *  @brief Interface for hybrid reachability analysis.
 */

#ifndef ARIADNE_HYBRID_REACHABILITY_ANALYSER_INTERFACE_HPP
#define ARIADNE_HYBRID_REACHABILITY_ANALYSER_INTERFACE_HPP

#include "evolution/evolver_interface.hpp"
#include "hybrid/hybrid_set_interface.hpp"
#include "logging/logging.hpp"
#include "reasoning/reachability_analyser_interface.hpp"
#include "system/continuous_time_hybrid_automaton_interface.hpp"

namespace Ariadne {

class ContinuousTimeHybridAutomatonInterface;
class AugmentedPaving;
template<class T>
class Hybrid;

//! \ingroup AnalysisModule
//! \ingroup HybridDynamicsSubModule
//! \brief A class for performing reachability analysis on a hybrid system.
class HybridReachabilityAnalyserInterface
    : public virtual ReachabilityAnalyserInterface<ContinuousTimeHybridAutomatonInterface> {
  public:
    typedef ContinuousTimeHybridAutomatonInterface SystemType;
    typedef SystemType::StateSpaceType StateSpaceType;
    typedef SystemType::TimeType TimeType;
    typedef EffectiveHybridOvertSetInterface OvertSetInterfaceType;
    typedef EffectiveHybridCompactSetInterface CompactSetInterfaceType;
    typedef EffectiveHybridLocatedSetInterface LocatedSetInterfaceType;
    typedef EffectiveHybridRegularSetInterface RegularSetInterfaceType;
    typedef Hybrid<AugmentedPaving> SetApproximationType;

  public:
    //!@{
    //! \name Constructors and destructors
    /*! \brief Virtual destructor */
    virtual ~HybridReachabilityAnalyserInterface() = default;

    /*! \brief Make a dynamically-allocated copy. */
    virtual HybridReachabilityAnalyserInterface* clone() const = 0;
    //!@}
};

//! \relates HybridReachabilityAnalyserInterface
//! \brief Factory for hybrid reachability analyser interface classes.
class HybridReachabilityAnalyserFactoryInterface
    : public ReachabilityAnalyserFactoryInterface<ContinuousTimeHybridAutomatonInterface> {
  public:
    //! \brief Create a copy of the factory.
    virtual HybridReachabilityAnalyserFactoryInterface* clone() const = 0;
    //! \brief Create a hybrid reachability analyser interface object around a \a system.
    virtual HybridReachabilityAnalyserInterface* create(const ContinuousTimeHybridAutomatonInterface& system) const = 0;
};

} // namespace Ariadne

#endif // ARIADNE_HYBRID_REACHABILITY_ANALYSER_INTERFACE_HPP
