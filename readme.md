# Have Fun, Screw Off!

HFSO is rollback based netcode inspired by <a href="https://www.ggpo.net/">GGPO</a>.
The goal of this project is to make code + feature improvements to the original concepts, as well as making libraries and bindings available to multiple platforms and languages.  Long term we intend for this project to be used in all kinds of online game projects, not just fighting games!


## Build
We are using CMake to make the multiplatform development a bit easier to do.


### Windows
HFPO uses CMake, and was originally developed on Windows 10, and Visual Studio 2022.
Other versions of Windows + Visual Studio may work, but aren't explicitly supported at this time.

Use the following command on windows to generate the project/solution files for VS 2022.
```
cmake -S . -B build/windows -G "Visual Studio 17 2022" -A x64
```

### Linux
TBD
```
cmake -S . -B build/linux
```

### macOS

Native builds are currently blocked because `src/Platform.h` only supports Windows and Linux. The commands below are for use once macOS support is added.

You’ll need the Xcode Command Line Tools or full Xcode, plus CMake 4.2 or newer. If either is missing, run the applicable command in Terminal. The CMake install command assumes you have Homebrew. [Apple’s Command Line Tools guide](https://developer.apple.com/documentation/xcode/installing-the-command-line-tools) · [Homebrew’s CMake formula](https://formulae.brew.sh/formula/cmake)

```sh
xcode-select --install
brew install cmake
```

From the repository root, build the static library, shared library, and example app, then run the example.

```sh
cmake -S . -B build/macos -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Debug
cmake --build build/macos --parallel
./build/macos/example-app
```

--------------------  
NOTE:  
https://mermaid.ai/open-source/syntax/flowchart.html

```mermaid
---
title: Polling Design
---
flowchart TD
A[DoPoll]-.->B{In Rollback?}
B -->|Yes| C[Do nothing]
B -->|No| X

subgraph X[My Subgraph]
    direction TB
    D[Network Receive \n Distribute Messages] -->
    E["Update Endpoints
       - update state/data
       - send data"] -->
    F[Handle Protocol Events]
end


```


<br />
<br />
<br />
<br />
<br />
<br />
<br />


