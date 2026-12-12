# Hohmann Transfer Simulator

**Analytical orbital mechanics · Numerical propagation · Interactive visualization**

A C++20 research simulator investigating ideal and perturbed heliocentric Hohmann transfers between the eight planets. The project combines analytical two-body mechanics, fourth-order Runge–Kutta integration (RK4), an interactive raylib visualizer, and a reproducible experimental pipeline.

![Jupiter–Saturn transfer in the interactive 3D visualizer](docs/simulator.webp)

*Actual application screenshot. Orbital distances are scaled in astronomical units; celestial body radii are exaggerated for visibility.*

## Scientific objectives

- Derive and evaluate the ideal two-impulse Hohmann transfer between circular, coplanar orbits.
- Validate numerical propagation against analytical solutions and conserved quantities.
- Investigate sensitivity to departure impulse magnitude, direction and target phase.
- Compare ideal transfers for all 56 ordered pairs of distinct planets.
- Explore the trade-off between travel time and velocity-change requirements for alternative interception trajectories.

## Features

- Analytical transfer time, departure and arrival velocity changes, and required target phase.
- Fixed-step RK4 propagation with exact time-limit handling and first closest-approach event localization.
- Adjustable injection conditions, integration timestep and playback speed.
- Live orbital elements, energy and angular momentum diagnostics.
- Interactive 2D and perspective 3D views of the same simulation, with physical reference grids and trajectory overlays.
- Textured planets, directional solar illumination, axial rotation and tilt, Saturn's rings, Earth's clouds and night lights, and a procedural starfield.
- Independent cameras and 3D target tracking for the Sun, planets and spacecraft.
- Seven experimental CSV datasets, sixteen reproducible SVG figures and automated regression tests.

## Quick start (Windows)

The application was developed with GCC under MSYS2 UCRT64, CMake, Ninja and raylib. Python is only required to regenerate the analysis figures.

