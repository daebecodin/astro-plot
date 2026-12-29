# Animation

[An orbit and its distance](../plots/animation.html){ .plot }
??? example "The program"

    ```cpp title="docs/examples/animation.cpp"
    --8<-- "docs/examples/animation.cpp"
    ```

## Display and playback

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

!!! note "The times belong to every call"

    `.animate({.seconds = 8})` alone throws, even if the figure already has a recording clock. Pass the times as well:
    `.animate({.time = time, .seconds = 8})`. Figures from astro know their times, so there `.animate()` is enough.

## Exact rules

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
