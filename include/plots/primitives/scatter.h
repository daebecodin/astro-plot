/** @file
 * Deduce the dimension of an independent scatter dataset from its coordinates.
 */
#pragma once

#include "../data/dataset.h"

namespace plots
{
/** A reusable scatter dataset. Coordinate arity determines the dimension. */
template <int dimensions> class scatter final : public detail::dataset<detail::primitive::scatter, dimensions>
{
  public:
    using detail::dataset<detail::primitive::scatter, dimensions>::dataset;
};

/// Deduce two dimensions from the coordinate arguments.
scatter(std::string, samples, samples, style = {}) -> scatter<2>;
/// Deduce three dimensions from the coordinate arguments.
scatter(std::string, samples, samples, samples, style = {}) -> scatter<3>;
/// Deduce two dimensions from the coordinate arguments.
scatter(series, series, style = {}) -> scatter<2>;
/// Deduce three dimensions from the coordinate arguments.
scatter(series, series, series, style = {}) -> scatter<3>;
} // namespace plots
