"""Package ImPlot3D with depth-sorted markers for the standalone renderer."""

from conan import ConanFile
from conan.tools.cmake import CMake, cmake_layout
from conan.tools.files import get, patch


class ImPlot3D(ConanFile):
    name = "implot3d"
    version = "0.5"
    license = "MIT"
    homepage = "https://github.com/brenocq/implot3d"
    package_type = "static-library"
    settings = "os", "arch", "compiler", "build_type"
    exports_sources = "CMakeLists.txt", "patches/*.patch"
    generators = "CMakeDeps", "CMakeToolchain"

    def requirements(self):
        """Expose the ImGui headers used by the public ImPlot3D interface."""
        self.requires("imgui/1.92.9b", transitive_headers=True)

    def layout(self):
        """Keep generated CMake files separate from the downloaded source."""
        cmake_layout(self)

    def source(self):
        """Verify the upstream archive before applying the local marker patch."""
        get(self, f"https://codeload.github.com/brenocq/implot3d/tar.gz/refs/tags/v{self.version}",
            sha256="61cb7730a4272fa7fde0c2b52c7c238064488d039ff0de43fa2e62aa2ddb9a2f",
            filename="implot3d.tar.gz", strip_root=True, destination="src")
        patch(self, base_path="src", patch_file="patches/extended-markers.patch")

    def build(self):
        """Configure and compile the static library for the selected Conan profile."""
        cmake = CMake(self)
        cmake.configure()
        cmake.build()

    def package(self):
        """Install the built library and public headers into the package."""
        CMake(self).install()

    def package_info(self):
        """Expose the installed library name to downstream build generators."""
        self.cpp_info.libs = ["implot3d"]
