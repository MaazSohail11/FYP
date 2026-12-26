<h1 align="center">FYP Prototype</h1>
<p align="center"><strong>A webcam mouse for Windows that learns how you pinch.</strong></p>
<p align="center">
  <img alt="Windows x64" src="https://img.shields.io/badge/Windows-x64-1769aa">
  <img alt="C++20" src="https://img.shields.io/badge/C%2B%2B-20-274568">
  <img alt="ONNX Runtime" src="https://img.shields.io/badge/ONNX_Runtime-CPU-65459b">
  <img alt="Calibration" src="https://img.shields.io/badge/Calibration-25_targets-087b70">
  <img alt="License MIT" src="https://img.shields.io/badge/License-MIT-435264">
</p>

<p align="center">
  <a href="#quick-start">Quick start</a> · <a href="#gestures">Gestures</a> ·
  <a href="#calibration">Calibration</a> · <a href="#architecture">Architecture</a> ·
  <a href="#module-guide">Modules</a> · <a href="#libraries">Libraries</a> ·
  <a href="#training">Training</a> · <a href="#verification">Tests</a>
</p>

FYP Prototype turns a webcam into a desktop pointing device. Move your palm to aim, pinch to select, and hold the same pinch to open a file. A ring on the camera preview shows exactly when the app will send the second click. The pointer stays anchored while you decide.

The Windows application runs locally on the CPU. A camera supplies hand images, two vision models locate the joints, and a personal profile translates the distances between them into actions. The optional Python tools train the gesture and motion networks. You can build and run the desktop application with the supplied weights.

## Quick start

**Already have a portable build?** Extract the whole folder, keep `onnxruntime.dll` and `models/` beside `fyp_prototype.exe`, and launch the executable. Start with control paused. Check that the camera sees your wrist and all five fingertips, then choose **Initialize hand**. Use **Ctrl+Alt+M** to toggle control after setup.

### Build from source

Use 64-bit Windows 10 or 11, a webcam, Git, CMake 3.25+ for the version 6 presets, Ninja and a C++20 Windows toolchain. Open an x64 Developer PowerShell with Visual Studio C++ tools and the Windows SDK, or a shell with a MinGW-compatible compiler and resource compiler on PATH. The first configure downloads the pinned libraries, runtime, vision models and test images. The running app can operate offline.

Open PowerShell in the project folder and run:

```powershell
cmake --preset default
cmake --build --preset default --parallel 2
ctest --preset default
.\build\bin\fyp_prototype.exe
```

The default preset creates a Release build in `build/`. Use `cmake --preset debug` and `cmake --build --preset debug` for `build-debug/`. The project also supports explicit configuration with CMake 3.24 or newer. CMake copies the runtime and all four ONNX files into the output tree.

| PowerShell helper in [scripts](scripts/) | Purpose |
|---|---|
| `Rebuild-FYPPrototype.ps1` | Configure a Ninja Release build and compile with two parallel jobs |
| `Test-FYPPrototype.ps1` | Run CTest and print failures |
| `Launch-FYPPrototype.bat` | Start the PowerShell launcher by double-clicking |
| `Launch-FYPPrototype.ps1` | Start the application from its binary folder or run with `-Benchmark` |
| `Benchmark-FYPPrototype.ps1` | Choose a frame count with `-Frames` and optionally pass a photograph with `-Image` |
| `package.ps1` | Build, test and stage the executable, DLL, four models, README, license, notices and changelog into a portable ZIP under `dist/` |

The PowerShell helpers accept `-BuildDir`. Use a fresh directory for a different compiler or generator. Set `-DFYP_PROTOTYPE_DEPS_DIR=D:/fyp-cache` during configuration to put the dependency cache on another drive.

## Gestures

| Action | What to do | What happens |
|:--|:--|:--|
| Move | Show a relaxed open hand | The palm center drives the pointer across the virtual desktop |
| Left click | Touch thumb and index, then open before **350 ms** | The button goes down and up on release at the locked point |
| Double-click | Hold one thumb–index pinch still until the ring fills | Two down/up pairs land at one point. Holding longer keeps the cursor locked until release |
| Drag and drop | Pinch and move the palm beyond the buffer for two consecutive frames before the deadline | The button goes down at the anchor. Continue moving, then release to drop |
| Right click | Touch thumb and pinky, then release | The right button follows the pinky pinch |
| Scroll | Extend index and middle in a V, fold the other fingers and move vertically or sideways | Motion accumulates into vertical or horizontal wheel events |
| Pause or resume | Press **Ctrl+Alt+M** or hold a fist for about a second | The controller toggles once. Open your hand before another fist toggle |

