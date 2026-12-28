from pathlib import Path

from conan import ConanFile
from conan.tools.build import check_min_cppstd
from conan.tools.cmake import CMake, CMakeDeps, CMakeToolchain, cmake_layout
from conan.tools.files import copy


class AstroPlot(ConanFile):
    name = "astro-plot"
    version = "0.1.0"
    description = "C++23 plotting library that draws the same figure with Plotly or ImPlot"
    license = "MIT"
    url = "https://github.com/daebecodin/astro-plot"
    package_type = "static-library"
    settings = "os", "compiler", "build_type", "arch"
    options = {"with_implot": [True, False]}
    # Plotly is always there. It needs only a JSON library, and ImPlot saves its .html files with it.
    default_options = {"with_implot": True}
    exports_sources = "CMakeLists.txt", "LICENSE", "include/*", "backend/*", "tests/*"

    def requirements(self):
        self.requires("nlohmann_json/3.12.0")
        if self.options.with_implot:
            self.requires("imgui/1.92.9b")
            self.requires("implot/1.1")
            # The recipe in conan/implot3d packages this release with more marker shapes.
            self.requires("implot3d/0.5")
            self.requires("sdl/3.4.16")

    def build_requirements(self):
        self.test_requires("gtest/1.17.0")

    def validate(self):
        check_min_cppstd(self, 23)

    def layout(self):
        cmake_layout(self)

    def generate(self):
        toolchain = CMakeToolchain(self)
        toolchain.cache_variables["PLOTS_PLOTLY"] = True
        toolchain.cache_variables["PLOTS_GUI"] = bool(self.options.with_implot)
        toolchain.generate()
        CMakeDeps(self).generate()

    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()
        if not self.conf.get("tools.build:skip_test", default=False, check_type=bool):
            cmake.ctest(["--output-on-failure"])

    def package(self):
        source = Path(self.source_folder)
        package = Path(self.package_folder)
        copy(self, "LICENSE", source, package / "licenses")
        copy(self, "*.h", source / "include", package / "include")
        for library in ("*.a", "*.lib"):
            copy(self, library, self.build_folder, package / "lib", keep_path=False)

    def package_info(self):
        # The targets have the same names as in CMakeLists.txt, so both ways to use the library link alike.
        self.cpp_info.set_property("cmake_file_name", "plots")
        self._component("plots", [])
        self._component("plots_plotly", ["plots", "nlohmann_json::nlohmann_json"])
        if self.options.with_implot:
            self._component("plots_backend", ["imgui::imgui", "implot::implot", "implot3d::implot3d", "sdl::sdl3"])
            self._component("plots_gui", ["plots", "plots_plotly", "plots_backend"])

    def _component(self, name, requires):
        """Describe one target. Only `plots` has no library, because it is header-only."""
        component = self.cpp_info.components[name]
        component.set_property("cmake_target_name", name)
        component.libs = [] if name == "plots" else [name]
        component.bindirs = []
        component.requires = requires
