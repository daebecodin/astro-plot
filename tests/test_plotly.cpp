/** @file
 * Check the data, page and files that the Plotly backend writes.
 */
#include "plots/plotly.h"
#include "backend/plotly/page.h"

#include <chrono>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <gtest/gtest.h>
#include <limits>
#include <numbers>
#include <nlohmann/json.hpp>
#include <sstream>
#include <thread>
#include <unistd.h>

namespace
{
using plots::figure;
using nlohmann::json;

const std::vector<double> t{1, 10, 100}, e{4, 5, 6};
const plots::series times("Time", t, "s"), energy("Energy", e, "J");

/** A folder of its own for each test, removed afterwards. */
class Plotly : public testing::Test
{
  protected:
    std::filesystem::path dir = std::filesystem::temp_directory_path() /
                                std::format("plotly-test-{}-{}", getpid(),
                                            testing::UnitTest::GetInstance()->current_test_info()->name());
    void SetUp() override
    {
        std::filesystem::create_directories(dir);
    }
    void TearDown() override
    {
        std::filesystem::remove_all(dir);
    }
};

/// Every plot becomes a matrix, as it does in show() and save().
plots::matrix panes(const figure &fig)
{
    return plots::matrix(1, 1, {fig});
}
plots::matrix panes(const plots::matrix &layout)
{
    return layout;
}

std::string text(const auto &plot, const plots::window &settings = {})
{
    return plots::plotly::json(panes(plot), settings);
}

std::string html(const auto &plot, const plots::window &settings = {})
{
    return plots::plotly::html(panes(plot), settings);
}

json parse(const auto &plot, const plots::window &settings = {})
{
    return json::parse(text(plot, settings));
}

std::string read(const std::filesystem::path &path)
{
    std::ostringstream text;
    text << std::ifstream(path).rdbuf();
    return text.str();
}

TEST_F(Plotly, DescribesLinesAndPoints)
{
    const auto fig = figure::xy()
                         .line(times, energy, {.color = plots::red, .width = 3})
                         .scatter("Samples", t, e, {.marker_size = 5})
                         .logx()
                         .legend(false);
    const auto plot = parse(fig);
    const auto &line = plot["data"][0], &points = plot["data"][1], &layout = plot["layout"];

    EXPECT_EQ(line["type"], "scatter");
    EXPECT_EQ(line["mode"], "lines");
    EXPECT_EQ(line["name"], "Energy");
    EXPECT_EQ(line["x"], json(t));
    EXPECT_EQ(line["y"], json(e));
    EXPECT_FALSE(line.contains("z"));
    EXPECT_EQ(line["line"], json({{"color", "#ff0000"}, {"width", 3}, {"dash", "solid"}}));

    EXPECT_EQ(points["mode"], "markers");
    EXPECT_EQ(points["marker"]["size"], 10) << "A radius of 5 pixels is 10 wide";
    EXPECT_EQ(points["marker"]["color"], "#ffa85a") << "The second color of the theme";

    EXPECT_EQ(layout["title"]["text"], "Energy vs Time");
    EXPECT_EQ(layout["xaxis"]["title"]["text"], "Time (s)");
    EXPECT_EQ(layout["yaxis"]["title"]["text"], "Energy (J)");
    EXPECT_EQ(layout["xaxis"]["type"], "log");
    EXPECT_EQ(layout["yaxis"]["type"], "linear");
    EXPECT_EQ(layout["showlegend"], false);
}

TEST_F(Plotly, KeepsEqualScaleInBothDimensions)
{
    const auto flat = parse(figure::xy().line("A", t, e).equal());
    EXPECT_EQ(flat["layout"]["yaxis"]["scaleanchor"], "x");
    EXPECT_FALSE(parse(figure::xy().line("A", t, e))["layout"]["yaxis"].contains("scaleanchor"));

    const auto spatial = parse(figure::xyz().line("A", t, e, t).equal());
    EXPECT_EQ(spatial["data"][0]["type"], "scatter3d");
    EXPECT_EQ(spatial["data"][0]["z"], json(t));
    EXPECT_EQ(spatial["layout"]["scene"]["aspectmode"], "data");
    EXPECT_EQ(parse(figure::xyz().line("A", t, e, t))["layout"]["scene"]["aspectmode"], "cube");
}

/** The angles mean the same as in ImPlot3D. At azimuth 0, the viewer looks along the y axis. */
TEST_F(Plotly, OpensFromTheSameSide)
{
    const auto scene = [](const figure &fig) { return parse(fig)["layout"]["scene"]; };
    const auto space = [](plots::view start = {}) { return figure::xyz(start).line("A", t, e, t); };
    const auto expect_eye = [&](plots::view start, std::array<double, 3> direction) {
        const auto eye = scene(space(start))["camera"]["eye"];
        const auto [x, y, z] = std::array{eye["x"].get<double>(), eye["y"].get<double>(), eye["z"].get<double>()};
        const double distance = std::hypot(x, y, z);
        constexpr double close = 2e-3;
        EXPECT_NEAR(x / distance, direction[0], close) << start.elevation << ", " << start.azimuth;
        EXPECT_NEAR(y / distance, direction[1], close) << start.elevation << ", " << start.azimuth;
        EXPECT_NEAR(z / distance, direction[2], close) << start.elevation << ", " << start.azimuth;
    };
    const double half = std::numbers::sqrt2 / 2;
    expect_eye({.elevation = 0, .azimuth = 0}, {0, -1, 0});
    expect_eye({.elevation = 0, .azimuth = -90}, {1, 0, 0});
    expect_eye({.elevation = 45, .azimuth = 0}, {0, -half, half});
    expect_eye({.elevation = 90, .azimuth = 0}, {0, 0, 1});
    EXPECT_NE(scene(space({.elevation = 90, .azimuth = 0}))["camera"]["eye"]["y"], 0) << "Plotly cannot look along z";
    EXPECT_EQ(scene(space())["camera"]["up"]["z"], 1);
    EXPECT_EQ(scene(space({.elevation = 120}))["camera"]["up"]["z"], -1) << "Seen from behind, upside down";

    const auto box = scene(space().box_scale(1, 2, .5));
    EXPECT_EQ(box["aspectmode"], "manual");
    EXPECT_EQ(box["aspectratio"], json({{"x", 1.}, {"y", 2.}, {"z", .5}}));
    EXPECT_EQ(box["camera"]["projection"]["type"], "orthographic") << "ImPlot3D has no perspective either";

    /* The samples cover 110 on x in a box of length 1, so y and z get twice and half of that. */
    const std::vector<double> x{0, 100}, y{0, 10};
    const auto line = figure::xyz().line("A", x, y, y).equal();
    const auto range = [](const json &axis) { return axis["range"].get<std::array<double, 2>>(); };
    const auto equal = scene(auto(line).box_scale(1, 2, .5));
    EXPECT_EQ(range(equal["xaxis"]), (std::array{-5., 105.}));
    EXPECT_EQ(range(equal["yaxis"]), (std::array{-105., 115.}));
    EXPECT_EQ(range(equal["zaxis"]), (std::array{-22.5, 32.5}));
    EXPECT_EQ(range(scene(auto(line).box_scale(1, 2, .5).zlim(0, 10))["zaxis"]), (std::array{0., 10.}));
}

TEST_F(Plotly, PlacesLimitsAndTicks)
{
    const auto axis = [](const figure &fig, const char *name) { return parse(fig)["layout"][name]; };
    const auto flat = [] { return figure::xy().line("A", t, e); };

    EXPECT_EQ(axis(flat().ylim(2, 8), "yaxis")["range"], json({2., 8.}));
    EXPECT_EQ(axis(flat().ylim(2, 8).inverty(), "yaxis")["range"], json({8., 2.}));
    EXPECT_EQ(axis(flat().inverty(), "yaxis")["autorange"], "reversed");
    EXPECT_FALSE(axis(flat().fity(false), "yaxis").contains("range")) << "The first view always fits";

    /* On a log axis, Plotly takes limits as powers of ten, but ticks as plain values. */
    const auto decades =
        flat().logx().xlim(10, 1000).xbounds(1, 10000).xticks({.at = {10, 100}, .labels = {"ten", "hundred"}});
    auto log = axis(decades, "xaxis");
    EXPECT_EQ(log["range"], json({1., 3.}));
    EXPECT_EQ(log["minallowed"], 0);
    EXPECT_EQ(log["maxallowed"], 4);
    EXPECT_EQ(log["tickvals"], json({10., 100.}));
    EXPECT_EQ(log["ticktext"], json({"ten", "hundred"}));

    EXPECT_EQ(axis(flat().xformat({.format = plots::general, .digits = 4}), "xaxis")["tickformat"], ".4~g");
    EXPECT_EQ(axis(flat().xformat({.format = plots::fixed, .digits = 1}), "xaxis")["tickformat"], ".1f");
    EXPECT_EQ(axis(flat().xformat({.format = plots::scientific, .digits = 3}), "xaxis")["tickformat"], ".3e");
    EXPECT_EQ(axis(flat(), "xaxis")["showgrid"], true);
    EXPECT_EQ(axis(flat().grid(false), "xaxis")["showgrid"], false);
    EXPECT_EQ(axis(flat().ticks(false), "xaxis")["showticklabels"], false);
    EXPECT_EQ(parse(figure::xyz().line("A", t, e, t).zlim(0, 5))["layout"]["scene"]["zaxis"]["range"], json({0., 5.}));
}

/** Plotly takes exact dash lengths and all our markers in 2D. In 3D it has a few of each, so the closest is used. */
TEST_F(Plotly, KeepsDashesAndMarkers)
{
    const plots::style ink{.color = plots::blue,
                           .opacity = .5f,
                           .pattern = plots::pattern::dashdot,
                           .marker = plots::marker::up,
                           .marker_size = 3};
    auto flat = parse(figure::xy().line("A", t, e, ink))["data"][0];
    EXPECT_EQ(flat["mode"], "lines+markers");
    EXPECT_EQ(flat["line"]["dash"], "8px,4px,2px,4px");
    EXPECT_EQ(flat["line"]["color"], "rgba(0, 0, 255, 0.5)");
    EXPECT_EQ(flat["marker"]["symbol"], "triangle-up");

    auto spatial = parse(figure::xyz().line("A", t, e, t, ink))["data"][0];
    EXPECT_EQ(spatial["line"]["dash"], "dashdot");
    EXPECT_EQ(spatial["marker"]["symbol"], "diamond");
    EXPECT_EQ(spatial["line"]["width"], 2 * flat["line"]["width"].get<double>()) << "Plotly halves it in 3D";
    EXPECT_LT(spatial["marker"]["size"], flat["marker"]["size"]) << "Plotly draws 3D markers wider than asked";
    const auto ring = figure::xyz().scatter("A", t, e, t).style({.marker_edge = plots::red, .hollow = true});
    EXPECT_EQ(parse(ring)["data"][0]["marker"]["symbol"], "circle-open");
    EXPECT_EQ(parse(ring)["data"][0]["marker"]["color"], "#ff0000");

    const auto hidden = plots::style{.pattern = plots::pattern::none};
    EXPECT_EQ(parse(figure::xy().line("A", t, e, hidden))["data"][0]["mode"], "none");
    EXPECT_EQ(parse(figure::xy().scatter("A", t, e).marker(plots::marker::none))["data"][0]["mode"], "none");
    const double one[]{1};
    EXPECT_EQ(parse(figure::xy().line("A", one, one))["data"][0]["mode"], "lines+markers") << "One sample has no line";
}

TEST_F(Plotly, SeparatesFillAndEdge)
{
    const auto look = [](const plots::style &ink) {
        return parse(figure::xy().scatter("A", t, e, ink))["data"][0]["marker"];
    };
    auto filled = look({.color = plots::red, .marker_fill = plots::white, .marker_width = 2, .marker_opacity = .5f});
    EXPECT_EQ(filled["color"], "#ffffff");
    EXPECT_EQ(filled["line"], json({{"color", "#ff0000"}, {"width", 2}}));
    EXPECT_EQ(filled["opacity"], .5) << "Plotly ignores opacity inside a 3D marker color";
    EXPECT_EQ(look({.color = plots::red, .hollow = true})["color"], "rgba(255, 0, 0, 0)");
}

/** Every second marker still needs the whole line, so the page gets a second trace without a legend entry. */
TEST_F(Plotly, MarksOnlyChosenSamples)
{
    const std::vector<double> x{0, 1, 2, 3, 4};
    const auto ink = plots::style{.marker_every = 2, .marker_offset = 1};
    auto line = parse(figure::xy().line("A", x, x, ink))["data"];
    ASSERT_EQ(line.size(), 2);
    EXPECT_EQ(line[0]["mode"], "lines");
    EXPECT_EQ(line[0]["x"], json(x));
    EXPECT_EQ(line[0]["showlegend"], false);
    EXPECT_EQ(line[1]["x"], json({1, nullptr, 3, nullptr})) << "The gaps keep the markers unconnected";
    EXPECT_EQ(line[0]["legendgroup"], line[1]["legendgroup"]);

    EXPECT_EQ(parse(figure::xy().scatter("A", x, x, ink))["data"].size(), 1);
    auto late = parse(figure::xy().line("A", x, x, {.marker_offset = 9}))["data"];
    ASSERT_EQ(late.size(), 1);
    EXPECT_EQ(late[0]["mode"], "lines") << "No sample is left to mark";
}

TEST_F(Plotly, DrawsMissingSamplesAsGaps)
{
    const std::vector<double> gap{1, std::numeric_limits<double>::quiet_NaN(), 3};
    EXPECT_EQ(parse(figure::xy().line("A", t, gap))["data"][0]["y"], json({1, nullptr, 3}));
}

/** The page cuts out the visible part itself, so every trace must say how it plays. */
TEST_F(Plotly, PlaysLinesAndPoints)
{
    const std::vector<double> x{0, 1, 2, 3};
    const auto every_second = plots::style{.marker_every = 2, .marker_offset = 1};
    auto plot = parse(figure::xy()
                          .line("Path", x, x, {.color = plots::red})
                          .line("Marked", x, x, every_second)
                          .animate({.time = plots::series("Time", x, "yr"), .seconds = 4}));
    const json clock{{"times", x}, {"seconds", 4.}, {"name", "Time"}, {"unit", "yr"}};
    EXPECT_EQ(plot["playback"]["clocks"], json::array({clock}));

    auto data = plot["data"];
    ASSERT_EQ(data.size(), 4);
    EXPECT_EQ(data[0]["x"], json(x)) << "The whole recording is stored once";
    EXPECT_EQ(data[0]["meta"], json({{"show", "path"}, {"clock", 0}, {"first", 0}, {"every", 1}, {"size", 1}}));
    const json newest{{"show", "newest"}, {"clock", 0}, {"of", 0}};
    EXPECT_EQ(data[1]["meta"], newest) << "The current position gets a marker";
    EXPECT_EQ(data[1]["x"], json::array({3.}));
    EXPECT_EQ(data[1]["showlegend"], false);
    EXPECT_EQ(data[3]["meta"], json({{"show", "path"}, {"clock", 0}, {"first", 1}, {"every", 2}, {"size", 2}}));

    EXPECT_FALSE(parse(figure::xy().line("A", t, e)).contains("playback"));
    EXPECT_NE(html(figure::xy().line("A", t, e).animate({.time = t})).find("id=\"slider\""), std::string::npos);
    EXPECT_EQ(html(figure::xy().line("A", t, e)).find("id=\"slider\""), std::string::npos);
}

/** Plotly numbers everything after the first pane. Each pane needs its own place, axes and legend. */
TEST_F(Plotly, WritesNotes)
{
    const plots::text_style boxed{.color = plots::red,
                                  .background = plots::black,
                                  .border = plots::white,
                                  .size = 20,
                                  .offset = {-15, 0},
                                  .angle = 30,
                                  .opacity = .5f,
                                  .arrow = true};
    const auto flat = parse(figure::xy()
                                .line("A", t, e)
                                .logx()
                                .annotate({.text = "<v> & w\nnext", .x = 100, .y = 2})
                                .annotate({.text = "Boxed", .x = 1, .y = 2, .style = boxed}))["layout"];
    const auto &plain = flat["annotations"][0];
    EXPECT_EQ(plain["text"], "&lt;v&gt; &amp; w<br>next") << "Shown as written, not as a web page";
    EXPECT_EQ(plain["x"], 2) << "A power of ten on a log axis";
    EXPECT_EQ(plain["yref"], "y");
    EXPECT_EQ(plain["showarrow"], false);
    EXPECT_EQ((std::array{plain["xanchor"], plain["yanchor"]}), (std::array<json, 2>{"left", "bottom"}));
    EXPECT_EQ((std::array{plain["xshift"], plain["yshift"]}), (std::array<json, 2>{10, 10})) << "Right and up";
    EXPECT_TRUE(flat["yaxis"].contains("range")) << "Notes do not change the view";

    const auto &arrow = flat["annotations"][1];
    EXPECT_EQ((std::array{arrow["ax"], arrow["ay"]}), (std::array<json, 2>{-15, 0}));
    EXPECT_EQ((std::array{arrow["xanchor"], arrow["yanchor"]}), (std::array<json, 2>{"right", "middle"}));
    EXPECT_EQ(arrow["textangle"], -30) << "Plotly turns clockwise";
    EXPECT_EQ(arrow["font"], json({{"color", "#ff0000"}, {"size", 20}}));
    EXPECT_EQ(arrow["arrowcolor"], "#ff0000");
    EXPECT_EQ(arrow["bgcolor"], "#000000");
    EXPECT_EQ(arrow["bordercolor"], "#ffffff");
    EXPECT_EQ(arrow["opacity"], .5);

    const auto space = figure::xyz().line("B", t, e, t).annotate({.text = "There", .x = 1, .y = 2, .z = 3});
    const auto both = parse(plots::matrix({figure::xy().line("A", t, e), space}))["layout"];
    EXPECT_EQ(both["scene2"]["annotations"][0]["z"], 3);
    EXPECT_FALSE(both["scene2"]["annotations"][0].contains("xref"));

    const auto moving = figure::xy()
                            .line("A", t, e)
                            .annotate({.text = "Later", .x = 1, .y = 2, .from = 1})
                            .annotate({.text = "Always", .x = 1, .y = 2});
    EXPECT_FALSE(parse(moving)["layout"]["annotations"][0].contains("meta")) << "A still figure shows every note";
    const auto timed = parse(figure::builder<2>(moving).animate({.time = t}))["layout"]["annotations"];
    EXPECT_EQ(timed[0]["meta"], json({{"clock", 0}, {"from", 1}}));
    EXPECT_FALSE(timed[1].contains("meta"));
}

TEST_F(Plotly, DrawsReferenceLines)
{
    const plots::reference zero{.at = 0, .label = "Zero", .style = {.pattern = plots::pattern::dotted}};
    const auto one = figure::xy().line("A", t, e).hline(zero).vline(
        {.at = 1, .label = "<Turn>", .style = {.color = plots::red, .width = 3}, .in_legend = true});
    const auto shapes = parse(one)["layout"]["shapes"];
    const auto &across = shapes[0], &upright = shapes[1];
    EXPECT_EQ(across["xref"], "x domain") << "Reaches from edge to edge in every zoom";
    EXPECT_EQ((std::array{across["y0"], across["y1"]}), (std::array<json, 2>{0, 0}));
    EXPECT_EQ(across["layer"], "below") << "Behind the data";
    EXPECT_EQ(across["line"]["dash"], "2px,4px");
    EXPECT_EQ(across["label"]["text"], "Zero");
    EXPECT_FALSE(across.contains("showlegend"));
    EXPECT_EQ(upright["yref"], "y domain");
    EXPECT_EQ((std::array{upright["x0"], upright["x1"]}), (std::array<json, 2>{1, 1}));
    EXPECT_EQ(upright["line"]["width"], 3);
    EXPECT_EQ(upright["showlegend"], true);

    const auto shared = parse(plots::matrix({one, one}).legend())["layout"]["shapes"];
    EXPECT_EQ(shared[3]["xref"], "x2");
    EXPECT_EQ(shared[1]["name"], "&lt;Turn&gt;");
    EXPECT_EQ(shared[1]["legendgroup"], shared[3]["legendgroup"]) << "A click works in both panes";
    EXPECT_EQ(shared[1]["showlegend"], true);
    EXPECT_EQ(shared[3]["showlegend"], false) << "One entry for both panes";
    EXPECT_EQ(parse(plots::matrix({one, one}))["layout"]["shapes"][3]["legend"], "legend2");
}

TEST_F(Plotly, DrawsReferencePlanes)
{
    const auto plot = parse(figure::xyz()
                                .line("A", t, e, t)
                                .ylim(0, 9)
                                .xyplane({.at = 1})
                                .yzplane({.at = 2, .style = {.color = plots::red, .opacity = .5f}}));
    const auto &flat = plot["data"][1], &upright = plot["data"][2];
    EXPECT_EQ(flat["type"], "mesh3d");
    EXPECT_EQ(flat["z"], json({1, 1, 1, 1}));
    EXPECT_EQ(flat["y"], json({0, 0, 9, 9})) << "As large as the plot";
    EXPECT_FLOAT_EQ(flat["opacity"].get<float>(), .16f);
    EXPECT_EQ(upright["x"], json({2, 2, 2, 2}));
    EXPECT_EQ(upright["color"], "#ff0000");
    EXPECT_TRUE(plot["layout"]["scene"]["zaxis"].contains("range")) << "Planes do not change the view";
}

TEST_F(Plotly, FollowsLegendSettings)
{
    const auto fig = figure::xy().line("A", t, e);
    const auto legend = [](const auto &plot) { return parse(plot)["layout"]["legend"]; };
    const plots::legend row{.position = plots::bottom_left,
                            .horizontal = true,
                            .interactive = false,
                            .background = plots::black,
                            .border = plots::red,
                            .size = 9};
    const auto expected = json({{"x", 0.},
                                {"y", 0.},
                                {"xanchor", "left"},
                                {"yanchor", "bottom"},
                                {"orientation", "h"},
                                {"itemclick", false},
                                {"itemdoubleclick", false},
                                {"bgcolor", "#000000"},
                                {"bordercolor", "#ff0000"},
                                {"borderwidth", 1},
                                {"font", {{"size", 9}}}});
    EXPECT_EQ(legend(figure::builder<2>(fig).legend(row)), expected);
    EXPECT_EQ(legend(plots::matrix({fig, fig}).legend(row)), expected) << "Shared by all panes";
    EXPECT_FALSE(parse(fig)["layout"].contains("legend")) << "Without settings, it stands beside the plot";

    const std::string highlight = ".legend .legendtoggle:hover";
    EXPECT_TRUE(html(fig).contains(highlight));
    EXPECT_FALSE(html(figure::builder<2>(fig).legend({.highlight = false})).contains(highlight));
}

/** Plotly reads "<b>" as bold and "&lt;" as "<". Every text of a figure must look as it was written. */
TEST_F(Plotly, WritesTextAsItIs)
{
    const double mean[]{1, 2, 3};
    const auto plot = parse(figure::xy()
                                .title("a<b>c")
                                .line({"t<i>", t}, {"x & y", e, "<m>"})
                                .color_by({"<s>", mean})
                                .colorbar()
                                .xticks({.at = {1}, .labels = {"<u>"}})
                                .tooltip({"<sup>", mean, "&"}));
    const auto &layout = plot["layout"];
    EXPECT_EQ(layout["title"]["text"], "a&lt;b&gt;c");
    EXPECT_EQ(layout["xaxis"]["title"]["text"], "t&lt;i&gt;");
    EXPECT_EQ(layout["xaxis"]["ticktext"][0], "&lt;u&gt;");
    EXPECT_EQ(layout["coloraxis"]["colorbar"]["title"]["text"], "&lt;s&gt;");
    for (const auto &trace : plot["data"])
    {
        EXPECT_EQ(trace.value("name", "x &amp; y"), "x &amp; y");
        EXPECT_FALSE(trace.value("hovertemplate", "").contains("<sup>"));
    }
    const auto panes = parse(plots::matrix({figure::xy().title("<b>").line("A", t, e), figure::xy().line("A", t, e)}));
    EXPECT_EQ(panes["layout"]["annotations"][0]["text"], "&lt;b&gt;");
}

TEST_F(Plotly, DividesThePage)
{
    const figure flat = figure::xy().line("A", t, e).title("Flat").xlabel("X");
    const figure space = figure::xyz().line("A", t, e, t);
    const auto plot = parse(plots::matrix(2, 2, {flat, space, flat}));
    auto layout = plot["layout"];
    EXPECT_FALSE(plot["data"][0].contains("xaxis")) << "The first pane has no number";
    EXPECT_EQ(plot["data"][1]["scene"], "scene2");
    EXPECT_EQ(plot["data"][2]["xaxis"], "x3");
    EXPECT_EQ(plot["data"][2]["yaxis"], "y3");
    EXPECT_EQ(plot["data"][2]["legend"], "legend3");
    EXPECT_EQ(layout["xaxis3"]["anchor"], "y3");
    EXPECT_EQ(layout["yaxis3"]["anchor"], "x3");
    EXPECT_EQ(layout["annotations"].size(), 2u) << "Plotly has only one title, so each pane gets a text";

    const auto part = [](const json &domain) { return std::pair{domain[0].get<double>(), domain[1].get<double>()}; };
    const auto [left, right] = part(layout["xaxis"]["domain"]);
    const auto [bottom, top] = part(layout["yaxis"]["domain"]);
    const auto [scene_left, scene_right] = part(layout["scene2"]["domain"]["x"]);
    const auto [low, high] = part(layout["yaxis3"]["domain"]);
    EXPECT_LT(left, right);
    EXPECT_LT(right, scene_left);
    EXPECT_DOUBLE_EQ(scene_right, 1);
    EXPECT_LT(high, bottom) << "Plotly counts from the bottom, a matrix from the top";
    EXPECT_GT(low, 0) << "Room for the numbers and the label";
    EXPECT_LT(top, 1);
    EXPECT_THROW(std::ignore = parse(plots::matrix(1, 40, std::vector(40, flat))), std::invalid_argument);
}

TEST_F(Plotly, SharesAxesAndLegend)
{
    const double late[]{5, 6, 7};
    const figure first = figure::xy().line("A", t, e).line("B", t, t), second = figure::xy().line("A", late, e);
    const figure space = figure::xyz().line("A", t, e, t);
    const auto linked = parse(plots::matrix({space, first, second}).sharex())["layout"];
    EXPECT_FALSE(linked["xaxis2"].contains("matches")) << "The first flat pane leads";
    EXPECT_EQ(linked["xaxis3"]["matches"], "x2");
    EXPECT_FALSE(linked["yaxis3"].contains("matches"));

    const figure moving = figure::xy().line("A", t, e).animate({.time = t});
    const auto range = parse(plots::matrix({moving, second}).sharex())["layout"]["xaxis"]["range"];
    EXPECT_LT(range[0], t[0]);
    EXPECT_GT(range[1], late[2]) << "Room for the data of both panes";
    const figure mirrored = figure::xy().line("A", t, e).invertx();
    EXPECT_THROW(std::ignore = parse(plots::matrix({first, mirrored}).sharex()), std::invalid_argument);

    const auto shared = parse(plots::matrix({first, second}).legend())["data"];
    EXPECT_FALSE(shared[0].contains("showlegend") || shared[1].contains("showlegend"));
    EXPECT_EQ(shared[2]["showlegend"], false) << "A second A";
    EXPECT_EQ(shared[2]["legendgroup"], shared[0]["legendgroup"]) << "One click hides both";
    EXPECT_FALSE(shared[2].contains("legend"));
}

/** Every trace follows the clock of its own pane. Equal clocks are stored once. */
TEST_F(Plotly, PlaysPanesTogether)
{
    const double other[]{0, 5, 9};
    const auto moving = [&](plots::samples clock, double seconds) -> figure {
        return figure::xy().line("A", t, e).animate({.time = clock, .seconds = seconds});
    };
    const figure still = figure::xy().line("A", t, e);
    const auto plot = parse(plots::matrix(2, 2, {moving(t, 4), still, moving(other, 8), moving(t, 4)}));
    ASSERT_EQ(plot["playback"]["clocks"].size(), 2u);
    EXPECT_EQ(plot["playback"]["clocks"][1]["seconds"], 8.);
    const auto &data = plot["data"];
    ASSERT_EQ(data.size(), 7u) << "Each animated line also has a marker";
    EXPECT_EQ(data[0]["meta"]["clock"], 0);
    EXPECT_FALSE(data[2].contains("meta"));
    EXPECT_EQ(data[3]["meta"]["clock"], 1);
    EXPECT_EQ(data[4]["meta"]["of"], 3) << "Counts the traces of all panes";
    EXPECT_EQ(data[4]["legendgroup"], "3: A") << "Plotly connects equal groups across legends";
    EXPECT_EQ(data[5]["meta"]["clock"], 0);
}

TEST_F(Plotly, DrawsInsets)
{
    const double other[]{0, 5, 9};
    const figure small = figure::xy().line("A", t, e).title("Part").animate({.time = other, .seconds = 3});
    const plots::inset_options corner_half{.position = plots::position::bottom_left, .share = .5};
    const figure fig = figure::xy().line("A", t, e).inset(small, corner_half);
    const auto plot = parse(plots::matrix(1, 2, {fig, fig}).sharex().legend());
    auto layout = plot["layout"];
    ASSERT_EQ(plot["data"].size(), 6u);
    EXPECT_EQ(plot["data"][1]["xaxis"], "x2");
    EXPECT_EQ(plot["data"][2]["xaxis"], "x3") << "Insets come after all panes, which draws them on top";
    EXPECT_EQ(plot["data"][4]["xaxis"], "x4");
    EXPECT_EQ(layout["xaxis2"]["matches"], "x");
    EXPECT_FALSE(layout["xaxis3"].contains("matches")) << "An inset shows its own range";
    EXPECT_EQ(plot["data"][2]["legend"], "legend3");
    EXPECT_TRUE(layout["xaxis3"]["showline"]) << "Only a border sets it apart";

    const auto within = [&](const char *inner, const char *outer) {
        const auto a = layout[inner]["domain"], b = layout[outer]["domain"];
        return b[0] < a[0] && a[1] < b[1];
    };
    EXPECT_TRUE(within("xaxis3", "xaxis") && within("yaxis3", "yaxis"));
    EXPECT_TRUE(within("xaxis4", "xaxis2") && within("yaxis4", "yaxis2"));
    EXPECT_LT(layout["yaxis3"]["domain"][1], .6) << "At the bottom";

    EXPECT_EQ(plot["playback"]["clocks"].size(), 1u);
    EXPECT_TRUE(html(fig, {.playback = true}).contains("id=\"slider\"")) << "Only the inset moves";

    /* The default corner of a legend and an inset is the same, so the legend gives way. */
    const auto corner = parse(figure::xy().line("A", t, e).inset(small))["layout"]["legend"];
    EXPECT_EQ(corner["xanchor"], "left");
    EXPECT_THROW(std::ignore = parse(figure::xyz().line("A", t, e, t).inset(small)), std::invalid_argument);
    EXPECT_NO_THROW(std::ignore = parse(figure::xy().line("A", t, e).inset(figure::xyz().line("B", t, e, t))));
}

/** Each pane has its own color scale, and its fields refer to it. */
TEST_F(Plotly, SeparatesColorScales)
{
    const double one[]{1, 1, 1}, two[]{1, 2, 3};
    const figure field = figure::xy()
                             .quiver({.label = "F", .x = t, .y = e, .u = one, .v = two})
                             .color_by(plots::series("S", two))
                             .colorbar();
    const auto plot = parse(plots::matrix({field, field}));
    EXPECT_EQ(plot["data"][1]["marker"]["coloraxis"], "coloraxis");
    EXPECT_EQ(plot["data"][3]["marker"]["coloraxis"], "coloraxis2");
    EXPECT_TRUE(plot["layout"]["coloraxis2"]["showscale"]);
    EXPECT_GT(plot["layout"]["coloraxis2"]["colorbar"]["x"], plot["layout"]["coloraxis"]["colorbar"]["x"]);
}

/** The page is only the plot until the window asks for more, and the mouse can do only what it allows. */
TEST_F(Plotly, FollowsTheWindow)
{
    const figure flat = figure::xy().line("A", t, e), space = figure::xyz().line("A", t, e, t);
    const auto plain = parse(flat), busy = parse(flat, {.toolbar = true, .hover = true});
    EXPECT_EQ(plain["config"]["displayModeBar"], false);
    EXPECT_EQ(plain["config"]["scrollZoom"], true);
    EXPECT_EQ(plain["layout"]["hovermode"], false);
    EXPECT_EQ(plain["layout"]["dragmode"], "pan") << "Plotly would draw a box, ImPlot moves the plot";
    EXPECT_EQ(busy["config"]["displayModeBar"], true);
    EXPECT_EQ(busy["config"]["showSendToCloud"], false) << "No button may offer to upload the data";
    EXPECT_EQ(busy["layout"]["hovermode"], "closest");

    const auto fixed = parse(flat, {.zoom = false, .pan = false});
    EXPECT_EQ(fixed["config"]["scrollZoom"], false);
    EXPECT_EQ(fixed["config"]["modeBarButtonsToRemove"], json({"zoom", "zoomIn", "zoomOut", "autoScale", "pan"}));
    EXPECT_EQ(fixed["layout"]["dragmode"], false);

    const auto drag = [&](const plots::window &settings) {
        return parse(space, settings)["layout"]["scene"]["dragmode"];
    };
    EXPECT_EQ(drag({}), "turntable");
    EXPECT_EQ(drag({.rotate = false}), "pan");
    EXPECT_EQ(drag({.pan = false, .rotate = false}), "zoom") << "Without it, the wheel would stop as well";
    EXPECT_EQ(drag({.zoom = false, .pan = false, .rotate = false}), false);

    const auto page = [](const plots::window &settings) {
        return html(figure::xy().line("A", t, e).animate({.time = t}), settings);
    };
    EXPECT_TRUE(page({}).contains("#controls { display: none"));
    EXPECT_TRUE(page({.playback = true}).contains("#controls { display: flex"));
    EXPECT_TRUE(page({}).contains("<body>"));
    EXPECT_TRUE(page({.input = false}).contains("<body inert>"));
    EXPECT_TRUE(page({.pan = false}).contains("{zoom: true, pan: false, rotate: true}"));
}

TEST_F(Plotly, UsesTheThemeAndFont)
{
    auto colors = plots::theme::dark;
    colors.frame = plots::white;
    colors.axis = plots::blue;
    colors.cycle.front() = plots::red;
    const auto file = [&](const char *name, const char *content) {
        std::ofstream(dir / name) << content;
        return (dir / name).string();
    };
    const plots::window settings{.theme = colors, .font = file("font.ttf", "abc")};
    const auto fig = figure::xy().line("A", t, e);
    auto plot = parse(fig, settings);
    EXPECT_EQ(plot["layout"]["paper_bgcolor"], "#ffffff");
    EXPECT_EQ(plot["layout"]["xaxis"]["color"], "#0000ff");
    EXPECT_EQ(plot["data"][0]["line"]["color"], "#ff0000");
    EXPECT_EQ(plot["layout"]["font"]["family"], "plot-font");
    EXPECT_TRUE(html(fig, settings).contains("src: url(data:font/ttf;base64,YWJj)"));
    EXPECT_FALSE(parse(fig)["layout"]["font"].contains("family"));

    for (const auto &path : {(dir / "missing.ttf").string(), file("collection.ttc", "ttcf and several fonts")})
    {
        EXPECT_THROW(std::ignore = html(fig, {.font = path}), std::invalid_argument) << path;
    }
}

TEST_F(Plotly, ShowsOnlyTheDataOnACanvas)
{
    const auto layout = parse(figure::xy().line(times, energy).canvas())["layout"];
    EXPECT_EQ(layout["title"]["text"], "");
    EXPECT_EQ(layout["xaxis"]["title"]["text"], "");
    EXPECT_EQ(layout["showlegend"], false);
    EXPECT_EQ(layout["margin"], json({{"l", 8}, {"r", 8}, {"t", 8}, {"b", 8}})) << "No room for a missing title";
    EXPECT_FALSE(parse(figure::xy().line(times, energy).ticks(false))["layout"].contains("margin"));
    EXPECT_EQ(parse(figure::xy().scatter("A", t, e).clip(false))["data"][0]["cliponaxis"], false);
}

/** Without fixed limits, Plotly would fit every frame again and the view would shake. */
TEST_F(Plotly, LeavesRoomForTheWholeRecording)
{
    const std::vector<double> x{0, 10}, y{1, 100};
    const auto moving = figure::xy().line("A", x, y).animate({.time = x});
    auto layout = parse(moving)["layout"];
    EXPECT_EQ(layout["xaxis"]["range"], json({-.5, 10.5}));

    auto log = parse(figure::xy().line("A", x, y).animate({.time = x}).logy().inverty())["layout"]["yaxis"]["range"];
    EXPECT_DOUBLE_EQ(log[0], 2.1);
    EXPECT_DOUBLE_EQ(log[1], -.1);
    EXPECT_FALSE(parse(figure::xy().line("A", x, y))["layout"]["xaxis"].contains("range"));
    EXPECT_EQ(parse(figure::xy().line("A", x, x).animate({.time = x}).xlim(0, 2))["layout"]["xaxis"]["range"],
              json({0., 2.}));
}

TEST_F(Plotly, DrawsArrows)
{
    const double x[]{0, 10}, zero[]{0, 0}, u[]{3, 0}, v[]{4, 0};
    const auto fig = figure::xy().quiver({.label = "Wind", .x = x, .y = zero, .u = u, .v = v, .longest = 5});
    auto plot = parse(fig);
    auto data = plot["data"];
    ASSERT_EQ(data.size(), 2) << "A legend entry and the arrows";
    EXPECT_EQ(data[0]["name"], "Wind");
    EXPECT_EQ(data[1]["type"], "quiver");
    EXPECT_EQ(data[1]["x"], json::array({0.})) << "The second arrow has no direction";
    EXPECT_DOUBLE_EQ(data[1]["u"][0], 3);
    EXPECT_DOUBLE_EQ(data[1]["v"][0], 4);
    EXPECT_FALSE(data[1].contains("meta"));
    EXPECT_EQ(plot["layout"]["xaxis"]["range"], json({-6., 16.})) << "Room for the arrows on both sides";

    const double up[]{0, 2};
    data = parse(figure::xyz().quiver(
        {.label = "Lift", .x = x, .y = zero, .z = zero, .u = zero, .v = zero, .w = up, .longest = 1}))["data"];
    ASSERT_EQ(data.size(), 3);
    auto &shafts = data[1], &heads = data[2];
    EXPECT_EQ(shafts["type"], "scatter3d");
    EXPECT_EQ(shafts["x"], json({10., 10., nullptr}));
    EXPECT_FLOAT_EQ(shafts["z"][1], .65f) << "The head takes the rest";
    EXPECT_EQ(heads["type"], "mesh3d");
    EXPECT_EQ(heads["z"][0], 1);
    EXPECT_EQ(heads["x"].size(), 5) << "The tip and four corners";
    EXPECT_EQ(heads["i"].size(), 4);
}

/** The vectors are packed as base64. The first ones are 1, 0 and -0.5 in units of the largest one. */
TEST_F(Plotly, PlaysArrows)
{
    const double when[]{0, 1}, x[]{0, 10}, zero[]{0, 0}, u[]{2e200, 0, -1e200, 0}, v[]{0, 0, 0, 1e200};
    auto data = parse(
        figure::xy().quiver({.label = "Force", .time = when, .x = x, .y = zero, .u = u, .v = v, .longest = 1}))["data"];
    auto &meta = data[1]["meta"];
    EXPECT_EQ(meta["show"], "arrows");
    EXPECT_EQ(meta["count"], 2);
    EXPECT_EQ(meta["positions"][0], json(x));
    EXPECT_EQ(meta["vectors"][0], json({{"unit", 2e200}, {"floats", "AACAPwAAAAAAAAC/AAAAAA=="}}));
    EXPECT_EQ(data[1]["u"], json({-1., 0.})) << "The data show the end of the recording";

    data = parse(figure::xyz().quiver(
        {.label = "Force", .time = when, .x = x, .y = zero, .z = zero, .u = u, .v = v, .w = v}))["data"];
    EXPECT_EQ(data[1]["meta"]["show"], "shafts");
    EXPECT_EQ(data[2]["meta"], json({{"show", "heads"}, {"clock", 0}, {"of", 1}}));
}

TEST_F(Plotly, SharesOneColorScale)
{
    const double x[]{0, 1, 2}, one[]{1, 1, 1}, pull[]{1, 10, 1000};
    const auto field = [&] {
        return figure::xy()
            .quiver({.label = "Gravity", .x = x, .y = x, .u = one, .v = one})
            .color_by({"Pull", pull, "N"});
    };
    auto plot = parse(field().colorbar());
    EXPECT_EQ(plot["data"][1]["marker"]["color"], json(pull));
    EXPECT_EQ(plot["data"][1]["marker"]["coloraxis"], "coloraxis");
    auto scale = plot["layout"]["coloraxis"];
    EXPECT_EQ(scale["cmax"], 1000);
    EXPECT_EQ(scale["colorscale"][0], json::parse(R"([0, "#440154"])"));
    EXPECT_EQ(scale["colorbar"]["title"]["text"], "Pull (N)");
    EXPECT_EQ(scale["showscale"], true);

    plot = parse(field().logcolor().colormap({.palette = plots::magma, .reverse = true}));
    EXPECT_EQ(plot["data"][1]["marker"]["color"], json({0., 1., 3.})) << "Plotly gets powers of ten";
    scale = plot["layout"]["coloraxis"];
    EXPECT_EQ(scale["cmax"], 3);
    EXPECT_EQ(scale["reversescale"], true);
    EXPECT_EQ(scale["colorbar"]["ticktext"][5], "1000") << "The labels show the original values";

    scale = parse(field().colormap(plots::paired))["layout"]["coloraxis"]["colorscale"];
    EXPECT_EQ(scale.size(), 24) << "Separate colors are not blended";

    auto spatial = parse(figure::xyz()
                             .quiver({.label = "Pull", .x = x, .y = x, .z = x, .u = one, .v = one, .w = one})
                             .color_by({"Pull", pull}))["data"];
    EXPECT_EQ(spatial[1]["line"]["color"].size(), 9) << "Two ends and a gap for each shaft";
    EXPECT_EQ(spatial[2]["intensity"].size(), 15) << "Five corners for each head";
    EXPECT_EQ(spatial[2]["intensity"][5], 10);
}

TEST_F(Plotly, ColorsAndSizesEachPoint)
{
    const auto dots = [] { return figure::xy().scatter("A", t, e); };
    const auto marker = [](const figure &fig) { return parse(fig)["data"].back()["marker"]; };
    const auto stars = dots().color_by(times).size_by(energy, {.small = 2, .large = 4});
    auto look = marker(stars);
    EXPECT_EQ(look["color"], json(t));
    EXPECT_EQ(look["coloraxis"], "coloraxis");
    EXPECT_EQ(look["line"]["color"], json(t)) << "The edge follows the fill";
    EXPECT_EQ(look["size"], json({4., 6., 8.})) << "Our sizes are radii";
    auto data = parse(stars)["data"];
    ASSERT_EQ(data.size(), 2);
    EXPECT_EQ(data[0]["marker"]["color"], "#21918c") << "The legend shows the middle of the palette";
    EXPECT_EQ(data[1]["showlegend"], false);
    EXPECT_EQ(marker(dots().color_by(times).logcolor())["color"], json({0., 1., 2.}));

    const std::vector shades{plots::red, plots::green, plots::blue};
    look = marker(dots().color_by(times).points({.colors = shades, .edges = shades, .opacity = {1, .5f, 0}}));
    EXPECT_EQ(look["color"], json({"#ff0000", "#00ff00", "#0000ff"})) << "Own colors win over color_by()";
    EXPECT_FALSE(look.contains("coloraxis"));
    EXPECT_EQ(look["opacity"], json({1., .5, 0.}));
    const auto hollow = plots::style{.marker_every = 2, .hollow = true};
    look = marker(dots().style(hollow).color_by(times));
    EXPECT_TRUE(look["color"].is_string());
    EXPECT_EQ(look["line"]["color"], json({1., 1., 100., 100.})) << "The gap after a sample repeats its value";

    look = marker(figure::xyz().scatter("A", t, e, t).size_by(energy).color_by(times));
    EXPECT_EQ(look["color"], json(t));
    EXPECT_EQ(look["size"].size(), 3);

    const auto hover = parse(dots().tooltip(energy))["data"][0];
    EXPECT_EQ(hover["customdata"], json(e));
    EXPECT_EQ(hover["hovertemplate"], "x = %{x}<br>y = %{y}<br>Energy = %{customdata:.6~g} J");
}

/** A flat line in Plotly has one color, so the page gets one trace per color. In 3D, one trace is enough. */
TEST_F(Plotly, ColorsLines)
{
    const std::vector<double> x{0, 1, 2, 3, 4}, level{0, 0, 9, 0, 0};
    const plots::series field("Level", level);
    auto data = parse(figure::xy().line("A", x, x).color_by(field).colormap(plots::grayscale))["data"];
    ASSERT_EQ(data.size(), 4) << "Legend entry, two colors, and the color bar";
    EXPECT_FALSE(data[0].contains("showlegend"));
    EXPECT_EQ(data[1]["x"], json({2, 3})) << "The piece after sample 2 has its color";
    EXPECT_EQ(data[2]["x"], json({0, 1, 2, nullptr, 3, 4}));
    EXPECT_EQ(data[2]["line"]["color"], "#fbfbfb");
    EXPECT_EQ(data[2]["legendgroup"], "A");
    EXPECT_EQ(data[3]["marker"]["coloraxis"], "coloraxis");

    data = parse(figure::xy().line("A", x, x).color_by(field).colormap(plots::deep))["data"];
    EXPECT_EQ(data[1]["line"]["color"], "#4c72b0") << "Separate colors stay exact";

    data = parse(figure::xyz().line("A", x, x, x).color_by(field))["data"];
    ASSERT_EQ(data.size(), 2);
    EXPECT_EQ(data[1]["line"]["color"], json(level));

    /* While playing, each part and the marker of the newest sample must know their samples. */
    data = parse(figure::xy().line("A", x, x).color_by(field).colormap(plots::grayscale).animate({.time = x}))["data"];
    ASSERT_EQ(data.size(), 5);
    EXPECT_EQ(data[2]["meta"], json({{"show", "part"}, {"clock", 0}, {"samples", {0, 1, 2, 2, 3, 4}}}));
    EXPECT_EQ(data[4]["meta"]["path"]["x"], json(x));
    EXPECT_EQ(data[4]["meta"]["marker"]["color"], json(level));
    EXPECT_EQ(data[4]["marker"]["color"], json::array({0.}));
}

/** Every setting the page would lose must be reported by name. */
TEST_F(Plotly, NamesWhatItCannotDraw)
{
    const auto flat = [] { return figure::xy().line("A", t, e); };
    const auto dots = [] { return figure::xy().scatter("A", t, e); };
    const auto space = [] { return figure::xyz().line("A", t, e, t); };
    std::vector<double> many;
    std::vector<plots::rgb> shades;
    for (int i = 0; i < 40; ++i)
    {
        many.push_back(i);
        shades.emplace_back(i, i, i);
    }
    const std::vector<std::pair<figure, std::string>> cases{
        {space().points({.opacity = {1, 0, 1}}), "points({.opacity}) in 3D"},
        {figure::xy().line("A", many, many).points({.colors = shades}), "more than 32 colors"},
        {flat().focus({.label = "A", .radius = 1}), "focus()"},
        {space().clip(false), "clip(false) in 3D"},
        {flat().legend({.padding = 9}), "legend padding and spacing"},
        {flat().symlogy(), "symlog"},
        {flat().yzoom(1, 2), "zoom limits"},
        {flat().xticks({.at = {1, 2}, .keep = true}), "custom ticks next to"},
    };
    for (const auto &[fig, name] : cases)
    {
        try
        {
            std::ignore = text(fig);
            ADD_FAILURE() << name << " was dropped silently";
        }
        catch (const std::invalid_argument &error)
        {
            EXPECT_NE(std::string(error.what()).find(name), std::string::npos) << error.what() << ", expected " << name;
        }
    }
    EXPECT_THROW(std::ignore = text(figure::xy()), std::invalid_argument) << "An empty figure";
}

TEST_F(Plotly, SavesAPage)
{
    const auto fig = figure::xy().line("</script><b>", t, e).animate({.time = plots::series("</script><b>", t)});
    plots::plotly::save(fig, {.file = "orbit.html", .folder = dir / "new"});
    const auto page = read(dir / "new" / "orbit.html");
    EXPECT_EQ(page, html(fig));
    EXPECT_EQ(page.find("</script><b>"), std::string::npos) << "A name must not end the script";
    EXPECT_NE(page.find("\\u003c/script>\\u003cb>"), std::string::npos);

    EXPECT_THROW(plots::plotly::save(fig, {.file = "orbit.jpg", .folder = dir}), std::invalid_argument);
    EXPECT_THROW(plots::plotly::save(fig, {.file = "../orbit", .folder = dir}), std::invalid_argument);
    EXPECT_THROW(plots::plotly::save(fig, {.file = "a.html", .folder = dir, .width = 9}), std::invalid_argument);
    std::filesystem::create_directories(dir / "folder.html"); /* A folder cannot be overwritten. */
    EXPECT_THROW(plots::plotly::save(fig, {.file = "folder.html", .folder = dir}), std::runtime_error);
}

/** Replace the browser that takes pictures with a script, so no test needs one or the internet. */
class PlotlyPicture : public Plotly
{
  protected:
    void SetUp() override
    {
        Plotly::SetUp();
        setenv("PLOTS_BROWSER", (dir / "browser").c_str(), 1);
    }
    void TearDown() override
    {
        unsetenv("PLOTS_BROWSER");
        Plotly::TearDown();
    }
    /// Install a stand-in that keeps its arguments and the page, writes a "picture" and reports a message.
    void install_browser(std::string_view message) const
    {
        std::ofstream(dir / "browser") << std::format("#!/bin/sh\n"
                                                      "for option; do echo \"$option\"\n"
                                                      "case $option in\n"
                                                      "--screenshot=*) echo png > \"${{option#*=}}\";;\n"
                                                      "file://*) cp \"${{option#file://}}\" '{0}/page';\n"
                                                      "ls \"$(dirname \"${{option#file://}}\")\" > '{0}/files';; esac\n"
                                                      "done > '{0}/options'\n"
                                                      "echo '{1}' >&2\n",
                                                      dir.string(), message);
        std::filesystem::permissions(dir / "browser", std::filesystem::perms::owner_all);
    }
    /// Return the message of a call that must fail.
    static std::string failure(auto call)
    {
        try
        {
            call();
        }
        catch (const std::runtime_error &error)
        {
            return error.what();
        }
        return {};
    }
};

TEST_F(PlotlyPicture, AsksTheBrowserForOneMoment)
{
    install_browser("plots: drawn");
    const auto fig = figure::xy().line("A", t, e).animate({.time = t});
    plots::plotly::save(fig, {.file = "orbit",
                              .folder = dir / "new",
                              .window = {.playback = true},
                              .width = 640,
                              .height = 480,
                              .transparent = true,
                              .fraction = .25});
    EXPECT_EQ(read(dir / "new" / "orbit.png"), "png\n");
    const auto options = read(dir / "options"), page = read(dir / "page");
    EXPECT_TRUE(options.contains("--window-size=640,480\n"));
    EXPECT_TRUE(options.contains("--default-background-color=00000000\n"));
    EXPECT_TRUE(page.contains("width: 640px; height: 480px"));
    EXPECT_TRUE(page.contains("elapsed = 0.25 * seconds;"));
    EXPECT_TRUE(page.contains("run(false)).then(() => console.log(\"plots: drawn\"))"));

    const auto start = options.find("file://") + 7;
    const std::filesystem::path source = options.substr(start, options.find('\n', start) - start);
    EXPECT_FALSE(std::filesystem::exists(source.parent_path())) << "The temporary folder is removed";

    /* Without these options the background stays. A copy of Plotly next to the picture is used. */
    std::ofstream(dir / "plotly-4.4.0.min.js") << "";
    plots::plotly::save(plots::matrix({fig, fig}), {.file = "still.png", .folder = dir});
    EXPECT_FALSE(read(dir / "options").contains("--default-background-color"));
    EXPECT_FALSE(read(dir / "page").contains("paper_bgcolor: clear"));
    EXPECT_TRUE(read(dir / "files").contains("plotly-4.4.0.min.js"));
}

/** A browser ends without an error even when it could draw nothing, so the page has to say that it worked. */
TEST_F(PlotlyPicture, ReportsWhatWentWrong)
{
    const auto fig = figure::xy().line("A", t, e);
    const auto save = [&] { plots::plotly::save(fig, {.file = "orbit", .folder = dir}); };
    EXPECT_TRUE(failure(save).contains("needs Chrome, Edge or Chromium"));
    install_browser("plots: no plotly");
    EXPECT_TRUE(failure(save).contains("needs the internet"));
    install_browser("some other line");
    EXPECT_TRUE(failure(save).contains("could not draw"));
    EXPECT_FALSE(std::filesystem::exists(dir / "orbit.png"));
    install_browser("plots: drawn");
    std::filesystem::create_directories(dir / "orbit.png"); /* A folder cannot be overwritten. */
    EXPECT_TRUE(failure(save).contains("Saving the picture failed"));

    EXPECT_THROW(plots::plotly::save(fig, {.file = "a", .folder = dir, .width = 0}), std::invalid_argument);
    EXPECT_THROW(plots::plotly::save(fig, {.file = "a", .folder = dir, .fraction = 2}), std::invalid_argument);
}

/** Replace the programs that open a browser. PATH holds nothing else, so the real one cannot start. */
class PlotlyShow : public Plotly
{
    std::string old_path_ = std::getenv("PATH");

  protected:
    void SetUp() override
    {
        Plotly::SetUp();
        setenv("PATH", dir.c_str(), 1);
    }
    void TearDown() override
    {
        setenv("PATH", old_path_.c_str(), 1);
        Plotly::TearDown();
    }
    /// Install a stand-in that waits for the file "go" and then writes down which page it got.
    void install_opener() const
    {
        const auto script = std::format("#!/bin/sh\n"
                                        "i=0\n"
                                        "while [ ! -e '{0}/go' ] && [ $i -lt 100 ]; do\n"
                                        "/bin/sleep .05; i=$((i+1)); done\n"
                                        "[ -e '{0}/go' ] || exit 1\n"
                                        "echo \"$1\" > '{0}/part' && /bin/mv '{0}/part' '{0}/opened'\n",
                                        dir.string());
        for (const auto *name : {"open", "xdg-open"})
        {
            std::ofstream(dir / name) << script;
            std::filesystem::permissions(dir / name, std::filesystem::perms::owner_all);
        }
    }
    /// Wait up to five seconds for the stand-in, which runs on its own.
    [[nodiscard]] bool opened() const
    {
        for (int i = 0; i < 100 && !std::filesystem::exists(dir / "opened"); ++i)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
        return std::filesystem::exists(dir / "opened");
    }
};

TEST_F(PlotlyShow, OpensThePageWithoutWaiting)
{
    install_opener();
    const auto fig = figure::xy().line("A", t, e);
    plots::plotly::show(fig);
    /* The stand-in only answers after "go". If show() waited for it, it would have given up by now. */
    std::ofstream(dir / "go") << "";
    ASSERT_TRUE(opened());

    std::string page = read(dir / "opened");
    page.pop_back(); /* The line break. */
    EXPECT_EQ(read(page), html(fig));
    std::filesystem::remove(page);
}

TEST_F(PlotlyShow, ReportsAMissingOpener)
{
    const auto fig = figure::xy().line("A", t, e);
    const plots::window controls{.toolbar = true};
    const auto check = [](auto show) {
        try
        {
            show();
            ADD_FAILURE() << "There is no program to open the page";
        }
        catch (const std::runtime_error &error)
        {
            const std::string message = error.what();
            const auto page = message.substr(message.find("The page is in ") + 15);
            EXPECT_TRUE(std::filesystem::remove(page)) << message;
        }
    };
    check([&] { plots::plotly::show(fig); });
    /* Without a backend, every spelling opens a page. */
    check([&] { fig.show(); });
    check([&] { fig.show(controls); });
    check([&] { fig.show({.toolbar = true}); });
    check([&] { plots::matrix({fig, fig}).show(); });
}
} // namespace
