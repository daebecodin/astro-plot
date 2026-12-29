# Roadmap

## Planned features

- [ ] Plotly: `focus()` and symlog axes.
- [ ] Accept already configured solver instances in `astro::bench`. Define how to reset solver state and preserve controller settings between trials.
- [ ] Equation rendering, including Greek symbols, subscripts, superscripts,
  fractions and roots. Evaluate full LaTeX support separately.
- [ ] Custom overlays beyond the built-in nearest-point connector.
- [ ] Additional named theme presets once their colors have been chosen.
- [ ] Buffered HDF5 playback and comparisons across saved runs.
- [ ] Live unit switching and selection across panes, including linked 3D cameras.
- [ ] Dedicated particle rendering, snapshots and bounded trails.
- [ ] Persist benchmark wall traces and reproducibility metadata separately from trajectories.
- [ ] Advanced research diagnostics, including phase drift and body-count scaling.
- [ ] Additional numeric export formats and vector graphics.
- [ ] Shaded regions and uncertainty bands.
- [ ] Error bars.
- [ ] Histograms and distributions.
- [ ] Heatmaps and density plots.

## Figures to try

- **From data Astro already records** — particle snapshots, coordinate and velocity
  histories, pair separation with the closest approach, phase space such as x–vx,
  energy against angular momentum, step-size histograms, and markers for periapsis
  and apoapsis.
- **Clusters** — virial ratio, half-mass and Lagrangian radii, density and velocity
  dispersion profiles, and distributions of speed, binding energy and eccentricity.
- **Planets** — semi-major axis against eccentricity or inclination, period ratios,
  resonance angles, sky-plane positions, line-of-sight velocity and transit times.
- **Stability** — Poincaré sections, power spectra and escape-time maps. A MEGNO map
  needs variational equations first.
- **Restricted three-body problem** — effective potential, Lagrange points,
  zero-velocity curves and drift of the Jacobi constant.
- **Solvers** — phase and period error, runtime and memory against body count, and
  Barnes–Hut force error against the opening angle.
- **3D** — force and velocity arrows, potential surfaces and octree cells.
- **SPH** — density, pressure and temperature fields, once Astro has a fluid model.

## Later interaction extensions

These signatures are proposals and do not exist yet.

```cpp
// Future controls of an open plot, with zero-based cells in reading order.
void focus(std::size_t cell, std::string_view label, double radius);
void clear_focus(std::size_t cell);
void seek(double elapsed_seconds);
```

Runtime focus would change the selected series index and axis bounds. It must
leave the stored measurements and the solver untouched.
