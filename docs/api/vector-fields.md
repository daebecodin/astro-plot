# Vector fields

[Gravity of a circular binary](../plots/binary_field.html){ .plot }
??? example "The program"

    ```cpp title="docs/examples/binary_field.cpp"
    --8<-- "docs/examples/binary_field.cpp"
    ```

## Draw arrows

`quiver()` draws an arrow at every point, such as the pull of gravity around moving bodies. Pass the
time first and the arrows play on their own:

```cpp
std::vector<vec2> points, pull;   // any container whose elements have x and y, and z in 3D
std::vector<double> strength;     // one value per vector
// ... fill them with your data

auto fig = plots::figure::xy()
    .quiver({.label = "Gravity", .time = time, .positions = points, .vectors = pull})
    .color_by({"Acceleration", strength}).logcolor().colorbar()
    .line("A", xa, ya)
    .equal();
```

| Data | 2D | 3D |
|---|---|---|
| Containers of points | `.positions`, `.vectors` | the same fields |
| One array per axis | `.x`, `.y`, `.u`, `.v` | `.x`, `.y`, `.z`, `.u`, `.v`, `.w` |
| Changing with time | also `.time` | also `.time` |

- **Order:** `.vectors` holds every arrow of the first time step, then every arrow of the second one,
  and so on. Give the points once if they do not move, and otherwise in the same order.
- **Containers or arrays:** both end up in the same storage, so playback is equally fast. A
  container is copied once while the figure is built. Named series are shared without a copy.
- **Playback:** the time starts it, and `.animate({.time = time, .seconds = 8})` changes the duration. Lines in the
  figure need one sample per time step. A field without a time stands still while the lines play.
- **Length:** all arrows are equally long and show only the direction. Use `.color_by()` for the
  strength. `.length = plots::arrow_length::proportional` shows it as length, and `.longest = 0.5` sets
  the longest arrow in axis units.
- **Missing arrows:** a zero or NaN vector draws nothing, and its color value is ignored.
- **Limits:** the axes must be linear and should share a unit. Markers, dashes, `.points()`,
  `.size_by()` and `.tooltip()` do not apply to arrows. ImPlot draws up to 4095 arrows in a 3D
  figure, and fewer next to long lines.
