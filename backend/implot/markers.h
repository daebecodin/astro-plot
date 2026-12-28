/** @file
 * Map marker presets to native symbols and render custom 2D glyphs in screen pixels.
 */
#pragma once

#include "plots/config/marker.h"
#include <implot.h>
#include <implot3d.h>

namespace plots::detail
{
/// Map a marker preset to the matching native renderer identifier.
inline int marker_id(marker shape, bool spatial)
{
    switch (shape)
    {
    case marker::horizontal:
        return spatial ? int(ImPlot3DMarker_Horizontal) : int(ImPlotMarker_Horizontal);
    case marker::vertical:
        return spatial ? int(ImPlot3DMarker_Vertical) : int(ImPlotMarker_Vertical);
    case marker::star:
        return spatial ? int(ImPlot3DMarker_Star) : int(ImPlotMarker_None);
    case marker::pentagon:
        return spatial ? int(ImPlot3DMarker_Pentagon) : int(ImPlotMarker_None);
    case marker::hexagon:
        return spatial ? int(ImPlot3DMarker_Hexagon) : int(ImPlotMarker_None);
    case marker::none:
        return spatial ? int(ImPlot3DMarker_None) : int(ImPlotMarker_None);
    case marker::circle:
        return spatial ? int(ImPlot3DMarker_Circle) : int(ImPlotMarker_Circle);
    case marker::square:
        return spatial ? int(ImPlot3DMarker_Square) : int(ImPlotMarker_Square);
    case marker::diamond:
        return spatial ? int(ImPlot3DMarker_Diamond) : int(ImPlotMarker_Diamond);
    case marker::up:
        return spatial ? int(ImPlot3DMarker_Up) : int(ImPlotMarker_Up);
    case marker::down:
        return spatial ? int(ImPlot3DMarker_Down) : int(ImPlotMarker_Down);
    case marker::left:
        return spatial ? int(ImPlot3DMarker_Left) : int(ImPlotMarker_Left);
    case marker::right:
        return spatial ? int(ImPlot3DMarker_Right) : int(ImPlotMarker_Right);
    case marker::cross:
        return spatial ? int(ImPlot3DMarker_Cross) : int(ImPlotMarker_Cross);
    case marker::plus:
        return spatial ? int(ImPlot3DMarker_Plus) : int(ImPlotMarker_Plus);
    case marker::asterisk:
        return spatial ? int(ImPlot3DMarker_Asterisk) : int(ImPlotMarker_Asterisk);
    }
    return spatial ? int(ImPlot3DMarker_None) : int(ImPlotMarker_None);
}
} // namespace plots::detail
