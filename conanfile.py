from conan import ConanFile
from conan.tools.cmake import CMake, CMakeDeps, CMakeToolchain, cmake_layout


class AstroPlot(ConanFile):
    name = "astro-plot"
    settings = "os", "compiler", "build_type", "arch"
    options = {"with_tests": [True, False], "with_hdf5": [True, False]}
    default_options = {"with_tests": True, "with_hdf5": False}

    def requirements(self):
        if self.options.with_tests:
            self.test_requires("gtest/1.17.0")
        if self.options.with_hdf5:
            self.requires("hdf5/1.14.6", options={
                "enable_cxx": False, "hl": False, "with_zlib": True
            })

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
