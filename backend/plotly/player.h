/** @file
 * The script and controls that play an animated figure in the page.
 *
 * Plotly's own animations store a full copy of the plot for every frame. Two lines with 2,000 samples
 * would already need more than 100 MB. This page stores each recording once, and the script below cuts out
 * the part that is visible at the moment.
 */
#pragma once

#include <string_view>

namespace plots::plotly
{
/** The play button, the slider and the time below the plot. */
inline constexpr std::string_view player_controls = R"html(<div id="controls">
<button id="play"></button>
<input id="slider" type="range" min="0" max="1" step="any" value="0" aria-label="Playback">
<output id="clock"></output>
</div>
)html";

/** The heads of arrows in space have the same shape as in backend/arrowhead.h. */
inline constexpr std::string_view player_script = R"js(
const {times, seconds, clock, unit} = plot.playback;
const recorded = plot.data;

// Vectors and colors arrive as 32-bit floats in base64, in units of their largest value.
function unpack({unit, floats}) {
    const bytes = Uint8Array.from(atob(floats), character => character.charCodeAt(0));
    return Float64Array.from(new Float32Array(bytes.buffer), value => value * unit);
}
for (const {meta} of recorded) {
    if (meta?.vectors) {
        meta.vectors = meta.vectors.map(unpack);
        meta.colors = meta.colors && unpack(meta.colors);
    }
}

// Copy a range of the coordinates.
function cut(trace, begin, end) {
    const part = {x: trace.x.slice(begin, end), y: trace.y.slice(begin, end)};
    return trace.z ? {...part, z: trace.z.slice(begin, end)} : part;
}

const along = (point, direction, amount) => point.map((value, axis) => value + amount * direction[axis]);
const cross = ([a, b, c], [d, e, f]) => [b * f - c * e, c * d - a * f, a * e - b * d];
const withLength = (vector, length) => vector.map(value => value * length / Math.hypot(...vector));

// Find the arrows of one time step. One without a position or a direction is left out.
function arrowsAt({count, equal, scale, positions, vectors, colors}, step) {
    const arrows = [];
    for (let entry = step * count; entry < (step + 1) * count; ++entry) {
        const tail = positions.map(axis => axis[entry % axis.length]);
        const vector = vectors.map(axis => axis[entry]);
        const strength = Math.hypot(...vector);
        if (strength > 0 && Number.isFinite(strength) && tail.every(Number.isFinite)) {
            const reach = vector.map(part => part * (equal ? scale / strength : scale));
            arrows.push({tail, reach, color: colors?.[entry], hover: [...tail, ...vector]});
        }
    }
    return arrows;
}

// Return the four corners at the base of an arrowhead.
function headBase({tail, reach}, head) {
    const smallest = reach.reduce((best, value, axis) => Math.abs(value) < Math.abs(reach[best]) ? axis : best, 0);
    const width = head.half_width * head.length * Math.hypot(...reach);
    const back = reach.map(value => -head.length * value);
    const side = withLength(cross(back, [0, 1, 2].map(axis => Number(axis === smallest))), width);
    const other = withLength(cross(back, side), width);
    const base = along(tail, reach, 1 - head.length);
    return [along(base, side, 1), along(base, other, 1), along(base, side, -1), along(base, other, -1)];
}

const columns = points => ({x: points.map(([x]) => x), y: points.map(([, y]) => y), z: points.map(([, , z]) => z)});
const repeat = (values, times) => values.flatMap(value => Array(times).fill(value));

