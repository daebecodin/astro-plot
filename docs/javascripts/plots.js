// Show every link with the class "plot" as the interactive page that it points to.
// Without JavaScript, or on GitHub, it stays an ordinary link.
document$.subscribe(() => {
    for (const link of document.querySelectorAll("a.plot")) {
        const frame = document.createElement("iframe");
        frame.src = link.href;
        frame.title = link.textContent;
        frame.loading = "lazy";

        const full = document.createElement("a");
        full.href = link.href;
        full.target = "_blank";
        full.textContent = "Open full size";

        const figure = document.createElement("figure");
        figure.className = link.className;
        figure.append(frame, full);
        link.replaceWith(figure);
    }
});
