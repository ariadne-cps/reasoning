/***************************************************************************
 *            reasoning/hybrid_auxiliary_mapping.hpp
 *
 *  Copyright  2011-20  Pieter Collins
 *
 ****************************************************************************/

/*
 *  This file is part of Ariadne Hybrid.
 *
 *  Ariadne Hybrid is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  Ariadne Hybrid is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with Ariadne Hybrid.  If not, see <https://www.gnu.org/licenses/>.
 */

/** @file reasoning/hybrid_auxiliary_mapping.hpp
 *  @brief Location-dependent auxiliary variable mappings.
 */
#ifndef ARIADNE_REASONING_HYBRID_AUXILIARY_MAPPING_HPP
#define ARIADNE_REASONING_HYBRID_AUXILIARY_MAPPING_HPP
#include <functional>
#include <utility>

#include "hybrid/discrete_location.hpp"
#include "hybrid/hybrid_space.hpp"
#include "labelled/labelled_mapping.hpp"

namespace Ariadne {

//! Location-indexed auxiliary functions, evaluated lazily and independent of an automaton.
class HybridAuxiliaryMapping {
    // Destroy the hybrid space before the provider, which may own its backing system.
    /** @brief Construct or destroy an instance. */
    std::function<LabelledMapping(const DiscreteLocation &)> _mapping;
    HybridSpace _state_auxiliary_space;

  public:
    HybridAuxiliaryMapping(const HybridSpace &space,
                           std::function<LabelledMapping(const DiscreteLocation &)> mapping)
        : _mapping(std::move(mapping)), _state_auxiliary_space(space) {}
    LabelledMapping operator()(const DiscreteLocation &q) const { return _mapping(q); }
    HybridSpace state_auxiliary_space() const { return _state_auxiliary_space; }
};

} // namespace Ariadne
#endif // ARIADNE_REASONING_HYBRID_AUXILIARY_MAPPING_HPP
