/** @file
 * Map marker presets to the numbers that ImPlot and ImPlot3D use for them.
 */
#pragma once

#include "plots/config/marker.h"
#include <implot.h>
#include <implot3d.h>

namespace plots::detail
{
/** The number of a marker shape in each library. */
struct native_marker
{
    int flat, spatial;
};

/// Find the numbers of a marker shape. ImPlot has no star, pentagon and hexagon, so we draw them ourselves.
constexpr native_marker native(marker shape)
{
    switch (shape)
    {
    case marker::horizontal:
        return {ImPlotMarker_Horizontal, ImPlot3DMarker_Horizontal};
    case marker::vertical:
        return {ImPlotMarker_Vertical, ImPlot3DMarker_Vertical};
    case marker::star:
        return {ImPlotMarker_None, ImPlot3DMarker_Star};
    case marker::pentagon:
        return {ImPlotMarker_None, ImPlot3DMarker_Pentagon};
    case marker::hexagon:
        return {ImPlotMarker_None, ImPlot3DMarker_Hexagon};
    case marker::none:
        return {ImPlotMarker_None, ImPlot3DMarker_None};
    case marker::circle:
        return {ImPlotMarker_Circle, ImPlot3DMarker_Circle};
    case marker::square:
        return {ImPlotMarker_Square, ImPlot3DMarker_Square};
    case marker::diamond:
        return {ImPlotMarker_Diamond, ImPlot3DMarker_Diamond};
    case marker::up:
        return {ImPlotMarker_Up, ImPlot3DMarker_Up};
    case marker::down:
        return {ImPlotMarker_Down, ImPlot3DMarker_Down};
    case marker::left:
        return {ImPlotMarker_Left, ImPlot3DMarker_Left};
    case marker::right:
        return {ImPlotMarker_Right, ImPlot3DMarker_Right};
    case marker::cross:
        return {ImPlotMarker_Cross, ImPlot3DMarker_Cross};
    case marker::plus:
        return {ImPlotMarker_Plus, ImPlot3DMarker_Plus};
    case marker::asterisk:
        return {ImPlotMarker_Asterisk, ImPlot3DMarker_Asterisk};
    }
    return {ImPlotMarker_None, ImPlot3DMarker_None};
}

/// Map a marker preset to the matching native renderer identifier.
constexpr int marker_id(marker shape, bool spatial)
{
    const auto [on_plane, in_space] = native(shape);
    return spatial ? in_space : on_plane;
}
} // namespace plots::detail
