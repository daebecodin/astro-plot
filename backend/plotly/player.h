/** @file
 * The script and controls that play an animated figure in the page.
 *
 * Plotly's own animations store a full copy of the plot for every frame. Two lines with 2,000 samples
 * would already need more than 100 MB. This page stores each recording once, and the script below cuts out
 * the part that is visible at the moment. page.cpp holds the functions that this script shares with a still page.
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

/** The heads of arrows in space have the same shape as in backend/arrows.h. */
inline constexpr std::string_view player_script = R"js(
const {clocks} = plot.playback;
const seconds = Math.max(...clocks.map(clock => clock.seconds));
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

// Copy a range of the coordinates and of the values for the tooltip.
function cut(trace, begin, end) {
    const stored = ["x", "y", "z", "customdata"].filter(name => trace[name]);
    return Object.fromEntries(stored.map(name => [name, trace[name].slice(begin, end)]));
}

// Reduce every list in the look of a marker to the value of one sample.
function lookAt(look, sample) {
    const pick = value => Array.isArray(value) ? [value[sample]] :
        typeof value === "object" ? lookAt(value, sample) : value;
    return Object.fromEntries(Object.entries(look).map(([name, value]) => [name, pick(value)]));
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

// How each kind of trace looks after `count` samples. The kinds are set in traces.cpp, samples.cpp, lines.cpp
// and arrows.cpp.
const show = {
    path: (trace, {first, every, size}, count) =>
        cut(trace, 0, size * Math.ceil(Math.max(0, count - first) / every)),
    part: (trace, {samples}, count) => cut(trace, 0, samples.findLastIndex(sample => sample < count) + 1),
    newest: (trace, {of, path = recorded[of], marker}, count) =>
        ({...cut(path, count - 1, count), marker: marker ? lookAt(marker, count - 1) : trace.marker}),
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

// Each clock has its own number of visible samples.
function frame(counts) {
    return recorded.map(({meta, ...trace}) =>
        meta ? {...trace, ...show[meta.show](trace, meta, counts[meta.clock])} : trace);
}

const button = document.getElementById("play"), slider = document.getElementById("slider");
const label = document.getElementById("clock");
plot.layout.uirevision = "keep"; // Keep the zoom, camera and hidden items of the reader in every frame.

let elapsed = 0, playing = true, shown = clocks.map(() => 1), previous = 0, pending = 0;

// Every redraw restarts Plotly's 3D camera, which then ignores the mouse for half a second. A frame leaves out
// the two functions that do this, so that the reader can turn the view while it plays.
function redraw(counts) {
    const restarts = ["setViewport", "updateFx"], views = scenes();
    views.forEach(view => restarts.forEach(name => view[name] = () => {}));
    Plotly.react(canvas, frame(counts), plot.layout, plot.config)
        .then(() => views.forEach(view => restarts.forEach(name => delete view[name])));
}

// A short recording waits at its end for the longer ones.
function recordedTime({times, seconds}) {
    const fraction = Math.min(1, elapsed / seconds);
    return (1 - fraction) * times[0] + fraction * times.at(-1);
}

// Show the recorded time, or the seconds of playback if the panes have different clocks.
function clockText() {
    if (clocks.length > 1) {
        return `${elapsed.toFixed(2)} s`;
    }
    const [{name, unit}] = clocks;
    return `${name} = ${Number(recordedTime(clocks[0]).toPrecision(5))} ${unit}`.trimEnd();
}

// Show each note only during its part of the recording. Return whether one appeared or disappeared.
const timed = [plot.layout, ...Object.values(plot.layout)]
    .flatMap(part => part?.annotations ?? []).filter(note => note.meta);
function timeNotes() {
    let changed = false;
    for (const note of timed) {
        const {clock, from = -Infinity, until = Infinity} = note.meta, time = recordedTime(clocks[clock]);
        const visible = from <= time && time <= until;
        changed ||= note.visible !== visible;
        note.visible = visible;
    }
    return changed;
}

// Count the samples up to the current moment, for each clock.
const visible = () => clocks.map(clock => {
    const time = recordedTime(clock);
    return Math.max(1, clock.times.findLastIndex(sample => sample <= time) + 1);
});

function draw() {
    const counts = visible();
    slider.value = elapsed / seconds;
    button.textContent = playing ? "Pause" : "Play";
    label.textContent = clockText();
    if (timeNotes() || counts.some((count, i) => count !== shown[i])) {
        shown = counts;
        redraw(counts);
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
)js";
} // namespace plots::plotly
