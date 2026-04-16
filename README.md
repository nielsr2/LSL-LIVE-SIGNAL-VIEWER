# LSL Live Signal Viewer

Real-time visualization of [Lab Streaming Layer (LSL)](https://labstreaminglayer.org/) streams. Built with C++17, Qt6 Charts, and liblsl.

![Dark themed Qt6 application for viewing live LSL signals]

## Features

- **Auto-discovery** — continuously scans the network for available LSL streams
- **One-click connect** — connect/disconnect to any discovered stream from the sidebar
- **Rolling live chart** — real-time scrolling signal display with per-channel color coding
- **Adjustable time window** — control how many seconds of data are visible (0.5–120 s)
- **Multi-stream support** — view multiple streams simultaneously in separate tabs
- **Min-max decimation** — handles high sample-rate streams without lag
- **Dark theme** — polished dark UI matching the Augmented Cognition Lab aesthetic
- **Python example** — includes an EMG RMS processing pipeline that creates a second LSL stream, so you can view raw and processed signals side by side

## Building

### Prerequisites

- CMake ≥ 3.20
- Qt 6 with Charts module
- C++17 compiler (MSVC 2022, Clang, GCC)

liblsl is fetched automatically via CMake FetchContent.

### Build (shared)

```bash
cmake -B build
cmake --build build --config Release
```

### Build (static, Windows)

```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64 -DSTATIC_BUILD=ON
cmake --build build --config Release
```

## Usage

1. **Start the app** — it immediately begins scanning for LSL streams
2. **Connect** — click "Connect" next to any discovered stream in the sidebar
3. **Adjust time window** — use the spinner in the toolbar (default: 5 seconds)
4. **Zoom Y-axis** — scroll wheel on the chart; middle-click drag to pan vertically
5. **Fit Y** — click "↕ Fit Y" in the toolbar to auto-scale the Y axis

### Dual-Stream Example (Raw + Processed EMG)

1. Start your EMG source (e.g., Delsys Trigno, or the XDF LSL Replayer)
2. Run the included Python processing script:
   ```bash
   pip install pylsl numpy
   python examples/emg_rms_pipeline.py
   ```
3. Open LSL Live Signal Viewer — you'll see both streams:
   - **EMG** — the raw signal from your device
   - **EMG_RMS** — the RMS envelope computed by the Python script
4. Connect to both and observe real-time raw vs. processed signals in separate tabs

## Project Structure

```
├── CMakeLists.txt
├── src/
│   ├── main.cpp              # App entry, splash screen, dark theme
│   ├── MainWindow.h/cpp      # Central window wiring all components
│   ├── StreamDiscovery.h/cpp  # Background LSL stream resolver
│   ├── LslInletThread.h/cpp   # Per-stream sample puller
│   ├── LiveChartView.h/cpp    # Rolling real-time chart
│   └── StreamSidebar.h/cpp    # Stream list with connect/disconnect
├── examples/
│   └── emg_rms_pipeline.py   # Python EMG → RMS processing example
└── .github/workflows/
    └── build.yml             # CI for Windows + macOS
```

## License

Made with ❤️ in Augmented Cognition Lab
