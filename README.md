# CXWindows16Emulator

Run compatible 16-bit Windows NE programs with modeled Windows services and a VGA display.

## Run

```sh
CXWindows16Emulator PROGRAM.EXE
```

Use `CXWindows16EmulatorTUI` for the terminal interface or `CXWindows16EmulatorGUI` for the desktop interface. Use `--workdir` to map the working directory and `--mount D=/path` to expose an additional guest drive.

## Build and package

Initialize the pinned dependencies under `dep/`. The Linux GUI requires GTK 3 development headers.

```sh
git submodule update --init --recursive
cmake -S . -B build -DBUILD_TESTING=OFF
cmake --build build --config Release
```

The maintained layout also works with a sibling `_mylibs/` directory and CXEmulator beside this checkout.

Run `bash packaging/linux.sh` on Linux or `packaging\windows.cmd` on Windows. The archive is written to `release/`.
