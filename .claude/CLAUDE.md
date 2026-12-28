# Programming principles for astro-plot

How to write and change code in this library. The rules come from astro. This file stands alone, so
change it in the same commit when a rule changes. How to use the library is in `doc/plotting.md`.

## What matters most, in order

1. **Correct plots.** A figure shows exactly the numbers it was given. Never change how data, scales or
   units are drawn without the user's confirmation.
2. **The same figure in both backends.** Plotly and ImPlot show the same data, ranges, colors and labels.
3. **Drawing speed.** ImPlot draws every frame again, and recordings are large. Keep those loops fast.
4. **Easy to read.** A reader should understand a function without opening another file.
5. **Modern C++.** C++20/23 is welcome wherever it helps point 4 and costs nothing at run time.

When two of these conflict, the higher one wins.

## Writing code

- **Every feature needs a reason.** Use a modern feature only where the code becomes easier to read.
  Keep a plain loop when it is just as clear. Never apply a feature everywhere for its own sake.
- **Two ways to reach members, and no third.**
  - Structured binding: the code uses every part, or the parts have no useful names (pairs, tuples, arrays).
    Bind with `const auto &` to read, `auto &` to update, and by value for a small returned view.
  - Member access: the code uses only some fields. `.` on an object, `->` through a pointer or optional.
- **One job per function.** Aim for 5 to 8 lines of logic. Split a function that does several things, or
  whose conditions need a comment. Prefer a free function when public access is enough.
- **Name calculations.** A formula goes into a named function, unless rounding or speed is a clear reason
  not to.
- **Name numbers.** No magic numbers. Use a constant or a small struct of related values. Constants that
  several files use live in one file as `inline constexpr`. A constant with one user stays beside its code.
- **Say it once.** Before writing a helper, search for one that already does the job. Before sharing two
  similar pieces of code, check that they mean the same thing and not only look alike.
- **Follow the existing structure.** New code copies the layout, names and comments of the closest code that
  is already here.

## Loops and lists

- Use `enumerate` from `detail/range_views.h` when a loop needs the position and the element. Do not use
  `std::views::enumerate`: Clang 22 and Apple Clang 17 do not have it.
- Use `to_vector(range, change)` when a loop only converts elements and appends them. Keep a loop when it
  fills several lists, can stop early or builds JSON.
- Use `std::optional::transform` when a function only changes a value that may be missing.

## Public functions

- Keep the public API small.
- Every public call exists for both backends. If one cannot draw something, it throws and names the setting.
  Nothing goes missing silently.
- A name says everything that a call does. A function that does two things says so.
- Never ask the caller for something that an argument already knows.
- Make clear who owns data and how long a view stays valid. Use `std::span` and lazy views to borrow.

## Errors

- Check inputs early, when the figure is built, and say in the message what was wrong.
- Check a precondition with `throw_if(problem, "message")`. Keep an `if` when the message is built at run
  time.
- In the Plotly backend, `reject_used` reports settings that Plotly cannot draw.
- The library throws. The program that uses it decides what to do about it.

## Style

- Format with clang-format: `{BasedOnStyle: Microsoft, ColumnLimit: 120}`. Put braces around every body.
- Document code with Doxygen comments. Explain why, not what the line already says.
- Write a `std::size_t` literal as `0uz` where the type matters. Convert an enum with `std::to_underlying`.
- Examples use only the public API, a `main()` without parameters and no error handling.

## Structure

- `include/plots/` is the public API. It is header-only and uses only the standard library. Each header
  includes everything it needs.
- `backend/*.h` holds what both backends share, such as ranges, palettes and dashes. It includes neither
  ImGui nor Plotly code.
- `backend/implot/` and `backend/plotly/` do not include each other's private headers.
- Nothing here may depend on astro. Its code lives in the namespace `plots`.
- Some code uses names inside Plotly that are not public. Its comments say so. Check each of them when
  `script_version` changes.

## Numbers

- Keep a formula whole when it moves. Splitting it across functions or statements can change the last bit
  of the result.
- Check for overflow and lost digits before a number changes its type. ImGui and Plotly's packed arrays use
  `float`.
- Data can contain NaN and infinity. A gap stays a gap, and ranges ignore both.
- Measure before claiming that something is faster, slower or free.

## Changing code

- **Bug:** write a test that fails, then fix it.
- **Tests:** use GoogleTest. Test each rule once and extend an existing test before adding one.
- **Refactor:** results stay identical. Compare the JSON, the pages and the ImPlot images of many figures
  with the previous code, not only the tests.
- **Public API:** show the exact signatures and wait for confirmation before editing. Put these changes in
  their own commit, and update every example, test and document with them.
- **Compilers:** the code must build with Clang 23, Clang 20, Apple Clang 17 and GCC 16.
- **Check the check.** Before trusting a comparison, make sure it runs the code that changed. "Identical"
  means nothing if the program never calls it.
- **Look for the opposite too.** After finding where a rule applies, find where it does not, and
  reconsider the rejected places at the end.

## Working with the user

- Work in small batches: one commit per batch with a detailed message, then report and wait for the go.
- Push only when asked.
- Never credit Claude in commits or pull requests.
- Report what was left alone and why, what was not tested, and what turned out to be wrong.
- The user is learning modern C++. Explain a feature with a short example from this code.
