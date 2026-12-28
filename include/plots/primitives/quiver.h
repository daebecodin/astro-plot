/** @file
 * Store the arrows of a vector field, for one moment or for every time step of an animation.
 */
#pragma once

#include "../data/curve.h"
#include "../data/mapping.h"
#include "../detail/throw_if.h"
#include "../detail/validation.h"

#include <array>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <memory>
#include <optional>
#include <ranges>
#include <utility>
#include <vector>

namespace plots
{
/** What the length of an arrow shows. */
enum class arrow_length
{
    equal,       /**< Only the direction. Use color_by() for the strength. */
    proportional /**< The strength. The strongest arrow of all time steps is the longest. */
};

namespace detail
{
/**
 * A container of points or vectors, such as std::vector<vec3>.
 *
 * Every element has members x and y, and z in 3D. A flat plot also accepts elements with a z and
 * draws their projection onto the plane.
 */
template <class Range, int dimensions>
concept coordinate_range =
    std::ranges::input_range<const Range> && requires(std::ranges::range_reference_t<const Range> point) {
        { point.x } -> std::convertible_to<double>;
        { point.y } -> std::convertible_to<double>;
        requires dimensions == 2 || requires {
            { point.z } -> std::convertible_to<double>;
        };
    };

/** Copy a container of points into one array per axis, the layout that both backends draw from. */
template <int dimensions, coordinate_range<dimensions> Range> std::array<series, 3> split_axes(const Range &points)
{
    std::vector<double> x, y, z;
    if constexpr (std::ranges::sized_range<const Range>)
    {
        const auto count = std::ranges::size(points);
        x.reserve(count);
        y.reserve(count);
        z.reserve(dimensions == 3 ? count : 0);
    }
    for (const auto &point : points)
    {
        x.push_back(point.x);
        y.push_back(point.y);
        if constexpr (dimensions == 3)
        {
            z.push_back(point.z);
        }
    }
    return {series("", std::move(x)), series("", std::move(y)), series("", std::move(z))};
}

/** How the arrows of a vector field are drawn. */
struct arrow_options
{
    arrow_length length;
    std::optional<double> longest;
};

/** Both ends of an arrow, in axis units. */
struct arrow_ends
{
    std::array<double, 3> tail, tip;
};

/**
 * The arrows of every time step, one step after the other:
 *
 *   u = [ step 0: every arrow | step 1: every arrow | ... ]
 *
 * The positions use the same order. If the arrows do not move, they are stored only once.
 * An entry is an index into u, v and w. The arrows of one step are the entries from first(step) on.
 */
class arrow_field
{
  public:
    /// Check the array sizes and settle the arrow length once for all time steps.
    arrow_field(std::shared_ptr<const curve> positions, std::array<series, 3> vectors, std::size_t steps,
                const arrow_options &options)
        : positions_(std::move(positions)), vectors_(std::move(vectors)), steps_(steps)
    {
        check_sizes();
        for (const auto &[bounds, values] : std::views::zip(extent_, positions_->coordinates()))
        {
            bounds = finite_bounds(values);
        }
        const double longest = options.longest.value_or(widest() * default_share);
        throw_if(!positive(longest), "Set .longest to a positive length for this field");
        for (auto &[lower, upper] : extent_)
        {
            lower -= longest;
            upper += longest;
        }
        equal_ = options.length == arrow_length::equal;
        scale_ = equal_ ? longest : longest / strongest();
    }

    /// Return the number of arrows in one time step.
    [[nodiscard]] std::size_t count() const noexcept
    {
        return count_;
    }
    /// Return the number of time steps. A field with one step stands still while lines play.
    [[nodiscard]] std::size_t steps() const noexcept
    {
        return steps_;
    }
    /// Return the number of vectors in all time steps.
    [[nodiscard]] std::size_t size() const noexcept
    {
        return vectors_.front().size();
    }
    /// Borrow the vector components in XYZ order. A flat field leaves the last one empty.
    [[nodiscard]] const std::array<series, 3> &vectors() const noexcept
    {
        return vectors_;
    }
    /// Return the space that the arrows need on each axis at any time, so that the view does not shake.
    [[nodiscard]] const std::array<limits, 3> &extent() const noexcept
    {
        return extent_;
    }

    /// Check whether all arrows are equally long.
    [[nodiscard]] bool equal() const noexcept
    {
        return equal_;
    }
    /// Return the length of equal arrows, or the axis units per unit of strength for proportional ones.
    [[nodiscard]] double scale() const noexcept
    {
        return scale_;
    }

    /// Find the first entry of a time step.
    [[nodiscard]] std::size_t first(std::size_t step) const noexcept
    {
        return steps_ == 1 ? 0 : step * count_;
    }
    /// Find the position that belongs to an entry.
    [[nodiscard]] std::size_t origin(std::size_t entry) const noexcept
    {
        return entry % positions_->x.size();
    }

    /// Check whether an entry has a position and a direction. A zero or missing vector draws nothing.
    [[nodiscard]] bool drawn(std::size_t entry) const
    {
        return at(entry).has_value();
    }

