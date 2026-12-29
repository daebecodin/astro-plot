# Layouts

[Shared axis, shared legend and an inset](../plots/layout.html){ .plot .tall }
??? example "The program"

    ```cpp title="docs/examples/layout.cpp"
    --8<-- "docs/examples/layout.cpp"
    ```

## Figures and matrices

Use `auto` to keep the builder type while adding curves. The compiler checks
that `figure::xy()` gets two coordinates and `figure::xyz()` gets three, for
both raw and named inputs. The builder checks array lengths at runtime.
Storing a finished builder as `plots::figure` preserves the plotted data and
exposes the read-only figure interface for display and mixed grids.

A **figure** is one graph. Add lines or scatter points to overlay measurements.
A **matrix** arranges figures in a window. Each figure occupies a **pane**.
The renderer handles pane sizing and placement internally.

```cpp
auto dashboard = plots::matrix({trajectory, eccentricity, inclination});
dashboard.show();
```

With three figures, the first fills the left two thirds and the other two
stack on the right. Other flat lists use a near-square grid in reading order.
Adding a figure to a flat list recalculates the arrangement.

To choose the rows, put each row in braces. Rows have equal height. Figures
within each row divide its width evenly.

```cpp
auto dashboard = plots::matrix({
    {trajectory},
    {eccentricity, inclination},
    {energy, momentum, runtime}
}).spacing(8);
```

For a fixed grid, specify the rows and columns. The following leaves one
empty cell at the bottom right. Use `.at(row, column)` or `[row, column]` for zero-based lookup.

```cpp
auto dashboard = plots::matrix(2, 2);
dashboard.add(trajectory).add(eccentricity).add(inclination);
```

The same constructor accepts a vector as its last argument. A fixed grid
rejects additions beyond its capacity. Adding to a nested layout extends
the last row. A matrix must contain a figure before it can be displayed.

## Insets

```cpp
const auto closest = plots::figure::xy().line("Closest point", x, y)
    .xlim(1.3, 1.55).ylim(-.4, .4).legend(false);
auto orbit = plots::figure::xy().line("Orbit", x, y)
    .inset(closest, {.position = plots::position::bottom_left, .share = .4});
```

- `.inset(figure, options)` draws a small figure inside another one. Without options, it sits in the top right
  corner and covers 35 % of the width and the height. A figure can have several.
- An inset is a complete figure with its own limits, legend and mouse input. It can be 2D or 3D.
- An inset does not take part in the shared axes and the shared legend of a matrix.
- To play an inset, give it its own `.animate()`. It then follows the same play button.
- The legend moves to another corner if an inset takes its place. A shared legend stays where it is.
- Plotly draws every 3D plot in front of the flat ones, so a 2D inset in a 3D plot works only in ImPlot.

## Shared axes and legends

```cpp
auto evolution = plots::matrix({
    {eccentricity},
    {inclination}
}).sharex().legend();
```

- `.sharex()` and `.sharey()` link the corresponding 2D axis across the
  matrix. Pan or zoom one graph to navigate the others. The initial range
  covers all samples, including future animation frames. An explicit limit
  locks that axis across the linked figures. 3D cameras stay independent.
- Linked axes require compatible unit labels, scales and explicit limits.
  Endpoint focus and equal aspect set their own ranges and cannot be combined
  with linked 2D axes.
- `.legend()` displays a single legend. A click toggles every series with
  the same label. Its first occurrence supplies the swatch. Reuse a style
  for each body to keep its appearance consistent across figures.
- `.spacing` sets both horizontal and vertical gaps, in pixels.

## Legends and themes

```cpp
const plots::legend key{
    .position = plots::bottom_left,
    .horizontal = true,
    .padding = 6,
    .spacing = 8,
    .size = 14,
};
fig.legend(key).grid();
constexpr plots::theme midnight{.window = {12, 15, 22}, .plot = {17, 20, 27}};
plots::plotly::show(fig, {.toolbar = true, .theme = midnight});
```

Use `matrix.legend(key)` for one shared legend. Positions cover the corners, edge centers and center.
`.background` and `.border` color the box. `.interactive = false` and `.highlight = false` turn off
the click and the highlight under the mouse.

The theme includes plot, axis, text, legend, control and tooltip colors,
an eight-color series cycle, padding, spacing, border thickness and rounding.
Series colors and explicit point overrides take precedence over the cycle.
