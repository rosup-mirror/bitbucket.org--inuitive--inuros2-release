from conans import ConanFile, CMake, tools

from conans.tools import load

import re, os

class InstallerApprovedPackConan(ConanFile):
    name="inuros_download_release_to_qa_approved"
    def requirements(self):
        self.requires("products/%s@%s/%s" % ( self.version, self.user, self.channel))

    def imports(self):
        self.copy("*", dst="", src="", folder=True)
