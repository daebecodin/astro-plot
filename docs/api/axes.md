# Axes, notes and reference lines

[Error of two integration rules](../plots/axes.html){ .plot }
??? example "The program"

    ```cpp title="docs/examples/axes.cpp"
    --8<-- "docs/examples/axes.cpp"
    ```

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

## Reference lines, scales and numeric ticks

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

## Annotations

`annotate({.text = "Here", .x = 1, .y = 2})` writes text at a point, with `.z` in 3D. `.from` and `.until`
restrict when it appears, and `.style` changes its look. Name a [`plots::note`](https://github.com/daebecodin/astro-plot/blob/main/include/plots/primitives/note.h)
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
- [Text styles](https://github.com/daebecodin/astro-plot/blob/main/include/plots/config/text_style.h) use the text color and size of the window by
  default. Opacity applies to the whole annotation. Offsets are screen pixels
  from the anchor to the nearest box edge. The default is 10 right and 10 up.
  Zero centers the box along that axis. An arrow points back to the anchor
  when the offset is nonzero.
- Text stays upright by default and draws over geometry. The renderer clips to each pane
  and checks explicit axis limits and endpoint focus. ImPlot3D 0.5 does not
  expose live axis ranges, so a point outside a manually zoomed or auto-fitted
  3D box can still show its label if it projects inside the pane.
