# 3D figures

[Inclined orbit](../plots/space.html){ .plot }
??? example "The program"

    ```cpp title="docs/examples/space.cpp"
    --8<-- "docs/examples/space.cpp"
    ```

## 3D view controls

Pass a `plots::view` in degrees to set the initial orientation. Both angles must
be finite. The default is 22.5° elevation and −45° azimuth. Both backends open from the
same side and draw without perspective, so closer parts are not larger.

```cpp
auto orbit = plots::figure::xyz({.elevation = 30, .azimuth = 45});
auto standard = plots::figure::xyz();
```

Each pane keeps its own live angles, even when two panes show the same figure.
Rotation leaves the XYZ samples and the figure’s `initial_view()` unchanged.

| Input over a 3D pane | Effect |
|---|---|
| Left / Right | Decrease / increase azimuth |
| Up / Down | Increase / decrease elevation |
| Right-button drag | Rotate from the current orientation |
| Two-finger press and drag | Rotate when the trackpad sends a secondary click |
| Wheel or two-finger scroll | Zoom the unlocked axes |
| R or double right-click | Restore the initial orientation and refit unlocked axes |

Hold an arrow key for continuous rotation. Active controls and text editors
keep keyboard input. Manual zoom pauses automatic fitting for that pane while
playback continues. Reset resumes automatic fitting for animated figures and
figures using `.fit()`. Explicit limits and the radius set by `.focus()` stay fixed.

## Rotated text and reference planes

`.angle` in a `plots::text_style` rotates an annotation counterclockwise
around the end of its offset. Plain text uses the selected font's glyphs.

```cpp
const plots::style plane{.color = plots::blue, .opacity = .15f};
auto orbit = plots::figure::xyz().line("Orbit", x, y, z).xyplane({.at = 0, .style = plane});
```

`.xyplane({.at = z})`, `.xzplane({.at = y})` and `.yzplane({.at = x})` draw translucent 3D quads
with native depth sorting. They span explicit axis limits or the dataset
extent and follow the endpoint focus box when enabled. Zooming does not
extend a plane beyond those bounds. Planes do not affect fitting.
