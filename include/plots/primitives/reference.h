/** @file
 * Define reusable axis-aligned lines and planes with optional legend entries.
 */
#pragma once

#include "../config/style.h"
#include "../detail/throw_if.h"

#include <cmath>
#include <cstddef>
#include <string>
#include <utility>

namespace plots
{
namespace detail
{
struct guide
{
    std::size_t axis;
    double value;
    std::string label;
    plots::style appearance;
    bool in_legend{};
};
} // namespace detail

/** A constant data coordinate spanning the visible perpendicular axis. */
template <std::size_t axis>
    requires(axis < 2)
class reference
{
  public:
    /// Construct a constant-coordinate guide in data units.
    explicit reference(double value, std::string label = {}, style appearance = {})
        : line_{axis, value, std::move(label), appearance}
    {
        detail::throw_if(!std::isfinite(value) || line_.label.contains('\0'),
                         "Expected a finite reference and a valid label");
    }
    /// Construct a constant-coordinate guide in data units.
    reference(double value, style appearance) : reference(value, {}, appearance)
    {
    }

    /// Include this named reference in the legend when enabled.
    reference &legend(bool enabled = true)
    {
        detail::throw_if(enabled && line_.label.empty(), "Name a reference before adding it to the legend");
        line_.in_legend = enabled;
        return *this;
    }

    /// Transfer the reference and its styling into the figure.
    [[nodiscard]] detail::guide data() &&
    {
        return std::move(line_);
    }

  private:
    detail::guide line_;
};
using hline = reference<1>;
using vline = reference<0>;
} // namespace plots
