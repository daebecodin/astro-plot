# Your first figure

This page builds one figure step by step. The examples leave out two lines:

```cpp
#include "plots/plotly.h"
using namespace plots;   // in a .cpp file, not in a header
```

## Name the numbers

A `series` holds numbers, a name and a unit. A `group` puts several of them on one axis:

```cpp
const series time("Time", t, "s");
const series kinetic("Kinetic", k, "J");
const series potential("Potential", u, "J");
const auto energy = group("Energy", {kinetic, potential});
```

The unit is only a label. It does not convert your numbers. It does stop you from putting joules and meters on the same
axis by accident.

## Draw them

A plot reads like the equation it shows. For y = f(x), write `line(x, y)`:

```cpp
const auto fig = figure::xy().line(time, energy);
```

[Energy vs Time](../plots/energy.html){ .plot }
??? example "The program"

    ```cpp title="docs/examples/energy.cpp"
    --8<-- "docs/examples/energy.cpp"
    ```

Nobody typed "Energy vs Time" or "Energy (J)". Both come from the names.

## Show or save it

```cpp
fig.show();                                                           // opens the browser
plotly::save(fig, {.file = "energy", .folder = "output"});            // output/energy.png
plotly::save(fig, {.file = "energy.html", .folder = "output"});       // the interactive page
```

[Show and save](../api/show-and-save.md) lists all options.

## Where to go from here

- [Data](../api/data.md) explains series, groups and plain arrays.
- [Styles](../api/styles.md) and [Colors](../api/colors.md) change the look.
- [Axes](../api/axes.md) covers limits, log scales, reference lines and ticks.
- [Vector fields](../api/vector-fields.md), [3D figures](../api/space.md) and [Animation](../api/animation.md) go further.
- [Layouts](../api/layouts.md) puts several figures in one window.
