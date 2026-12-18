# Dev Containers

The repository has one VS Code Dev Container configuration in `.devcontainer/`.
It uses prebuilt images for the supported Spack environments listed in `envs/`:

| Environment | Geant4 | Default |
| --- | --- | --- |
| `g4-10-4-3` | 10.4.3 | Yes |
| `g4-11-4-2` | 11.4.2 | No |

Both images include the project development toolchain and dependencies. The
`g4-11-4-2` environment is also used to produce the geometry illustrations in
CI. Environment definitions in `envs/<name>/spack.yaml` describe the software
stack used to build the corresponding image.

## Open the repository in a container

1. Install Docker and the VS Code Dev Containers extension.
2. Open the repository folder in VS Code.
3. Run **Dev Containers: Reopen in Container** from the Command Palette.

The default image is `g4-10-4-3`. To select the alternate image, set
`DEVCONTAINER_ENV` in the environment from which VS Code is launched:

```bash
export DEVCONTAINER_ENV=g4-11-4-2
code .
```

Then run **Dev Containers: Rebuild Container**. The setting is read when the
container is built; changing it while a container is already running does not
switch the image. Unset `DEVCONTAINER_ENV` to return to the default.

After creation, `.devcontainer/setup.sh` clears stale CMake cache files and
generates the ignored `CMakeUserPresets.json` file with the `spack` configure
preset and CTest presets. Use the `spack` preset in the VS Code CMake Tools
extension to configure and build. The generated test presets are `run-all-tests`
and `run-g4lbnf-tests`.

For manual setup outside VS Code, see [Installation](installation.md) and
[Developing g4lbnf](develop.md).
