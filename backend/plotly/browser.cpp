/** @file
 * Open a page in the browser, or start one without a window and wait for the picture.
 */
#include "browser.h"
#include "schema.h"

#include <cerrno>
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <fcntl.h>
#include <format>
#include <spawn.h>
#include <stdexcept>
#include <sys/wait.h>
#include <system_error>
#include <thread>
#include <unistd.h>
#include <vector>

extern char **environ;

namespace plots::plotly
{
namespace
{
#ifdef __APPLE__
constexpr auto opener = "open";
#else
constexpr auto opener = "xdg-open";
#endif

/** Give up after this time, because a browser that hangs would block the program forever. */
constexpr std::chrono::seconds patience{60};

/** Where the browsers are. Names without a folder are searched in PATH. */
std::vector<std::string> browsers()
{
    if (const char *chosen = std::getenv("PLOTS_BROWSER"); chosen && *chosen)
    {
        return {chosen};
    }
#ifdef __APPLE__
    return {"/Applications/Google Chrome.app/Contents/MacOS/Google Chrome",
            "/Applications/Microsoft Edge.app/Contents/MacOS/Microsoft Edge",
            "/Applications/Chromium.app/Contents/MacOS/Chromium"};
#else
    return {"google-chrome", "google-chrome-stable", "chromium", "chromium-browser", "microsoft-edge"};
#endif
}

/** A new folder that only this user can read. It is removed with everything in it. */
class workspace
{
  public:
    workspace()
    {
        auto name = (std::filesystem::temp_directory_path() / "plot-XXXXXX").string();
        if (!mkdtemp(name.data()))
        {
            throw std::system_error(errno, std::generic_category(), "Creating a temporary folder failed");
        }
        folder_ = name;
    }
    ~workspace()
    {
        std::error_code ignored; /* A leftover file in the temporary folder is no reason to fail. */
        std::filesystem::remove_all(folder_, ignored);
    }
    workspace(const workspace &) = delete;
    workspace &operator=(const workspace &) = delete;

    [[nodiscard]] std::filesystem::path operator/(std::string_view name) const
    {
        return folder_ / name;
    }

  private:
    std::filesystem::path folder_;
};

/// Start the first browser that is installed. Its messages go to the log.
pid_t start(const std::vector<std::string> &options, const std::filesystem::path &log)
{
    posix_spawn_file_actions_t files;
    posix_spawn_file_actions_init(&files);
    posix_spawn_file_actions_addopen(&files, STDIN_FILENO, "/dev/null", O_RDONLY, 0);
    posix_spawn_file_actions_addopen(&files, STDOUT_FILENO, log.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0600);
    posix_spawn_file_actions_adddup2(&files, STDOUT_FILENO, STDERR_FILENO);
    /* A group of its own, so that stop() also reaches the helpers of the browser. */
    posix_spawnattr_t group;
    posix_spawnattr_init(&group);
    posix_spawnattr_setflags(&group, POSIX_SPAWN_SETPGROUP);
    posix_spawnattr_setpgroup(&group, 0);

    pid_t browser{};
    int error = ENOENT;
    for (const auto &name : browsers())
    {
        std::vector<const char *> arguments{name.c_str()};
        for (const auto &option : options)
        {
            arguments.push_back(option.c_str());
        }
        arguments.push_back(nullptr);
        /* posix_spawnp takes char *const * for historical reasons and does not change the text. */
        error = posix_spawnp(&browser, name.c_str(), &files, &group, const_cast<char *const *>(arguments.data()),
                             environ);
        if (error != ENOENT)
        {
            break;
        }
    }
    posix_spawnattr_destroy(&group);
    posix_spawn_file_actions_destroy(&files);
    if (error == ENOENT)
    {
        throw std::runtime_error("Plotly needs Chrome, Edge or Chromium to write a PNG file. Install one, set "
                                 "PLOTS_BROWSER to its path, save as .html, or use ImPlot");
    }
    if (error)
    {
        throw std::system_error(error, std::generic_category(), "Starting the browser failed");
    }
    return browser;
}

/// Wait until the browser has ended, and stop it when it takes too long.
void wait_for(pid_t browser)
{
    constexpr std::chrono::milliseconds pause{10};
    const auto deadline = std::chrono::steady_clock::now() + patience;
    while (waitpid(browser, nullptr, WNOHANG) == 0)
    {
        if (std::chrono::steady_clock::now() > deadline)
        {
            kill(-browser, SIGKILL);
            waitpid(browser, nullptr, 0);
            throw std::runtime_error(std::format("The browser took longer than {} to draw the picture", patience));
        }
        std::this_thread::sleep_for(pause);
    }
}
} // namespace

/**
 * The shell starts the program that opens files in the background and ends at once, so this never waits
 * for the browser. Its output is dropped, because it would appear in the middle of a terminal interface.
 */
void open_in_browser(const std::filesystem::path &page)
{
    constexpr auto script = R"(command -v "$0" >/dev/null || exit 1; "$0" "$1" >/dev/null 2>&1 &)";
    const auto file = page.string();
    const char *arguments[]{"sh", "-c", script, opener, file.c_str(), nullptr};
    pid_t shell{};
    /* posix_spawn takes char *const * for historical reasons and does not change the text. */
    const int error = posix_spawn(&shell, "/bin/sh", nullptr, nullptr, const_cast<char *const *>(arguments), environ);
    if (error)
    {
        throw std::system_error(error, std::generic_category(), "Opening the browser failed");
    }
    int status{};
    waitpid(shell, &status, 0);
    if (status)
    {
        throw std::runtime_error(
            std::format("Opening the browser needs the program {}. The page is in {}", opener, file));
    }
}

void take_picture(const std::string &page, const picture &still, const std::filesystem::path &target)
{
    const workspace work;
    const auto source = work / "page.html", image = work / "picture.png", log = work / "log";
    write(source, page);
    const auto script = std::format("plotly-{}.min.js", script_version);
    if (const auto copy = std::filesystem::absolute(target).parent_path() / script; std::filesystem::exists(copy))
    {
        std::filesystem::create_symlink(copy, work / script);
    }

    /* The time budget is counted by the clock of the page, which stands still while it loads or computes. */
    std::vector<std::string> options{"--headless",
                                     "--user-data-dir=" + (work / "profile").string(),
                                     "--no-first-run",
                                     "--hide-scrollbars",
                                     "--force-device-scale-factor=1",
                                     "--enable-logging=stderr",
                                     "--virtual-time-budget=1000",
                                     std::format("--window-size={},{}", still.width, still.height),
                                     "--screenshot=" + image.string()};
    if (still.transparent)
    {
        options.emplace_back("--default-background-color=00000000");
    }
    options.push_back("file://" + source.string());
    wait_for(start(options, log));

    const auto messages = read(log);
    if (messages.contains(report::no_plotly))
    {
        throw std::runtime_error(
            std::format("A PNG file from Plotly needs the internet, or the file {} in the output folder", script));
    }
    if (!messages.contains(report::drawn) || !std::filesystem::exists(image))
    {
        throw std::runtime_error("The browser could not draw the picture");
    }
    std::error_code error;
    std::filesystem::copy_file(image, target, std::filesystem::copy_options::overwrite_existing, error);
    if (error)
    {
        throw std::runtime_error("Saving the picture failed: " + target.string());
    }
}
} // namespace plots::plotly
