# Standalone numerical plots

The plotting library draws ordinary numbers. Its namespace is `plots`, and it needs no other Astro
library. Figures are header-only. The window is a separate part, `plots_gui`, which uses Dear ImGui,
ImPlot, ImPlot3D and SDL3. Pages for the browser are a third part, `plots_plotly`, which uses Plotly
and nlohmann/json. Both save PNG files.

## Read a plot like an equation

For y = f(x), pass the independent coordinate first. Use `(x, y)` for 2D and
`(x, y, z)` for 3D. For example, `line("Energy error", runtime, error)` places
elapsed wall seconds on x and energy error on y. Parametric paths preserve
sample order even when x repeats or decreases.

## Series and groups

A [series](../include/plots/data/series.h) owns one sequence of numbers, a name and an
optional unit symbol. Copies share immutable numerical storage. A [group](../include/plots/data/group.h)
can hold series with a shared x axis or complete datasets with their own coordinates.

```cpp
#include "plots/plotly.h"

int main()
{
    const double t[]{0, 1, 3};
    const double k[]{2, 3, 2};
    const double u[]{-5, -6, -5};
    const double e[]{-3, -3, -3};

    const plots::series time("Time", t, "s");
    const plots::series kinetic("Kinetic", k, "J");
    const plots::series potential("Potential", u, "J");
    const plots::series total("Total", e, "J");

    auto energy = plots::group("Energy", {kinetic, potential, total});
    auto fig = plots::figure::xy().line(time, energy);
    fig.show();
}
```

This opens one figure titled **Energy vs Time** in the browser. Its axes read **Time (s)** and
**Energy (J)**. The legend lists **Kinetic**, **Potential** and **Total**.
All three curves share the same time buffer. Use `.animate({.time = time, .seconds = 8})` to reuse
it for playback as well. Each curve remains individually selectable by name
with `.focus({.label = "Kinetic", .radius = 2})`.

Each group needs a name and at least one member with a unique nonempty legend
name. A group of series requires equal sample counts and identical unit symbols.
It uses the common x series in the supplied order. Check that the measurements
were sampled at the same epochs before grouping. To add an independent reference,
chain `.line(time, reference)`. The group keeps its axis name.

For a single curve use `.line(time, kinetic)`. The final coordinate supplies
the legend name in both 2D and 3D. For raw arrays use `.line("Kinetic", t, k)`,
which copies the coordinates. Omit unit symbols for unscaled series. A unit symbol
describes the input and does not convert it.

`kinetic.name()` and `kinetic.unit()` return strings by reference.
`kinetic.values()` borrows a read-only span. Keep a series owner alive for its
lifetime. Pass a finished `std::vector<double>` with `std::move` to hand over its buffer
without copying the samples: `plots::series("Energy", std::move(values), "J")`.

## Reusable styles

A [style](../include/plots/config/style.h) is a list of named fields, as in `{.color = plots::red, .width = 4}`.
Leave out what should stay as it is, and keep the rest in the order of the table in that file. Pass it as the last
argument to a series, line or scatter, or name it once and reuse it. The final coordinate supplies the default style.
A dataset can override individual properties, and a figure can override them
again without changing the original. Numerical buffers stay shared.

```cpp
const double t[]{0, 1, 2}, a[]{2, 4, 3}, b[]{3, 2, 1};
const plots::style reference{
    .color = plots::rgb(70, 90, 140),
    .width = 2,
    .opacity = 0.8f,
    .marker = plots::marker::down,
    .marker_size = 5,
    .marker_fill = plots::black,
    .marker_edge = plots::black,
};

const plots::series time("Time", t, "s");
const plots::series ref("Reference", a, "J", reference);
const plots::series run("Run", b, "J", reference);
const auto energy = plots::group("Energy", {ref, run});
auto fig = plots::figure::xy().line(time, energy);
```

Both curves have black downward triangles. Omit the unit for dimensionless
data, as in `plots::series("Mercury", eccentricity, reference)`. For a single
curve, `.line(time, run, reference)` also accepts the style directly. Use
`.style(overrides)` to change the last item or group after adding it.
To keep each group member's original color, apply a style that only sets width,
opacity or marker properties. A fixed stroke color replaces an earlier scalar
mapping. A separate marker color overrides the mapping for markers only.

### Stroke presets and marker controls

```cpp
const plots::style observations{
    .color = plots::black,
    .width = 2,
    .pattern = plots::pattern::dashed,
    .marker = plots::marker::diamond,
    .marker_size = 5,
    .marker_fill = plots::white,
    .marker_edge = plots::black,
    .marker_width = 1.5f,
    .marker_opacity = .9f,
    .marker_every = 10,
    .marker_offset = 2,
};
```

Pass this style as the final argument of a line to draw a dashed black curve
with white diamonds at samples 2, 12, 22 and so on. Indices start at zero.
The stroke still connects every sample. The same style on a scatter dataset
draws just the diamonds.

Choose a [preset](../include/plots/config/pattern.h) with `.pattern(plots::pattern::dashed)`.
The API accepts only the enum. The renderer measures distances in projected
pixels, including on logarithmic axes and rotated 3D views. Phase continues
across vertices and resets at a nonfinite projected point.

