# Reproducing the scientific results

The analytical and numerical experiment executables do not depend on raylib, shaders, textures, or a graphical display. Run all commands from the repository root. A C++20 compiler (GCC or compatible Clang), CMake 3.20+, and native Python 3.13 are recommended. The three direct Python package versions are stated in `scripts/requirements.txt`; transitive dependencies and compiler/library versions can still vary.

## 1. Build the scientific programs and tests

Windows PowerShell (with the MSYS2 UCRT64 toolchain on PATH):

```powershell
cmake -S . -B build-headless -G Ninja -DBUILD_VISUALIZER=OFF -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-headless
ctest --test-dir build-headless --output-on-failure
```

Linux (with GCC and CMake installed):

```sh
cmake -S . -B build-headless -DBUILD_VISUALIZER=OFF -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-headless
ctest --test-dir build-headless --output-on-failure
```

Expected: three CTest suites pass (`PhysicsTest`, `SimulationTest`, `AnalysisTest`). Use `ctest --test-dir build-headless -V` for their detailed results. The tests remain active in Release builds.

## 2. Generate the datasets

**The runner overwrites the existing experimental CSV files.** Preserve a copy of the original data and validation summary, or use a separate clean checkout, if exact historical results matter.

Windows:

```powershell
.\build-headless\HohmannExperiments.exe
```

Linux:

```sh
./build-headless/HohmannExperiments
```

| Dataset under `data/` | Rows (excluding header) | Simulations |
|---|---:|---:|
| `validation/baseline.csv` | 2 | 2 |
| `convergence/earth_mars.csv` | 14 | 14 |
| `sensitivity/burn_magnitude.csv` | 41 | 82 |
| `sensitivity/burn_angle.csv` | 61 | 122 |
| `sensitivity/phase_offset.csv` | 61 | 122 |
| `sensitivity/coupled_burn.csv` | 2,501 | 5,002 |
| `planetary/all_transfers.csv` | 56 | 56 |
| **Total** | **2,736** | **5,400** |

Sensitivity trials use both nominal-duration and first-encounter searches. The coupled study covers 80–120% departure impulse magnitude and −30° to +30° direction in unit increments. The convergence experiment halves the integration timestep from 172,800 seconds to 21.09375 seconds over fourteen trials.

## 3. Install the Python dependencies and regenerate figures

Use native Python on Windows rather than MSYS2's Python if following the Windows virtual environment commands. Replace `python` with the absolute native interpreter path if `python` selects the MSYS2 interpreter.

```powershell
python -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r scripts\requirements.txt
.\.venv\Scripts\python.exe scripts\generate_figures.py
```

Linux:

```sh
python3 -m venv .venv
./.venv/bin/python -m pip install -r scripts/requirements.txt
./.venv/bin/python scripts/generate_figures.py
```

The script writes sixteen SVG figures and `validation_summary.txt` to `report/figures/`. To inspect a different dataset or avoid replacing existing figures, use the supported `--data-dir` and `--output-dir` arguments.

## 4. Interpret the checks

The analysis verifies dataset sizes and consistency, checks analytical reverse-transfer symmetry and phase-offset geometry, compares coupled-grid cross-sections with single-variable sweeps, fits the convergence trend over the first six trials, and records SHA-256 input hashes.

The expected fitted convergence orders are approximately 4.02 for position and 4.03 for velocity. The recorded maximum relative errors across the planetary transfer matrix are approximately 5.8e-11 (position) and 5.4e-11 (specific orbital energy).

A hash mismatch across machines does not by itself indicate incorrect physics: floating-point arithmetic, mathematical libraries, text line endings and other environment differences can change exported bytes. Compare numerical results against tolerances and inspect the recorded invariants. The hashes identify particular CSV files, not a universal expected output. The first-six-trial fit intentionally excludes the smaller-timestep regime where measured errors stop following the expected fourth-order trend.

A search minimum larger than the nominal endpoint separation is not necessarily a bug: the first detected local encounter can occur before another, closer encounter. Do not interpret the sweep as a global optimization or a guarantee of real-world mission interception. The coupled separation heatmap saturates below 10,000 km for readability; use the raw data for small-separation comparisons.

## 5. Preserve the evidence

Keep the source revision/tag, build mode, compiler version, CMake version, Python version, installed package versions, seven CSV files and generated validation summary together when archiving results. For example, `git rev-parse HEAD`, `g++ --version`, `cmake --version`, and the virtual environment interpreter's `--version` and `-m pip freeze` commands provide useful environment records.

Keep `.venv/`, `build/` and `build-headless/` out of version control; retain the analysis scripts, reference datasets, figures and regression tests. The project has no dependency lock for all transitive libraries, so this process aims for numerical reproducibility rather than guaranteed byte-identical outputs.
