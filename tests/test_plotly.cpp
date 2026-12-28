/** @file
 * Check the data, page and files that the Plotly backend writes.
 */
#include "plots/plotly.h"

#include <chrono>
#include <cstdlib>
#include <fstream>
#include <gtest/gtest.h>
#include <limits>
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

json parse(const figure &fig)
{
    return json::parse(plots::plotly::json(fig));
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
                         .line(times, energy, plots::style().color(plots::red).width(3))
                         .scatter("Samples", t, e, plots::style().marker_size(5))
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
    EXPECT_EQ(line["line"], json({{"color", "#ff0000"}, {"width", 3}}));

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

TEST_F(Plotly, DrawsMissingSamplesAsGaps)
{
    const std::vector<double> gap{1, std::numeric_limits<double>::quiet_NaN(), 3};
    EXPECT_EQ(parse(figure::xy().line("A", t, gap))["data"][0]["y"], json({1, nullptr, 3}));
}

/** Every setting the page would lose must be reported by name. */
TEST_F(Plotly, NamesWhatItCannotDraw)
{
    using plots::style;
    const auto flat = [] { return figure::xy().line("A", t, e); };
    const auto dots = [] { return figure::xy().scatter("A", t, e); };
    const auto space = [](plots::view start = {}) { return figure::xyz(start).line("A", t, e, t); };
    const std::vector<std::pair<figure, std::string>> cases{
        {flat().animate(t), "playback"},
        {flat().annotate(1, 1, "Here"), "annotations"},
        {flat().hline(1), "reference lines"},
        {space().xyplane(0), "planes"},
        {dots().color_by(energy).colorbar(), "color bars"},
        {dots().color_by(energy), "color_by()"},
        {dots().size_by(energy), "size_by()"},
        {flat().tooltip(energy), "tooltip()"},
        {flat().focus("A", 1), "focus()"},
        {space().box_scale(1, 2, 1), "box_scale()"},
        {space({.elevation = 10}), "start view"},
        {flat().grid(false), "grid lines"},
        {flat().legend(plots::legend().horizontal()), "legend settings"},
        {flat().symlogy(), "symlog"},
        {flat().xlim(0, 1), "axis limits"},
        {space().zbounds(0, 1), "zoom limits"},
        {flat().yzoom(1, 2), "zoom limits"},
        {flat().invertx(), "inverted"},
        {flat().fity(false), "fitting"},
        {flat().xticks({1, 2}), "ticks"},
        {flat().yformat(plots::format::fixed), "tick formats"},
        {flat().style(style().opacity(.5f)), "opacity"},
        {flat().style(style().pattern(plots::pattern::dashed)), "dashed"},
        {flat().marker(plots::marker::circle), "markers on lines"},
        {flat().style(style().marker_every(2)), "markers on lines"},
        {dots().marker(plots::marker::star), "marker shapes"},
        {dots().style(style().hollow()), "marker fill"},
    };
    for (const auto &[fig, name] : cases)
    {
        try
        {
            std::ignore = plots::plotly::json(fig);
            ADD_FAILURE() << name << " was dropped silently";
        }
        catch (const std::invalid_argument &error)
        {
            EXPECT_NE(std::string(error.what()).find(name), std::string::npos) << error.what() << ", expected " << name;
        }
    }
    EXPECT_THROW(std::ignore = plots::plotly::json(figure::xy()), std::invalid_argument) << "An empty figure";
}

TEST_F(Plotly, SavesAPage)
{
    const auto fig = figure::xy().line("</script><b>", t, e);
    plots::plotly::save(fig, "orbit", dir / "new");
    const auto page = read(dir / "new" / "orbit.html");
    EXPECT_EQ(page, plots::plotly::html(fig));
    EXPECT_EQ(page.find("</script><b>"), std::string::npos) << "A name must not end the script";
    EXPECT_NE(page.find("\\u003c/script>\\u003cb>"), std::string::npos);

    EXPECT_THROW(plots::plotly::save(fig, "orbit.png", dir), std::invalid_argument);
    EXPECT_THROW(plots::plotly::save(fig, "../orbit", dir), std::invalid_argument);
    std::filesystem::create_directories(dir / "folder.html"); /* A folder cannot be overwritten. */
    EXPECT_THROW(plots::plotly::save(fig, "folder", dir), std::runtime_error);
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
    EXPECT_EQ(read(page), plots::plotly::html(fig));
    std::filesystem::remove(page);
}

TEST_F(PlotlyShow, ReportsAMissingOpener)
{
    try
    {
        plots::plotly::show(figure::xy().line("A", t, e));
        FAIL() << "There is no program to open the page";
    }
    catch (const std::runtime_error &error)
    {
        const std::string message = error.what();
        const auto page = message.substr(message.find("The page is in ") + 15);
        EXPECT_TRUE(std::filesystem::remove(page)) << message;
    }
}
} // namespace
