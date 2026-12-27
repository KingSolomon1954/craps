import os
from conan import ConanFile
# from conan.tools.cmake import cmake_layout
from conan.tools.cmake import CMake

class AppRecipe(ConanFile):
    name = "RoyalCraps"  # Library name published to Conan Center
    license = "MIT Software License"
    settings = "os", "compiler", "build_type", "arch"
    generators = "CMakeToolchain", "CMakeDeps"

    # The GUI libraries are off by default. The static release build of the
    # console edition does not ask for them and must not need them.
    # Each setting has its own lock files: {debug,prod}.lock without the
    # GUI, gui-{debug,prod}.lock with it.
    options = {"gui": [True, False]}
    default_options = {
        "gui": False,
        "sfml/*:network": False,
    }

    def layout(self):
        self.folders.root = "../.."
        if self.settings.build_type == "Debug":
            btype = "debug"
        if self.settings.build_type == "Release":
            btype = "prod"
        self.folders.build = os.path.join("_build", btype)
        self.folders.generators = os.path.join("_build", btype, "generators")

    def requirements(self):
        self.requires("fmt/12.2.1");
        self.requires("cxxopts/3.3.1")
        self.requires("rang/3.2")
        self.requires("yaml-cpp/[~0.9.0]")
        self.requires("doctest/[~2.5.3]")
        if self.options.gui:
            self.requires("sfml/3.0.2")
        
    def configure(self):
        pass

    def build_requirements(self):
        pass

    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()
