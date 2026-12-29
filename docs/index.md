# Welcome to astro-plot

astro-plot is a **C++23** plotting library for research. You describe a figure once, then show it in the browser with
Plotly or in a window with ImPlot. It draws lines, points and vector fields in 2D and 3D, with animation.

[Gravity of a circular binary](plots/binary_field.html){ .plot }

*Drag to move the plot, turn the wheel to zoom and double-click to reset. Every plot on this site is the real output of
a program. [This one](research/binary-field.md) has about 70 lines.*

## A first plot

Give your numbers a name and a unit. The title, the axis labels and the legend then write themselves:

```cpp
#include "plots/plotly.h"

int main()
{
    using namespace plots;

    const double t[]{0, 1, 2, 3}, k[]{2, 3, 2, 1}, u[]{-5, -6, -5, -4};

    const series time("Time", t, "s");
    const series kinetic("Kinetic", k, "J");
    const series potential("Potential", u, "J");

    const auto energy = group("Energy", {kinetic, potential});
    const auto fig = figure::xy().line(time, energy);   // titled "Energy vs Time"
    fig.show();                                         // opens in the browser
}
```

## Features

- **Two backends.** Plotly makes interactive pages for the browser. ImPlot opens a fast native window. Both save PNG
  files.
- **Names and units.** Labels come from the data. Series with different units can't share an axis by accident.
- **2D and 3D.** Lines, points, arrows, reference lines and planes, and text.
- **Animation.** Play a recording, zoom and turn it while it plays, or save one moment as a picture.
- **Layouts.** Grids with shared axes and one legend, 2D and 3D side by side, and small figures inside larger ones.
- **Early errors.** Wrong sizes, mixed units and values that a log axis can't show are refused when you build the
  figure.
- **Light to include.** Figures are header-only and need only the standard library.

---

## Design

A plot should read like the equation it shows. For y = f(x), write `line(x, y)`, and in space `line(x, y, z)`. Every
call adds one thing to the figure, so you read a plot from top to bottom.

A figure holds only data and settings. It doesn't know who draws it, so the same figure works in both backends. If a
backend can't draw something, the call throws and names the setting. Nothing goes missing silently.

## Where to go next

| You want to | Read |
|---|---|
| Install the library | [Installation](quickstart/installation.md) |
| Learn it step by step | [Your first figure](quickstart/first-figure.md) |
| Look up a call | [Cheat sheet](api/cheat-sheet.md) |
| See it used in research | [Research](research/index.md) |

## Related projects

- [astro](https://daebecodin.github.io/astro/) simulates gravitational N-body systems and draws them with this library.
- [astro-units](https://daebecodin.github.io/astro-units/) gives numbers physical units and checks them.

## License

[MIT](https://github.com/daebecodin/astro-plot/blob/main/LICENSE)
