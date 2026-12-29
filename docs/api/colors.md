# Colors

[Orbit colored by speed](../plots/color.html){ .plot }
??? example "The program"

    ```cpp title="docs/examples/color.cpp"
    --8<-- "docs/examples/color.cpp"
    ```

## Color by a quantity

Use `scatter` with the same arguments as `line`, including a 2D group.
The last coordinate supplies the default color and legend name. A series can
carry its default color into any number of figures.

```cpp
const double xs[]{1, 0, -1}, ys[]{0, 1, 0}, v[]{28, 32, 30};
const plots::series x("X", xs, "au");
const auto y = plots::series("Y", ys, "au").color(plots::rgb(255, 120, 40));
const plots::series speed("Speed", v, "km/s");

auto orbit = plots::figure::xy()
    .line(x, y)
    .scatter("Samples", xs, ys).style({.marker = plots::marker::diamond, .marker_size = 5})
    .color_by(speed).colormap(plots::viridis).clim(25, 35).colorbar()
    .equal();
plots::plotly::show(orbit);
```

The path is orange. The diamonds show speed using the **Speed (km/s)** scale.
Use distinct legend names for overlaid items. RGB channels are integers from
0 through 255. Named colors include `plots::blue`, `plots::orange` and `plots::cyan`.

- `.color(plots::red)` or `.color_by(speed)` styles the last line, scatter or
  entire group in this figure. The last color choice wins. Each mapped series
  must have one finite scalar per point and share the same unit label.
- `.style({.marker = plots::marker::star, .marker_size = 5})` sets the radius in pixels and marks every visible
  sample. By default scatter shows circles and an animated line marks
  only its current endpoint.
- `.colormap()`, `.clim()` and `.colorbar()` configure the whole figure.
  Limits default to the extrema across all mapped samples, including future
  frames. Constant data gets a small interval around the value. Outliers
  use the nearest end of the palette. The bar appears only with mapped data
  and hides when the pane is too narrow.
- Both dimensions use the same ImPlot sampler. The default is `plots::viridis`.
  See [colormaps](#colormaps-and-per-point-styling) for the other presets.

## Colormaps and per-point styling

```cpp
auto stars = plots::scatter("Stars", x, y, z)
    .color_by(temperature).size_by(mass, {.small = 2, .large = 9});
auto cloud = plots::figure::xyz().scatter(stars)
    .colormap({.palette = plots::cividis, .reverse = true}).logcolor()
    .colorbar({.format = plots::scientific, .digits = 2});
```

`.colormap(plots::cividis)` is enough without `.reverse`. `.logcolor()`
requires positive scalar samples and limits. The color bar reports original
values. The available presets are:

- Continuous backend palettes — `viridis`, `plasma`, `grayscale`, `spectral`,
  `rdbu`, `hot`, `twilight`.
- Nine-stop approximations — `inferno`, `magma`, `coolwarm`, `cividis`,
  `turbo`, `blues`, `reds`, `greens`.
- Categorical — `deep`, `pastel`, `paired`.

Use `.points({.colors = ..., .fills = ..., .edges = ..., .sizes = ..., .opacity = ...})`
on a dataset or the last figure item/group. Each supplied vector must match
the sample count. Explicit point colors override the sampled palette.
Point opacity multiplies the corresponding line or marker opacity.
`.size_by(series, {.small = 2, .large = 8})` maps the field linearly to pixel radii. The values shown
are the defaults. A constant field uses their midpoint. Call it after `.points()` to retain
other overrides. Set a marker on a line to display sizes along the whole line.
