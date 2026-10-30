from conan import ConanFile
from conan.tools.cmake import CMake, cmake_layout

class DuckDuckConan(ConanFile):
    settings = "os", "compiler", "build_type", "arch"
    generators = "CMakeDeps", "CMakeToolchain"

    def configure(self):
        # The code needs C++20 (jthread, semaphore). Dependencies built for
        # an older standard are still compatible and are reused.
        if self.settings.compiler.cppstd:
            self.settings.compiler.cppstd = "20"

    def requirements(self):
        self.requires("boost/1.87.0")
        self.requires("gtest/1.16.0")
        self.requires("nlohmann_json/3.11.2")

    def layout(self):
        cmake_layout(self)

    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()
        cmake.test()
