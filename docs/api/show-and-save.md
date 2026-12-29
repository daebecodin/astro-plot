# Show and save

```cpp
fig.show();                                                   // open the browser
fig.show({.playback = true, .toolbar = true, .hover = true}); // with controls
plotly::save(fig, {.file = "energy", .folder = "output"});    // output/energy.png
```

## The same calls for both backends

`plots::plotly` and `plots::implot` have the same `show` and `save`. Name the backend once and use it everywhere:

```cpp
#include "plots/plotly.h"        // or "plots/implot.h"

namespace plt = plots::plotly;   // or plots::implot
plt::show(fig, controls);
plt::save(fig, {.file = "energy", .folder = "output", .window = controls});
```

`using plots::plotly::show;` works as well. Both save a PNG file with the same options. An animated figure plays in
both, and `{.playback = true}` adds the play button and the slider.

| [Save option](https://github.com/daebecodin/astro-plot/blob/main/include/plots/config/output.h) | Default | Meaning |
|---|---|---|
| `file` | required | The name. Without an ending it becomes `.png`. With `.html`, both backends write the Plotly page |
| `folder` | the current one | Where the file goes. A missing folder is created |
| `window` | only the plot | The settings of the window or page |
| `width`, `height` | 1600, 1000 | Size in pixels |
| `transparent` | off | No background |
| `fraction` | 1 | Which moment of an animation, from 0 to 1 |

The last three rows are only for pictures. Setting one for a page is an error, so nothing is ignored without
telling you.

## Choosing the backend at run time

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

## Window, figure and data settings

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

| [Window field](https://github.com/daebecodin/astro-plot/blob/main/include/plots/config/window.h) | Default | ImPlot | Plotly |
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

## Settings panel and values under the mouse

With `{.toolbar = true}`, **Settings** selects a pane and edits its grid, ticks, legend, title, labels, axes,
camera, datasets, palette and appearance. **Reset** restores the constructed settings
and navigation. Playback time is independent.

With `{.hover = true}`, a line connects the mouse to the closest projected sample in its pane. A box reports
the series, index, coordinates, units and available timestamp. It skips hidden series and
future samples. The search is linear in the visible samples in that pane.
The same 3D depth limitation described under annotations applies to picking.

## Plotly pages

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
