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
inline constexpr auto config = "config";     /**< What the reader can do with the page. */
inline constexpr auto playback = "playback"; /**< Ours: the clocks of animated figures. */
inline constexpr auto meta = "meta";         /**< Ours: how the page plays a trace. Plotly passes it through. */

inline constexpr auto follow_size = "responsive"; /**< Fit the plot to the browser window. */
inline constexpr auto toolbar = "displayModeBar";
inline constexpr auto hidden_buttons = "modeBarButtonsToRemove";
inline constexpr auto upload_button = "showSendToCloud"; /**< Offers to send the data to Plotly's server. */
inline constexpr auto wheel_zoom = "scrollZoom";
inline constexpr auto double_click = "doubleClick";
inline constexpr auto axis_handles = "showAxisDragHandles"; /**< Drag an axis to move it, or its ends to zoom. */

inline constexpr auto type = "type";
inline constexpr auto mode = "mode";
inline constexpr auto name = "name";
inline constexpr auto x = "x";
inline constexpr auto y = "y";
inline constexpr auto z = "z";
inline constexpr auto u = "u";
inline constexpr auto v = "v";
inline constexpr auto i = "i"; /**< The three corners of each triangle in a mesh. */
inline constexpr auto j = "j";
inline constexpr auto k = "k";
inline constexpr auto line = "line";
inline constexpr auto marker = "marker";
inline constexpr auto color = "color";
inline constexpr auto width = "width";
inline constexpr auto dash = "dash";
inline constexpr auto size = "size";
inline constexpr auto symbol = "symbol";
inline constexpr auto opacity = "opacity";
inline constexpr auto legend_group = "legendgroup"; /**< Traces in one group share a legend entry. */
inline constexpr auto length_mode = "lengthmode";
inline constexpr auto intensity = "intensity"; /**< One color value per corner of a mesh. */
inline constexpr auto lighting = "lighting";
inline constexpr auto hover = "hoverinfo";
inline constexpr auto hover_text = "hovertemplate";
inline constexpr auto hover_values = "customdata";
inline constexpr auto clip = "cliponaxis"; /**< Whether markers end at the edge of the plot. */

inline constexpr auto color_axis = "coloraxis";
inline constexpr auto color_scale = "colorscale";
inline constexpr auto reversed_scale = "reversescale";
inline constexpr auto color_min = "cmin";
inline constexpr auto color_max = "cmax";
inline constexpr auto show_scale = "showscale";
inline constexpr auto color_bar = "colorbar";

inline constexpr auto title = "title";
inline constexpr auto text = "text";
inline constexpr auto font = "font";
inline constexpr auto font_family = "family";
inline constexpr auto hover_mode = "hovermode";
inline constexpr auto hover_label = "hoverlabel";
inline constexpr auto drag_mode = "dragmode";
inline constexpr auto margin = "margin";
inline constexpr auto show_legend = "showlegend";
inline constexpr auto legend = "legend";
inline constexpr auto marker_sizes = "itemsizing"; /**< How large markers are in the legend. */
inline constexpr auto orientation = "orientation";
inline constexpr auto entry_click = "itemclick"; /**< Hides or shows the entry. */
inline constexpr auto entry_double_click = "itemdoubleclick";
inline constexpr auto anchor_x = "xanchor";
inline constexpr auto anchor_y = "yanchor";
inline constexpr auto relative_x = "xref";
inline constexpr auto relative_y = "yref";
inline constexpr auto notes = "annotations";
inline constexpr auto align = "align"; /**< Of the lines of a text. */
inline constexpr auto text_angle = "textangle";
inline constexpr auto text_position = "textposition";
inline constexpr auto show_arrow = "showarrow";
inline constexpr auto arrow_head = "arrowhead"; /**< One of eight shapes. */
inline constexpr auto arrow_size = "arrowsize"; /**< Of the head, compared to the width of the line. */
inline constexpr auto arrow_width = "arrowwidth";
inline constexpr auto arrow_color = "arrowcolor";
inline constexpr auto tail_x = "ax"; /**< From the point to the text, in pixels to the right and down. */
inline constexpr auto tail_y = "ay";
inline constexpr auto shift_x = "xshift"; /**< The same without an arrow, in pixels to the right and up. */
inline constexpr auto shift_y = "yshift";
inline constexpr auto frame_color = "bordercolor"; /**< Of the box around a note or a legend. */
inline constexpr auto frame_width = "borderwidth";
inline constexpr auto border_space = "borderpad";
inline constexpr auto shapes = "shapes"; /**< Lines that are not data. */
inline constexpr auto layer = "layer";
inline constexpr auto label = "label";
inline constexpr auto start_x = "x0";
inline constexpr auto start_y = "y0";
inline constexpr auto end_x = "x1";
inline constexpr auto end_y = "y1";
inline constexpr auto visible = "visible";
inline constexpr auto area = "domain";     /**< The place of an axis, in shares of the page. */
inline constexpr auto anchor = "anchor";   /**< The other axis of the same pane. */
inline constexpr auto distance = "standoff";
inline constexpr auto linked = "matches";  /**< Move and zoom together with this axis. */
inline constexpr auto length = "len";
inline constexpr auto background = "bgcolor";
inline constexpr auto page_color = "paper_bgcolor";
inline constexpr auto plot_color = "plot_bgcolor";
inline constexpr auto scene = "scene";
inline constexpr auto box_shape = "aspectmode";
inline constexpr auto box_lengths = "aspectratio";
inline constexpr auto camera = "camera";
inline constexpr auto eye = "eye"; /**< Where the viewer is, seen from the middle of the box. */
inline constexpr auto up = "up";
inline constexpr auto projection = "projection";
inline constexpr auto x_axis = "xaxis";
inline constexpr auto y_axis = "yaxis";
inline constexpr auto z_axis = "zaxis";
inline constexpr auto grid_color = "gridcolor";
inline constexpr auto zero_color = "zerolinecolor";
inline constexpr auto show_grid = "showgrid";
inline constexpr auto show_zero = "zeroline";
inline constexpr auto show_tick_labels = "showticklabels";
inline constexpr auto show_border = "showline";
inline constexpr auto border_color = "linecolor";
inline constexpr auto both_sides = "mirror"; /**< Draw the border on the opposite side as well. */
inline constexpr auto range = "range";
inline constexpr auto fit = "autorange";
inline constexpr auto smallest = "minallowed";
inline constexpr auto largest = "maxallowed";
inline constexpr auto tick_mode = "tickmode";
inline constexpr auto tick_values = "tickvals";
inline constexpr auto tick_labels = "ticktext";
inline constexpr auto tick_format = "tickformat";
inline constexpr auto exponents = "exponentformat";
inline constexpr auto most_ticks = "nticks";
inline constexpr auto widen_margin = "automargin";
inline constexpr auto same_scale_as = "scaleanchor";
} // namespace key

