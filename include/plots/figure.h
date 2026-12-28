/** @file
 * Compose 2D and 3D scientific figures and arrange them into linked matrices.
 */
#pragma once

#include "config/axis.h"
#include "config/defaults.h"
#include "config/legend.h"
#include "config/display.h"
#include "data/group.h"
#include "detail/cleanup.h"
#include "detail/range_views.h"
#include "detail/throw_if.h"
#include "primitives/annotation.h"
#include "primitives/line.h"
#include "primitives/quiver.h"
#include "primitives/reference.h"
#include "primitives/scatter.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <expected>
#include <functional>
#include <initializer_list>
#include <limits>
#include <memory>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace plots
{
/** Initial 3D orientation, in degrees. */
struct view
{
    double elevation{22.5};
    double azimuth{-45};

    constexpr bool operator==(const view &) const = default;
};

namespace detail
{
/**
 * The member function show() of figures and matrices.
 *
 * Plot is the class that inherits it. Self is the object they were called on, together with
 * its constness and whether it is a temporary, so each function covers every kind of call:
 *
 *   fig.show()                 named or const object, copied so the caller keeps it
 *   std::move(fig).show()      moved, the samples and settings are handed over
 *   figure::xy().show()        temporary, moved
 *   figure::xy().line(...)     a builder, shown as the figure it builds. Its setters return a
 *             .show()          reference, so this counts as a named object and is copied
 */
template <class Plot> struct displayable
{
    /// Open an ImPlot window, as plots::show() does. Include plots/implot.h to call it.
    template <class Self> void show(this Self &&self, const window &settings = {});
    /// Open the figure with the backend in the options. Include plots/backend.h to call it.
    template <class Self> void show(this Self &&self, const display &options);

  private:
    /**
     * Convert the caller to Plot and keep its constness and value category.
     *
     * A figure::builder derives from figure, so Self can be the builder. Only its figure part
     * is displayed. The cast is a plain upcast and never copies.
     */
    template <class Self> [[nodiscard]] static constexpr decltype(auto) as_plot(Self &&self) noexcept
    {
        using target = std::conditional_t<std::is_const_v<std::remove_reference_t<Self>>, const Plot, Plot>;
        return std::forward_like<Self>(static_cast<target &>(self));
    }
};

class controls;
}
class figure;
class matrix;

struct focus_target
{
    std::size_t index;
    double radius;
};

/** Where a small figure goes inside the plot of another one. `share` is its part of the width and the height. */
struct inset_options
{
    plots::position position{plots::position::top_right};
    double share{.35};
};

struct inset_target
{
    std::shared_ptr<const figure> content;
    inset_options options;
};

/** A completed figure owns its series. Matrices can store either dimension by value. */
class figure : public detail::displayable<figure>
{
  public:
    template <int dimensions>
        requires(dimensions == 2 || dimensions == 3)
    class builder;

    /// Start a planar figure with independent X and Y coordinates.
    [[nodiscard]] static builder<2> xy();
    /// Start a spatial figure with the requested initial view angles in degrees.
    [[nodiscard]] static builder<3> xyz(view initial = {});

    /// Borrow the resolved X axis settings.
    [[nodiscard]] const axis &xaxis() const
    {
        const auto &[x, y, z] = axes_;
        return x.settings();
    }
    /// Borrow the resolved Y axis settings.
    [[nodiscard]] const axis &yaxis() const
    {
        const auto &[x, y, z] = axes_;
        return y.settings();
    }
    /// Borrow the resolved Z axis settings.
    [[nodiscard]] const axis &zaxis() const
    {
        const auto &[x, y, z] = axes_;
        return z.settings();
    }
    /// Check whether spatial units occupy equal distances on screen.
    [[nodiscard]] bool equal_scale() const
    {
        return equal_;
    }
    /// Check whether automatic fitting is active, including during animation.
    [[nodiscard]] bool auto_fit() const
    {
        return fit_ || !times_.empty();
    }
    /// Return the orientation used on first display and camera reset.
    [[nodiscard]] view initial_view() const noexcept
    {
        return initial_;
    }
    /// Check whether this figure has a Z coordinate.
    [[nodiscard]] bool spatial() const
    {
        return spatial_;
    }
    /// Borrow the resolved title after automatic labeling or explicit overrides.
    [[nodiscard]] const auto &title() const
    {
        return title_;
    }
    /// Borrow the coordinate buffers in drawing order, including scatter datasets.
    [[nodiscard]] const auto &lines() const
    {
        return lines_;
    }
    /// Borrow the labels anchored to this figure.
    [[nodiscard]] const auto &annotations() const & noexcept
    {
        return notes_;
    }
    /// Prevent a borrowed view from outliving its temporary owner.
    const auto &annotations() const && = delete;
    /// Inspect per-item rendering options in dataset order.
    [[nodiscard]] const auto &styles() const
    {
        return styles_;
    }
    /// Borrow the axis constraints and tick formatting for one coordinate.
    [[nodiscard]] const auto &options(std::size_t i) const
    {
        return options_.at(i);
    }
    /// Borrow the reference lines or planes in insertion order.
    [[nodiscard]] const auto &guides() const noexcept
    {
        return guides_;
    }
    /// Return the relative spatial box dimensions in XYZ order.
    [[nodiscard]] auto box_scale() const noexcept
    {
        return box_;
    }
    /// Borrow the layout and appearance of the legend.
    [[nodiscard]] const auto &legend_options() const noexcept
    {
        return legend_;
    }
    /// Check whether the plot has a grid.
    [[nodiscard]] bool grid_visible() const noexcept
    {
        return grid_;
    }
    /// Check whether the plot has its own legend. A shared one belongs to the matrix.
    [[nodiscard]] bool legend_visible() const noexcept
    {
        return show_legend_;
    }
    /// Check whether the axes have marks and numbers.
    [[nodiscard]] bool ticks_visible() const noexcept
    {
        return ticks_;
    }
    /// Check whether markers and arrows are cut off at the edge of the plot.
    [[nodiscard]] bool clipped() const noexcept
    {
        return clip_;
    }
    /// Check whether increasing scalar values traverse the palette backwards.
    [[nodiscard]] bool reversed() const noexcept
    {
        return reverse_;
    }
    /// Check whether positive scalar values are mapped logarithmically.
    [[nodiscard]] bool log_colors() const noexcept
    {
        return log_colors_;
    }
    /// Return the palette currently selected for scalar data.
    [[nodiscard]] palette colormap() const
    {
        return palette_;
    }
    /// Return the tick formatting used by the shared color scale.
    [[nodiscard]] auto color_format() const noexcept
    {
        return color_format_;
    }
    /// Check whether the figure requests a visible scalar scale.
    [[nodiscard]] bool has_colorbar() const
    {
        return bar_;
    }

    /** One scale over all mapped samples, independent of the playhead. */
    [[nodiscard]] axis color_axis() const
    {
        detail::axis_state state{"Value"};
        std::optional<limits> extent;
        for (const auto &item : styles_)
        {
            if (!item.mapped)
            {
                continue;
            }
            const auto &[field, bounds] = *item.mapped;
            state.inherit(field);
            if (!extent)
            {
                extent = bounds;
            }
            detail::extend(*extent, bounds);
        }
        if (extent)
        {
            const auto [lo, hi] = color_limits_.value_or(*extent);
            if (log_colors_)
            {
                state.set_logarithmic();
            }
            const auto [lower, upper] = lo == hi ? detail::expand_constant(lo, log_colors_) : limits{lo, hi};
            state.set_limits(lower, upper);
        }
        return state.settings();
    }

    /// Inspect the optional tracked dataset and viewport radius.
    [[nodiscard]] const auto &focus() const
    {
        return focus_;
    }
    /// Borrow the small figures drawn inside this one.
    [[nodiscard]] const auto &insets() const
    {
        return insets_;
    }
    /// Borrow the named series defining the animation timeline.
    [[nodiscard]] const series &clock() const & noexcept
    {
        return times_;
    }
    /// Return the playback duration in wall seconds.
    [[nodiscard]] double duration() const
    {
        return seconds_;
    }
    /// Borrow the ordered timestamps associated with the plotted samples.
    [[nodiscard]] samples times() const & noexcept
    {
        return times_.values();
    }
    /// Prevent a borrowed view from outliving its temporary owner.
    samples times() const && = delete;

    /** Interpolate the scientific timestamp, including between irregular samples. */
    [[nodiscard]] double time_at(double fraction) const
    {
        const auto t = times();
        detail::throw_if(t.empty() || !std::isfinite(fraction), "Expected an animated figure and finite playhead");
        return std::lerp(t.front(), t.back(), std::clamp(fraction, 0., 1.));
    }

    /** Count samples at or before the playhead, including the initial state. */
    [[nodiscard]] std::size_t visible(double fraction) const
    {
        const auto t = times();
        const auto time = time_at(fraction);
        return static_cast<std::size_t>(std::ranges::upper_bound(t, time) - t.begin());
    }

  private:
    friend class detail::controls;
    friend class matrix;
    friend class playback;
    /// Install a validated playback clock for a single figure or matrix pane.
    void assign_clock(series times, double seconds)
    {
        times_ = std::move(times);
        seconds_ = seconds;
    }

    /// Borrow the coordinate scale and its interaction settings together.
    auto axis_settings(std::size_t i)
    {
        return std::tie(axes_[i], options_[i]);
    }

    /// Fill unspecified dataset colors in theme order, preserving explicit colors.
    void apply_cycle(const theme &preset)
    {
        for (const auto &[i, settings] : detail::enumerate(styles_))
        {
            if (!settings.appearance.color())
            {
                settings.appearance.color(preset.series_color(i));
            }
        }
    }
    /// Initialize a figure for the selected number of coordinates.
    explicit figure(bool spatial) : spatial_(spatial)
    {
    }
    using lines_type = std::vector<std::shared_ptr<const detail::curve>>;
    /// Locate a plotted item by its exact legend label.
    lines_type::const_iterator find(const std::string &label) const
    {
        return std::ranges::find(lines_, label, &detail::curve::label);
    }

    using axes_type = std::array<detail::axis_state, 3>;

    /// Require the scalar field to agree with the existing shared color scale.
    void check_color_unit(const series &field, std::size_t count) const
    {
        for (const auto &item : std::span(styles_).first(count))
        {
            detail::throw_if(item.mapped && item.mapped->field.unit() != field.unit(),
                             "Shared color scales require matching units");
        }
    }

    /// Check whether an item can follow a clock. Arrows with a single time step stand still.
    static bool follows_clock(const detail::curve &data, const detail::item_style &item, std::size_t timestamps)
    {
        const auto steps = item.arrows ? item.arrows->steps() : data.x.size();
        return steps == timestamps || (item.arrows && steps == 1);
    }

    /// Check whether the figure draws a vector field. Its straight arrows need linear axes.
    [[nodiscard]] bool has_arrows() const
    {
        return std::ranges::any_of(styles_, [](const auto &item) { return item.arrows != nullptr; });
    }

    /// Validate the candidate and its inherited axes before publishing the new item.
    void append(std::shared_ptr<const detail::curve> data, detail::item_style settings,
                const std::string &group_name = {})
    {
        const auto &[label, x, y, z] = *data;
        detail::throw_if(find(label) != lines_.end(), "Use a unique series label");
        detail::throw_if(!times_.empty() && !follows_clock(*data, settings, times_.size()),
                         "Playback requires one timestamp per point");
        detail::throw_if(settings.arrows && !std::ranges::all_of(axes_, &detail::axis_state::linear),
                         "Arrows require linear axes");
        if (settings.mapped)
        {
            if (log_colors_)
            {
                settings.mapped->check_positive();
            }
            check_color_unit(settings.mapped->field, styles_.size());
        }
        auto next = axes_;
        auto &[horizontal, vertical, depth] = next;
        horizontal.inherit(x);
        vertical.inherit(y, group_name);
        if (spatial_)
        {
            depth.inherit(z);
        }
        auto title = resolved_title(next);
        styles_.push_back(std::move(settings));
        detail::cleanup_on_failure([&] { lines_.push_back(std::move(data)); }, [&] { styles_.pop_back(); });
        last_begin_ = lines_.size() - 1;
        axes_ = std::move(next);
        title_ = std::move(title);
    }

    /// Derive a title from unambiguous axis quantities unless explicitly overridden.
    [[nodiscard]] std::string resolved_title(const axes_type &next) const
    {
        if (manual_title_)
        {
            return title_;
        }
        const auto &[horizontal, vertical, depth] = next;
        const auto &x = horizontal.quantity();
        const auto &y = vertical.quantity();
        const auto &z = depth.quantity();
        if (x.empty() || y.empty())
        {
            return {};
        }
        if (!spatial_)
        {
            return y + " vs " + x;
        }
        if (z.empty())
        {
            return {};
        }
        return x + ", " + y + ", " + z;
    }

    /**
     * Whether an axis can switch to a log scale, or the reason it cannot. A log scale shows only
     * positive values, so the samples, limits, ticks, annotations and guides must all be positive.
     * The settings menu shows the reason. Builders throw it through require_log_scale().
     */
    [[nodiscard]] std::expected<void, const char *> can_use_log_scale(std::size_t index) const
    {
        const auto &display = axes_[index].settings();
        const auto &options = options_[index];
        const auto not_positive = [](double value) { return value <= 0; };
        const auto has_log_samples = [index](const auto &line) {
            return std::ranges::all_of(line->coordinates()[index], detail::positive<double>);
        };
        const auto has_bad_guide = [index](const auto &guide) {
            return guide.axis == index && guide.value <= 0;
        };
        if (display.scaling == scale::logarithmic)
        {
            return {};
        }
        if (equal_ || focus_)
        {
            return std::unexpected("Equal scaling and endpoint focus require linear axes");
        }
        if (has_arrows())
        {
            return std::unexpected("Arrows require linear axes");
        }
        if (display.range && not_positive(display.range->lower))
        {
            return std::unexpected("Log axes require positive limits");
        }
        if (!std::ranges::all_of(lines_, has_log_samples))
        {
            return std::unexpected("Log axes require finite positive samples");
        }
        if (std::ranges::any_of(notes_, [&](const auto &note) { return not_positive(note.position[index]); }))
        {
            return std::unexpected("Log axes require positive annotation coordinates");
        }
        if (std::ranges::any_of(guides_, has_bad_guide))
        {
            return std::unexpected("Log axes require positive reference values");
        }
        if (options.ticks && std::ranges::any_of(options.ticks->values, not_positive))
        {
            return std::unexpected("Log axes require positive ticks");
        }
        if (options.bounds && not_positive(options.bounds->lower))
        {
            return std::unexpected("Log axes require positive zoom bounds");
        }
        return {};
    }

    /// Throw the reason when an axis cannot switch to a log scale.
    void require_log_scale(std::size_t index) const
    {
        if (const auto allowed = can_use_log_scale(index); !allowed)
        {
            throw std::invalid_argument(allowed.error());
        }
    }

    /// Reject nonlinear axes for equal scaling and endpoint tracking.
    void require_linear() const
    {
        for (const auto &state : axes_)
        {
            detail::throw_if(!state.linear(), "Equal scaling and endpoint focus require linear axes");
        }
    }

    /// Resolve the tracked dataset and check that its viewport remains finite.
    void set_focus(const std::string &label, double radius)
    {
        require_linear();
        const auto it = find(label);
        detail::throw_if(it == lines_.end() || !detail::positive(radius),
                         "Focus requires a known series and a positive radius");
        detail::throw_if(styles_[it - lines_.begin()].arrows != nullptr, "Focus requires a line or points");
        const auto [x, y, z] = (*it)->coordinates();
        const auto valid = [radius](double value) {
            return detail::valid_range(value - radius, value + radius, false);
        };
        detail::throw_if(!std::ranges::all_of(x, valid) || !std::ranges::all_of(y, valid) ||
                         !std::ranges::all_of(z, valid),
                         "Invalid focus bounds");
        focus_ = {static_cast<std::size_t>(it - lines_.begin()), radius};
    }

    /// Require strictly increasing epochs and one timestamp per point on every curve.
    void check_clock(samples times, double seconds) const
    {
        const bool valid = !lines_.empty() && times.size() >= 2 && detail::positive(seconds);
        detail::throw_if(!valid, "Playback needs lines, two samples and a positive duration");
        for (const auto &[line, item] : std::views::zip(lines_, styles_))
        {
            detail::throw_if(!follows_clock(*line, item, times.size()), "Playback requires one timestamp per point");
        }
        detail::throw_if(!detail::increasing(times), "Timestamps must be finite and strictly increasing");
    }

    axes_type axes_{detail::axis_state{detail::axis_names[0]}, detail::axis_state{detail::axis_names[1]},
                    detail::axis_state{detail::axis_names[2]}};
    bool equal_{}, fit_{}, manual_title_{};
    bool spatial_;
    view initial_{};
    std::string title_;
    lines_type lines_;
    std::vector<detail::note> notes_;
    std::vector<detail::guide> guides_;
    std::array<detail::axis_options, 3> options_{};
    std::array<double, 3> box_{1, 1, 1};
    plots::legend legend_;
    bool grid_{true}, show_legend_{true}, ticks_{true}, clip_{true};
    bool reverse_{}, log_colors_{};
    std::vector<detail::item_style> styles_;
    std::size_t last_begin_{};
    palette palette_{viridis};
    std::optional<limits> color_limits_;
    bool bar_{};
    detail::tick_format color_format_{format::general, detail::default_digits::colorbar};
    std::optional<focus_target> focus_;
    std::vector<inset_target> insets_;
    series timeline_, times_;
    double seconds_{};
};

/** A builder retains its dimension through every configuration call. */
template <int dimensions>
    requires(dimensions == 2 || dimensions == 3)
class figure::builder final : public figure
{
  public:
    /// Bind coordinate arity to the figure and validate any supplied view angles.
    builder() : figure(dimensions == 3)
    {
    }
    /// Bind coordinate arity to the figure and validate any supplied view angles.
    explicit builder(view initial)
        requires(dimensions == 3)
        : figure(true)
    {
        const auto &[elevation, azimuth] = initial;
        detail::throw_if(!std::isfinite(elevation) || !std::isfinite(azimuth),
                         "Expected finite view angles in degrees");
        initial_ = initial;
    }

    using figure::colormap;
    using figure::focus;
    using figure::title;

    /// Override the title inferred from the plotted quantities.
    builder &title(std::string text)
    {
        title_ = std::move(text);
        manual_title_ = true;
        return *this;
    }

    using figure::box_scale;
    /// Set positive relative lengths of the three displayed box edges.
    builder &box_scale(double x, double y, double z)
        requires(dimensions == 3)
    {
        detail::throw_if(!detail::positive(x) || !detail::positive(y) || !detail::positive(z),
                         "Expected positive finite box dimensions");
        box_ = {x, y, z};
        return *this;
    }

    /// Show or hide the grid.
    builder &grid(bool show = true)
    {
        grid_ = show;
        return *this;
    }
    /// Show or hide the marks and numbers on every axis.
    builder &ticks(bool show = true)
    {
        ticks_ = show;
        return *this;
    }
    /// Cut markers and arrows off at the edge of the plot, or let them reach beyond it.
    builder &clip(bool on = true)
    {
        clip_ = on;
        return *this;
    }
    /** Show only the data. A later call brings a single part back, as in canvas().title("Orbit"). */
    builder &canvas()
    {
        for (std::size_t i = 0; i < axes_.size(); ++i)
        {
            label(i, "");
        }
        bar_ = false;
        return title("").ticks(false).grid(false).legend(false);
    }
    /**
     * Draw a small figure inside this one, for example to enlarge a part of a curve.
     *
     *   orbit.inset(closest, {.position = position::bottom_left, .share = .4})
     *
     * It keeps its own limits, legend and recording. An animated inset needs its own animate() and then plays
     * together with this figure.
     */
    builder &inset(figure small, inset_options options = {})
    {
        detail::throw_if(small.lines().empty(), "Add a series to the inset");
        detail::throw_if(!small.insets().empty(), "An inset cannot contain another inset");
        detail::throw_if(!(options.share > 0 && options.share < 1), "The share of an inset must be between 0 and 1");
        insets_.push_back({std::make_shared<const figure>(std::move(small)), options});
        return *this;
    }
    /// Configure visibility and layout of the figure legend.
    builder &legend(bool show = true)
    {
        show_legend_ = show;
        return *this;
    }
    /// Configure visibility and layout of the figure legend.
    builder &legend(plots::legend options)
    {
        legend_ = options;
        return legend(true);
    }

    /// Use symmetric logarithmic scaling on X for signed values.
    builder &symlogx()
    {
        return symmetric(0);
    }
    /// Reverse the X axis direction.
    builder &invertx(bool on = true)
    {
        return invert(0, on);
    }
    /// Override automatic fitting on X.
    builder &fitx(bool on = true)
    {
        return fit_axis(0, on);
    }
    /// Constrain the visible X coordinates to the supplied bounds.
    builder &xbounds(double lo, double hi)
    {
        return constrain(0, lo, hi, false);
    }
    /// Limit the visible X span while zooming.
    builder &xzoom(double lo, double hi)
    {
        return constrain(0, lo, hi, true);
    }
    /// Select X tick notation and precision.
    builder &xformat(format mode, int digits = detail::default_digits::axis)
    {
        return numbers(0, mode, digits);
    }
    /// Supply ordered X tick positions and optional labels.
    builder &xticks(std::vector<double> values, std::vector<std::string> labels = {}, bool keep = false)
    {
        return ticks(0, {std::move(values), std::move(labels), keep});
    }

    /// Use symmetric logarithmic scaling on Y for signed values.
    builder &symlogy()
    {
        return symmetric(1);
    }
    /// Reverse the Y axis direction.
    builder &inverty(bool on = true)
    {
        return invert(1, on);
    }
    /// Override automatic fitting on Y.
    builder &fity(bool on = true)
    {
        return fit_axis(1, on);
    }
    /// Constrain the visible Y coordinates to the supplied bounds.
    builder &ybounds(double lo, double hi)
    {
        return constrain(1, lo, hi, false);
    }
    /// Limit the visible Y span while zooming.
    builder &yzoom(double lo, double hi)
    {
        return constrain(1, lo, hi, true);
    }
    /// Select Y tick notation and precision.
    builder &yformat(format mode, int digits = detail::default_digits::axis)
    {
        return numbers(1, mode, digits);
    }
    /// Supply ordered Y tick positions and optional labels.
    builder &yticks(std::vector<double> values, std::vector<std::string> labels = {}, bool keep = false)
    {
        return ticks(1, {std::move(values), std::move(labels), keep});
    }

    /// Use symmetric logarithmic scaling on Z for signed values.
    builder &symlogz()
        requires(dimensions == 3)
    {
        return symmetric(2);
    }
    /// Reverse the Z axis direction.
    builder &invertz(bool on = true)
        requires(dimensions == 3)
    {
        return invert(2, on);
    }
    /// Override automatic fitting on Z.
    builder &fitz(bool on = true)
        requires(dimensions == 3)
    {
        return fit_axis(2, on);
    }
    /// Constrain the visible Z coordinates to the supplied bounds.
    builder &zbounds(double lo, double hi)
        requires(dimensions == 3)
    {
        return constrain(2, lo, hi, false);
    }
    /// Limit the visible Z span while zooming.
    builder &zzoom(double lo, double hi)
        requires(dimensions == 3)
    {
        return constrain(2, lo, hi, true);
    }
    /// Select Z tick notation and precision.
    builder &zformat(format mode, int digits = detail::default_digits::axis)
        requires(dimensions == 3)
    {
        return numbers(2, mode, digits);
    }
    /// Supply ordered Z tick positions and optional labels.
    builder &zticks(std::vector<double> values, std::vector<std::string> labels = {}, bool keep = false)
        requires(dimensions == 3)
    {
        return ticks(2, {std::move(values), std::move(labels), keep});
    }

    /// Mark a fixed X coordinate with a vertical reference line.
    builder &vline(plots::vline line)
        requires(dimensions == 2)
    {
        return guide(std::move(line).data());
    }
    /// Mark a fixed X coordinate with a vertical reference line.
    builder &vline(double value, std::string label = {}, plots::style ink = {})
        requires(dimensions == 2)
    {
        return vline(plots::vline(value, std::move(label), ink));
    }
    /// Mark a fixed X coordinate with a vertical reference line.
    builder &vline(double value, plots::style ink)
        requires(dimensions == 2)
    {
        return vline(plots::vline(value, ink));
    }

    /// Mark a fixed Y coordinate with a horizontal reference line.
    builder &hline(plots::hline line)
        requires(dimensions == 2)
    {
        return guide(std::move(line).data());
    }
    /// Mark a fixed Y coordinate with a horizontal reference line.
    builder &hline(double value, std::string label = {}, plots::style ink = {})
        requires(dimensions == 2)
    {
        return hline(plots::hline(value, std::move(label), ink));
    }
    /// Mark a fixed Y coordinate with a horizontal reference line.
    builder &hline(double value, plots::style ink)
        requires(dimensions == 2)
    {
        return hline(plots::hline(value, ink));
    }

    /// Mark the plane at a fixed X coordinate.
    builder &yzplane(double value, plots::style ink = {})
        requires(dimensions == 3)
    {
        return guide({0, value, {}, ink});
    }
    /// Mark the plane at a fixed Y coordinate.
    builder &xzplane(double value, plots::style ink = {})
        requires(dimensions == 3)
    {
        return guide({1, value, {}, ink});
    }
    /// Mark the plane at a fixed Z coordinate.
    builder &xyplane(double value, plots::style ink = {})
        requires(dimensions == 3)
    {
        return guide({2, value, {}, ink});
    }

    /** Add a label independently of series, legends and axis fitting. */
    builder &annotate(annotation<dimensions> label)
    {
        for (int i = 0; i < dimensions; ++i)
        {
            if (axes_[i].logarithmic())
            {
                label.data().check_positive(i);
            }
        }
        notes_.push_back(std::move(label).data());
        return *this;
    }

    /// Attach a text label at the supplied data coordinates.
    builder &annotate(double x, double y, std::string text, text_style appearance = {})
        requires(dimensions == 2)
    {
        return annotate(annotation(x, y, std::move(text), appearance));
    }

    /// Attach a text label at the supplied data coordinates.
    builder &annotate(double x, double y, double z, std::string text, text_style appearance = {})
        requires(dimensions == 3)
    {
        return annotate(annotation(x, y, z, std::move(text), appearance));
    }

    /** Explicit labels override inherited names and units in either call order. */
    builder &xlabel(std::string text)
    {
        return label(0, std::move(text));
    }
    /// Override the inferred Y axis label.
    builder &ylabel(std::string text)
    {
        return label(1, std::move(text));
    }
    /// Override the inferred Z axis label.
    builder &zlabel(std::string text)
        requires(dimensions == 3)
    {
        return label(2, std::move(text));
    }

    /// Set fixed lower and upper X limits in data units.
    builder &xlim(double lo, double hi)
    {
        return range(0, lo, hi);
    }
    /// Set fixed lower and upper Y limits in data units.
    builder &ylim(double lo, double hi)
    {
        return range(1, lo, hi);
    }
    /// Set fixed lower and upper Z limits in data units.
    builder &zlim(double lo, double hi)
        requires(dimensions == 3)
    {
        return range(2, lo, hi);
    }

    /// Require positive samples and select logarithmic scaling on X.
    builder &logx()
    {
        return log_axis(0);
    }
    /// Require positive samples and select logarithmic scaling on Y.
    builder &logy()
    {
        return log_axis(1);
    }
    /// Require positive samples and select logarithmic scaling on Z.
    builder &logz()
        requires(dimensions == 3)
    {
        return log_axis(2);
    }
    /// Validate both coordinates before enabling logarithmic X and Y scales.
    builder &loglog()
        requires(dimensions == 2)
    {
        require_log_scale(0);
        require_log_scale(1);
        auto &[x, y, z] = axes_;
        x.set_logarithmic();
        y.set_logarithmic();
        return *this;
    }

    /** Preserve spatial proportions in the backend. */
    builder &equal()
    {
        require_linear();
        equal_ = true;
        return *this;
    }

    /** Fit visible samples on axes without explicit limits. */
    builder &fit()
    {
        fit_ = true;
        return *this;
    }

    /** Reuse a configured line without copying its samples. */
    builder &line(const plots::line<dimensions> &item)
    {
        append(item.data(), item.settings());
        return *this;
    }

    /// Copy raw coordinates into a named line dataset.
    builder &line(std::string label, samples x, samples y, plots::style appearance = {})
        requires(dimensions == 2)
    {
        return line(plots::line(std::move(label), x, y, appearance));
    }

    /// Inherit coordinate labels, units and styling from the supplied series.
    builder &line(series x, series y, plots::style appearance = {})
        requires(dimensions == 2)
    {
        return line(plots::line(std::move(x), std::move(y), appearance));
    }

    /// Copy raw coordinates into a named line dataset.
    builder &line(std::string label, samples x, samples y, samples z, plots::style appearance = {})
        requires(dimensions == 3)
    {
        return line(plots::line(std::move(label), x, y, z, appearance));
    }

    /// Inherit coordinate labels, units and styling from the supplied series.
    builder &line(series x, series y, series z, plots::style appearance = {})
        requires(dimensions == 3)
    {
        return line(plots::line(std::move(x), std::move(y), std::move(z), appearance));
    }

    /// Append independently sampled line datasets as one styling group.
    builder &line(const group &items, plots::style appearance = {})
    {
        return independent<plots::line<dimensions>>(items, appearance);
    }

    /// Append shared-coordinate line datasets as one styling group.
    builder &line(const series &x, const group &ys, plots::style appearance = {})
        requires(dimensions == 2)
    {
        return shared_axis<plots::line<2>>(x, ys, appearance);
    }

    /** Reuse a configured scatter without copying its samples. */
    builder &scatter(const plots::scatter<dimensions> &item)
    {
        append(item.data(), item.settings());
        return *this;
    }

    /// Copy raw coordinates into a named scatter dataset.
    builder &scatter(std::string label, samples x, samples y, plots::style appearance = {})
        requires(dimensions == 2)
    {
        return scatter(plots::scatter(std::move(label), x, y, appearance));
    }

    /// Inherit coordinate labels, units and styling from the supplied series.
    builder &scatter(series x, series y, plots::style appearance = {})
        requires(dimensions == 2)
    {
        return scatter(plots::scatter(std::move(x), std::move(y), appearance));
    }

    /// Copy raw coordinates into a named scatter dataset.
    builder &scatter(std::string label, samples x, samples y, samples z, plots::style appearance = {})
        requires(dimensions == 3)
    {
        return scatter(plots::scatter(std::move(label), x, y, z, appearance));
    }

    /// Inherit coordinate labels, units and styling from the supplied series.
    builder &scatter(series x, series y, series z, plots::style appearance = {})
        requires(dimensions == 3)
    {
        return scatter(plots::scatter(std::move(x), std::move(y), std::move(z), appearance));
    }

    /// Append independently sampled scatter datasets as one styling group.
    builder &scatter(const group &items, plots::style appearance = {})
    {
        return independent<plots::scatter<dimensions>>(items, appearance);
    }

    /// Append shared-coordinate scatter datasets as one styling group.
    builder &scatter(const series &x, const group &ys, plots::style appearance = {})
        requires(dimensions == 2)
    {
        return shared_axis<plots::scatter<2>>(x, ys, appearance);
    }

    /**
     * Draw a vector field as arrows.
     *
     *   quiver("Gravity", x, y, ax, ay)        arrows that stand still
     *   quiver("Gravity", time, x, y, ax, ay)  arrows that change with time
     *
     * x and y are the starting points, u and v the directions. With a time, u and v hold every arrow
     * of the first time step, then every arrow of the second one, and so on. The positions are given
     * once if the arrows do not move, and otherwise in the same order as u and v.
     *
     * The time also starts the playback. Call animate() afterward to change its duration. A zero or
     * missing (NaN) vector draws no arrow. The arrows need linear axes that share a unit.
     */
    builder &quiver(std::string label, samples x, samples y, samples u, samples v, arrows options = {})
        requires(dimensions == 2)
    {
        return quiver(std::move(label), samples{}, x, y, u, v, options);
    }

    /// Draw arrows that change with time. The arrays are copied.
    builder &quiver(std::string label, samples time, samples x, samples y, samples u, samples v, arrows options = {})
        requires(dimensions == 2)
    {
        return add_arrows(std::move(label), series("Time", time), {series("", x), series("", y)},
                          {series("", u), series("", v)}, options);
    }

    /// Draw arrows from named series, which share their samples and label the axes.
    builder &quiver(std::string label, series x, series y, series u, series v, arrows options = {})
        requires(dimensions == 2)
    {
        return quiver(std::move(label), series{}, std::move(x), std::move(y), std::move(u), std::move(v), options);
    }

    /// Draw arrows that change with time from named series, which share their samples.
    builder &quiver(std::string label, series time, series x, series y, series u, series v, arrows options = {})
        requires(dimensions == 2)
    {
        return add_arrows(std::move(label), std::move(time), {std::move(x), std::move(y)},
                          {std::move(u), std::move(v)}, options);
    }

    /// Draw arrows in space. The arrays are copied.
    builder &quiver(std::string label, samples x, samples y, samples z, samples u, samples v, samples w,
                    arrows options = {})
        requires(dimensions == 3)
    {
        return quiver(std::move(label), samples{}, x, y, z, u, v, w, options);
    }

    /// Draw arrows in space that change with time. The arrays are copied.
    builder &quiver(std::string label, samples time, samples x, samples y, samples z, samples u, samples v,
                    samples w, arrows options = {})
        requires(dimensions == 3)
    {
        return add_arrows(std::move(label), series("Time", time), {series("", x), series("", y), series("", z)},
                          {series("", u), series("", v), series("", w)}, options);
    }

    /// Draw arrows in space from named series, which share their samples and label the axes.
    builder &quiver(std::string label, series x, series y, series z, series u, series v, series w,
                    arrows options = {})
        requires(dimensions == 3)
    {
        return quiver(std::move(label), series{}, std::move(x), std::move(y), std::move(z), std::move(u),
                      std::move(v), std::move(w), options);
    }

    /// Draw arrows in space that change with time from named series, which share their samples.
    builder &quiver(std::string label, series time, series x, series y, series z, series u, series v, series w,
                    arrows options = {})
        requires(dimensions == 3)
    {
        return add_arrows(std::move(label), std::move(time), {std::move(x), std::move(y), std::move(z)},
                          {std::move(u), std::move(v), std::move(w)}, options);
    }

    /// Draw arrows from containers of points and vectors, such as std::vector<vec2>.
    template <detail::coordinate_range<dimensions> Positions, detail::coordinate_range<dimensions> Vectors>
    builder &quiver(std::string label, const Positions &positions, const Vectors &vectors, arrows options = {})
    {
        return quiver(std::move(label), samples{}, positions, vectors, options);
    }

    /// Draw arrows that change with time from containers of points and vectors.
    template <detail::coordinate_range<dimensions> Positions, detail::coordinate_range<dimensions> Vectors>
    builder &quiver(std::string label, samples time, const Positions &positions, const Vectors &vectors,
                    arrows options = {})
    {
        return add_arrows(std::move(label), series("Time", time), detail::split_axes<dimensions>(positions),
                          detail::split_axes<dimensions>(vectors), options);
    }

    /** Override the most recently added item or group in this figure only. */
    builder &style(const plots::style &overrides)
    {
        detail::throw_if(last().front().arrows && (overrides.marker() || overrides.pattern()),
                         "Arrows have no markers or dashes");
        for (auto &settings : last())
        {
            settings.apply(overrides);
        }
        return *this;
    }

    /// Set a uniform color on the most recently added dataset or group.
    builder &color(rgb value)
    {
        return style(plots::style{}.color(value));
    }

    /** Apply point channels to the last item or group, after checking every member. */
    builder &points(point_style values)
    {
        return point_options([&](auto &ink, std::size_t n) { ink.points(values, n); });
    }

    /** One extra quantity per point for the nearest-sample overlay. */
    builder &tooltip(const series &field)
    {
        return point_options([&](auto &ink, std::size_t n) { ink.tooltip(field, n); });
    }

    /// Map a scalar field to marker radii in pixels.
    builder &size_by(const series &field, float small = detail::point_radius::small,
                     float large = detail::point_radius::large)
    {
        return point_options([&](auto &ink, std::size_t n) { ink.size_by(field, n, small, large); });
    }

    /// Map a scalar field through the shared palette for the last item or group.
    builder &color_by(series field)
    {
        auto items = last();
        const auto &arrows = items.front().arrows;
        for (const auto &item : std::span(lines_).subspan(last_begin_))
        {
            detail::throw_if(field.size() != (arrows ? arrows->size() : item->x.size()),
                             "Expected one color sample per point, or per arrow and time step");
        }
        check_color_unit(field, last_begin_);
        const auto mapping =
            arrows ? detail::mapping::make(std::move(field), [&](std::size_t i) { return arrows->drawn(i); })
                   : detail::mapping::make(std::move(field));
        if (log_colors_)
        {
            mapping->check_positive();
        }
        for (auto &item : items)
        {
            item.mapped = mapping;
        }
        return *this;
    }

    /// Select the marker shape and optional radius for the last dataset or group.
    builder &marker(plots::marker value)
    {
        return style(plots::style{}.marker(value));
    }

    /// Select the marker shape and optional radius for the last dataset or group.
    builder &marker(plots::marker value, float size)
    {
        return style(plots::style{}.marker(value, size));
    }

    /// Choose the shared scalar palette and its direction.
    builder &colormap(palette value, bool reverse = false)
    {
        palette_ = value;
        reverse_ = reverse;
        return *this;
    }

    /// Map positive scalar values through a logarithmic color scale.
    builder &logcolor()
    {
        if (color_limits_)
        {
            const auto &[lo, hi] = *color_limits_;
            detail::checked_range(lo, hi, true);
        }
        for (const auto &item : styles_)
        {
            if (item.mapped)
            {
                item.mapped->check_positive();
            }
        }
        log_colors_ = true;
        return *this;
    }
    /// Configure the visible scalar scale and its numeric formatting.
    builder &colorbar(format mode = format::general, int digits = detail::default_digits::colorbar)
    {
        const detail::tick_format next{mode, digits};
        next.validate();
        color_format_ = next;
        bar_ = true;
        return *this;
    }

    /// Fix the shared color range in scalar data units.
    builder &clim(double lo, double hi)
    {
        color_limits_ = detail::checked_range(lo, hi, log_colors_);
        return *this;
    }

    /// Retain recorded epochs without starting playback.
    builder &timeline(series epochs)
    {
        timeline_ = std::move(epochs);
        return *this;
    }

    /// Play recorded epochs, leaving a single snapshot static.
    builder &animate()
    {
        if (timeline_.size() == 1)
        {
            return *this;
        }
        detail::throw_if(timeline_.empty(), "Supply timestamps for this figure");
        return animate(timeline_);
    }

    /** Play the supplied timestamps over a duration in wall seconds. */
    builder &animate(samples times, double seconds = detail::playback_seconds)
    {
        check_clock(times, seconds);
        assign_clock(series("", times), seconds);
        return *this;
    }

    /** Reuse the same timestamps for plotted coordinates and playback. */
    builder &animate(std::same_as<series> auto times, double seconds = detail::playback_seconds)
    {
        check_clock(times.values(), seconds);
        assign_clock(std::move(times), seconds);
        return *this;
    }

    /** Follow an endpoint without changing the plotted coordinates. */
    builder &focus(const std::string &label, double radius)
    {
        set_focus(label, radius);
        return *this;
    }

  private:
    /// Add arrows to a copy first, so that a rejected clock leaves the figure unchanged.
    builder &add_arrows(std::string label, series time, std::array<series, 3> positions,
                        std::array<series, 3> vectors, const arrows &options)
    {
        detail::throw_if(!detail::valid_label(label), "Use a nonempty series label without ## or nulls");
        auto &[x, y, z] = positions;
        const auto data = std::make_shared<const detail::curve>(
            detail::curve{std::move(label), std::move(x), std::move(y), std::move(z)});
        const auto steps = std::max(time.size(), 1uz);
        auto field = std::make_shared<const detail::arrow_field>(data, std::move(vectors), steps, options);
        auto next = *this;
        next.append(data, {detail::primitive::quiver, {}, {}, std::move(field)});
        next.play_arrows(std::move(time));
        *this = std::move(next);
        return *this;
    }

    /// Start playback with the time of a vector field, or check that it matches the running clock.
    void play_arrows(series time)
    {
        if (timeline_.empty())
        {
            timeline_ = time;
        }
        if (time.size() < 2)
        {
            return;
        }
        if (times_.empty())
        {
            animate(std::move(time));
            return;
        }
        detail::throw_if(!detail::same_clock(times(), time.values()), "Arrows need the timestamps of this figure");
    }

    /// Validate all point overrides on copies before replacing the original styles.
    builder &point_options(auto update)
    {
        auto items = last();
        detail::throw_if(items.front().arrows != nullptr, "Point settings need a line or points");
        std::vector<detail::item_style> next(items.begin(), items.end());
        for (std::size_t i = 0; i < next.size(); ++i)
        {
            update(next[i].appearance, lines_[last_begin_ + i]->x.size());
        }
        std::ranges::move(next, items.begin());
        return *this;
    }

    /// Add a reference after checking its coordinate against the selected scale.
    builder &guide(detail::guide line)
    {
        detail::throw_if(!std::isfinite(line.value) || (axes_[line.axis].logarithmic() && line.value <= 0),
                         "Invalid reference coordinate");
        guides_.push_back(std::move(line));
        return *this;
    }

    /// Enable a signed logarithmic axis after checking layout constraints.
    builder &symmetric(std::size_t i)
    {
        detail::throw_if(equal_ || focus_ || has_arrows(), "Equal scaling, focus and arrows require linear axes");
        axes_[i].set_symlog();
        return *this;
    }

    /// Override automatic fitting for one coordinate.
    builder &fit_axis(std::size_t i, bool on)
    {
        options_[i].fit = on;
        return *this;
    }

    /// Reverse the selected coordinate's display direction.
    builder &invert(std::size_t i, bool on)
    {
        options_[i].invert = on;
        return *this;
    }

    /// Apply ordered limits to the visible domain or the permitted zoom span.
    builder &constrain(std::size_t i, double lo, double hi, bool span)
    {
        auto &options = options_[i];
        (span ? options.zoom : options.bounds) = detail::checked_range(lo, hi, span || axes_[i].logarithmic());
        return *this;
    }

    /// Store validated tick notation and precision for one coordinate.
    builder &numbers(std::size_t i, format mode, int digits)
    {
        const detail::tick_format next{mode, digits};
        next.validate();
        options_[i].numbers = next;
        return *this;
    }

    /// Own tick positions and labels so their renderer pointers remain stable.
    builder &ticks(std::size_t i, detail::tick_set next)
    {
        next.validate(axes_[i].logarithmic());
        auto data = std::make_shared<detail::tick_set>(std::move(next));
        data->index_labels();
        options_[i].ticks = std::move(data);
        return *this;
    }

    /// Borrow the most recently added item or group for style updates.
    std::span<detail::item_style> last()
    {
        detail::throw_if(styles_.empty(), "Add a line or scatter before styling it");
        return std::span(styles_).subspan(last_begin_);
    }

    /// Prefer an unambiguous recorded name and fall back to a stable particle identifier.
    builder &label(std::size_t index, std::string text)
    {
        axes_[index].set_label(std::move(text));
        return *this;
    }

    /// Set explicit limits in the current coordinate domain.
    builder &range(std::size_t index, double lo, double hi)
    {
        axes_[index].set_limits(lo, hi);
        return *this;
    }

    /// Validate existing data before enabling the selected log transform.
    builder &log_axis(std::size_t index)
    {
        require_log_scale(index);
        axes_[index].set_logarithmic();
        return *this;
    }

    /** Stage the whole group so a rejected member leaves the figure unchanged. */
    template <class Members, class MakeItem>
    builder &append_group(const Members &members, MakeItem make_item, const std::string &axis_name,
                          const plots::style &overrides)
    {
        auto next = *this;
        for (const auto &member : members)
        {
            const auto &item = make_item(member);
            auto settings = item.settings();
            settings.apply(overrides);
            next.append(item.data(), std::move(settings), axis_name);
        }
        const auto first = lines_.size();
        *this = std::move(next);
        last_begin_ = first;
        return *this;
    }

    /// Pair each group member with the same independent coordinate buffer.
    template <class Item> builder &shared_axis(const series &x, const group &ys, const plots::style &appearance)
    {
        const auto pair = [&x](const series &y) { return Item(x, y); };
        return append_group(ys.members(), pair, ys.name(), appearance);
    }

    /// Append a group whose members each supply their own coordinates.
    template <class Item> builder &independent(const group &items, const plots::style &appearance)
    {
        return append_group(items.datasets<Item>(), std::identity{}, {}, appearance);
    }

};

/// Start a planar figure with independent X and Y coordinates.
inline figure::builder<2> figure::xy()
{
    return {};
}
/// Start a spatial figure with the requested initial view angles in degrees.
inline figure::builder<3> figure::xyz(view initial)
{
    return builder<3>(initial);
}

namespace detail
{
/** A pane occupies a fraction of the matrix before spacing is deducted. */
struct pane_share
{
    float left, top, width, height;
};

/// Find the place of a pane for a backend.
pane_share placement(const matrix &layout, std::size_t index);
} // namespace detail

/** A matrix owns figures in reading order. Pane geometry stays internal. */
class matrix : public detail::displayable<matrix>
{
  public:
    /** Fit a flat list into a near-square grid. Three figures use a large leading pane. */
    explicit matrix(std::vector<figure> figures) : figures_(std::move(figures)), automatic_(true)
    {
        check_figures();
        balance();
    }

    /** Each supplied row divides its width evenly among its figures. */
    matrix(std::initializer_list<std::initializer_list<figure>> rows)
    {
        offsets_.push_back(0);
        for (const auto &row : rows)
        {
            detail::throw_if(!row.size(), "Matrix rows cannot be empty");
            figures_.append_range(row);
            offsets_.push_back(figures_.size());
            columns_ = std::max(columns_, row.size());
        }
        rows_ = rows.size();
        check_figures();
    }

    /** A fixed grid can be filled incrementally in row-major order. */
    matrix(std::size_t rows, std::size_t columns, std::vector<figure> figures = {})
        : figures_(std::move(figures)), rows_(rows), columns_(columns)
    {
        detail::throw_if(!rows || !columns || rows > max_count / columns || size() > capacity(),
                         "Invalid matrix dimensions or too many figures");
        for (const auto &fig : figures_)
        {
            check_figure(fig);
        }
    }

    /// Append a pane in reading order after validating capacity and shared axes.
    matrix &add(figure fig)
    {
        detail::throw_if<std::length_error>(size() == max_count ||
                                            (!automatic_ && offsets_.empty() && size() == capacity()),
                                            "The matrix is full");
        check_figure(fig);
        for (std::size_t i = 0; i < links_.size(); ++i)
        {
            if (links_[i])
            {
                validate_link(i, &fig);
            }
        }
        figures_.push_back(std::move(fig));
        if (automatic_)
        {
            balance();
        }
        if (!offsets_.empty())
        {
            offsets_.back() = size();
            columns_ = std::max(columns_, size() - offsets_[rows_ - 1]);
        }
        return *this;
    }

    /// Synchronize recorded panes only when their physical epochs and units agree.
    matrix &animate()
    {
        detail::throw_if(figures_.empty(), "No panes to animate");
        const auto &clock = figures_.front().timeline_;
        detail::throw_if(clock.empty(), "Supply timestamps for this matrix");
        for (const auto &fig : figures_)
        {
            const auto &other = fig.timeline_;
            detail::throw_if(clock.unit() != other.unit() || !detail::same_clock(clock.values(), other.values()),
                             "Matrix panes have different recording clocks");
        }
        if (clock.size() == 1)
        {
            return *this;
        }
        return animate(clock);
    }

    /// Validate every pane before installing one immutable playback clock.
    matrix &animate(std::same_as<series> auto clock, double seconds = detail::playback_seconds)
    {
        detail::throw_if(figures_.empty(), "No panes to animate");
        for (const auto &fig : figures_)
        {
            fig.check_clock(clock.values(), seconds);
        }
        for (auto &fig : figures_)
        {
            fig.assign_clock(clock, seconds);
        }
        return *this;
    }

    /// Supply a numerical clock in the same coordinate order as the pane samples.
    matrix &animate(samples times, double seconds = detail::playback_seconds)
    {
        return animate(series("", times), seconds);
    }

    /// Return the number of layout rows.
    [[nodiscard]] std::size_t rows() const noexcept
    {
        return rows_;
    }
    /// Return the maximum number of columns across rows.
    [[nodiscard]] std::size_t columns() const noexcept
    {
        return columns_;
    }
    /// Return the number of occupied panes.
    [[nodiscard]] std::size_t size() const noexcept
    {
        return figures_.size();
    }
    /// Return the number of available layout positions including filled cells.
    [[nodiscard]] std::size_t capacity() const noexcept
    {
        return offsets_.empty() && !featured() ? rows_ * columns_ : size();
    }
    /// Borrow figures in insertion order for inspection.
    [[nodiscard]] const auto &figures() const & noexcept
    {
        return figures_;
    }
    /// Prevent a borrowed view from outliving its temporary owner.
    const std::vector<figure> &figures() const && = delete;

    /** Zero-based lookup. Both left cells belong to the first pane in the three-figure layout. */
    [[nodiscard]] const figure &at(std::size_t row, std::size_t column) const &
    {
        detail::throw_if<std::out_of_range>(row >= rows_ || column >= columns_, "Cell outside matrix");
        if (featured())
        {
            return figures_[column ? row + 1 : 0];
        }
        if (offsets_.empty())
        {
            return figures_.at(row * columns_ + column);
        }
        detail::throw_if<std::out_of_range>(column >= offsets_[row + 1] - offsets_[row], "Cell outside matrix row");
        return figures_[offsets_[row] + column];
    }
    /// Prevent a borrowed view from outliving its temporary owner.
    const figure &at(std::size_t, std::size_t) const && = delete;

    /**
     * Borrow the figure at a zero-based row and column, exactly as at() does.
     *
     *   const auto &energy = layout[1, 0];
     *
     * Throws std::out_of_range for a cell outside the matrix, past the end of a short row, or
     * not filled yet. The reference is valid until the matrix changes or is destroyed.
     */
    [[nodiscard]] const figure &operator[](std::size_t row, std::size_t column) const &
    {
        return at(row, column);
    }
    /// Prevent a borrowed figure from outliving its temporary matrix.
    const figure &operator[](std::size_t, std::size_t) const && = delete;

    /// Check whether planar panes share their horizontal range.
    [[nodiscard]] bool shares_x() const noexcept
    {
        const auto &[x, y] = links_;
        return x;
    }
    /// Check whether planar panes share their vertical range.
    [[nodiscard]] bool shares_y() const noexcept
    {
        const auto &[x, y] = links_;
        return y;
    }
    /// Check whether matching labels are toggled together across panes.
    [[nodiscard]] bool shared_legend() const noexcept
    {
        return legend_;
    }
    /// Return the optional gap between adjacent panes in pixels.
    [[nodiscard]] auto spacing() const noexcept
    {
        return spacing_;
    }

    /// Link horizontal navigation across compatible planar panes.
    matrix &sharex()
    {
        return link(0);
    }
    /// Link vertical navigation across compatible planar panes.
    matrix &sharey()
    {
        return link(1);
    }
    /// Borrow the layout and appearance of the legend.
    [[nodiscard]] const auto &legend_options() const noexcept
    {
        return legend_options_;
    }
    /// Share a single interactive legend across matching pane labels.
    matrix &legend(plots::legend options) noexcept
    {
        legend_options_ = options;
        return legend();
    }
    /// Share a single interactive legend across matching pane labels.
    matrix &legend() noexcept
    {
        legend_ = true;
        return *this;
    }
    /// Set the gap between panes in pixels.
    matrix &spacing(float pixels)
    {
        detail::throw_if(!detail::nonnegative(pixels), "Expected a finite nonnegative pane spacing");
        spacing_ = pixels;
        return *this;
    }

  private:
    friend class playback;
    friend detail::pane_share detail::placement(const matrix &, std::size_t);
    /// Edit shared legend options on the session copy.
    auto &shared_options() noexcept
    {
        return legend_options_;
    }
    /// Borrow mutable panes for session-local interaction.
    auto &panes() noexcept
    {
        return figures_;
    }
    static constexpr std::size_t max_count = std::numeric_limits<int>::max();
    std::vector<figure> figures_;
    std::vector<std::size_t> offsets_;
    std::size_t rows_{}, columns_{};
    bool automatic_{}, legend_{};
    std::optional<float> spacing_;
    plots::legend legend_options_;
    std::array<bool, 2> links_{};

    /// Reject panes with no drawable datasets.
    static void check_figure(const figure &fig)
    {
        detail::throw_if(fig.lines().empty(), "Add a series to each figure");
    }

    /// Validate the matrix size and each supplied figure.
    void check_figures() const
    {
        detail::throw_if(figures_.empty() || size() > max_count, "Expected a nonempty matrix of figures");
        for (const auto &fig : figures_)
        {
            check_figure(fig);
        }
    }

    /// Choose a compact row and column count for automatic placement.
    void balance()
    {
        columns_ = static_cast<std::size_t>(std::ceil(std::sqrt(double(size()))));
        rows_ = 1 + (size() - 1) / columns_;
    }

    /// Check for the automatic three-figure layout with one tall left pane.
    [[nodiscard]] bool featured() const noexcept
    {
        return automatic_ && size() == 3;
    }

    /// Resolve the pane rectangle as fractions of the available matrix area.
    [[nodiscard]] detail::pane_share placement(std::size_t index) const
    {
        if (featured())
        {
            /* The first pane is twice as wide as the other two, which are stacked beside it. */
            constexpr float wide = 2.f / 3, narrow = 1.f / 3, half = .5f;
            if (!index)
            {
                return {0, 0, wide, 1};
            }
            return {wide, index == 1 ? 0.f : half, narrow, half};
        }
        auto row = index / columns_, column = index % columns_, count = columns_;
        if (!offsets_.empty())
        {
            row = std::ranges::upper_bound(offsets_, index) - offsets_.begin() - 1;
            column = index - offsets_[row];
            count = offsets_[row + 1] - offsets_[row];
        }
        return {float(column) / count, float(row) / rows_, 1.f / count, 1.f / rows_};
    }

    /// Validate all existing panes before sharing a coordinate range.
    matrix &link(std::size_t dimension)
    {
        validate_link(dimension);
        links_[dimension] = true;
        return *this;
    }

    /** Only like-scaled 2D axes with compatible units can share navigation. */
    void validate_link(std::size_t dimension, const figure *extra = nullptr) const
    {
        std::optional<scale> mode;
        std::optional<limits> fixed;
        std::string_view unit;
        const auto check = [&](const figure &fig) {
            if (fig.spatial())
            {
                return;
            }
            detail::throw_if(fig.focus() || fig.equal_scale(), "Linked axes conflict with focus or equal aspect");
            const auto &display = dimension ? fig.yaxis() : fig.xaxis();
            detail::throw_if(mode && *mode != display.scaling, "Shared axes require matching scales");
            mode = display.scaling;
            detail::throw_if(display.range && fixed && *display.range != *fixed, "Shared axes have conflicting limits");
            if (display.range)
            {
                fixed = display.range;
            }
            for (const auto &item : fig.lines())
            {
                const auto &candidate = (dimension ? item->y : item->x).unit();
                if (candidate.empty())
                {
                    continue;
                }
                detail::throw_if(!unit.empty() && unit != candidate, "Shared axes require matching units");
                unit = candidate;
            }
        };
        for (const auto &fig : figures_)
        {
            check(fig);
        }
        if (extra)
        {
            check(*extra);
        }
    }
};

inline detail::pane_share detail::placement(const matrix &layout, std::size_t index)
{
    return layout.placement(index);
}
} // namespace plots