### How the pointer stays on target

A pinch can shift your palm a few pixels before the camera sees contact. The engine keeps a short cursor history and looks back **100 ms** by default to recover the point you were aiming at. It freezes that point and starts the hold timer at the first pinch observation. A pending pinch keeps the left button up.

```mermaid
stateDiagram-v2
    Moving --> Locked: Index pinch begins
    Locked --> Moving: Open early / single click
    Locked --> Dragging: Palm exceeds buffer twice before deadline
    Locked --> Held: Deadline reached / double-click once
    Held --> Moving: Open / unlock
    Dragging --> Moving: Open / button up
    Locked --> PausedOrLost: Pause or lose hand / cancel
    Dragging --> PausedOrLost: Pause or lose hand / button up
    PausedOrLost --> Moving: Tracking and control resume with open hand
```

The drag decision uses the wrist and four knuckles in screen-scaled coordinates. It can detect motion even at the desktop edge where the visible pointer has reached its limit. The cursor itself uses smoothed coordinates. Once a drag starts, movement continues from the locked point. After release, the controller gradually reduces the offset between hand and pointer.

**Settings → Double-click hold** accepts 200–850 ms. **Drag buffer** accepts 4–60 pixels. Increasing the hold time gives you longer to start dragging. Increasing the buffer lets your hand move farther during a stationary hold.

## Calibration

Choose **Initialize hand** in the header. Control pauses while the live camera view shows a palm dot, a target ring and an animated example. Each of five stages visits the center, left, right, top and bottom. That gives **25 demonstrations** spanning different parts of the camera view.

| Stage | Demonstration | What the profile learns |
|:--|:--|:--|
| 1 · Move | Spread your fingers and hold the palm dot in each ring for 14 tracked frames | Open-hand reference and four boundaries of comfortable reach |
| 2 · Left click | During recording, make one natural thumb–index pinch and relax | Index contact distance and the shape of the fingers during a tap |
| 3 · Double-click | Make one steady thumb–index hold through the recording | Sustained contact and how much your palm shifts while you hold still |
| 4 · Right click | Bring thumb and pinky together and release | A separate gap for the little finger |
| 5 · Scroll | Hold a V sign and slide vertically inside the ring | Finger extension pattern during scrolling |

### What changes after each demonstration

**Reach.** The dashboard converts the mirrored palm center into fractions of the camera width and height. The outer targets define a rectangle. The mapper trims 14% from each side of that rectangle so that you can reach a monitor edge while the camera still sees the hand. It then scales the remaining rectangle across all Windows monitors, including displays with negative coordinates.

**Contact.** The app divides distances by the length from wrist to middle knuckle. For example, a thumb–index gap of 0.25 means a quarter of that length. The six values used in the drill are thumb–index gap, thumb–pinky gap and the four wrist-to-fingertip distances. This lets the app compare a hand near the webcam with the same hand farther away.

**Sampling.** Start inside the ring. After an 800 ms preparation period the drill records two seconds of tracked poses. You can move beyond the ring during a pinch. The prompt labels the recording, so an example can teach the app even when the current detector calls it Move. Each target contributes its closest 10% of samples, with at least two frames. The median across five targets limits the effect of an unusual example. Taps and holds contribute equally to the final index profile.

**Steadiness.** During each hold the app measures palm displacement in the middle portion of the recording. It takes the 90th percentile of those distances, then the median across targets. The suggested drag buffer is `clamp(1.5 × median + 4, 12, 60)` pixels. The hold timer stays under your control in Settings.

**Saving.** Retry target repeats one position. Cancel setup discards the draft. Finishing all stages activates the profile and writes it to `%APPDATA%\FYP Prototype\settings.ini`. Under **Gestures**, toggle **Use personal calibration** to switch between the saved profile and defaults. Repeating setup replaces the active profile on completion. Calibration updates measurements and settings locally. The ONNX weights change only when you run the training tools.

## Architecture

```mermaid
flowchart TD
    A[Webcam or still image] --> B[Latest frame]
    B --> C[Palm search and landmark tracking]
    C --> D[21 hand landmarks]
    D --> E[World coordinates]
    D --> F[Image coordinates]
    E --> G[81 features and gesture MLP]
    E --> H[Personal fingertip distances and finger reach]
    F --> I[Palm center and motion smoother]
    I --> J[Desktop mapper]
    G --> K[Gesture selection]
    H --> K
    K --> L[Gesture engine]
    J --> L
    L --> M[Windows SendInput]
    D --> N[Dashboard and optional CSV recorder]
    N --> O[Calibration profile]
    O --> H
    O --> J
```

