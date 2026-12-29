# Phase portrait of a pendulum

**Which motions of a pendulum are possible, and what separates them?**

A pendulum with angle $\theta$ follows $\ddot\theta = -\sin\theta$, if time is measured in units of $\sqrt{l/g}$. Its state is a
point: the angle on x and the angular velocity $\omega$ on y. The arrows show where each state moves next.

[Phase portrait of a pendulum](../plots/pendulum.html){ .plot .tall }

## What the figure shows

- **Closed curves** are swings. A small swing is nearly a circle, as for a spring. A large one is stretched, because the
  pendulum spends more time near its turning points.
- **Open curves** above and below are rotations. The pendulum has enough energy to go over the top.
- **The dashed curve** is the border, called the separatrix. The energy
  $E = \omega^2/2 - \cos\theta$ is 1 there, which gives $\omega = \pm 2\cos(\theta/2)$.

The swing from 2.8 rad runs close to the separatrix but never crosses it. This is a useful check: the curve comes from an
integrator and the border from a formula.

## How it is drawn

`quiver` draws the flow, and each `line` adds one orbit on top. All arrows have the same length and show only the
direction, so slow regions stay readable.

??? example "The program"

    ```cpp title="docs/examples/pendulum.cpp"
    --8<-- "docs/examples/pendulum.cpp"
    ```
