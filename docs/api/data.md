# Data

[Energy vs Time](../plots/energy.html){ .plot }
??? example "The program"

    ```cpp title="docs/examples/energy.cpp"
    --8<-- "docs/examples/energy.cpp"
    ```

## Read a plot like an equation

For y = f(x), pass the independent coordinate first. Use `(x, y)` for 2D and
`(x, y, z)` for 3D. For example, `line("Energy error", runtime, error)` places
elapsed wall seconds on x and energy error on y. Parametric paths preserve
sample order even when x repeats or decreases.

## Series and groups

A [series](https://github.com/daebecodin/astro-plot/blob/main/include/plots/data/series.h) owns one sequence of numbers, a name and an
optional unit symbol. Copies share immutable numerical storage. A [group](https://github.com/daebecodin/astro-plot/blob/main/include/plots/data/group.h)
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

## Independently sampled lines and scatter

Each integrator can produce a different number of benchmark results. Construct
each [line](https://github.com/daebecodin/astro-plot/blob/main/include/plots/primitives/line.h) with its own coordinates, then group the lines.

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
dataset in one dimension. To mix lines and [scatter](https://github.com/daebecodin/astro-plot/blob/main/include/plots/primitives/scatter.h), add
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