The runtime divides work among capture, processing and the dashboard. The capture thread publishes the newest frame. Processing consumes it, applies pending settings and generates actions. The UI reads a snapshot and recent measurements so it can render plots without doing inference inside the render loop. If processing falls behind, using the newest camera frame keeps old movement from queuing up.

### One frame, from camera to click

1. Media Foundation supplies a timestamped image. The tracker searches for a palm when it needs a new hand and follows the region of interest while tracking succeeds.
2. The landmark model estimates 21 points in the image and in hand-relative 3D space. The dashboard draws the image points. Gesture analysis uses the 3D points.
3. The feature extractor calculates 15 joint angles, 10 tip-to-tip gaps, five wrist distances, five palm-center distances, four finger-direction angles and 42 hand-local coordinates. Together these form an **81-value vector**.
4. The model evaluates the pose. The runtime combines that result with the personal rules below. Separately, averaging the wrist and four knuckles yields the pointer location.
5. The smoother filters this point in frame-height units. The mapper accounts for aspect ratio, mirror preference, active region and virtual desktop size.
6. The gesture engine checks pose confidence, recent observations, timing and button state. It produces a list of move, button and wheel events. The Windows injector sends that list when control is enabled. Losing the hand releases held buttons and clears pending interaction state.

### Gesture recognition

The model and the click rules have distinct jobs. The neural classifier produces five scores. The pipeline accepts a fist at a score of at least 0.8. For clicks, the runtime measures the index and pinky gaps directly. A confident scroll score can also select scrolling in the default profile. With calibration active, the app compares the four finger reaches against the saved open and scroll examples.

The model has a historical middle-pinch output slot. The runtime assigns the right-button action to **thumb–pinky contact** using landmark geometry. This distinction matters when interpreting training reports or changing class labels.

For an index pinch, the saved contact gap is bounded to 0.10–0.32 palm lengths. A matching finger curl and a clearly separated pinky allow up to 0.025 extra tolerance. Opening uses a slightly wider release threshold to reduce rapid switching. A very clear calibrated pinch can enter on one frame. Less certain calibrated poses use two frames. The engine also requires a hand that appears already pinched to open before clicking.

### Pointer smoothing

| Mode | How it works | When to try it |
|:--|:--|:--|
| Raw | Uses the current palm estimate directly | Inspect tracking noise and compare filters |
| One Euro | Adjusts the low-pass cutoff with movement speed | Reduce small stationary tremors while preserving quick motion |
| AI smoother | Uses the last 16 raw positions and estimated camera rate to estimate the current point | Improve stability when aiming at small targets |
| AI smoother + prediction | Blends the denoised point with a one-frame-ahead estimate | Compensate for lag during continuous motion |

The learned filter receives 32 coordinates plus a frame-rate input. Prediction strength controls how far to blend toward the forecast. Changing modes or losing tracking clears the filter history. If the learned smoother is unavailable, the app can use One Euro. Compare the raw and filtered traces in **Smoothing** with your hand still, then repeat while moving between two targets.

## Module guide

For a click bug, start with the measured gaps in the dashboard, then inspect pose selection and finally the button events. For pointer lag, start with the capture and smoothing paths. These paths meet inside the processing loop.

