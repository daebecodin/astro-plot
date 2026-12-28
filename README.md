# astro-plot

A C++23 plotting library for research. It draws lines, points, vector fields, reference lines and text in 2D and 3D, with playback, an interactive window and PNG export. Plotly can draw the same figure as a page for the browser.

```cpp
#include "plots/implot.h"

int main()
{
    const double t[]{0, 1, 3};
    const double k[]{2, 3, 2};

    const plots::series time("Time", t, "s");
    const plots::series energy("Kinetic", k, "J");
    const auto fig = plots::figure::xy().line(time, energy);
    fig.show();
}
```

The figure does not know who draws it, so the same one also goes to Plotly:

```cpp
#include "plots/plotly.h"

plots::plotly::show(fig);                          // open it in the browser
plots::plotly::save(fig, "energy.html", "output"); // or write the page to a file
```

A program that links both can use the same call for either one. A window or browser tab holds only the plot
until you ask for more:

```cpp
#include "plots/backend.h"

const plots::window controls{.playback = true, .toolbar = true, .hover = true};
fig.show(controls);                                                 // ImPlot
fig.show({.backend = plots::backend::plotly, .window = controls});  // Plotly
```

The [plotting guide](doc/plotting.md) covers series, styles, axes, matrices, playback and export.

## When a call returns

- **ImPlot window:** `show()` opens a window and blocks. Your program continues when the window is closed. Call it on the main thread.
- **ImPlot picture:** `save()` opens no window. It returns once the PNG is written.
- **Plotly page:** `show()` opens the plot in the browser and returns right away, so your program keeps running. `save()` returns once the page is written.

## Build and test

You need a C++23 compiler, CMake 3.23 or newer and Conan 2. The first command installs a patched ImPlot3D and is needed only once.

```sh
conan create conan/implot3d --build=missing
conan install . --build=missing
cmake --preset conan-release -DPLOTS_GUI=ON -DPLOTS_PLOTLY=ON
cmake --build --preset conan-release --parallel
ctest --preset conan-release --output-on-failure
```

To use it in your own CMake project, add it as a subdirectory. Link `plots` to describe figures, `plots_gui` for the window and PNG files, and `plots_plotly` for the browser.

```cmake
set(PLOTS_GUI ON)    # only for plots_gui
set(PLOTS_PLOTLY ON) # only for plots_plotly
add_subdirectory(astro-plot)
target_link_libraries(my_app PRIVATE plots_gui plots_plotly)
```

## License

[MIT](LICENSE)
