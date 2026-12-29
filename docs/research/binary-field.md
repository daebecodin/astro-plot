# Gravity around a binary

**Where does a small body near two orbiting stars get pulled?**

Two stars of equal mass circle each other once. At every point of a grid, the program adds the pull of both:

$$
\mathbf a = \sum_{i=1}^{2} \frac{G m_i\,(\mathbf r_i - \mathbf r)}{\left(|\mathbf r_i - \mathbf r|^2 + \varepsilon^2\right)^{3/2}}
$$

The units are chosen so that the total mass, the separation and G are 1. The softening $\varepsilon = 0.05$ keeps the value
finite at a star.

[Gravity of a circular binary](../plots/binary_field.html){ .plot .tall }

## What the figure shows

- **Far away**, the arrows point to the center and hardly change. The binary acts almost like a single star.
- **Between the stars**, the arrows turn quickly, and the pull vanishes in the middle.
- **The colors** use a log scale, because the strength differs by a factor of about 370 between the corners and the stars.

This is the force at a fixed point in a frame that does not rotate. A body that moves with the stars also feels the
rotation, so its balance points, the Lagrange points, are in other places.

## How it is drawn

The vectors hold all arrows of the first moment, then all of the second one, and so on. With a `.time`, the field plays on
its own.

??? example "The program"

    ```cpp title="docs/examples/binary_field.cpp"
    --8<-- "docs/examples/binary_field.cpp"
    ```
