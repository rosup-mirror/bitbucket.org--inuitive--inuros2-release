# CMake Cache Variables Documentation

This file documents the purpose and usage of each cache variable used in the CMake configuration (`settings.json`).

---

## General Build Configuration

| Variable                 | Type    | Default | Description                                                               |
|--------------------------|---------|---------|---------------------------------------------------------------------------|
| `USE_CONAN`             | `BOOL`  | `TRUE`  | If `TRUE`, downloads the latest version of packages from Conan.            |
| `CLEAN_CONAN`           | `BOOL`  | `TRUE`  | Cleans Conan-imported files that are no longer in use.                     |
| `CMAKE_VERBOSE_MAKEFILE`| `BOOL`  | `FALSE` | Enables detailed compilation messages.                                     |
| `CMAKE_TOOLCHAIN_FILE`  | `PATH`  | `cmake/linux_gcc-7.4_x86_64.cmake` | Specifies the toolchain file for cross-compilation. Alternatives available in comments. |

---

## Build Scope & Targets

| Variable             | Type    | Default | Description                                                               |
|----------------------|---------|---------|---------------------------------------------------------------------------|
| `BUILD_SANDBOX`     | `BOOL`  | `TRUE`  | If `TRUE`, builds the Sandbox in addition to other components.             |
| `INUSTREAMS_ONLY`   | `BOOL`  | `FALSE` | If `TRUE`, builds only InuStreams, wrappers, and Sandbox.                  |
| `BUILD_PYTHON`      | `STRING`| `NONE`  | Controls Python build: `NONE`, `ONLY`, or `ALL`.                           |
| `EXCLUDE_OPENCV_BASED_ALGO` | `BOOL` | `FALSE` | If `TRUE`, skips building algorithms that depend on OpenCV-heavy components. |
| `WITH_SANITIZIER` | `BOOL` | `FALSE` | If `TRUE`, compiles with Sanitizer.                                           |

---

## Dependency Management

| Variable             | Type    | Default | Description                                                                 |
|----------------------|---------|---------|-----------------------------------------------------------------------------|
| `LOCAL_RESOURCES`   | `BOOL`  | `FALSE` | If `TRUE`, uses local compilers/libs instead of Conan-provided packages.     |
| `OPEN_SOURCE`       | `BOOL`  | `FALSE` | If `TRUE`, builds without proprietary Inuitive code.                         |

---

## Override Conan Dependencies with Local Paths

| Variable               | Type    | Default | Description                                                         |
|------------------------|---------|---------|---------------------------------------------------------------------|
| `BOOST_ROOT`          | `PATH`  | `""`    | Path to local Boost library (if not using Conan version).            |
| `OPENCV_ROOT`         | `PATH`  | `""`    | Path to local OpenCV library (if not using Conan version).           |
| `OPENCV_VER`          | `STRING`| `""`    | Version of OpenCV to match the path provided in `OPENCV_ROOT`.       |
| `INU_COMMON_ROOT`     | `PATH`  | `""`    | Path to local InuCommon repository.                                  |
| `INU_ALGORUNTIME_ROOT`| `PATH`  | `""`    | Path to local InuAlgoRuntime repository.                             |
| `FW_ROOT`             | `PATH`  | `""`    | Path to local firmware repository.                                   |

---

## Output and Workspace

| Variable              | Type    | Default                          | Description                                      |
|-----------------------|---------|----------------------------------|--------------------------------------------------|
| `cmake.buildDirectory`| `PATH`  | `${workspaceFolder}/out`        | Directory where CMake will generate build output. |

---

## Visual Studio Code Appearance (Optional)

These are cosmetic settings for your VSCode environment and not part of the CMake configuration:

| Setting                      | Description                                   |
|-----------------------------|------------------------------------------------|
| `activityBar.background`    | Sets the background color of the activity bar. |
| `titleBar.activeBackground` | Background color of the active title bar.      |
| `titleBar.activeForeground` | Text color for the active title bar.           |
