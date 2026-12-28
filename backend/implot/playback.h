/** @file
 * Keep what an open plot needs between two frames: its clock, view, hidden series and reused memory.
 */
#pragma once

#include "backend/bounds.h"
#include "detail/throw_if.h"
#include "detail/validation.h"
#include "figure.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

namespace plots
{
namespace detail
{
struct viewport; /* In geometry.h, which needs ImGui. */

/** Reused for generated segments and subsampled marker coordinates. */
struct batch
{
    std::vector<double> x, y, z;
    std::vector<std::uint32_t> colors, fills, edges;
    std::vector<float> sizes;

    /// Reset scratch lengths without releasing renderer allocations.
    void clear()
    {
        x.clear();
        y.clear();
        z.clear();
        colors.clear();
        fills.clear();
        edges.clear();
        sizes.clear();
    }
};

struct axis_link
{
    limits range;
    bool locked;
};

using linked_axes = std::array<std::optional<axis_link>, 2>;
using legend_entry = std::vector<std::pair<std::size_t, std::size_t>>;
using legend_rows = std::vector<legend_entry>;

struct camera
{
    view angles;
    bool manual_zoom{};
};

struct projected_note
{
    std::size_t index;
    float x, y;
};

struct figure_cache
{
    axis scale;
    std::vector<std::vector<std::uint32_t>> samples;
    std::vector<bool> hidden;
    camera orientation;
    std::vector<projected_note> labels{};
    box_bounds extent{};
};
} // namespace detail

namespace implot
{
/** A matrix with a shared playback clock. The window and the PNG export draw it with their own contexts. */
class playback
{
  public:
    /// Own the layout and initialize per-pane state for one playback session.
    explicit playback(matrix layout, window settings = {});
    /// Submit one frame to the active host context and optionally omit background fills.
    void draw(bool transparent = false);
    /// Pause at a normalized position between the first and last sample.
    void seek(double fraction)
    {
        detail::throw_if(!detail::unit_interval(fraction), "Playback fraction must be in [0,1]");
        playing_ = false;
        elapsed_ = fraction * duration_;
    }

  private:
    matrix layout_;
    window settings_;
    std::optional<matrix> original_;
    window defaults_;
    bool shared_legend_{true}; /**< The panel can hide the legend that all panes share. */
    int selected_{};
    unsigned generation_{};
    /// Draw the buttons for settings and reset, and the panel with the settings.
    void toolbar();
    /// Draw the playback controls and move the clock by one frame.
    void advance();
    /// Prepare per-pane caches, shared navigation and legend membership.
    void initialize();
    /// Find the part of the area that belongs to one pane of the matrix.
    [[nodiscard]] detail::viewport pane_box(std::size_t i, const detail::viewport &area) const;
    /// Draw every pane that has room, and return where the plots are. A pane without room gets an empty one.
    std::vector<detail::viewport> draw_panes(const detail::viewport &area);
    /// Draw one pane with its own legend, and return where its plot is on the screen.
    detail::viewport draw_pane(std::size_t i, const detail::viewport &box);
    /// Draw the insets of one pane in the corners of its plot.
    void draw_insets(std::size_t pane, const detail::viewport &plot, bool transparent);
    /// Draw one inset with the clock and the settings of this session.
    void draw_inset(playback &inset, bool transparent) const;
    std::vector<detail::figure_cache> figures_;
    std::vector<detail::legend_rows> legends_;
    std::vector<std::vector<playback>> insets_; /**< The insets of each pane. They follow this clock. */
    detail::linked_axes links_;
    detail::batch scratch_;
    double duration_{};
    double elapsed_{};
    bool playing_{true};
};
} // namespace implot
} // namespace plots
