# Research with astro-plot

These pages start from a question and end with a figure that answers it. They need only this library and a few lines of
C++, so you can use them as templates.

| Question | Page |
|---|---|
| Which motions of a pendulum are possible? | [Phase portrait of a pendulum](pendulum.md) |
| Does my integrator have the order that I expect? | [Order of an integration method](convergence.md) |
| How does gravity act around two moving stars? | [Gravity around a binary](binary-field.md) |

Studies with full N-body simulations are in the documentation of [astro](https://daebecodin.github.io/astro/).

## From a question to a figure

1. **Decide what the axes mean** before you write code. Put what you choose on x and what you measure on y.
2. **Compute plain numbers.** The library takes arrays and vectors, so the calculation stays separate.
3. **Name them with units.** The labels are then right without extra work.
4. **Add what you expect**, such as a reference line. A figure is easier to judge next to a prediction.
5. **Save the page and the program together**, so that you can repeat the figure later.