| Source | Responsibility | Output or consumer |
|---|---|---|
| [app](src/app/) · `main.cpp` | Parse arguments, choose the camera or image source, set up application data, hotkey, benchmark and window lifetime | Owns the pipeline and dashboard. The resource script embeds the Windows icon and manifest |
| [capture](src/capture/) · `camera_source`, `mf_camera`, `image_source` | Define a common source interface, enumerate devices, negotiate capture and replay a photo | Timestamped frames suitable for both live processing and repeatable diagnostics |
| [core](src/core/) · `frame`, `clock`, `geometry`, `rolling_stats`, `log` | Store pixels and timestamps, measure elapsed time, calculate vector distances, summarize recent values and write diagnostics | Shared types and instrumentation used by all stages |
| [vision](src/vision/) · `ort_model`, `image_ops` | Load the CPU inference runtime, manage model sessions, prepare network inputs and convert coordinates | Tensor and image operations shared by detection and tracking |
| [vision](src/vision/) · `palm_detector`, `hand_landmarker`, `hand_tracker` | Decode palm candidates, crop the oriented hand, recover joints and update the next tracking region | One tracked hand with image landmarks, world landmarks, handedness and confidence |
| [ai](src/ai/) · `features`, `gesture_classifier` | Convert landmark geometry to a stable feature order, run the gesture MLP and associate scores with pose slots | Scores for the processing loop and diagnostic labels |
| [ai](src/ai/) · `smoother`, `one_euro`, `ai_smoother` | Estimate frame rate, choose the filter, maintain motion history and blend prediction | A continuous palm point for mapping |
| [pipeline/settings.h](src/pipeline/settings.h) and [settings.cpp](src/pipeline/settings.cpp) | Store preferences, normalize contact rules, read profile fields and resolve the active rectangle | Shared settings for the dashboard and processor |
| [pipeline.cpp](src/pipeline/pipeline.cpp) | Coordinate frame delivery, inference, pose selection, recording, filtering, virtual-screen mapping and snapshots | One control update per processed frame plus live metrics |
| [control](src/control/) · `cursor_mapper` | Mirror, clamp and scale the camera rectangle to the Windows virtual desktop | Desktop pixel coordinates |
| [gesture_engine.cpp](src/control/gesture_engine.cpp) | Smooth pose scores, require an open hand on entry, track pending clicks, holds, drags, scroll and pause | Ordered actions, progress and counters. Scripted tests can drive this directly |
| [control](src/control/) · `mouse_action`, `mouse_injector` | Represent actions, convert them to absolute coordinates and Win32 button or wheel flags, track held buttons | Windows input events through `SendInput` |
| [recorder](src/recorder/) · `recorder` | Schedule labeled captures and write valid hand samples with timestamps | CSV files for optional offline experiments |
| [ui](src/ui/) · `d3d_window`, `dashboard` | Own the native window, graphics device, preview texture, tabs, calibration samples and live controls | The interactive setup and diagnostic interface |

### Dashboard guide

| Tab | What to inspect | A practical check |
|---|---|---|
| **Performance** | Camera FPS, dropped frames, processing times, latency and CPU usage | Compare palm detection during reacquisition with landmark time during steady tracking |
| **Smoothing** | Raw and filtered coordinates, jitter and prediction | Hold still for a few seconds, then trace a small square. Watch for rounded corners and overshoot |
| **Gestures** | Smoothed pose scores, personal calibration switch and action counters | A steady hold should increment Double clicks once. Check Drags if the pointer moved first |
| **Settings** | Camera, mirroring, region, timing, buffer, scroll and inference options | Use Apply and restart for changes that require reopening the camera |
| **Recorder** | Label, start delay, duration and sample count | Start a short labeled take and inspect the CSV before collecting a larger dataset |

## Libraries

The application uses C++20, Win32 resources, CMake and PowerShell. The training and model-export code uses Python 3.10+. The table distinguishes software loaded by the desktop app from tools used during a build or training run.

| Component | Role in this repository |
|---|---|
| **Windows Media Foundation** · `mfplat`, `mfreadwrite`, `mf`, `mfuuid` | Enumerate camera devices, connect the source reader and deliver video frames |
| **COM and Windows shell** · `ole32`, `oleaut32`, `uuid`, `shell32`, `shlwapi` | Initialize Windows components, resolve identifiers, handle application paths and open folders |
| **Win32 User32** | Register the global hotkey, read virtual desktop bounds and inject mouse input |
| **Direct3D 11**, **DXGI**, **D3DCompiler** | Create the rendering device and swap chain, upload camera textures and draw the dashboard |
| **DWM API** and **IMM32** | Support native window composition and input in the ImGui backend |
| **ONNX Runtime 1.30.0** | Load the four neural networks and execute CPU inference using the C API. CMake extracts the Windows DLL from a pinned wheel |
| **Dear ImGui 1.92.9** | Draw buttons, sliders, tabs, camera overlays, animated finger examples and progress rings |
| **ImPlot 1.0** | Plot rolling latency, motion and jitter traces inside the dashboard |
| **stb_image** · revision `2c980bb` | Decode still photos for the image source, integration tests and reproducible benchmarks |
| **doctest 2.5.3** | Register native test cases and report assertions through the test executable |
| **CMake**, **Ninja**, **CTest** | Resolve dependencies, build the core library, app and test executable, stage assets and run tests |
| **Python**, **setuptools**, **pip** | Install the optional training package in an isolated environment |
| **NumPy** | Generate arrays, transform landmarks, calculate features and compare motion errors |
| **PyTorch** | Train the two small neural networks offline |
| **ONNX** | Construct portable network graphs and serialize trained parameters |
| **ONNX Runtime for Python** | Run exported models against known inputs and compare predictions |
| **pytest** | Exercise geometry, synthetic data, motion windows and export behavior |
| **GitHub Actions** | Build Windows configurations, run native and Python tests, and exercise a still-image benchmark |

