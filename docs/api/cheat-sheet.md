# Cheat sheet

With `using namespace plots;`, as above.

**Start a figure**

| Call | Result |
|---|---|
| `figure::xy()` | A 2D figure |
| `figure::xyz()` | A 3D figure |
| `figure::xyz({.elevation = 30, .azimuth = 45})` | A 3D figure seen from this side, in degrees |

**Add data**

| Call | Draws |
|---|---|
| `.line(x, y)` · `.line("A", x, y)` | A line |
| `.scatter(x, y)` | Points |
| `.quiver({.label = "F", .x = x, .y = y, .u = u, .v = v})` | Arrows |
| `.hline({.at = 1})` · `.vline({.at = 2})` | A reference line, in 2D |
| `.xyplane({.at = 0})` | A reference plane, in 3D |
| `.annotate({.text = "Here", .x = 1, .y = 2})` | Text |
| `.inset(small)` | A figure inside this one |

**Change the look of the last item**

| Call | Effect |
|---|---|
| `.style({.color = red, .width = 2})` | Color, width, pattern, markers and opacity |
| `.color_by(series)` | Color by a value |
| `.size_by(series)` | Marker size by a value |

**Set up the figure**

| Call | Effect |
|---|---|
| `.title("...")` · `.xlabel("...")` | Text |
| `.xlim(0, 10)` | A fixed range |
| `.logx()` · `.loglog()` · `.symlogx()` | Scale. Symlog works only in ImPlot so far |
| `.equal()` | The same scale on every axis |
| `.xticks({.at = {0, 1}, .labels = {"Start", "End"}})` | Your own ticks |
| `.xformat({.format = fixed, .digits = 1})` | The number format |
| `.colormap(plasma)` · `.clim(0, 1)` · `.logcolor()` · `.colorbar()` | The color scale |
| `.grid(false)` · `.ticks(false)` · `.legend(false)` | Hide a part |
| `.animate({.time = t, .seconds = 8})` | Play it |
| `.focus({.label = "A", .radius = 2})` | Follow a moving point. Works only in ImPlot so far |

Calls that start with `x` also exist for `y`, and for `z` in 3D.

**Arrange several**

| Call | Effect |
|---|---|
| `matrix({a, b, c})` | Arrange them automatically |
| `matrix({{a}, {b, c}})` | Choose the rows |
| `.sharex()` · `.sharey()` | Zoom and move together |
| `.legend()` | One legend for all |

---