Requirements: C++20 compiler, CMake 3.20 or later, Ninja (for the commands below), raylib with OpenGL 3.3 and PNG support, and a compatible graphics driver. Install [MSYS2](https://www.msys2.org/) and run the following in its **UCRT64** shell after updating the installation according to the MSYS2 instructions:

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-raylib
```

From the repository root in PowerShell (adjust the MSYS2 path if necessary):

```powershell
$env:Path = "C:\msys64\ucrt64\bin;$env:Path"
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
.\build\HohmannVisualizer.exe
```

If reusing an existing configured build directory, `cmake --build build` is usually sufficient. Do not mix toolchains or CMake generators in a single build directory.

**Launch from the repository root**, not from `build/`, so relative shader and texture paths resolve correctly. Keep the `assets/` tree in place. For the console demonstration, run `.\build\HohmannTransfer.exe`.

The graphical build expects the two celestial GLSL shader files under `assets/shaders/` and PNG textures under `assets/textures/planets/`. The application includes fallback drawing for missing planetary textures. A compatible interface font can be supplied at `assets/fonts/Interface.ttf`.

## Using the simulator

Choose departure and destination planets and a termination mode. The default injection is the ideal Hohmann impulse (100% magnitude, 0° direction offset, 0° target phase offset). Change the values using the sliders or numerical fields before launch. Reset the mission to reconfigure its physical parameters.

| Termination mode | Behavior |
|---|---|
| Nominal transfer | Propagates until the analytical Hohmann transfer time. |
| Fixed duration | Propagates to the specified elapsed time. |
| Closest approach | Stops at the first detected approaching-to-receding transition, or at the search limit. |
| Free propagation | Continues indefinitely until stopped. |

### Controls

| Input | Action |
|---|---|
| Space / R / S | Play or pause / reset mission / stop |
| Up / Down | Double or halve playback speed (1–480 days/s) |
| `[` / `]` | Halve or double integration timestep (7.5 min–48 h, before launch) |
| A / D | Decrease / increase burn magnitude by 1 percentage point |
| Q / E | Decrease / increase burn direction by 1° |
| Z / X | Decrease / increase target phase offset by 1° |
| I | Restore ideal injection conditions |
| M | Cycle termination modes before launch |
| F2 | Toggle orbital diagnostics |
| F3 | Switch between 2D and 3D views |
| F4 | Cycle 3D focus: Free → Sun → departure → destination → spacecraft → Free |
| Scroll | Zoom |
| RMB drag | Pan in 2D or in free 3D camera mode |
| LMB drag (3D) | Rotate around the camera target |
| C | Reset active camera |
| B | Toggle background stars (3D only) |
| G / O | Toggle grid / planetary orbital paths |
| H / T | Toggle analytical reference / numerical trail |
| L | Toggle planetary labels |

Playback speed changes simulated time advanced per real second, not the integration timestep. Camera and visibility operations do not change the physical state.

## Mathematical model

The spacecraft is a test particle subject to a stationary Sun's inverse-square gravitational field:

$$
\ddot{\mathbf r}=-\frac{\mu_\odot}{\|\mathbf r\|^3}\mathbf r.
$$

For departure and destination orbital radii $r_1,r_2$, the ideal transfer ellipse has semi-major axis $a_t=(r_1+r_2)/2$. Its nominal flight time and total two-impulse velocity change are

$$
t_H=\pi\sqrt{\frac{a_t^3}{\mu_\odot}},\qquad
\Delta v_{\mathrm{total}}=|\Delta v_1|+|\Delta v_2|.
$$

The impulses follow from the difference between the circular and transfer velocities obtained with the vis-viva equation. The simulator propagates the injected trajectory, not the arrival burn. Closest approach is localized using a sign change of the relative-position/relative-velocity dot product.

## Experimental results

For the nominal Earth–Mars case (1 AU to 1.524 AU):

| Quantity | Value |
|---|---:|
| Transfer semi-major axis | 1.262 AU |
| Transfer eccentricity | 0.207607 |
| Departure Δv | 2.9461 km/s |
| Arrival Δv | 2.6500 km/s |
| Total ideal Δv | 5.5960 km/s |
| Transfer duration | 258.9152 days |
| Initial target phase | 44.3612° |

The convergence study finds approximately fourth-order global accuracy in the truncation-dominated regime. Very small timesteps eventually cease to improve the computed endpoint, consistent with floating-point error becoming significant. Across the 56 nominal planetary transfer cases, the largest observed relative position error and relative energy error are approximately $5.8\times10^{-11}$ and $5.4\times10^{-11}$, respectively, in the idealized numerical model.

The full experiment suite consists of 2,736 records generated from 5,400 simulations. The separate software regression suite contains 21 named cases across three CTest executables. Headless results were reproduced on Linux in addition to the original Windows environment; small floating-point differences are expected.

See [reproducibility instructions](docs/REPRODUCIBILITY.md) for exact commands, dataset counts, verification details and interpretation caveats. Generated figures are stored in `report/figures/`.

## Repository layout

```text
src/
  physics/          Analytical mechanics, states and RK4
  simulation/       Mission, termination, event localization, diagnostics
  analysis/         CSV exporter and automated experiments
  visualization/    raylib rendering, cameras, assets and UI
  main.cpp          Console demonstration
tests/              Automated regression suites and earlier demonstrations
scripts/            Python analysis and dependency requirements
data/               Experimental CSV datasets
report/figures/     Generated SVG figures and validation summary
assets/             Textures, shaders and optional interface font
docs/               Usage and reproducibility documentation
CMakeLists.txt      Build configuration
```

## Scope and limitations

The dynamics are **planar, heliocentric two-body dynamics**. The 3D view renders the same planar physical state in perspective but does not simulate three-dimensional orbital mechanics. Planetary paths are circular and coplanar; planetary gravity, finite thrust, launch and capture dynamics, plane changes and perturbations are omitted. Arrival velocity matching is an analytical or hypothetical impulse, not a propagated capture maneuver.

The closest-approach search reports the first detected local minimum within its search horizon, not a global optimum; coarse steps may miss events. Errors in numerical validation are errors relative to the simplified mathematical model. The rendering uses exaggerated body radii, simplified lighting and atmospheric effects, approximate spin phases and a synthetic starfield. Long free-propagation sessions accumulate trajectory history.

## Credits and attribution

- Rendering: [raylib](https://www.raylib.com/).
- Planetary and solar maps: [Solar System Scope](https://www.solarsystemscope.com/textures/), CC BY 4.0; maps are renamed and JPEG assets converted to PNG. Preserve `assets/textures/ATTRIBUTION.md` and any accompanying source notices.
- Planetary physical parameters: [NASA JPL Solar System Dynamics](https://ssd.jpl.nasa.gov/planets/phys_par.html) and [NASA Planetary Fact Sheet](https://nssdc.gsfc.nasa.gov/planetary/factsheet/).
- Scientific analysis: NumPy, pandas and Matplotlib.

Third-party asset and dependency licenses remain separate from the project's source-code license. No new source-code license is granted by this README.

## License

The original source code and associated software documentation of the Hohmann Transfer Simulator are licensed under the MIT License.

Copyright (c) 2026 Hanzo J.

See [LICENSE](LICENSE) for the full license text.

### Third-Party Assets

Planetary and solar textures are provided by
[Solar System Scope](https://www.solarsystemscope.com/textures/) under the [Creative Commons Attribution 4.0 International License](https://creativecommons.org/licenses/by/4.0/).

These assets retain their original license and are not relicensed under the MIT License.

See [texture attribution](assets/textures/ATTRIBUTION.md) for further details.

Third-party software dependencies retain their respective licenses.
