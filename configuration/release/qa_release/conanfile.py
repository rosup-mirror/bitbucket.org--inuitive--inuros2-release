from conans import ConanFile, CMake, tools

from conans.tools import load

import re, os

class InstallerPackConan(ConanFile):
    name="inuros2_download_release_qa"
    def requirements(self):
        with open("inuros2_products_list.txt") as product:
            for package_name in product.readlines():
                self.requires(package_name.strip() + "/%s@%s/%s" % ( self.version, self.user, self.channel))
                
    def imports(self):
        self.copy("*", dst="galactic", src="galactic")
        self.copy("*", dst="humble", src="humble")
        self.copy("*.txt", dst="", src="")
