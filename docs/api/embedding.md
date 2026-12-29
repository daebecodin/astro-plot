# Plots in a web page

`save` with a name that ends in `.html` writes one complete page. You can put it into any website, blog or set of docs.

## In plain HTML

```html
<iframe src="plots/energy.html" title="Energy vs Time" loading="lazy" width="100%" height="460"></iframe>
```

The page fills the frame, so the height of the frame is the height of the plot. `loading="lazy"` waits until the reader
scrolls there, which helps on pages with many plots.

## In Zensical, as on this site

Write an ordinary link and give it the class `plot`:

```markdown
[Energy vs Time](../plots/energy.html){ .plot }
[Two rows](../plots/layout.html){ .plot .tall }
```

[plots.js](https://github.com/daebecodin/astro-plot/blob/main/docs/javascripts/plots.js) turns it into a frame. On GitHub or without JavaScript it stays a link. To
use it in your own docs, copy `plots.js` and [extra.css](https://github.com/daebecodin/astro-plot/blob/main/docs/stylesheets/extra.css), and turn on `attr_list`:

```toml
[project]
extra_css = ["stylesheets/extra.css"]
extra_javascript = ["javascripts/plots.js"]

[project.markdown_extensions]
attr_list = {}
```

## Show the program below it

The source is included from the file, so the page can never show old code:

````markdown
??? example "The program"

    ```cpp
    ;--8<-- "docs/examples/energy.cpp"
    ```
````

## Keep plots up to date

The programs are in `docs/examples`, and each one writes its pages to `docs/plots`. After a change to the library, build
and run all of them:

```sh
conan install docs/examples -of build/docs --build=missing
cmake -S docs/examples -B build/docs -DCMAKE_TOOLCHAIN_FILE=build/docs/conan_toolchain.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build/docs --target docs_plots
```

Run this from the root of the repository. The results are the same on every run, so `git diff` shows only real changes.

## Size

| Plot | Size of the page |
|---|---|
| A few lines | 5 to 50 kB |
| 289 arrows at 121 moments | 620 kB |

Plotly itself is not in the page. It loads from the internet, or from `plotly-4.4.0.min.js` in the same folder. One copy
serves all pages there.
