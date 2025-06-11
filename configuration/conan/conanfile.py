from conans import ConanFile, CMake, tools
from conans.tools import load
import re, os


class InuRos2Conan(ConanFile):
    name = "inuros2"
    def set_version(self):
        content = load(os.path.join(self.recipe_folder, "include/Version.h"))
        version = re.search(r"#define INUROS_VERSION_STR (.*)", content).group(1)
        self.version = version.strip().replace('"', '')
    license = "<Put the package license here>"
    author = "<Put your name here> <And your email here>"
    url = "<Package recipe repository url here, for issues about the package>"
    description = "Conan recipe for InuROS2 debian for all platforms."
    settings = "os", "compiler", "build_type", "arch"
    options = {"shared": [True, False]}
    default_options = {"shared": False}
    generators = "compiler_args"
    exports_sources = "package_output/*"

    def package(self):
        self.copy("*humble*ARM*", dst="humble/arm", src="package_output", excludes=("*.deb"))
        self.copy("*galactic*ARM*", dst="galactic/arm", src="package_output", excludes=("*.deb"))
        self.copy("*humble*AMD*", dst="humble/Linux", src="package_output", excludes=("*.deb"))
        self.copy("*galactic*AMD*", dst="galactic/Linux", src="package_output", excludes=("*.deb"))
        self.copy("*.deb", dst="humble/Linux", src="package_output/humble")
        self.copy("*.deb", dst="galactic/Linux", src="package_output/galactic")
        self.copy("InuSW*.txt", dst=".", src="package_output")