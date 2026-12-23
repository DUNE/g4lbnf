# Repository Structure

The repository contains the g4lbnf simulation, supporting production and analysis utilities, build environments, and the user manual. The main directories and files are:

| Path | Purpose |
| --- | --- |
| `.devcontainer/` | VS Code Dev Container configuration and its post-create setup script. |
| `.github/workflows/` | GitHub Actions workflows for builds/tests, the web manual, and the PDF manual. |
| `ci/` | Scripts used by continuous integration to discover build environments, build/test the project, and generate geometry illustrations. |
| `docs/` | Markdown manual, images, JavaScript, and stylesheets. |
| `envs/` | Spack environment definitions used by the development and CI container images. CI will try to pull an image with tag corresponding to any directory in this env and run all tests within that container. The spack files are just for documentation and not used by CI. |
| `gdml/` | GDML geometry input files. |
| `include/` | C++ headers for simulation, geometry, physics, and output components. |
| `locations/` | Detector locations for which energy is calculated and stored in dk2nu ntuple. |
| `macros/` | Geant4 macro files, including the default design, systematic variations, tests, and visualization examples. |
| `ProductionScripts/` | Grid job submission scripts. |
| `src/` | C++ implementation of the simulation and its components. |
| `utils/` | Auxiliary tools, including beam histogram processing, geometry visualization, documentation generation, and the FLUKA interface. |
| `bin/`, `lib/` | CMake output locations for executables and libraries; generated build outputs, not source directories. |
| `build/` | Typical local CMake build directory; generated and not part of the source layout. |
| `CMakeLists.txt` | Root CMake project configuration and test registration. |
| `zensical.toml` | Configuration for building and navigating the documentation site. |

## Where to make common changes

- Simulation behavior and Geant4 actions: `src/` and `include/`.
- Beamline geometry: `src/LBNFGeo*.cc` and the corresponding headers in `include/`.
- Default and example simulation setups: `macros/`.
- Production and analysis programs: `ProductionScripts/` or the appropriate subdirectory of `utils/`.
- User-facing documentation: `docs/`; add new manual pages to `zensical.toml` and, when appropriate, `docs/index.md`.
- Build and test automation: `ci/` and `.github/workflows/`.
- Software environment definitions: `envs/<environment>/spack.yaml`.

The root `CMakeLists.txt` builds the main `g4lbnf` executable and adds the `ProductionScripts/`, `utils/beamHist/` and `utils/prismHist/` subprojects. Tests are registered with CTest and are run by the CI build script.