// How each kind of trace looks after `count` samples. The kinds are set in traces.cpp and arrows.cpp.
const show = {
    path: (trace, {first, every, size}, count) =>
        cut(trace, 0, size * Math.ceil(Math.max(0, count - first) / every)),
    newest: (trace, {of}, count) => cut(recorded[of], count - 1, count),
    arrows(trace, field, count) {
        const arrows = arrowsAt(field, count - 1);
        const {x: u, y: v} = columns(arrows.map(({reach}) => reach));
        const {x, y} = columns(arrows.map(({tail}) => tail));
        const marker = field.colors ? {...trace.marker, color: arrows.map(({color}) => color)} : trace.marker;
        return {x, y, u, v, marker, customdata: arrows.map(({hover}) => hover)};
    },
    shafts(trace, field, count) {
        const arrows = arrowsAt(field, count - 1), gap = [null, null, null];
        const ends = ({tail, reach}) => [tail, along(tail, reach, 1 - field.head.length), gap];
        const colors = () => repeat(arrows.map(({color}) => color), 3);
        const line = field.colors ? {...trace.line, color: colors()} : trace.line;
        return {...columns(arrows.flatMap(ends)), line, customdata: repeat(arrows.map(({hover}) => hover), 3)};
    },
    heads(trace, {of}, count) {
        const field = recorded[of].meta, arrows = arrowsAt(field, count - 1);
        const corners = arrow => [along(arrow.tail, arrow.reach, 1), ...headBase(arrow, field.head)];
        const sides = offset => arrows.flatMap((_, a) => [0, 1, 2, 3].map(side => 5 * a + 1 + (side + offset) % 4));
        const intensity = field.colors && {intensity: repeat(arrows.map(({color}) => color), 5)};
        const tips = repeat(arrows.map((_, a) => 5 * a), 4);
        return {...columns(arrows.flatMap(corners)), i: tips, j: sides(0), k: sides(1), ...intensity};
    }
};

function frame(count) {
    return recorded.map(({meta, ...trace}) => meta ? {...trace, ...show[meta.show](trace, meta, count)} : trace);
}

const canvas = document.getElementById("plot"), button = document.getElementById("play");
const slider = document.getElementById("slider"), label = document.getElementById("clock");
plot.layout.uirevision = "keep"; // Keep the zoom, camera and hidden items of the reader in every frame.

let elapsed = 0, playing = true, shown = 1, previous = 0, pending = 0;

// Every redraw restarts Plotly's 3D camera, which then ignores the mouse for half a second. A frame leaves out
// the two functions that do this, so that the reader can turn the view while it plays. They are not part of
// Plotly's public interface: check this again when script_version changes.
function redraw(count) {
    const scene = canvas._fullLayout.scene?._scene, restarts = ["setViewport", "updateFx"];
    if (scene) {
        restarts.forEach(name => scene[name] = () => {});
    }
    Plotly.react(canvas, frame(count), plot.layout, config)
        .then(() => restarts.forEach(name => delete scene?.[name]));
}

function draw() {
    const fraction = elapsed / seconds;
    const time = (1 - fraction) * times[0] + fraction * times.at(-1);
    const count = Math.max(1, times.findLastIndex(sample => sample <= time) + 1);
    slider.value = fraction;
    button.textContent = playing ? "Pause" : "Play";
    label.textContent = `${clock} = ${Number(time.toPrecision(5))} ${unit}`.trimEnd();
    if (count !== shown) {
        shown = count;
        redraw(count);
    }
}

function advance(now) {
    elapsed = Math.min(seconds, elapsed + Math.max(0, now - previous) / 1000);
    previous = now;
    playing = elapsed < seconds;
    draw();
    pending = playing ? requestAnimationFrame(advance) : 0;
}

function run(on) {
    cancelAnimationFrame(pending);
    playing = on;
    previous = performance.now();
    draw();
    pending = on ? requestAnimationFrame(advance) : 0;
}

button.onclick = () => {
    if (elapsed >= seconds) {
        elapsed = 0;
    }
    run(!playing);
};
slider.oninput = () => {
    elapsed = slider.valueAsNumber * seconds;
    run(false);
};
// A hidden tab gets no frames. Without this, the plot would jump ahead when the reader returns.
document.addEventListener("visibilitychange", () => previous = performance.now());

Plotly.newPlot(canvas, frame(1), plot.layout, config).then(() => run(true));
)js";
} // namespace plots::plotly