    /// Place an arrow, or return nothing if it has no position or direction.
    [[nodiscard]] std::optional<arrow_ends> at(std::size_t entry) const
    {
        const double length = strength(entry);
        const auto tail = pick(positions_->coordinates(), origin(entry));
        const auto [x, y, z] = tail;
        if (!positive(length) || !std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z))
        {
            return std::nullopt;
        }
        const double scale = equal_ ? scale_ / length : scale_;
        const auto [u, v, w] = components(entry);
        return arrow_ends{tail, {x + scale * u, y + scale * v, z + scale * w}};
    }

  private:
    /** Length of the longest arrow as a share of the widest axis, if the caller does not set it. */
    static constexpr double default_share = 1. / 20;

    /// Read one sample per axis. A flat field has no third axis.
    static std::array<double, 3> pick(const std::array<samples, 3> &axes, std::size_t i)
    {
        const auto &[x, y, z] = axes;
        return {x[i], y[i], z.empty() ? 0 : z[i]};
    }

    [[nodiscard]] std::array<double, 3> components(std::size_t entry) const
    {
        const auto &[u, v, w] = vectors_;
        return pick({u.values(), v.values(), w.values()}, entry);
    }

    [[nodiscard]] double strength(std::size_t entry) const
    {
        const auto [u, v, w] = components(entry);
        return std::hypot(u, v, w);
    }

    /// Require whole time steps, with a position for every arrow or for every arrow and step.
    void check_sizes()
    {
        const auto &[label, x, y, z] = *positions_;
        const auto &[u, v, w] = vectors_;
        const bool matching = x.size() == y.size() && u.size() == v.size() && (z.empty() || z.size() == x.size()) &&
                              w.size() == (z.empty() ? 0 : u.size());
        throw_if(!matching || x.empty() || u.empty(), "Expected matching, nonempty positions and vectors");
        throw_if(u.size() % steps_ != 0, "Expected one vector per arrow and time step");
        count_ = u.size() / steps_;
        throw_if(x.size() != count_ && x.size() != u.size(),
                 "Expected one position per arrow, or one per arrow and time step");
        throw_if(!std::in_range<int>(count_), "Too many arrows in one time step");
    }

    /// Find the range of the usable positions on one axis. A flat field gets an empty range at zero.
    static limits finite_bounds(samples values)
    {
        if (values.empty())
        {
            return {0, 0};
        }
        limits bounds = empty_range;
        for (const double value : values)
        {
            if (std::isfinite(value))
            {
                extend(bounds, value);
            }
        }
        const auto [lower, upper] = bounds;
        throw_if(lower > upper, "Arrows need finite positions");
        return bounds;
    }

    [[nodiscard]] double widest() const
    {
        return std::ranges::max(extent_ | std::views::transform([](limits axis) { return axis.upper - axis.lower; }));
    }

    /// Find the largest finite vector of all time steps, or 1 if every vector is zero or missing.
    [[nodiscard]] double strongest() const
    {
        double largest = 0;
        for (const auto entry : std::views::iota(0uz, size()))
        {
            const double value = strength(entry);
            largest = std::isfinite(value) ? std::max(largest, value) : largest;
        }
        return largest > 0 ? largest : 1;
    }

    std::shared_ptr<const curve> positions_;
    std::array<series, 3> vectors_;
    std::size_t steps_, count_{};
    std::array<limits, 3> extent_{};
    bool equal_{};
    double scale_{}; /**< Axis units per arrow, or per unit of strength for proportional arrows. */
};
} // namespace detail

/** A container of points or vectors, such as std::vector<vec3>, stored as one series per axis. */
template <int dimensions> struct point_list
{
    std::array<series, 3> axes{};

    point_list() = default;
    template <detail::coordinate_range<dimensions> Points>
    point_list(const Points &points) : axes(detail::split_axes<dimensions>(points))
    {
    }
};

/**
 * A vector field for quiver(). x and y are the starting points of the arrows, u and v their directions.
 *
 *   fig.quiver({.label = "Gravity", .x = x, .y = y, .u = ax, .v = ay});                 stands still
 *   fig.quiver({.label = "Gravity", .time = time, .x = x, .y = y, .u = ax, .v = ay});   changes with time
 *
 * With a time, u and v hold every arrow of the first time step, then every arrow of the second one, and
 * so on. The positions are given once if the arrows do not move, and otherwise in the same order.
 */
template <int dimensions>
    requires(dimensions == 2 || dimensions == 3)
struct vector_field;

template <> struct vector_field<2>
{
    std::string label{};
    column time{}, x{}, y{}, u{}, v{};
    arrow_length length{arrow_length::equal};
    std::optional<double> longest{}; /**< In axis units. The default depends on the width of the field. */
};

template <> struct vector_field<3>
{
    std::string label{};
    column time{}, x{}, y{}, z{}, u{}, v{}, w{};
    arrow_length length{arrow_length::equal};
    std::optional<double> longest{}; /**< In axis units. The default depends on the width of the field. */
};

/** The same field from containers of points and vectors, such as std::vector<vec2>. */
template <int dimensions>
    requires(dimensions == 2 || dimensions == 3)
struct vector_points
{
    std::string label{};
    column time{};
    point_list<dimensions> positions{}, vectors{};
    arrow_length length{arrow_length::equal};
    std::optional<double> longest{}; /**< In axis units. The default depends on the width of the field. */
};
} // namespace plots
