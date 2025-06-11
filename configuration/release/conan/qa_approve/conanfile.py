from conans import ConanFile, CMake, tools
from conans.tools import load
import re, os


class QAReleasePackConan(ConanFile):
    name = "qa_approve"
    def set_version(self):
        content = load(os.path.join(self.recipe_folder, "version.txt"))
        version = re.search(r"(.*)", content).group(1)
        self.version = version.strip().replace('"', '')
    license = "<Put the package license here>"
    author = "<Put your name here> <And your email here>"
    url = "<Package recipe repository url here, for issues about the package>"
    description = "Conan recipe for installers  do release to QA approved"
    settings = "os", "compiler", "build_type", "arch"
    options = {"shared": [True, False]}
    default_options = {"shared": False}
    generators = "compiler_args"
    exports_sources = "products/galactic/*", "products/humble/*", "InuSW*.txt"

    def package(self):
        self.copy("*", dst="", src="")