The exact download locations and checksums are in [Dependencies.cmake](cmake/Dependencies.cmake) and [Assets.cmake](cmake/Assets.cmake). The app uses the MediaPipe hand models distributed through OpenCV Zoo. Image preparation is implemented in C++ inside the vision directory.

### Runtime model inventory

| File under `bin/models/` | Input → result | Provisioning |
|---|---|---|
| `palm_detection_mediapipe_2023feb.onnx` | Full image → palm candidates and keypoints for the first crop | Downloaded at configure time |
| `handpose_estimation_mediapipe_2023feb.onnx` | Oriented crop → 21 joints, presence and handedness | Downloaded at configure time |
| [gesture_mlp.onnx](models/gesture_mlp.onnx) | 81 features → five pose scores | Tracked in Git with the [gesture evaluation](models/gesture_report.json) |
| [smoother.onnx](models/smoother.onnx) | Motion history and frame rate → current and predicted pointer position | Tracked in Git with the [motion evaluation](models/smoother_report.json) |

The reports describe the datasets used in those evaluations. A frame-level score measures how often the model labels a sample correctly. A successful double-click also depends on tracking continuity, the learned contact distances, stillness and how long the pinch lasts. Test those actions separately on your camera.

## Training

Use **Initialize hand** for everyday personalization. For model experiments, **Recorder** saves labeled rows with a timestamp in microseconds, handedness and both world and image coordinates for 21 joints. The camera preview stays in memory during normal operation. Recording produces landmark CSVs, and the screenshot command explicitly saves the dashboard image.

### Python workflow

From the repository root in PowerShell, create an environment and install the development dependencies. The two training commands can run independently. Keep the current ONNX files under version control so you can compare results.

```powershell
cd training
py -3.12 -m venv .venv
.\.venv\Scripts\python.exe -m pip install -e ".[dev]"
.\.venv\Scripts\python.exe -m pytest -q
.\.venv\Scripts\python.exe -m fyp_prototype_train.train_gestures
.\.venv\Scripts\python.exe -m fyp_prototype_train.train_smoother
cd ..
cmake --build --preset default
ctest --preset default
```

To include recordings, pass `--recordings "$env:APPDATA\FYP Prototype\recordings"` to the gesture trainer. Inspect the label column first. The dashboard can write `PINCH_PINKY` while the training loader accepts `PINCH_MIDDLE` for class 2 and skips unrecognized labels. A pinky demonstration in Initialize hand immediately affects the personal right-click rule. Training a new pinky class would also require coordinated changes to the sampler, label list, validation fixtures and runtime mapping.

### Training module map

All modules below live in [training/fyp_prototype_train](training/fyp_prototype_train/).

| Module | Job |
|---|---|
| `__init__.py` | Defines the ordered model classes used by sampling, recording import and evaluation |
| `handmodel.py` | Builds a kinematic hand with joint chains and adjustable proportions |
| `synth_gestures.py` | Samples labeled hand shapes, applies variation and produces synthetic landmarks |
| `features.py` | Mirrors the C++ feature order and normalization so a trained model sees comparable data on Windows |
| `recordings.py` | Parses dashboard CSV files and stacks labeled 21 × 3 world-coordinate arrays |
| `train_gestures.py` | Combines examples, trains the pose classifier, evaluates it and exports the gesture model |
| `synth_motion.py` | Simulates pointer paths with sampling variation and noise for the smoothing task |
| `one_euro.py` | Provides an adaptive filter baseline for comparing motion estimates |
| `train_smoother.py` | Trains the denoising and prediction outputs and writes reference motion vectors |
| `onnx_mlp.py` | Converts dense network weights and activations into an ONNX graph for native inference |

An experiment that changes feature order needs corresponding updates in Python and C++. The [reference vectors](tests/data/) let you compare implementations using identical inputs. After exporting a model, rebuild to stage the files and restart the executable to load the new sessions.

## Verification

Run the following commands from the repository root after a Release build. The benchmark uses a dry run, so a photo of a pinch cannot send a real mouse click.

