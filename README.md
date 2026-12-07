# Computer Graphics I

Welcome to the **Computer Graphics I** exercise skeleton. This guide will help you set up the required tools, compile your code, and run your exercises efficiently on various platforms. Follow the instructions below to get started!

## Requirements

To build and run your exercises, ensure you have the following installed:

* **CMake**: A cross-platform build system generator.
* **C++ Compiler**: Specific to your operating system (e.g., GCC on Linux/MacOS, MSVC on Windows).

## Installation Instructions

### Linux

To install the required dependencies on a Linux system, follow these steps:

1. Install `cmake`:
   ```bash
   sudo apt install cmake
   ```
2. Install `gcc` (GNU Compiler Collection):
   ```bash
   sudo apt install gcc g++
   ```
3. Install X11 and OpenGL dependencies (tested on Ubuntu 24.04):
   ```bash
   sudo apt install libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl-dev
   ```

### Windows
1. Download and install [CMake](https://cmake.org/download/#latest).
2. Install the Microsoft Visual C++ (MSVC) compiler, which is part of [Visual Studio](https://visualstudio.microsoft.com/downloads/).
   Note: You are not required to use the Visual Studio IDE itself - feel free to use any editor of your choice once MSVC is installed.

### MacOS

On MacOS, you can use Homebrew to install `cmake` and Xcode to install `clang`:

1. Install `cmake` via Homebrew:
   ```bash
   brew install cmake
   ```
2. Install the Xcode command line tools, which include `clang`:
   ```bash
   xcode-select --install
   ```

## Compiling Your Code

Once you have installed the necessary tools, follow these steps to compile your code:

1. Open a terminal.
2. Navigate to the root directory of your project, where the CMakeLists.txt file is located.
3. Generate the build files using CMake:
   ```bash
   cmake -B build -S . -DCMAKE_BUILD_TYPE=Release
   ```
   The `Release` build type optimizes the compiled code for performance, though it removes debugging information. If you wish to debug your program, use `Debug` instead:
   ```bash
   cmake -B build -S . -DCMAKE_BUILD_TYPE=Debug
   ```
   *Note* (Windows): The flag `DCMAKE_BUILD_TYPE` is ignored if you use Visual Studio because the generated solution supports both `Debug` and `Release` builds. The desired configuration must be appended to the compile command below (`... --config Release`, `... --config Debug`).
4. Compile your code:
   ```bash
   cmake --build build --parallel
   ```
   *Note*: You will need to re-run this command whenever you modify your code.

## Running Your Program

Once compiled, you can execute your program. Below are the instructions for different platforms (`{CONFIG}` is either one of `Debug` or `Release`):

### Linux

To run the executable on Linux, use:
```bash
./build/{CONFIG}/ex0
```

### Windows

On Windows, execute:
```bash
.\build\{CONFIG}\ex0.exe
```

### MacOS

For MacOS users, the command is:
```bash
./build/{CONFIG}/ex0
```

## Working with an IDE

If you prefer to work within an Integrated Development Environment (IDE), you can easily set it up to handle compilation and execution for you.

### Visual Studio Code

For those using Visual Studio Code, we recommend installing the following extensions to streamline your workflow:

* [CMake Tools](https://marketplace.visualstudio.com/items?itemName=ms-vscode.cmake-tools): Manages CMake configuration and builds.
* [C/C++](https://marketplace.visualstudio.com/items?itemName=ms-vscode.cpptools): Provides C++ IntelliSense, debugging, and code browsing.

Once the extensions are installed, Visual Studio Code will assist in managing your build process, allowing you to focus on writing and testing your code without needing to manually compile it in the terminal.

## Final remarks

By following this guide, you should be able to set up your environment, compile your projects, and run your exercises smoothly across different platforms. Enjoy coding and exploring the world of Computer Graphics!