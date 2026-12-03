# AETHER 3.0 Hardware Monitor

AETHER is a real-time hardware monitoring application for Windows that I developed using C++ and Qt. It allows you to monitor your CPU, GPU, RAM, storage and network performance, with live graphs and a modern interface. It currently supports both Intel and AMD processors, but only NVIDIA graphics cards.

I'm still learning programming, and I created this project with the help of OpenAI Codex to improve my skills and learn more about software development. AETHER is a personal project that I plan to keep improving over time.

Any feedback, suggestions or bug reports are welcome!

AETHER is built with C++20 and Qt 6.12.1. The Dashboard, CPU, GPU, RAM, Storage, Network and Settings pages share interface components and show 60-second history graphs. The optional compact sidebar and adaptive dashboard cards use a dark graphite theme with subtle blue and purple accents. Graphs scroll continuously between sensor readings; gauges and bars animate value changes unless Reduce interface animations is enabled. The `?` button beside the Dashboard title explains its metrics, graphs and `N/A` values in the selected language.

## Build and run

From PowerShell in the project directory:

```powershell
& 'C:/Qt/Tools/CMake_64/bin/cmake.exe' -S . -B build -G Ninja `
  -DCMAKE_BUILD_TYPE=Debug `
  -DCMAKE_PREFIX_PATH='C:/Qt/6.12.1/mingw_64' `
  -DCMAKE_MAKE_PROGRAM='C:/Qt/Tools/Ninja/ninja.exe' `
  -DCMAKE_CXX_COMPILER='C:/Qt/Tools/mingw1510_64/bin/g++.exe' `
  -DCMAKE_RC_COMPILER='C:/Qt/Tools/mingw1510_64/bin/windres.exe'
& 'C:/Qt/Tools/CMake_64/bin/cmake.exe' --build build --config Debug
.\build\AETHER.exe
```

These paths match the Qt and MinGW installation used during development; adjust them for your machine. After a fresh build, run `& 'C:/Qt/6.12.1/mingw_64/bin/windeployqt.exe' build/AETHER.exe` to copy the required Qt runtime files. VS Code uses `build`, as configured in `.vscode/settings.json`. Keep the generated `build/i18n` translation files beside the executable when moving it.

The smoke test checks navigation, page sampling, settings, all five translations and the Dashboard help dialog. It uses its own settings under `build/smoke_settings`:

```powershell
& 'C:/Qt/Tools/CMake_64/bin/ctest.exe' --test-dir build --output-on-failure
```

For a portable Windows distribution, build with `-DCMAKE_BUILD_TYPE=Release`, copy `AETHER.exe` and the generated `i18n` directory into a package folder, then run `windeployqt --release` on the copied executable. Distribute the entire folder as a ZIP; the executable needs the bundled DLLs and plugins beside it. The package does not include NVIDIA-SMI, which is supplied by a compatible NVIDIA driver.

## Project structure

- `src/pages`: Dashboard, CPU, GPU, RAM, Storage, Network and Settings pages.
- `src/ui/widgets` and `src/ui/windows`: shared components and the main window.
- `src/i18n` and `translations`: translation loader and catalogs for five languages.
- `src/tests/page_smoke.cpp`: application smoke test.
- `build`: CMake output and Qt runtime files, excluded from Git.

## Data sources and limitations

Capacities and data rates use decimal units: 1 KB = 1,000 bytes, 1 MB = 1,000,000 bytes, 1 GB = 1,000,000,000 bytes and 1 TB = 1,000,000,000,000 bytes. MiB values returned by NVIDIA-SMI are converted to bytes before formatting. Usage percentages are calculated from the original sensor counters.

The Total RAM card shows the nominal capacity of installed memory modules reported by `GetPhysicallyInstalledSystemMemory`. Used and available memory use decimal units; the percentage uses the addressable physical memory reported by Windows. The nominal installed capacity can differ from addressable memory.

- **GPU:** `nvidia-smi` runs asynchronously. The GPU page and Dashboard show the first NVIDIA GPU. Unsupported or unavailable readings display `N/A`. AMD and Intel graphics monitoring is not implemented.
- **CPU:** Windows provides processor usage and current frequency for compatible Intel and AMD processors. `MaxMhz` is shown as a base reference, not a guaranteed turbo frequency. CPU temperature and power display `N/A` without a reliable sensor.
- **RAM:** Windows `GlobalMemoryStatusEx` and `GetPerformanceInfo` provide memory readings. Committed memory, commit limit and Windows memory load remain available in the expandable Advanced details section.
- **Storage:** Qt detects mounted volumes. Windows APIs provide drive type and I/O counters when available; activity displays `N/A` when the driver does not expose reliable counters.
- **Network:** Qt provides local IP addresses, and Windows provides 64-bit traffic counters. Active adapters are summed in the main cards. VPNs or virtual adapters can cause the same traffic to appear on multiple interfaces; each adapter also shows its own counters.
- **Settings:** Windows startup remains disabled until selected. Its registry entry points to the current executable path and must be set again if the executable is moved.
- **Language:** English is the initial language. Italian, French, German and Spanish are also selectable in Settings. QTranslator loads the `.qm` files generated by CMake. Optional metric descriptions can be disabled.
- **Graphs:** The history covers 60 seconds. A grid, border and first-sample marker show where the collected trace begins.

Backups and build output are not part of this repository.
