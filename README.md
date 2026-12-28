# astro-plot

A C++23 plotting library for research. It draws lines, points, vector fields, reference lines and text in 2D and 3D, with playback. Plotly shows a figure in the browser and ImPlot shows the same figure in a window. Both save it as a PNG file.

```cpp
#include "plots/plotly.h"

int main()
{
    const double t[]{0, 1, 3};
    const double k[]{2, 3, 2};

    const plots::series time("Time", t, "s");
    const plots::series energy("Kinetic", k, "J");
    const auto fig = plots::figure::xy().line(time, energy);
    fig.show(); // opens in the browser
}
```

The figure does not know who draws it. A program that links both backends chooses with one word, and Plotly is
the default. A browser tab or window holds only the plot until you ask for more:

```cpp
#include "plots/backend.h"

const plots::window controls{.playback = true, .toolbar = true, .hover = true};
fig.show(controls);                                                 // Plotly
fig.show({.backend = plots::backend::implot, .window = controls});  // ImPlot

fig.save({.file = "energy", .folder = "output"});                   // Plotly, output/energy.png
fig.save({.backend = plots::backend::implot, .file = "energy"});    // ImPlot, energy.png
```

Each backend also has a namespace with the same functions. Name it once and use it everywhere:

```cpp
namespace plt = plots::plotly; // or plots::implot
plt::show(fig, controls);
plt::save(fig, {.file = "energy", .folder = "output", .window = controls});
```

The [plotting guide](doc/plotting.md) covers series, styles, axes, matrices, playback and export.

## When a call returns

- **Plotly page:** `show()` opens the plot in the browser and returns right away, so your program keeps running.
- **Plotly picture:** `save()` lets Chrome, Edge or Chromium draw the plot without opening a window. It returns once the PNG is written, after about two seconds.
- **ImPlot window:** `show()` opens a window and blocks. Your program continues when the window is closed. Call it on the main thread.
- **ImPlot picture:** `save()` opens no window. It returns once the PNG is written. A name that ends in `.html` gives the Plotly page.

## Build and test

You need a C++23 compiler, CMake 3.23 or newer and Conan 2. The first command installs a patched ImPlot3D and is needed only once.

```sh
conan create conan/implot3d --build=missing
conan install . --build=missing
cmake --preset conan-release
cmake --build --preset conan-release --parallel
ctest --preset conan-release --output-on-failure
```

To use it in a project with Conan, install the package once and require it:

```sh
conan create . --build=missing
```

```python
self.requires("astro-plot/0.1.0")   # in conanfile.py
```

```cmake
find_package(plots CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE plots_gui plots_plotly)
```

The option `astro-plot/*:with_implot=False` leaves out ImPlot, SDL and `plots_gui`.

You can also add it as a subdirectory. Your project then has to find the libraries itself. Link `plots` to describe figures, `plots_gui` for ImPlot, and `plots_plotly` for the browser. Both save PNG files.

```cmake
set(PLOTS_GUI ON)    # only for plots_gui
set(PLOTS_PLOTLY ON) # only for plots_plotly
add_subdirectory(astro-plot)
target_link_libraries(my_app PRIVATE plots_gui plots_plotly)
```

## License

[MIT](LICENSE)
