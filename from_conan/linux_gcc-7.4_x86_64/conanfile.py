from conans import ConanFile, CMake, tools
from conans.tools import load
import re, os

class SWInstallerConan(ConanFile):
    
    def requirements(self):
        self.requires("inudev_installer_linux_gcc-7.4_x86_64/%s@%s/%s" % (self.version, self.user, self.channel))
         
    def imports(self):
        self.copy("*.tar.gz", dst="../mydeb", src="")
        self.copy("vcs_linux_gcc-7.4_x86_64.txt", dst="../mydeb", src="")

