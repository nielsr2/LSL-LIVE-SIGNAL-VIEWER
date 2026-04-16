"""
EMG RMS Processing Pipeline — Example for LSL Live Signal Viewer
=================================================================

This script:
  1. Discovers a raw EMG stream on the LSL network
  2. Computes a sliding-window RMS envelope with optional scaling
  3. Publishes the processed signal as a new LSL stream ("EMG_RMS")

Usage:
  1. Start your EMG source (e.g., Delsys Trigno, or the XDF LSL Replayer)
  2. Run this script:  python emg_rms_pipeline.py
  3. Open LSL Live Signal Viewer — you'll see both the raw EMG stream
     and the processed EMG_RMS stream available for connection

Requirements:
  pip install pylsl numpy
"""

import numpy as np
from pylsl import StreamInlet, StreamOutlet, StreamInfo, resolve_byprop

# 1. Find the raw EMG stream
print("Looking for EMG stream...")
streams = resolve_byprop('type', 'EMG', timeout=5)
if not streams:
    print("No EMG stream found. Make sure your EMG source is running.")
    exit(1)

inlet = StreamInlet(streams[0], max_buflen=60)
info = inlet.info()
fs = info.nominal_srate()       # e.g. 2000 Hz for Delsys
n_ch = info.channel_count()
print(f"Connected: {info.name()}, {fs} Hz, {n_ch} channels")

# 2. Create an outlet for the processed signal
window_s = 0.05     # 50 ms RMS window
hop_s = 0.01        # 10 ms hop → 100 Hz output rate

out_info = StreamInfo(
    name='EMG_RMS',
    type='EMG_Processed',
    channel_count=n_ch,
    nominal_srate=1.0 / hop_s,         # 50 Hz output
    channel_format='float32',
    source_id='emg_rms_pipeline'
)
outlet = StreamOutlet(out_info)
print(f"Publishing: EMG_RMS, {1.0/hop_s:.0f} Hz, {n_ch} channels")

# 3. Processing loop: sliding-window RMS with scaling
window_n = int(fs * window_s)
hop_n = int(fs * hop_s)
buf_data = np.zeros((0, n_ch))
buf_ts = np.zeros(0)
scale = 1000.0      # scale to a useful range for visualization

print("Processing... (Ctrl+C to stop)")
try:
    while True:
        samples, timestamps = inlet.pull_chunk(timeout=1.0, max_samples=1024)
        if not samples:
            continue

        buf_data = np.vstack([buf_data, np.asarray(samples)])
        buf_ts = np.concatenate([buf_ts, np.asarray(timestamps)])

        while len(buf_data) >= window_n:
            window = buf_data[:window_n]
            rms = np.sqrt(np.mean(window ** 2, axis=0)) * scale
            # Use the timestamp at the center of the window
            t = buf_ts[window_n // 2]
            outlet.push_sample(rms.tolist(), t)
            buf_data = buf_data[hop_n:]
            buf_ts = buf_ts[hop_n:]

except KeyboardInterrupt:
    print("\nStopped.")
