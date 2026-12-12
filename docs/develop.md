# Developing g4lbnf

Before starting significant work, discuss the plan with the Beam Interface Working Group (BIWG) conveners or subgroup leaders and, where appropriate, present the idea at a BIWG meeting. Open or link an issue for bug reports and feature proposals so the work can be tracked and discussed.

For the complete contribution requirements, read [`CONTRIBUTING.md`](https://github.com/DUNE/g4lbnf/blob/main/CONTRIBUTING.md) in the repository root.

## Set up the repository

Clone the repository and enter it:

```bash
git clone git@github.com:DUNE/g4lbnf.git
cd g4lbnf
```

Follow the [installation instructions](installation.md) to setup Spack environment and configure the required Geant4, ROOT, dk2nu, Boost. On a DUNE gpvm, activate the environment described on that page. For local development, the repository's VS Code dev container provides a prepared build environment; open the repository in the container and use the `spack` CMake preset.  

Create a branch from an up-to-date `main` branch. Give the branch a descriptive name:

```bash
git switch main
git pull --ff-only
git switch -c feat/new-target-geometry
```

Branch names should describe the change, for example `fix/horn-geo-overlaps` or `feat/dark-matter`.

## Build and test

Configure and build from the repository root:

```bash
cmake -S . -B build -G Ninja
cmake --build build
```

The build places executables in `bin/` and libraries in `lib/`. Build only the relevant target when iterating quickly, or use `cmake --build build --target g4lbnf`.

Run the test suite after building:

```bash
ctest --test-dir build --output-on-failure
```

The `ctest` suite includes the g4lbnf macro tests and beam-histogram processing tests.

Before submitting a change, run the repository CI build script as a final local check:

```bash
bash ci/build.sh
```

Set `BUILD_DIR` to use another build directory, for example `BUILD_DIR=build-local bash ci/build.sh`. CI uses this script across the environments listed under `envs/`.

## Update documentation

Keep documentation in `docs/` in sync with user-visible behavior, macro options, configuration parameters, and output changes. For documentation-only edits, no code build is required.

Zensical builds the manual. Install Zensical and preview changes locally:

```bash
zensical build
zensical serve
```

When adding a page, add it to `zensical.toml` and update `docs/index.md` if the page is intended for the manual overview or an existing navigation section.

## Submit a pull request

Keep changes focused and add tests for new behavior. Commit and push the branch, then open a [pull request](https://github.com/DUNE/g4lbnf/pulls). Before submission:

- Verify that the code builds and all relevant tests pass.
- Check that the change does not unexpectedly alter neutrino flux predictions.
- Update documentation and tests when needed.
- Review the diff for unintended or generated-file changes.
- Fill out the pull request template.
- Link related issues, for example `Closes #123`.
- Confirm that required CI checks pass.

Code that does not compile or pass tests will not pass CI and cannot be merged to `main`.
