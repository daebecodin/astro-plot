# Order of an integration method

**Does the error fall as fast as theory says?**

A method of order $p$ has an error proportional to $h^p$, where $h$ is the step size. On log axes this is a straight line
with the slope $p$. The test problem is $\ddot x = -x$, because its exact solution $x = \cos t$ is known.

[Error after 10 s](../plots/convergence.html){ .plot }

## Result

The program measures the slope between two step sizes, 0.05 s and 0.025 s:

| Method | Expected order | Measured |
|---|---|---|
| Euler | 1 | 1.09 |
| Midpoint | 2 | 2.00 |
| RK4 | 4 | 4.00 |

Euler is still slightly off at these steps. Its error is so large that terms of higher order matter. The slope comes
closer to 1 for smaller steps.

## Use it for your own integrator

Replace one of the three functions with yours. If the slope is too small, the method usually has a wrong coefficient or
evaluates a stage at the wrong time. If the line becomes flat on the left, rounding has taken over and smaller steps do
not help.

??? example "The program"

    ```cpp title="docs/examples/convergence.cpp"
    --8<-- "docs/examples/convergence.cpp"
    ```
