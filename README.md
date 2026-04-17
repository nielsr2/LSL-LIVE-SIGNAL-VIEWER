# LSL Live Signal Viewer

![LSL Live Signal Viewer screenshot](LSLLiveSignalViewer_Fo2AYw5S3A.png)

Real-time visualization of Lab Streaming Layer (LSL) streams, built with C++17, Qt6 Charts, and liblsl.

## Overview

LSL Live Signal Viewer discovers streams on your network and lets you connect to them instantly for low-latency plotting. It is designed for biosignal and real-time experimentation workflows where seeing clean, scrolling data quickly matters.

The repository also includes a Python processing example that publishes a derived stream (RMS envelope) so you can compare raw and processed EMG side by side.

## Features

- Auto-discovery of available LSL streams
- One-click connect/disconnect from the sidebar
- Rolling live chart with per-channel color coding
- Adjustable visible time window (0.5 to 120 seconds)
- Multi-stream support (separate tabs)
- Min-max decimation for high sample-rate streams
- Dark theme tuned for long monitoring sessions
- Python example pipeline for EMG RMS processing

## Requirements

- CMake 3.20+
- Qt 6 (Charts module required)
- C++17 compiler (MSVC 2022, Clang, or GCC)

liblsl is fetched automatically via CMake FetchContent.

## Build

### Shared build

```bash
cmake -B build
cmake --build build --config Release
```

### Static build (Windows)

```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64 -DSTATIC_BUILD=ON
cmake --build build --config Release
```

## Run

1. Launch the application from your build output.
2. Wait for stream discovery to populate the sidebar.
3. Click Connect on one or more streams.
4. Use the toolbar to change the time window.
5. Use mouse wheel to zoom Y and Fit Y to auto-scale.

## Python Example (EMG RMS Pipeline)

Install dependencies and run:

```bash
pip install pylsl numpy
python examples/emg_rms_pipeline.py
```

Python example code:

```python
import numpy as np
from pylsl import StreamInlet, StreamOutlet, StreamInfo, resolve_byprop

print("Looking for EMG stream...")
streams = resolve_byprop('type', 'EMG', timeout=5)
if not streams:
   print("No EMG stream found. Make sure your EMG source is running.")
   exit(1)

inlet = StreamInlet(streams[0], max_buflen=60)
info = inlet.info()
fs = info.nominal_srate()
n_ch = info.channel_count()

window_s = 0.05
hop_s = 0.01

out_info = StreamInfo(
   name='EMG_RMS',
   type='EMG_Processed',
   channel_count=n_ch,
   nominal_srate=1.0 / hop_s,
   channel_format='float32',
   source_id='emg_rms_pipeline'
)
outlet = StreamOutlet(out_info)

window_n = int(fs * window_s)
hop_n = int(fs * hop_s)
buf_data = np.zeros((0, n_ch))
buf_ts = np.zeros(0)

while True:
   samples, timestamps = inlet.pull_chunk(timeout=1.0, max_samples=1024)
   if not samples:
      continue

   buf_data = np.vstack([buf_data, np.asarray(samples)])
   buf_ts = np.concatenate([buf_ts, np.asarray(timestamps)])

   while len(buf_data) >= window_n:
      window = buf_data[:window_n]
      rms = np.sqrt(np.mean(window ** 2, axis=0)) * 1000.0
      t = buf_ts[window_n // 2]
      outlet.push_sample(rms.tolist(), t)
      buf_data = buf_data[hop_n:]
      buf_ts = buf_ts[hop_n:]
```

When running, you should see two streams in the viewer:

- EMG (raw)
- EMG_RMS (processed)

## Repository Layout

```text
CMakeLists.txt
src/
  main.cpp
  MainWindow.h / MainWindow.cpp
  StreamDiscovery.h / StreamDiscovery.cpp
  LslInletThread.h / LslInletThread.cpp
  LiveChartView.h / LiveChartView.cpp
  StreamSidebar.h / StreamSidebar.cpp
examples/
  emg_rms_pipeline.py
resources/
```

## License

Made in Augmented Cognition Lab.
