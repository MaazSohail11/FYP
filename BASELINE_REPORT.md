# FYP Prototype Baseline Report

Date: 2026-12-26
Source: Local project baseline
Installation: `C:\Users\inten\Documents\Codex\2026-12-26\new-chat\work\fyp-prototype`
Baseline source revision: `main` / `e50b36a2622a9106c62e4644085c01880d7977e5`
Working branch: `codex/compat-mingw`

## Machine

- Windows 10 Pro, 64-bit, build 2009.
- Intel Core i5-4300M @ 2.60 GHz; 7.44 GiB installed RAM.
- Intel HD Graphics 4600, driver 20.19.15.5126.
- FYP Prototype detected `HP HD Webcam` at 1280x720, 30 FPS.
- Initial free space: C: about 0.47 GB; D: about 74.3 GB. Build/dependency artifacts were placed on D:.
- Git 2.54.0.windows.1.
- CMake 4.5.2; Ninja 1.13.2.
- LLVM-MinGW UCRT 23.1.8 (Clang/GCC front ends, x86_64-w64-windows-gnu target).
- Visual Studio Build Tools 2022 is installed, but the MSVC workload/Windows SDK was not added because the C: drive had only about 0.4 GB free and the installer required 6.59 GB.
- Microsoft Visual C++ x64 runtime v14.44.35211 is installed.
- Python 3.12.10 is available. An isolated training environment is at `D:\.tmp\fyp-prototype\training-venv`.

## Build

The repository's `default` preset is Release/Ninja, but its preset puts the build under the source tree. Because C: was nearly full, the verified equivalent Release configure used D::

```powershell
cmake -S . -B D:\.tmp\fyp-prototype\build-fyp-release -G Ninja `
  -DCMAKE_BUILD_TYPE=Release `
  -DFYP_PROTOTYPE_DEPS_DIR=D:\.tmp\fyp-prototype\deps
cmake --build D:\.tmp\fyp-prototype\build-fyp-release --parallel 2
```

Executable: `D:\.tmp\fyp-prototype\build-fyp-release\bin\fyp_prototype.exe`
Tests: `D:\.tmp\fyp-prototype\build-fyp-release\bin\fyp_prototype_tests.exe`
Runtime DLL: `D:\.tmp\fyp-prototype\build-fyp-release\bin\onnxruntime.dll`

Runtime models copied beside the executable:

- `palm_detection_mediapipe_2023feb.onnx`
- `handpose_estimation_mediapipe_2023feb.onnx`
- `gesture_mlp.onnx`
- `smoother.onnx`

## Compatibility change

On LLVM-MinGW, `src/capture/mf_camera.cpp` needed an explicit `#include <cstdlib>` for `std::labs`. This is the only source change, and it is isolated on `codex/compat-mingw`. No functionality, tests, models, or safety checks were disabled.

## Automated tests

- C++/CTest: **1/1 test target passed** in 1.11 seconds.
- Python training tests: **14 passed** in 7.19 seconds using NumPy, ONNX, ONNX Runtime, and pytest in the isolated venv.
- Full PyTorch training/retraining was not run. The optional PyTorch wheel download was interrupted at 81.3/132.2 MB; shipped models were not changed.
- The tests cover feature invariance, procedural gesture geometry, ONNX export parity, smoothing math, motion windows, model interfaces, and the committed real-photo report. They do not prove real-world gesture accuracy, lighting robustness, or safe behavior on every desktop.

## Benchmarks

All benchmark runs use `--benchmark`, which sets dry-run mode and never injects mouse input.

### Webcam benchmark

Command: `fyp_prototype.exe --benchmark 300`
Result: 291 frames measured in the 120-second benchmark window; camera FPS 29.1; hand visible 0%; dropped frames 10. The camera opened successfully as `HP HD Webcam 1280x720 @ 30 fps`.

### Hand-image benchmark

Command: `fyp_prototype.exe --image ...\fist.jpg --benchmark 300`
Result: 290 frames, 30.0 FPS, 100% hand visible, 0 dropped frames, `FIST=290`.

| Stage | Average | p50 | p95 | Max |
|---|---:|---:|---:|---:|
| Hand landmarks | 7.41 ms | 7.03 ms | 9.90 ms | 12.02 ms |
| Gesture AI | 0.06 ms | 0.06 ms | 0.08 ms | 0.18 ms |
| Smoothing | 0.04 ms | 0.03 ms | 0.05 ms | 0.09 ms |
| Pipeline total | 7.51 ms | 7.12 ms | 10.01 ms | 12.13 ms |
| Camera to cursor | 7.54 ms | 7.15 ms | 10.04 ms | 12.14 ms |

An external process sample during the image benchmark measured about 2% average CPU across all logical processors and 70 MB peak working set for the FYP Prototype process. Cursor jitter was not measured because the benchmark does not produce a physical hand trajectory; the application dashboard measures it during a stationary-hand session.

## Supported gestures

- Open/relaxed hand: move the cursor.
- Thumb/index pinch: left click; two quick pinches: double click; hold while moving: drag and drop.
- Thumb/middle pinch: right click.
- Index+middle V sign: vertical or horizontal scroll based on hand movement.
- Fist held for one second: pause/resume.
- Emergency keyboard toggle: **Ctrl+Alt+M**. The application starts paused, and this is also the immediate disable shortcut.

## Runtime and manual verification

The executable, ONNX Runtime DLL, four required ONNX models, and configuration/runtime search paths were verified by the successful webcam and image benchmarks. The webcam initialized successfully. The graphical dashboard has not yet been manually exercised with a visible hand in this session; that requires the user to inspect the live preview and choose when to enable input.

Manual checks still requiring user participation:

1. Launch `scripts\Launch-FYP Prototype.bat`; verify the status badge is `PAUSED`.
2. Show an open palm and verify the camera preview, landmarks, gesture label, performance tab, settings tab, and recorder tab.
3. Keep control paused while exploring. Press **Ctrl+Alt+M** only when ready to test cursor movement.
4. Test left click, double click, drag, right click, vertical/horizontal scroll, fist pause/resume, tracking loss/recovery, stationary stability, hand angles/distances, and lighting changes.
5. Press **Ctrl+Alt+M** again to disable control immediately.

## Known limitations

- No physical webcam hand was presented during the headless webcam benchmark, so its 0% hand-visible result is expected and is not a gesture-accuracy result.
- No automated test replaces real-world validation with the user's hand, desktop, lighting, or multiple monitors.
- MSVC/Windows SDK was not installed because of insufficient C: space; the build uses LLVM-MinGW, which required the one portability include above.
- Full Python retraining was not attempted and supplied models were not replaced.

## Repeatable commands

```powershell
powershell -ExecutionPolicy Bypass -File scripts\Launch-FYP Prototype.ps1
powershell -ExecutionPolicy Bypass -File scripts\Test-FYP Prototype.ps1
powershell -ExecutionPolicy Bypass -File scripts\Benchmark-FYP Prototype.ps1 -Frames 300
powershell -ExecutionPolicy Bypass -File scripts\Rebuild-FYP Prototype.ps1
```
