/** @file
 * Deduce the dimension of a reusable line from its coordinate series.
 */
#pragma once

#include "../data/dataset.h"

namespace plots
{
/** A reusable line dataset. Coordinate arity determines the dimension. */
template <int dimensions> class line final : public detail::dataset<detail::primitive::line, dimensions>
{
  public:
    using detail::dataset<detail::primitive::line, dimensions>::dataset;
};

/// Deduce two dimensions from the coordinate arguments.
line(std::string, samples, samples, style = {}) -> line<2>;
/// Deduce three dimensions from the coordinate arguments.
line(std::string, samples, samples, samples, style = {}) -> line<3>;
/// Deduce two dimensions from the coordinate arguments.
line(series, series, style = {}) -> line<2>;
/// Deduce three dimensions from the coordinate arguments.
line(series, series, series, style = {}) -> line<3>;
} // namespace plots
