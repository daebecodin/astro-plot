# API documentation

Everything is in the namespace `plots`. A figure is built from calls that each add one thing, so you read it from top to
bottom:

```cpp
auto fig = figure::xy()                   // what kind of figure
    .line(time, energy)                   // what to draw
    .style({.width = 2})                  // how the last item looks
    .logy().ylabel("Energy (J)")          // the axes
    .animate({.time = time});             // playback
fig.show({.playback = true});             // the window around it
```

| Topic | Main calls |
|---|---|
| [Data](data.md) | `series`, `group`, `line`, `scatter` |
| [Styles](styles.md) | `style`, `pattern`, `marker` |
| [Colors](colors.md) | `color_by`, `colormap`, `colorbar`, `size_by` |
| [Axes](axes.md) | `xlim`, `loglog`, `equal`, `hline`, `annotate`, `xticks` |
| [Vector fields](vector-fields.md) | `quiver` |
| [3D figures](space.md) | `figure::xyz`, `xyplane`, `box_scale` |
| [Animation](animation.md) | `animate`, `focus` |
| [Layouts](layouts.md) | `matrix`, `sharex`, `legend`, `inset` |
| [Show and save](show-and-save.md) | `show`, `save`, `window`, `theme` |

## Four objects hold all settings

| Object | Holds | Example |
|---|---|---|
| `plots::style` | The look of the data | width, dashes, markers, opacity |
| `plots::figure` | One plot and what is written around it | title, limits, `.grid()`, `.ticks()`, `.legend()` |
| `plots::matrix` | The arrangement of several figures | shared axes, one common legend, spacing |
| `plots::window` | The window or browser tab | zoom, toolbar, play button, theme |

## Errors

A wrong input throws while you build the figure, and the message says what was wrong. A backend that cannot draw a
setting throws `std::invalid_argument` and names it, such as "Not supported by plotly yet: symlog axes".
