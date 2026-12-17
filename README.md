# Env2CC

**Env2CC** is a cross-platform **VST3 / AU / Standalone** audio FX plugin built with C++20 and JUCE 8 that extracts the amplitude envelope from an audio track and converts it in real time into **MIDI Control Change (CC)** messages, while passing the audio through cleanly.

## Features

### Detector & Averaging
- **Averaging Modes**:
  - **Peak**: Instantaneous rectified peak follower
  - **RMS**: Exact sliding-window Root Mean Square
  - **SMA (Mean)**: Simple Moving Average of rectified amplitude `|x|`
  - **EMA (Exp)**: Exponential Moving Average
  - **RMS (dB)**: Log-scaled RMS (`-60 dB` to `0 dB`) for perceptual loudness tracking
- **Flexible Window Unit**: Switch between **Time (`0.5–500 ms`)** and **Samples (`1–16384 smp`)**
- **Ballistics**: Configurable **Attack** (`0–500 ms`), **Hold** (`0–500 ms`), and **Release** (`1–2000 ms`)
- **Input Conditioning**: Pre-gain (`-24 dB` to `+36 dB`), Detector High-Pass Filter (`20–2000 Hz`), and Channel Mode (`Stereo Avg`, `Stereo Max`, `Left`, `Right`)

### Scaler & Shaper
- **Scale** (`0.0x–4.0x`): Multiplicative depth/gain scaler
- **Offset** (`-1.0` to `+1.0`): Additive DC bias
- **Curve** (`0.2–5.0`): Power response curve (concave / linear / convex)
- **Floor** (`0.0–0.95`): Noise-floor threshold
- **Invert**: Invert the shaped envelope (`1 - env`) for ducking / inverse modulation

### MIDI CC Output & Visualization
- **MIDI Channel** (`1–16`) and **Target CC** (`0–127`, with live standard CC name readout)
- **Mapping Range**: Configurable **CC Min** (`0–127`) and **CC Max** (`0–127`) — supports inverted ranges (`CC Min > CC Max`)
- **CC Rate Limit** (`0–100 ms`) with change-only deduplication to prevent DAW MIDI flooding
- **MIDI Thru** and **Bypass** switches
- **Real-time Scope & CC Meter**: Live input waveform, scaled envelope curve, MIDI CC curve, and vertical range meter

## Building from Source

### Prerequisites
- CMake `>= 3.22`
- C++20 compiler (GCC 12+, Clang 15+, MSVC 2022+)
- On Linux: `libasound2-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxcomposite-dev libfreetype-dev libfontconfig1-dev libgl1-mesa-dev`

### Build & Test
```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

The built VST3 bundle is output to:
`build/Env2CC_artefacts/Release/VST3/Env2CC.vst3`

## License
MIT
