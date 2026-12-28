# astro-plot

A **C++23** plotting library for research. Describe a figure once, then show it in the browser with Plotly or in a
window with ImPlot.

![standard](https://img.shields.io/badge/std-c%2B%2B23-blue.svg)
![license](https://img.shields.io/badge/license-MIT-orange.svg)

`astro-plot` draws lines, points and vector fields in 2D and 3D, with animation. Give your numbers a name and a unit,
and the title, axis labels and legend write themselves:

```cpp
#include "plots/plotly.h"

int main()
{
    const double t[]{0, 1, 2, 3}, k[]{2, 3, 2, 1}, u[]{-5, -6, -5, -4};

    const plots::series time("Time", t, "s");
    const plots::series kinetic("Kinetic", k, "J");
    const plots::series potential("Potential", u, "J");

    const auto energy = plots::group("Energy", {kinetic, potential});
    const auto fig = plots::figure::xy().line(time, energy);   // titled "Energy vs Time"
    fig.show();                                                // opens in the browser
}
```

![Arrows show the gravity around two stars, colored by strength](doc/images/gravity.png)

*Gravity around two orbiting stars: one `quiver()` and two `line()` calls, drawn by Plotly.*

## Design

A plot should read like the equation it shows. For y = f(x), write `line(x, y)`, and in space `line(x, y, z)`. Every
call adds one thing to the figure, so you read a plot from top to bottom.

A figure holds only data and settings. It doesn't know who draws it, so the same figure works in both backends. If a
backend can't draw something, the call throws and names the setting. Nothing goes missing silently.

## Contents

- [Design](#design)
- [Features](#features)
- [Requirements](#requirements)
- [Getting started](#getting-started)
  - [Data](#data) · [Style](#style) · [Color](#color) · [Axes](#axes)
- [Vector fields](#vector-fields)
- [Animation](#animation)
- [Several figures](#several-figures)
- [Show and save](#show-and-save)
- [Integration](#integration)
- [Cheat sheet](#cheat-sheet)
- [Documentation](#documentation)
- [License](#license)

---

## Features

- **Two backends.** Plotly makes interactive pages for the browser. ImPlot opens a fast native window. Both save PNG
  files.
- **Names and units.** Labels come from the data. Series with different units can't share an axis by accident.
- **2D and 3D.** Lines, points, arrows, reference lines and planes, and text.
- **Animation.** Play a recording, zoom and turn it while it plays, or save one moment as a picture.
- **Layouts.** Grids with shared axes and one legend, 2D and 3D side by side, and small figures inside larger ones.
- **Early errors.** Wrong sizes, mixed units and values that a log axis can't show are refused when you build the
  figure.
- **Light to include.** Figures are header-only and need only the standard library.

---

## Requirements

You need a **C++23** compiler, CMake 3.23 or newer and Conan 2.

| Compiler | Status, on macOS |
|---|---|
| Clang 23 | Builds and passes all tests |
| Clang 22, Apple Clang 17, GCC 16 | The code compiles, but the tests have not run |

GCC on macOS can't build the ImPlot window, because SDL needs Clang there. Saving a PNG with Plotly needs Chrome, Edge
or Chromium. Plotly pages load Plotly from the internet, unless you
[put it in the same folder](doc/plotting.md#plotly-pages).

---

## Getting started

### Data

Plot plain arrays with a label, or name them once as a `series`:

```cpp
auto quick = plots::figure::xy().line("Kinetic", t, k);     // a label and two arrays

const plots::series time("Time", t, "s");                   // name, values, unit
const plots::series kinetic("Kinetic", k, "J");
auto named = plots::figure::xy().line(time, kinetic);       // labels come from the series
auto orbit = plots::figure::xyz().scatter("Orbit", x, y, z);
```

The unit is only a label. It doesn't convert your numbers.

### Style

A style is a list of named fields. Leave out what should stay as it is:

```cpp
const plots::style reference{
    .color = plots::gray,
    .width = 2,
    .pattern = plots::pattern::dashed,
};
auto fig = plots::figure::xy()
    .line("Exact", t, k, reference)
    .scatter("Measured", t, u).style({.marker = plots::marker::star, .marker_size = 5});
```

`.style()` changes the last item that you added.

### Color

Color a line, points or arrows by any other quantity:

```cpp
const plots::series speed("Speed", v, "km/s");
auto fig = plots::figure::xy()
    .scatter("Orbit", x, y)
    .color_by(speed).colormap(plots::viridis).colorbar()
    .equal();                                               // one unit is equally long on x and y
```

### Axes

```cpp
auto fig = plots::figure::xy()
    .line("Error", t, error)
    .logy().xlim(0, 10)
    .xlabel("Time (s)").ylabel("Relative error").title("Convergence")
    .hline({.at = 1e-6, .label = "Goal"})
    .annotate({.text = "Close encounter", .x = 2, .y = 1e-3});
```

---

## Vector fields

`quiver()` draws an arrow at every point. The arrows show the direction, and their color shows the strength:

```cpp
auto fig = plots::figure::xy()
    .quiver({.label = "Gravity", .x = x, .y = y, .u = ax, .v = ay})
    .color_by({"Acceleration", strength, "m/s²"}).logcolor().colorbar()
    .equal();
```

Add `.time` to let the field change. The vectors then hold every arrow of the first time step, then every arrow of the
second one, and so on. Points and vectors can also be containers such as `std::vector<vec2>`. See
[arrows and vector fields](doc/plotting.md#arrows-and-vector-fields).

## Animation

Give a figure one time for each sample. It plays when it opens:

```cpp
auto fig = plots::figure::xy()
    .line("Orbit", x, y)
    .animate({.time = time, .seconds = 8});                 // play it over 8 seconds
fig.show({.playback = true});                               // with a play button and a slider
```

## Several figures

A `matrix` arranges figures. Each pair of inner braces is a row:

```cpp
auto page = plots::matrix({{orbit}, {energy, momentum}}).spacing(8);
auto linked = plots::matrix({{energy}, {momentum}}).sharex().legend();   // zoom together, one legend

auto closer = plots::figure::xy().line(energy_line).xlim(0, 1).legend(false);
auto inset = plots::figure::xy().line(energy_line).inset(closer);        // a small figure in the corner
```

## Show and save

A window or page holds only the plot until you ask for more:

```cpp
const plots::window controls{.playback = true, .toolbar = true, .hover = true};
fig.show(controls);
fig.save({.file = "energy", .folder = "output"});           // output/energy.png
fig.save({.file = "energy.html", .folder = "output"});      // the interactive page
```

Plotly is the default. To choose while the program runs, include `plots/backend.h` and link both backends:

```cpp
#include "plots/backend.h"

fig.show({.backend = plots::backend::implot, .window = controls});
fig.save({.backend = plots::backend::implot, .file = "energy"});
```

`show()` returns right away with Plotly. With ImPlot, it waits until the window is closed, so call it on the main
thread.

---

## Integration

Build the patched ImPlot3D and then the library. You need the first command only once:

```sh
conan create conan/implot3d --build=missing
conan create . --build=missing
```

Then require it in your `conanfile.py` and link what you use:

```python
self.requires("astro-plot/0.1.0")
```

```cmake
find_package(plots CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE plots_plotly)   # and plots_gui for ImPlot
```

| Target | Include | What it gives you |
|---|---|---|
| `plots` | `plots/figure.h` | Figures and data, without a backend |
| `plots_plotly` | `plots/plotly.h` | Plotly pages and pictures |
| `plots_gui` | `plots/implot.h` | The ImPlot window and its pictures |
| both backends | `plots/backend.h` | Choose the backend while the program runs |

The option `astro-plot/*:with_implot=False` leaves out ImPlot and SDL.

<details>
<summary>Without a package, and running the tests</summary>

Add the repository as a subdirectory. Your project then has to find the other libraries itself:

```cmake
set(PLOTS_PLOTLY ON)
set(PLOTS_GUI ON)
add_subdirectory(astro-plot)
```

To work on the library itself:

```sh
conan install . --build=missing
cmake --preset conan-release
cmake --build --preset conan-release --parallel
ctest --preset conan-release --output-on-failure
```

</details>

---

## Cheat sheet

**Start a figure**

| Call | Result |
|---|---|
| `plots::figure::xy()` | A 2D figure |
| `plots::figure::xyz()` | A 3D figure |
| `plots::figure::xyz({.elevation = 30, .azimuth = 45})` | A 3D figure seen from this side, in degrees |

**Add data**

| Call | Draws |
|---|---|
| `.line(x, y)` · `.line("A", x, y)` | A line |
| `.scatter(x, y)` | Points |
| `.quiver({.label = "F", .x = x, .y = y, .u = u, .v = v})` | Arrows |
| `.hline({.at = 1})` · `.vline({.at = 2})` | A reference line, in 2D |
| `.xyplane({.at = 0})` | A reference plane, in 3D |
| `.annotate({.text = "Here", .x = 1, .y = 2})` | Text |
| `.inset(small)` | A figure inside this one |

**Change the look of the last item**

| Call | Effect |
|---|---|
| `.style({.color = plots::red, .width = 2})` | Color, width, pattern, markers and opacity |
| `.color_by(series)` | Color by a value |
| `.size_by(series)` | Marker size by a value |

**Set up the figure**

| Call | Effect |
|---|---|
| `.title("...")` · `.xlabel("...")` | Text |
| `.xlim(0, 10)` | A fixed range |
| `.logx()` · `.loglog()` · `.symlogx()` | Scale. Symlog works only in ImPlot so far |
| `.equal()` | The same scale on every axis |
| `.xticks({.at = {0, 1}, .labels = {"Start", "End"}})` | Your own ticks |
| `.xformat({.format = plots::fixed, .digits = 1})` | The number format |
| `.colormap(plots::plasma)` · `.clim(0, 1)` · `.logcolor()` · `.colorbar()` | The color scale |
| `.grid(false)` · `.ticks(false)` · `.legend(false)` | Hide a part |
| `.animate({.time = t, .seconds = 8})` | Play it |
| `.focus({.label = "A", .radius = 2})` | Follow a moving point. Works only in ImPlot so far |

Calls that start with `x` also exist for `y`, and for `z` in 3D.

**Arrange several**

| Call | Effect |
|---|---|
| `plots::matrix({a, b, c})` | Arrange them automatically |
| `plots::matrix({{a}, {b, c}})` | Choose the rows |
| `.sharex()` · `.sharey()` | Zoom and move together |
| `.legend()` | One legend for all |

---

## Documentation

- [Plotting guide](doc/plotting.md): every call, setting and default
- [What Plotly can and can't show](doc/plotting.md#plotly-pages)
- [Mouse and keyboard in 3D](doc/plotting.md#3d-view-controls)
- [Color palettes](doc/plotting.md#colormaps-and-per-point-styling)
- [Planned features](doc/plotting.md#plotting-todos)

## License

[MIT](LICENSE)