namespace value
{
inline constexpr auto scatter = "scatter"; /**< Lines and points in 2D. */
inline constexpr auto scatter3d = "scatter3d";
inline constexpr auto quiver = "quiver"; /**< Arrows in 2D. */
inline constexpr auto mesh = "mesh3d";   /**< Triangles in 3D. */
inline constexpr auto raw = "raw";       /**< Draw arrows as long as u and v say. */
inline constexpr auto skip = "skip";
inline constexpr auto left = "left";
inline constexpr auto right = "right";
inline constexpr auto top = "top";
inline constexpr auto middle = "middle";
inline constexpr auto center = "center";
inline constexpr auto bottom = "bottom";
inline constexpr auto page = "paper"; /**< Positions in shares of the page instead of data. */
inline constexpr auto shared_colors = "coloraxis"; /**< Refers to the color scale of the pane. */
inline constexpr auto line = "line";
inline constexpr auto below = "below";        /**< Under the grid. page.cpp then moves reference lines above it. */
inline constexpr auto whole_plot = " domain"; /**< After an axis: a share of the plot instead of a value. */
inline constexpr auto start = "start";
inline constexpr auto in_a_row = "h";
inline constexpr auto lines = "lines";
inline constexpr auto markers = "markers";
inline constexpr auto lines_and_markers = "lines+markers";
inline constexpr auto nothing = "none";
inline constexpr auto constant = "constant";

inline constexpr auto solid = "solid";
inline constexpr auto dashed = "dash";
inline constexpr auto dotted = "dot";
inline constexpr auto dashdot = "dashdot";
inline constexpr auto long_dash = "longdash";

inline constexpr auto circle = "circle";
inline constexpr auto square = "square";
inline constexpr auto diamond = "diamond";
inline constexpr auto open_circle = "circle-open";
inline constexpr auto open_square = "square-open";
inline constexpr auto open_diamond = "diamond-open";
inline constexpr auto x = "x";
inline constexpr auto plus = "cross"; /**< Plotly calls a plus sign a cross. */
inline constexpr auto thin_x = "x-thin";
inline constexpr auto thin_plus = "cross-thin";
inline constexpr auto asterisk = "asterisk";
inline constexpr auto vertical = "line-ns";
inline constexpr auto horizontal = "line-ew";
inline constexpr auto triangle_up = "triangle-up";
inline constexpr auto triangle_down = "triangle-down";
inline constexpr auto triangle_left = "triangle-left";
inline constexpr auto triangle_right = "triangle-right";
inline constexpr auto star = "star";
inline constexpr auto pentagon = "pentagon";
inline constexpr auto hexagon = "hexagon";

inline constexpr auto linear = "linear";
inline constexpr auto logarithmic = "log";
inline constexpr auto reversed = "reversed";
inline constexpr auto listed = "array";     /**< Ticks at the positions in tick_values. */
inline constexpr auto scientific = "e";     /**< Write 1e-5 instead of 10µ. */
inline constexpr auto box_like_data = "data"; /**< One unit is equally long on all three axes. */
inline constexpr auto box_like_cube = "cube";
inline constexpr auto without_perspective = "orthographic"; /**< Closer parts are not drawn larger. */
inline constexpr auto box_as_listed = "manual"; /**< Use the lengths in box_lengths. */

inline constexpr auto closest = "closest"; /**< Hovering shows the values of the closest point. */
inline constexpr auto pan = "pan";         /**< What dragging does. */
inline constexpr auto zoom = "zoom";
inline constexpr auto turn = "turntable";
inline constexpr auto reset = "reset"; /**< What a double click does. */
inline constexpr auto reset_or_fit = "reset+autosize";

inline constexpr auto page_font = "plot-font"; /**< Ours: the font file that the page brings along. */
} // namespace value
} // namespace plots::plotly
