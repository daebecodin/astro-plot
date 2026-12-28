# astro-plot

A C++23 plotting library for research. It draws lines, points, reference lines and text in 2D and 3D, with playback, an interactive window and PNG export.

```cpp
#include "plots/implot.h"

int main()
{
    const double t[]{0, 1, 3};
    const double k[]{2, 3, 2};

    const plots::series time("Time", t, "s");
    const plots::series energy("Kinetic", k, "J");
    plots::figure::xy().line(time, energy).show();
}
```

The [plotting guide](doc/plotting.md) covers series, styles, axes, matrices, playback and export.

## When a call returns

- **ImPlot window:** `show()` opens a window and blocks. Your program continues when the window is closed. Call it on the main thread.
- **ImPlot picture:** `save()` opens no window. It returns once the PNG is written.
- **Plotly (planned):** `show()` will open the plot in the browser and return right away, so your program keeps running.

## Build and test

You need a C++23 compiler, CMake 3.23 or newer and Conan 2. The first command installs a patched ImPlot3D and is needed only once.

```sh
conan create conan/implot3d --build=missing
conan install . --build=missing
cmake --preset conan-release -DPLOTS_GUI=ON
cmake --build --preset conan-release --parallel
ctest --preset conan-release --output-on-failure
```

To use it in your own CMake project, add it as a subdirectory. Link `plots` to describe figures, or `plots_gui` to show and save them as well.

```cmake
set(PLOTS_GUI ON) # only for plots_gui
add_subdirectory(astro-plot)
target_link_libraries(my_app PRIVATE plots_gui)
```

## License

[MIT](LICENSE)
