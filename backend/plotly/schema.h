/** @file
 * Names that Plotly understands, written once.
 *
 * Plotly ignores a name it does not know. With these constants, a typo such as `value::scater` does
 * not compile. The meaning of each name is in https://plotly.com/javascript/reference/.
 */
#pragma once

namespace plots::plotly
{
/** The Plotly.js version every page loads. A fixed version keeps old pages looking the same. */
inline constexpr auto script_version = "4.4.0";

namespace key
{
inline constexpr auto data = "data";
inline constexpr auto layout = "layout";

inline constexpr auto type = "type";
inline constexpr auto mode = "mode";
inline constexpr auto name = "name";
inline constexpr auto x = "x";
inline constexpr auto y = "y";
inline constexpr auto z = "z";
inline constexpr auto line = "line";
inline constexpr auto marker = "marker";
inline constexpr auto color = "color";
inline constexpr auto width = "width";
inline constexpr auto size = "size";

inline constexpr auto title = "title";
inline constexpr auto text = "text";
inline constexpr auto font = "font";
inline constexpr auto show_legend = "showlegend";
inline constexpr auto page_color = "paper_bgcolor";
inline constexpr auto plot_color = "plot_bgcolor";
inline constexpr auto scene = "scene";
inline constexpr auto scene_color = "bgcolor";
inline constexpr auto box_shape = "aspectmode";
inline constexpr auto x_axis = "xaxis";
inline constexpr auto y_axis = "yaxis";
inline constexpr auto z_axis = "zaxis";
inline constexpr auto grid_color = "gridcolor";
inline constexpr auto zero_color = "zerolinecolor";
inline constexpr auto same_scale_as = "scaleanchor";
} // namespace key

namespace value
{
inline constexpr auto scatter = "scatter"; /**< Lines and points in 2D. */
inline constexpr auto scatter3d = "scatter3d";
inline constexpr auto lines = "lines";
inline constexpr auto markers = "markers";
inline constexpr auto linear = "linear";
inline constexpr auto logarithmic = "log";
inline constexpr auto box_like_data = "data"; /**< One unit is equally long on all three axes. */
inline constexpr auto box_like_cube = "cube";
} // namespace value
} // namespace plots::plotly