| Preset | Appearance |
|---|---|
| `solid` | Continuous stroke (default) |
| `none` | Suppress the stroke, leaving configured markers |
| `dashed`, `short_dash`, `long_dash` | Standard, shorter or longer dashes |
| `dotted` | Repeated short marks |
| `dashdot`, `dashdotdot` | A dash followed by one or two dots |
| `dense_dash`, `dense_dot` | Narrower gaps |
| `loose_dash`, `loose_dot` | Wider gaps |

Choose a [marker](../include/plots/config/marker.h) in either dimension.

- Closed shapes include `circle`, `square`, `diamond`, `up`, `down`, `left`,
  `right`, `star`, `pentagon` and `hexagon`. The alias `triangle` means `up`.
- Open shapes include `cross`, `plus`, `asterisk`, `vertical` and `horizontal`.
  These use the edge color and have no interior.
- `none` suppresses all markers, including animated endpoints.
- `.marker_size(r)` sets radius in pixels (default 4). `.marker_width(w)`
  sets outline thickness independently of the stroke width. Both require
  positive finite values.
- `.marker_color(c)` sets both fill and edge. Use `.marker_fill(c)` and
  `.marker_edge(c)` separately to override either. `.hollow()` suppresses
  fill until `.hollow(false)`, `.marker_fill(c)` or `.marker_color(c)`.
- `.opacity(a)` sets overall opacity. `.marker_opacity(a)` overrides it
  for markers. Both accept values from 0 (transparent) to 1 (opaque).
- `.marker_every(n)` requires a positive integer. `.marker_offset(i)`
  requires a nonnegative integer. The selection uses the original sample
  indices during playback. A starting index past the playhead draws no markers.
- By default an animated line shows one circle at its current endpoint,
  inheriting the line color or the scalar color at that sample. Explicit
  marker shapes or sampling controls switch to historical markers. Setting
  the marker size or color alone keeps the single endpoint.

All 3D markers use ImPlot3D's native box clipping and depth sorting. The
local Conan patch adds the star, pentagon, hexagon and vertical and horizontal
ticks to that renderer. Marker size stays in screen pixels as the view rotates.
In 2D, the three additional polygons use the same drawing code as the legend.

The legend shows each dataset's stroke and marker. Click a row to toggle
visibility in that pane. Hidden entries are crossed out. Scroll long
lists and hover a clipped label to see the full name. Very small cells
hide the legend to preserve drawing space.

## Independently sampled lines and scatter

Each integrator can produce a different number of benchmark results. Construct
each [line](../include/plots/primitives/line.h) with its own coordinates, then group the lines.

```cpp
const double error_a[]{1e-8, 1e-6, 1e-4}, seconds_a[]{8, 2, 0.5};
const double error_b[]{1e-9, 1e-5}, seconds_b[]{10, 1};
const plots::style dark{
    .color = plots::black,
    .pattern = plots::pattern::dashed,
    .marker = plots::marker::down,
    .marker_size = 5,
};
const plots::style light{
    .color = plots::gray,
    .pattern = plots::pattern::solid,
    .marker = plots::marker::diamond,
    .marker_size = 5,
    .hollow = true,
};

const plots::line a("Method A", error_a, seconds_a, dark);
const plots::line b("Method B", error_b, seconds_b, light);
const auto methods = plots::group("Integrators", {a, b});
auto fig = plots::figure::xy().line(methods).loglog()
    .xlabel("Relative energy error").ylabel("Runtime (s)");
```

The group name identifies the collection. It does not replace a physical axis
label. Each member has a separate legend entry. A group contains one kind of
dataset in one dimension. To mix lines and [scatter](../include/plots/primitives/scatter.h), add
them separately to the figure. For example, `.line(a).scatter("Samples",
error_b, seconds_b, light)` draws a line and a set of points.

The compiler infers 2D or 3D from the coordinates. You can write
`auto orbit = plots::line("Earth", x, y, z, dark)` and
`auto cloud = plots::scatter("Bodies", x, y, z, light).color_by(speed)`.
Pass them to `plots::figure::xyz().line(orbit).scatter(cloud)`. Raw coordinates
are copied once. Named series reuse their buffers and retain axis metadata.

Each scalar mapping needs one value per point. For unequal sample counts, set
`.color_by()` on each dataset individually. Playback still requires a common
schedule. A rejected group leaves the original figure unchanged.

ImPlot can draw 65,535 vertices in one 3D figure. That is enough for 16,383 line segments, 16,383 squares
or 6,553 circles. A figure with more throws `std::invalid_argument`, because ImPlot would leave out the rest.
Use fewer samples, `.marker_every()`, several panes or Plotly. Long dashed lines may still lose their last
dashes, because their number depends on the view. 2D figures have no limit.

## Arrows and vector fields

`quiver()` draws an arrow at every point, such as the pull of gravity around moving bodies. Pass the
time first and the arrows play on their own:

```cpp
std::vector<vec2> points, pull;   // any container whose elements have x and y, and z in 3D
std::vector<double> strength;     // one value per vector
// ... fill them with your data

auto fig = plots::figure::xy()
    .quiver({.label = "Gravity", .time = time, .positions = points, .vectors = pull})
    .color_by({"Acceleration", strength}).logcolor().colorbar()
    .line("A", xa, ya)
    .equal();
```

