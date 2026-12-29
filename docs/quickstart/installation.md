# Installation

## Requirements

You need a **C++23** compiler, CMake 3.23 or newer and Conan 2.

| Compiler | Status, on macOS |
|---|---|
| Clang 23 | Builds and passes all tests |
| Clang 22, Apple Clang 17, GCC 16 | The code compiles, but the tests have not run |

GCC on macOS can't build the ImPlot window, because SDL needs Clang there. Saving a PNG with Plotly needs Chrome, Edge
or Chromium. Plotly pages load Plotly from the internet, unless you
[put it in the same folder](../api/show-and-save.md#plotly-pages).

---

## Install and link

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

## Build and test the library

You need a C++23 compiler, CMake 3.23 or newer and Conan 2. The window uses SDL 3.4.16, Dear ImGui
1.92.9b, ImPlot 1.1 and a patched ImPlot3D 0.5. ImPlot pins this Dear ImGui release.

Build the ImPlot3D recipe once, and again whenever the recipe or its
[marker patch](https://github.com/daebecodin/astro-plot/blob/main/conan/implot3d/patches/extended-markers.patch) changes. It checks the release
archive, applies the patch and installs the library. The other packages come from ConanCenter.

```sh
conan create conan/implot3d --build=missing
conan install . --build=missing
cmake --preset conan-release
cmake --build --preset conan-release --parallel
ctest --preset conan-release --output-on-failure
./build/Release/tests/plots_example                # opens a window
```

Add `-o "&:with_implot=False"` to `conan install` to build and test without a window. The
window part includes the page writer, because it also saves `.html` files. GCC on macOS cannot build the window,
because SDL needs Clang there.

The code has four parts. Each backend uses the first two. ImPlot also calls `plots::plotly::save()` for `.html` files:

| Folder | Content |
| --- | --- |
| [include/plots](https://github.com/daebecodin/astro-plot/tree/main/include/plots) | Figures, data and options. Nothing here knows who draws them. |
| [backend](https://github.com/daebecodin/astro-plot/tree/main/backend) | What both backends need, such as dash lengths, palettes and axis ranges |
| [backend/implot](https://github.com/daebecodin/astro-plot/tree/main/backend/implot) | The SDL window and its pictures (`plots_gui`) |
| [backend/plotly](https://github.com/daebecodin/astro-plot/tree/main/backend/plotly) | The pages for the browser and their pictures (`plots_plotly`) |

The private [SDL renderer](https://github.com/daebecodin/astro-plot/blob/main/backend/implot/sdl_renderer.cpp) handles window creation,
events, display scaling, presentation and shutdown. [window.cpp](https://github.com/daebecodin/astro-plot/blob/main/backend/implot/window.cpp)
owns the GUI contexts and event loop. [render.cpp](https://github.com/daebecodin/astro-plot/blob/main/backend/implot/render.cpp) draws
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
