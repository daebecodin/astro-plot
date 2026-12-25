from conan import ConanFile
from conan.tools.cmake import CMake, CMakeDeps, CMakeToolchain, cmake_layout


class AstroPlot(ConanFile):
    name = "astro-plot"
    settings = "os", "compiler", "build_type", "arch"
    options = {"with_tests": [True, False], "with_hdf5": [True, False]}
    default_options = {
        "with_tests": True,
        "with_hdf5": False,
        "highfive/*:with_eigen": False,
        "highfive/*:with_xtensor": False,
        "hdf5/*:enable_cxx": False,
        "hdf5/*:hl": False,
        "hdf5/*:with_zlib": True,
    }

    def requirements(self):
        if self.options.with_tests:
            self.test_requires("gtest/1.17.0")
        if self.options.with_hdf5:
            self.requires("highfive/3.1.1")
            # HighFive's Conan recipe pins 1.14.3. Keep Astro Plot on 1.14.6.
            self.requires("hdf5/1.14.6", override=True)

    def layout(self):
        cmake_layout(self)

    def generate(self):
        toolchain = CMakeToolchain(self)
        toolchain.cache_variables["BUILD_TESTING"] = bool(self.options.with_tests)
        toolchain.cache_variables["ASTRO_PLOT_HDF5"] = bool(self.options.with_hdf5)
        toolchain.generate()
        CMakeDeps(self).generate()

    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()