| Data | 2D | 3D |
|---|---|---|
| Containers of points | `.positions`, `.vectors` | the same fields |
| One array per axis | `.x`, `.y`, `.u`, `.v` | `.x`, `.y`, `.z`, `.u`, `.v`, `.w` |
| Changing with time | also `.time` | also `.time` |

- **Order:** `.vectors` holds every arrow of the first time step, then every arrow of the second one,
  and so on. Give the points once if they do not move, and otherwise in the same order.
- **Containers or arrays:** both end up in the same storage, so playback is equally fast. A
  container is copied once while the figure is built. Named series are shared without a copy.
- **Playback:** the time starts it, and `.animate({.time = time, .seconds = 8})` changes the duration. Lines in the
  figure need one sample per time step. A field without a time stands still while the lines play.
- **Length:** all arrows are equally long and show only the direction. Use `.color_by()` for the
  strength. `.length = plots::arrow_length::proportional` shows it as length, and `.longest = 0.5` sets
  the longest arrow in axis units.
- **Missing arrows:** a zero or NaN vector draws nothing, and its color value is ignored.
- **Limits:** the axes must be linear and should share a unit. Markers, dashes, `.points()`,
  `.size_by()` and `.tooltip()` do not apply to arrows. ImPlot draws up to 4095 arrows in a 3D
  figure, and fewer next to long lines.

## Scatter, RGB and color bars

Use `scatter` with the same arguments as `line`, including a 2D group.
The last coordinate supplies the default color and legend name. A series can
carry its default color into any number of figures.

```cpp
const double xs[]{1, 0, -1}, ys[]{0, 1, 0}, v[]{28, 32, 30};
const plots::series x("X", xs, "au");
const auto y = plots::series("Y", ys, "au").color(plots::rgb(255, 120, 40));
const plots::series speed("Speed", v, "km/s");

auto orbit = plots::figure::xy()
    .line(x, y)
    .scatter("Samples", xs, ys).style({.marker = plots::marker::diamond, .marker_size = 5})
    .color_by(speed).colormap(plots::viridis).clim(25, 35).colorbar()
    .equal();
plots::plotly::show(orbit);
```

The path is orange. The diamonds show speed using the **Speed (km/s)** scale.
Use distinct legend names for overlaid items. RGB channels are integers from
0 through 255. Named colors include `plots::blue`, `plots::orange` and `plots::cyan`.

- `.color(plots::red)` or `.color_by(speed)` styles the last line, scatter or
  entire group in this figure. The last color choice wins. Each mapped series
  must have one finite scalar per point and share the same unit label.
- `.style({.marker = plots::marker::star, .marker_size = 5})` sets the radius in pixels and marks every visible
  sample. By default scatter shows circles and an animated line marks
  only its current endpoint.
- `.colormap()`, `.clim()` and `.colorbar()` configure the whole figure.
  Limits default to the extrema across all mapped samples, including future
  frames. Constant data gets a small interval around the value. Outliers
  use the nearest end of the palette. The bar appears only with mapped data
  and hides when the pane is too narrow.
