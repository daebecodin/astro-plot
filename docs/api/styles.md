# Styles

[Patterns and markers](../plots/styles.html){ .plot }
??? example "The program"

    ```cpp title="docs/examples/styles.cpp"
    --8<-- "docs/examples/styles.cpp"
    ```

## Reusable styles

A [style](https://github.com/daebecodin/astro-plot/blob/main/include/plots/config/style.h) is a list of named fields, as in `{.color = plots::red, .width = 4}`.
Leave out what should stay as it is, and keep the rest in the order of the table in that file. Pass it as the last
argument to a series, line or scatter, or name it once and reuse it. The final coordinate supplies the default style.
A dataset can override individual properties, and a figure can override them
again without changing the original. Numerical buffers stay shared.

```cpp
const double t[]{0, 1, 2}, a[]{2, 4, 3}, b[]{3, 2, 1};
const plots::style reference{
    .color = plots::rgb(70, 90, 140),
    .width = 2,
    .opacity = 0.8f,
    .marker = plots::marker::down,
    .marker_size = 5,
    .marker_fill = plots::black,
    .marker_edge = plots::black,
};

const plots::series time("Time", t, "s");
const plots::series ref("Reference", a, "J", reference);
const plots::series run("Run", b, "J", reference);
const auto energy = plots::group("Energy", {ref, run});
auto fig = plots::figure::xy().line(time, energy);
```

Both curves have black downward triangles. Omit the unit for dimensionless
data, as in `plots::series("Mercury", eccentricity, reference)`. For a single
curve, `.line(time, run, reference)` also accepts the style directly. Use
`.style(overrides)` to change the last item or group after adding it.
To keep each group member's original color, apply a style that only sets width,
opacity or marker properties. A fixed stroke color replaces an earlier scalar
mapping. A separate marker color overrides the mapping for markers only.

### Stroke presets and marker controls

```cpp
const plots::style observations{
    .color = plots::black,
    .width = 2,
    .pattern = plots::pattern::dashed,
    .marker = plots::marker::diamond,
    .marker_size = 5,
    .marker_fill = plots::white,
    .marker_edge = plots::black,
    .marker_width = 1.5f,
    .marker_opacity = .9f,
    .marker_every = 10,
    .marker_offset = 2,
};
```

Pass this style as the final argument of a line to draw a dashed black curve
with white diamonds at samples 2, 12, 22 and so on. Indices start at zero.
The stroke still connects every sample. The same style on a scatter dataset
draws just the diamonds.

Choose a [preset](https://github.com/daebecodin/astro-plot/blob/main/include/plots/config/pattern.h) with `.pattern(plots::pattern::dashed)`.
The API accepts only the enum. The renderer measures distances in projected
pixels, including on logarithmic axes and rotated 3D views. Phase continues
across vertices and resets at a nonfinite projected point.

| Preset | Appearance |
|---|---|
| `solid` | Continuous stroke (default) |
| `none` | Suppress the stroke, leaving configured markers |
| `dashed`, `short_dash`, `long_dash` | Standard, shorter or longer dashes |
| `dotted` | Repeated short marks |
| `dashdot`, `dashdotdot` | A dash followed by one or two dots |
| `dense_dash`, `dense_dot` | Narrower gaps |
| `loose_dash`, `loose_dot` | Wider gaps |

Choose a [marker](https://github.com/daebecodin/astro-plot/blob/main/include/plots/config/marker.h) in either dimension.

- Closed shapes include `circle`, `square`, `diamond`, `up`, `down`, `left`,
  `right`, `star`, `pentagon` and `hexagon`. The alias `triangle` means `up`.
- Open shapes include `cross`, `plus`, `asterisk`, `vertical` and `horizontal`.
  These use the edge color and have no interior.
- `none` suppresses all markers, including animated endpoints.
- `.marker_size(r)` sets radius in pixels (default 4). `.marker_width(w)`
  sets outline thickness independently of the stroke width. Both require
  positive finite values.
- `.marker_color(c)` sets both fill and edge. Use `.marker_fill(c)` and
  `.marker_edge(c)` separately to override either. `.hollow()` suppresses
  fill until `.hollow(false)`, `.marker_fill(c)` or `.marker_color(c)`.
- `.opacity(a)` sets overall opacity. `.marker_opacity(a)` overrides it
  for markers. Both accept values from 0 (transparent) to 1 (opaque).
- `.marker_every(n)` requires a positive integer. `.marker_offset(i)`
  requires a nonnegative integer. The selection uses the original sample
  indices during playback. A starting index past the playhead draws no markers.
- By default an animated line shows one circle at its current endpoint,
  inheriting the line color or the scalar color at that sample. Explicit
  marker shapes or sampling controls switch to historical markers. Setting
  the marker size or color alone keeps the single endpoint.

All 3D markers use ImPlot3D's native box clipping and depth sorting. The
local Conan patch adds the star, pentagon, hexagon and vertical and horizontal
ticks to that renderer. Marker size stays in screen pixels as the view rotates.
In 2D, the three additional polygons use the same drawing code as the legend.

The legend shows each dataset's stroke and marker. Click a row to toggle
visibility in that pane. Hidden entries are crossed out. Scroll long
lists and hover a clipped label to see the full name. Very small cells
hide the legend to preserve drawing space.