```powershell
ctest --preset default
.\build\bin\fyp_prototype.exe --image .deps\testimages\victory.jpg --benchmark 90
.\build\bin\fyp_prototype.exe --benchmark 300
```

| Test area | What it checks |
|---|---|
| [Core](tests/test_core.cpp) and [image operations](tests/test_image_ops.cpp) | Shared math, timing helpers, statistics and image transforms |
| [Vision](tests/test_vision.cpp) | Model loading and landmark inference on reference images |
| [Features](tests/test_features.cpp) and [smoothing](tests/test_smoother.cpp) | Numeric agreement with recorded vectors and filter behavior |
| [Settings](tests/test_settings.cpp) | Profile round trips, calibration rules, desktop reach and scripted contacts |
| [Control](tests/test_control.cpp) | Timed releases at 349 and 350 ms, click position, drag release, scrolling, tracking loss and pause |
| [Python](training/tests/test_training.py) | Hand construction, feature invariance, sampling and ONNX execution |
| [Windows and Python CI](.github/workflows/ci.yml) | Checks on pushes to main, pull requests and manual runs |

**Live acceptance check.** Start in a blank drawing area. Tap once and look for one mark. Hold still through the ring and check the double-click counter. Continue holding and move your hand to verify that the cursor stays anchored. Release, then repeat with an early palm movement to draw a line. During a drag, remove your hand and check that the button releases. This exercise tests the camera, the profile and Windows together.

### Command-line options

| Option | Example | Effect |
|---|---|---|
| `--camera` | `--camera 1` | Select another indexed capture device |
| `--image` | `--image "C:\images\hand.jpg"` | Repeat a still image through the tracker |
| `--benchmark` | `--benchmark 300` | Process a bounded run and print timing statistics with desktop injection disabled |
| `--screenshot` | `--screenshot dashboard.bmp` | Render a timed dashboard capture in dry-run mode and exit |
| `--tab` | `--tab 2` | Select a dashboard tab by zero-based index, useful for screenshots |

### Reading a benchmark

Compare two runs with the same image, resolution and settings. A still image isolates inference cost. A camera run also includes exposure, capture cadence and tracking loss. The median shows typical behavior and p95 shows slow frames. If palm detection dominates, check whether the tracker keeps losing the hand. If the frame rate is low but processing finishes quickly, inspect the camera's exposure and negotiated capture mode.

## Local data and troubleshooting

The application uses the roaming Windows profile. Paste `%APPDATA%\FYP Prototype` into File Explorer to inspect it.

| File | Contents |
|---|---|
| `settings.ini` | Camera selection, personal distances, reach, smoothing preferences, timing and drag thresholds |
| `fyp_prototype.log` | Startup, device, model-loading and recording diagnostics |
| `recordings\*.csv` | Explicitly captured hand measurements for training |

| Symptom | First check |
|---|---|
| Black preview | Check Windows desktop camera permission, close other camera clients and select the correct device in Settings |
| Palm visible but control paused | Press Ctrl+Alt+M. If another program owns the shortcut, use the dashboard toggle |
| Pinches appear as Move | Keep all fingertips in view. Watch the index gap during setup. Pinch during the recording interval and retry that target if you missed the cue |
| Double-click becomes a drag | Hold with your wrist supported. Increase Drag buffer or rerun the steady-hold stage during setup |
| Drag becomes a double-click | Start moving sooner, lower Drag buffer or lengthen Double-click hold |
| Cursor misses a monitor edge | Repeat the reach targets at a comfortable distance. With personal calibration enabled, the saved rectangle controls the mapping |
| Right click feels inconsistent | Check that the camera can see the little finger meeting the thumb and that the index stays farther away |
| Missing DLL or model | Rebuild the assets target with the normal build command and keep the full binary directory together |
| Preset or compiler error | Check `cmake --version`, `ninja --version` and the selected compiler in the current shell. Choose a fresh build folder after changing toolchains |

## Project files

The [CMake project](CMakeLists.txt) defines the core library, Windows executable, asset staging and test target. [Training](training/) contains the offline Python package. [Models](models/) contains the gesture and smoothing networks and their reports. The [design documents](docs/design/) record earlier planning decisions. For current bindings, use the gesture table above and the in-app Gestures tab.

The application code is distributed under the [MIT license](LICENSE). See [third-party notices](THIRD_PARTY_NOTICES.md) for model sources, library licenses and test assets. Include both files when sharing a portable build.