- Both dimensions use the same ImPlot sampler. The default is `plots::viridis`.
  See [colormaps](#colormaps-and-per-point-styling) for the other presets.

## Axis configuration

- `.title()`, `.xlabel()`, `.ylabel()` and `.zlabel()` accept explicit text.
  These overrides win whether called before or after adding curves. A named 2D
  plot derives its title from the quantity names. A named 3D plot lists x, y and z.
- Axes inherit names and units. Different ungrouped names on one axis fall
  back to the common unit, then X, Y or Z if no unit is available. Convert
  conflicting unit labels before plotting.
- `.xlim(lo, hi)`, `.ylim(lo, hi)` and `.zlim(lo, hi)` set finite, increasing
  bounds. `.fit()` fits visible samples on unconstrained axes. Animation fits
  automatically. Endpoint focus takes priority over ordinary limits.
- `.equal()` requests equal spatial scale. Use it for Cartesian trajectories.
- `.logx()`, `.logy()` and `.logz()` select base-10 scales. `.loglog()` applies
  both 2D scales. Log axes require finite positive samples and bounds. Equal
  scaling and additive focus radii require linear axes. Z controls require 3D.

## Figures and matrices

Use `auto` to keep the builder type while adding curves. The compiler checks
that `figure::xy()` gets two coordinates and `figure::xyz()` gets three, for
both raw and named inputs. The builder checks array lengths at runtime.
Storing a finished builder as `plots::figure` preserves the plotted data and
exposes the read-only figure interface for display and mixed grids.

A **figure** is one graph. Add lines or scatter points to overlay measurements.
A **matrix** arranges figures in a window. Each figure occupies a **pane**.
The renderer handles pane sizing and placement internally.

```cpp
auto dashboard = plots::matrix({trajectory, eccentricity, inclination});
dashboard.show();
```

With three figures, the first fills the left two thirds and the other two
stack on the right. Other flat lists use a near-square grid in reading order.
Adding a figure to a flat list recalculates the arrangement.

To choose the rows, put each row in braces. Rows have equal height. Figures
within each row divide its width evenly.

```cpp
auto dashboard = plots::matrix({
    {trajectory},
    {eccentricity, inclination},
    {energy, momentum, runtime}
}).spacing(8);
```

For a fixed grid, specify the rows and columns. The following leaves one
empty cell at the bottom right. Use `.at(row, column)` or `[row, column]` for zero-based lookup.

```cpp
auto dashboard = plots::matrix(2, 2);
dashboard.add(trajectory).add(eccentricity).add(inclination);
```

The same constructor accepts a vector as its last argument. A fixed grid
rejects additions beyond its capacity. Adding to a nested layout extends
the last row. A matrix must contain a figure before it can be displayed.

### Insets

```cpp
const auto closest = plots::figure::xy().line("Closest point", x, y)
    .xlim(1.3, 1.55).ylim(-.4, .4).legend(false);
auto orbit = plots::figure::xy().line("Orbit", x, y)
    .inset(closest, {.position = plots::position::bottom_left, .share = .4});
```

- `.inset(figure, options)` draws a small figure inside another one. Without options, it sits in the top right
  corner and covers 35 % of the width and the height. A figure can have several.
- An inset is a complete figure with its own limits, legend and mouse input. It can be 2D or 3D.
- An inset does not take part in the shared axes and the shared legend of a matrix.
- To play an inset, give it its own `.animate()`. It then follows the same play button.
- The legend moves to another corner if an inset takes its place. A shared legend stays where it is.
- Plotly draws every 3D plot in front of the flat ones, so a 2D inset in a 3D plot works only in ImPlot.

### Shared axes and legends

```cpp
auto evolution = plots::matrix({
    {eccentricity},
    {inclination}
}).sharex().legend();
```

- `.sharex()` and `.sharey()` link the corresponding 2D axis across the
  matrix. Pan or zoom one graph to navigate the others. The initial range
  covers all samples, including future animation frames. An explicit limit
  locks that axis across the linked figures. 3D cameras stay independent.
- Linked axes require compatible unit labels, scales and explicit limits.
  Endpoint focus and equal aspect set their own ranges and cannot be combined
  with linked 2D axes.
- `.legend()` displays a single legend. A click toggles every series with
  the same label. Its first occurrence supplies the swatch. Reuse a style
  for each body to keep its appearance consistent across figures.
- `.spacing` sets both horizontal and vertical gaps, in pixels.

### Display and playback

```cpp
#include "plots/implot.h"

int main()
{
    const double t[]{0, 1, 3, 4};
    const double x[]{1, 0, -1, 0};
    const double y[]{0, 1, 0, -1};

    auto path = plots::figure::xy().title("Path")
        .line("A", x, y).animate({.time = t, .seconds = 8}).focus({.label = "A", .radius = 2});
    auto curve = plots::figure::xyz().title("Space and time")
        .line("A", x, y, t).animate({.time = t, .seconds = 8});

    plots::implot::show(plots::matrix({path, curve})); // Plotly has no focus yet
}
```

Use `plots::implot::show(path)` to open one figure and `plots::implot::save(path, {.file = "path"})` to
write a picture. Call both on the main thread. `show` opens an SDL3 window and returns when it is closed.

Playback works the same in both backends:

| What you want | Call |
|---|---|
| Play the figure over 8 seconds | `.animate({.time = time, .seconds = 8})` on the figure |
| A play button, a slider and the time | `.show({.playback = true})` |
| A picture of the middle of the recording | `.save({.file = "half", .fraction = .5})` |

An animated figure starts to play when it opens. All figures of a matrix play together.

### Plotly pages

```cpp
#include "plots/plotly.h"

const auto fig = plots::figure::xy().line(time, energy).logy();
plots::plotly::show(fig);                            // opens the browser and returns right away
plots::plotly::save(fig, {.file = "energy", .folder = "output"});        // a picture, output/energy.png
plots::plotly::save(fig, {.file = "energy.html", .folder = "output"});   // the page itself
```

`show` takes the [window settings](#window-figure-and-data-settings) as its last argument, and `save` takes them
as `.window`.

- **Pictures:** Chrome, Edge or Chromium draws the PNG file without opening a window, which takes about two seconds.
  Set the environment variable `PLOTS_BROWSER` to the path of the program if it is installed somewhere else.


- A page shows lines, points and vector fields in 2D and 3D, with their colors, opacity, widths, dash
  patterns and markers. It shows the title, the legend and the axes with their labels, limits, navigation bounds,
  direction, log or equal scale, grid, ticks and number formats, and also notes, reference lines and planes.
- **Legend:** the only figure and a shared legend have it beside the plot, so it covers no data. Any other place
  than `top_right`, or `.horizontal = true`, moves it into the plot. `.padding` and `.spacing` are errors, because
  Plotly has no such settings.
- **Mouse:** in 2D, drag to move the plot, turn the wheel to zoom and double-click to reset. Hold Shift and
  drag to zoom into a box. In 3D, drag to turn it, and use the right button to move it.
- **Upload:** Plotly's button that sends the data to its server is always left out.
- In 3D, Plotly has fewer dashes and marker shapes, so the page uses the closest one. The dashes are
  dotted, dashed, long dashed and dash-dot. The shapes are circle, square, diamond, x and plus:
  triangles become diamonds, and stars, pentagons and hexagons become circles. The edge width of
  hollow markers has no effect.
- **Animation:** an animated figure plays when the page opens. `{.playback = true}` adds a button, a slider
  and the recorded time below it. You can zoom and turn the view while it plays.
- **Size:** the page stores each recording once and draws every moment from it. 2,000 time steps of 441
  arrows take 14 MB, and of 1,000 arrows in 3D 44 MB. Vectors and colors keep seven digits.
- **Colors:** a flat line in Plotly has a single color. With `.color_by()`, the page divides it into parts with
  up to 32 colors, so the color changes in small steps and dashes begin again with each part. Colors from
  `.points()` stay exact, and more than 32 of them on a flat line are an error.
- **Opacity:** `.points({.opacity = ...})` works in 2D. In 3D it is an error.
- `.clip(false)` works for 2D lines and points only. In 3D and for arrows it is an error.
- A page fits the data once, when it opens. `.fitx(false)` therefore changes nothing.
- Anything else throws `std::invalid_argument` and is named in the message, such as
  "Not supported by plotly yet: symlog axes".
- **Matrices:** both calls also take a `plots::matrix`, with 2D and 3D panes, shared axes and a shared
  legend. All panes play together. The page shows the recorded time if they have the same clock, and the
  seconds of playback otherwise. The space between panes suits a page of about 1100 x 720 pixels, so labels
  may touch in a much smaller one.
- Every page and picture loads the same fixed version of Plotly from the internet. To work offline, put
  [plotly-4.4.0.min.js](https://cdn.plot.ly/plotly-4.4.0.min.js) (4.7 MB) in the same folder. All
  pages in that folder share it.
- `show()` writes the page to the temporary folder of the system and starts `open` on macOS or
  `xdg-open` on Linux. It does not delete the page, because the browser may still need it.

### The same calls for both backends

`plots::plotly` and `plots::implot` have the same `show` and `save`. Name the backend once and use it everywhere:

```cpp
#include "plots/plotly.h"        // or "plots/implot.h"

namespace plt = plots::plotly;   // or plots::implot
plt::show(fig, controls);
plt::save(fig, {.file = "energy", .folder = "output", .window = controls});
```

`using plots::plotly::show;` works as well. Both save a PNG file with the same options. An animated figure plays in
both, and `{.playback = true}` adds the play button and the slider.

| [Save option](../include/plots/config/output.h) | Default | Meaning |
|---|---|---|
| `file` | required | The name. Without an ending it becomes `.png`. With `.html`, both backends write the Plotly page |
| `folder` | the current one | Where the file goes. A missing folder is created |
| `window` | only the plot | The settings of the window or page |
| `width`, `height` | 1600, 1000 | Size in pixels |
| `transparent` | off | No background |
| `fraction` | 1 | Which moment of an animation, from 0 to 1 |

The last three rows are only for pictures. Setting one for a page is an error, so nothing is ignored without
telling you.

### Choosing the backend at run time

```cpp
#include "plots/backend.h"   // link plots_gui and plots_plotly

plots::display options{.window = {.playback = true}};
fig.show(options);                            // Plotly, the default
options.backend = plots::backend::implot;
fig.show(options);                            // ImPlot, with the same settings
plots::matrix({path, curve}).show({.backend = plots::backend::implot});

fig.save({.file = "energy", .folder = "output"});                  // Plotly, output/energy.png
fig.save({.backend = plots::backend::implot, .file = "energy"});   // ImPlot, energy.png
```

A program that links only Plotly includes `plots/plotly.h` and has `fig.show()` and `fig.show(controls)`.

`fig.save` takes the options of the table above, and `.backend` in front of them.

An ImPlot window blocks until it is closed, and a page returns right away. If the chosen backend cannot draw
the figure, the call throws `std::invalid_argument`, so a program can catch it and offer the other one.

### Interaction signatures

- `animate({.time = times, .seconds = 10})` plays the stored sequence over the requested wall duration, or over
  10 seconds without `.seconds`. The times are a named series, an array or a `std::vector<double>`. They must be
  finite and strictly increasing.
  Every plotted series in the figure uses that schedule. The matrix shares elapsed playback
  seconds. Use matching time domains and durations to synchronize scientific epochs.
- `focus({.label = "Earth", .radius = 2})` selects one existing
  line when building the figure. The view follows its current endpoint with a
  half-width in axis units. A static plot uses its last sample. Coordinates stay
  in the original frame.
- `matrix(rows, columns, figures)` places figures from left to right, then
  top to bottom. Figures share immutable coordinate buffers.
- `layout[row, column]` borrows a figure from a named matrix, like
  `layout.at(row, column)`. Both throw `std::out_of_range` for an empty cell.

### 3D view controls

Pass a `plots::view` in degrees to set the initial orientation. Both angles must
be finite. The default is 22.5° elevation and −45° azimuth. Both backends open from the
same side and draw without perspective, so closer parts are not larger.

```cpp
auto orbit = plots::figure::xyz({.elevation = 30, .azimuth = 45});
auto standard = plots::figure::xyz();
```

Each pane keeps its own live angles, even when two panes show the same figure.
Rotation leaves the XYZ samples and the figure’s `initial_view()` unchanged.

| Input over a 3D pane | Effect |
|---|---|
| Left / Right | Decrease / increase azimuth |
| Up / Down | Increase / decrease elevation |
| Right-button drag | Rotate from the current orientation |
| Two-finger press and drag | Rotate when the trackpad sends a secondary click |
| Wheel or two-finger scroll | Zoom the unlocked axes |
| R or double right-click | Restore the initial orientation and refit unlocked axes |

Hold an arrow key for continuous rotation. Active controls and text editors
keep keyboard input. Manual zoom pauses automatic fitting for that pane while
playback continues. Reset resumes automatic fitting for animated figures and
figures using `.fit()`. Explicit limits and the radius set by `.focus()` stay fixed.

### Annotations

`annotate({.text = "Here", .x = 1, .y = 2})` writes text at a point, with `.z` in 3D. `.from` and `.until`
restrict when it appears, and `.style` changes its look. Name a [`plots::note`](../include/plots/primitives/note.h)
to mark the same event in several figures.

```cpp
const plots::text_style event{
    .color = plots::white,
    .background = plots::black,
    .border = plots::red,
    .size = 14,
    .offset = {15, -20},
    .opacity = .9f,
    .arrow = true,
};

const plots::note<2> encounter{
    .text = "Close encounter",
    .x = 2.5,
    .y = -0.48,
    .from = 2.5,
    .until = 4.0,
    .style = event,
};

auto energy_plot = plots::figure::xy()
    .line(time, energy)
    .annotate(encounter)
    .annotate({.text = "Ejection", .x = 6.2, .y = -0.51, .style = event})
    .animate({.time = time});

auto orbit = plots::figure::xyz()
    .line("Orbit", x, y, z)
    .annotate({.text = "Periapsis", .x = 1, .y = 0, .z = 0, .style = event});
```

- Coordinates follow XYZ order and use the same units as the axes. Each must
  be finite and positive on logarithmic axes. Labels do not change fitting,
  legend entries, series styling or the playback sample count.
- Either time bound can be omitted. Both are inclusive and use the clock series'
  units. At playback fraction `f`, the scientific time is
  `lerp(first, last, clamp(f, 0, 1))`, including between samples. Static figures
  show all annotations regardless of time bounds.
- [Text styles](../include/plots/config/text_style.h) use the text color and size of the window by
  default. Opacity applies to the whole annotation. Offsets are screen pixels
  from the anchor to the nearest box edge. The default is 10 right and 10 up.
  Zero centers the box along that axis. An arrow points back to the anchor
  when the offset is nonzero.
- Text stays upright by default and draws over geometry. The renderer clips to each pane
  and checks explicit axis limits and endpoint focus. ImPlot3D 0.5 does not
  expose live axis ranges, so a point outside a manually zoomed or auto-fitted
  3D box can still show its label if it projects inside the pane.

### Reference lines, scales and numeric ticks

```cpp
const plots::style stroke{.color = plots::orange, .pattern = plots::pattern::dashed};
const plots::reference threshold{.at = .5, .label = "Equilibrium", .style = stroke, .in_legend = true};
auto fig = plots::figure::xy()
    .line("Virial ratio", t, q)
    .hline(threshold).vline({.at = 4, .label = "Collapse", .style = stroke})
    .xticks({.at = {0, 4, 8}, .labels = {"Start", "Collapse", "End"}})
    .yformat({.format = plots::scientific, .digits = 3})
    .xbounds(0, 8).xzoom(.1, 8).fity();
```

- `.hline({.at = y})` and `.vline({.at = x})` span the visible plot behind the data and do
  not affect fitting. Both accept a label, a style, or both. Use a named
  `plots::reference` and set `.in_legend = true` to list it in the legend.
- `.box_scale(x, y, z)` changes 3D box proportions. Values must be positive.
  `.equal()` controls the physical scale of the axes separately. With both, the shorter axes
  show a longer range until one unit is equally long everywhere.
- `.symlogx()` accepts negative values and zero. Both backends transform
  with `2 asinh(x/2)`. Patterned lines interpolate in transformed space.
- `.xticks({.at = {1, 2}, .labels = {"One", "Two"}, .keep = true})` accepts strictly increasing values, optional
  labels and a flag that keeps the automatic ticks. `.xformat({.format = plots::fixed, .digits = 1})`
  accepts `plots::format::general`, `fixed` or `scientific` with precision 0–17.
  General uses significant digits. Fixed and scientific use decimal places.
- `.xbounds(lo, hi)` limits navigation. `.xzoom(min, max)` limits the visible
  span. `.invertx()` flips direction. `.fitx(false)` disables automatic fitting
  on that axis. Explicit limits, focus and shared axes take precedence.
  All these axis calls have corresponding Y and, on 3D figures, Z forms.

### Window, figure and data settings

Every setting belongs to one of four objects:

| Object | Holds | Example |
|---|---|---|
| `plots::style` | The look of the data | width, dashes, markers, opacity |
| `plots::figure` | One plot and what is written around it | title, limits, `.grid()`, `.ticks()`, `.legend()` |
| `plots::matrix` | The arrangement of several figures | shared axes, one common legend, spacing |
| `plots::window` | The window or browser tab | zoom, toolbar, play button, theme |

A window shows only the plot until you ask for more. Both backends take the same settings:

```cpp
const plots::window controls{.playback = true, .toolbar = true, .hover = true};
fig.show(controls);                                                 // Plotly
fig.show({.backend = plots::backend::implot, .window = controls});  // ImPlot
```

| [Window field](../include/plots/config/window.h) | Default | ImPlot | Plotly |
|---|---|---|---|
| `zoom`, `pan`, `rotate` | on | What the mouse may do | The same |
| `playback` | off | Play button and slider of an animated figure | The same |
| `toolbar` | off | Settings, Reset and right-click menus | Plotly's row of buttons |
| `hover` | off | Mouse position and the values of the nearest point | The values of the nearest point |
| `input` | on | `false` ignores the mouse and keyboard | The same, for the whole page |
| `theme` | `plots::theme::dark` | Colors, padding, borders and rounding | Colors and padding |
| `font` | empty | A font file | A `.ttf` or `.otf` file, stored in the page |

List the fields in the order of the table, because C++ requires the order of the struct.

A figure without data can prepare the look of many. Copy it and add the data:

```cpp
const auto prepared = plots::figure::xy().grid(false).title("Energy");
const auto first = plots::figure::builder<2>(prepared).line(time, kinetic);
const auto second = plots::figure::builder<2>(prepared).line(time, potential);
```

`.grid(false)`, `.ticks(false)` and `.legend(false)` hide one part, and an empty title or label takes no
space. `.ticks(false)` hides the marks and their numbers. `.canvas()` hides everything around the data, and
later calls bring parts back: `.canvas().title("Orbit")`. `.clip(false)` lets data cross the edge of the plot.

### Legends and themes

```cpp
const plots::legend key{
    .position = plots::bottom_left,
    .horizontal = true,
    .padding = 6,
    .spacing = 8,
    .size = 14,
};
fig.legend(key).grid();
constexpr plots::theme midnight{.window = {12, 15, 22}, .plot = {17, 20, 27}};
plots::plotly::show(fig, {.toolbar = true, .theme = midnight});
```

Use `matrix.legend(key)` for one shared legend. Positions cover the corners, edge centers and center.
`.background` and `.border` color the box. `.interactive = false` and `.highlight = false` turn off
the click and the highlight under the mouse.

The theme includes plot, axis, text, legend, control and tooltip colors,
an eight-color series cycle, padding, spacing, border thickness and rounding.
Series colors and explicit point overrides take precedence over the cycle.

### Colormaps and per-point styling

```cpp
auto stars = plots::scatter("Stars", x, y, z)
    .color_by(temperature).size_by(mass, {.small = 2, .large = 9});
auto cloud = plots::figure::xyz().scatter(stars)
    .colormap({.palette = plots::cividis, .reverse = true}).logcolor()
    .colorbar({.format = plots::scientific, .digits = 2});
```

`.colormap(plots::cividis)` is enough without `.reverse`. `.logcolor()`
requires positive scalar samples and limits. The color bar reports original
values. The available presets are:

- Continuous backend palettes — `viridis`, `plasma`, `grayscale`, `spectral`,
  `rdbu`, `hot`, `twilight`.
- Nine-stop approximations — `inferno`, `magma`, `coolwarm`, `cividis`,
  `turbo`, `blues`, `reds`, `greens`.
- Categorical — `deep`, `pastel`, `paired`.

Use `.points({.colors = ..., .fills = ..., .edges = ..., .sizes = ..., .opacity = ...})`
on a dataset or the last figure item/group. Each supplied vector must match
the sample count. Explicit point colors override the sampled palette.
Point opacity multiplies the corresponding line or marker opacity.
`.size_by(series, {.small = 2, .large = 8})` maps the field linearly to pixel radii. The values shown
are the defaults. A constant field uses their midpoint. Call it after `.points()` to retain
other overrides. Set a marker on a line to display sizes along the whole line.

### Settings panel and values under the mouse

With `{.toolbar = true}`, **Settings** selects a pane and edits its grid, ticks, legend, title, labels, axes,
camera, datasets, palette and appearance. **Reset** restores the constructed settings
and navigation. Playback time is independent.

With `{.hover = true}`, a line connects the mouse to the closest projected sample in its pane. A box reports
the series, index, coordinates, units and available timestamp. It skips hidden series and
future samples. The search is linear in the visible samples in that pane.
The same 3D depth limitation described under annotations applies to picking.

### Rotated text and reference planes

`.angle` in a `plots::text_style` rotates an annotation counterclockwise
around the end of its offset. Plain text uses the selected font's glyphs.

```cpp
const plots::style plane{.color = plots::blue, .opacity = .15f};
auto orbit = plots::figure::xyz().line("Orbit", x, y, z).xyplane({.at = 0, .style = plane});
```

`.xyplane({.at = z})`, `.xzplane({.at = y})` and `.yzplane({.at = x})` draw translucent 3D quads
with native depth sorting. They span explicit axis limits or the dataset
extent and follow the endpoint focus box when enabled. Zooming does not
extend a plane beyond those bounds. Planes do not affect fitting.

### Plotting TODOs

- [ ] Plotly: `focus()` and symlog axes.
- [ ] Accept already configured solver instances in `astro::bench`. Define how to reset solver state and preserve controller settings between trials.
- [ ] Equation rendering, including Greek symbols, subscripts, superscripts,
  fractions and roots. Evaluate full LaTeX support separately.
- [ ] Custom overlays beyond the built-in nearest-point connector.
- [ ] Additional named theme presets once their colors have been chosen.
- [ ] Buffered HDF5 playback and comparisons across saved runs.
- [ ] Live unit switching and selection across panes, including linked 3D cameras.
- [ ] Dedicated particle rendering, snapshots and bounded trails.
- [ ] Persist benchmark wall traces and reproducibility metadata separately from trajectories.
- [ ] Advanced research diagnostics, including phase drift and body-count scaling.
- [ ] Additional numeric export formats and vector graphics.
- [ ] Shaded regions and uncertainty bands.
- [ ] Error bars.
- [ ] Histograms and distributions.
- [ ] Heatmaps and density plots.

### Figures to add

- **From data Astro already records** — particle snapshots, coordinate and velocity
  histories, pair separation with the closest approach, phase space such as x–vx,
  energy against angular momentum, step-size histograms, and markers for periapsis
  and apoapsis.
- **Clusters** — virial ratio, half-mass and Lagrangian radii, density and velocity
  dispersion profiles, and distributions of speed, binding energy and eccentricity.
- **Planets** — semi-major axis against eccentricity or inclination, period ratios,
  resonance angles, sky-plane positions, line-of-sight velocity and transit times.
- **Stability** — Poincaré sections, power spectra and escape-time maps. A MEGNO map
  needs variational equations first.
- **Restricted three-body problem** — effective potential, Lagrange points,
  zero-velocity curves and drift of the Jacobi constant.
- **Solvers** — phase and period error, runtime and memory against body count, and
  Barnes–Hut force error against the opening angle.
- **3D** — force and velocity arrows, potential surfaces and octree cells.
- **SPH** — density, pressure and temperature fields, once Astro has a fluid model.

### Later interaction extensions

These signatures are proposals and do not exist yet.

```cpp
// Future controls of an open plot, with zero-based cells in reading order.
void focus(std::size_t cell, std::string_view label, double radius);
void clear_focus(std::size_t cell);
void seek(double elapsed_seconds);
```

Runtime focus would change the selected series index and axis bounds. It must
leave the stored measurements and the solver untouched.

## Build and test

You need a C++23 compiler, CMake 3.23 or newer and Conan 2. The window uses SDL 3.4.16, Dear ImGui
1.92.9b, ImPlot 1.1 and a patched ImPlot3D 0.5. ImPlot pins this Dear ImGui release.

Build the ImPlot3D recipe once, and again whenever the recipe or its
[marker patch](../conan/implot3d/patches/extended-markers.patch) changes. It checks the release
archive, applies the patch and installs the library. The other packages come from ConanCenter.

```sh
conan create conan/implot3d --build=missing
conan install . --build=missing
cmake --preset conan-release -DPLOTS_GUI=ON -DPLOTS_PLOTLY=ON
cmake --build --preset conan-release --parallel
ctest --preset conan-release --output-on-failure
./build/Release/tests/plots_example                # opens a window
```

Leave out `-DPLOTS_GUI=ON` to build and test without a window, and both options to build only the figures. The
window part includes the page writer, because it also saves `.html` files. GCC on macOS cannot build the window,
because SDL needs Clang there.

The code has four parts. Each backend uses the first two. ImPlot also calls `plots::plotly::save()` for `.html` files:

| Folder | Content |
| --- | --- |
| [include/plots](../include/plots) | Figures, data and options. Nothing here knows who draws them. |
| [backend](../backend) | What both backends need, such as dash lengths, palettes and axis ranges |
| [backend/implot](../backend/implot) | The SDL window and its pictures (`plots_gui`) |
| [backend/plotly](../backend/plotly) | The pages for the browser and their pictures (`plots_plotly`) |

The private [SDL renderer](../backend/implot/sdl_renderer.cpp) handles window creation,
events, display scaling, presentation and shutdown. [window.cpp](../backend/implot/window.cpp)
owns the GUI contexts and event loop. [render.cpp](../backend/implot/render.cpp) draws
the matrix and controls in an existing ImGui frame. SDL types stay out of the public API.
CTest uses SDL's dummy video driver. Run the following command in a desktop session
to exercise the native driver with two self-closing windows.

```sh
./build/Release/tests/plots_tests --gtest_filter='SDLWindow.*'
```

### API references

Consult the [SDL installation guide](https://github.com/libsdl-org/SDL/blob/main/INSTALL.md)
and [ImPlot3D explorer](https://pthom.github.io/imgui_explorer/?lib=implot3d).
Check signatures against the installed headers before adopting them.
