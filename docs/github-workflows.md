# GitHub Actions Workflows

The repository has three tracked workflows in `.github/workflows/`.

## CI

[`ci.yml`](https://github.com/DUNE/g4lbnf/blob/main/.github/workflows/ci.yml)
builds and tests the project in each eligible environment under `envs/`.

**Triggers**

- Pushes to `main`, except changes limited to the documentation and the listed
  documentation-related files.
- Pull requests, with the same documentation-only path exclusions.
- Manual runs through `workflow_dispatch`.

**Jobs**

1. **Discover environments** checks out the repository and calls
   `ci/list-envs.sh` to produce the matrix from `envs/`. A `.ci-skip` marker
   excludes an environment; `.ci-optional` lets its build job fail without
   failing the whole workflow.
2. **Build** runs for each matrix environment. It frees runner disk space,
   checks out submodules, pulls the matching image from GitHub Container
   Registry, and runs `ci/build.sh` inside the image. In the `g4-11-4-2`
   environment it also runs `ci/geometry-vis.sh` and uploads the generated
   geometry images and models as the `geometry-vis` artifact for 90 days.

The workflow has read-only repository and package permissions. Builds are
cancelled when a newer run for the same workflow and ref starts.

## Documentation

[`docs.yml`](https://github.com/DUNE/g4lbnf/blob/main/.github/workflows/docs.yml)
builds and deploys the HTML manual to GitHub Pages.

**Triggers**

- Pushes to `main`.
- Completion of the CI workflow on `main`.
- Manual runs through `workflow_dispatch`.

For CI-triggered runs, the build proceeds only if CI succeeded and was not
triggered by a pull request. The build downloads geometry illustrations from
the successful CI run, installs Zensical, builds the site, and uploads it as a
Pages artifact. The deploy job publishes that artifact to the `github-pages`
environment.

## Build and Publish PDF Manual

[`docs-pdf.yaml`](https://github.com/DUNE/g4lbnf/blob/main/.github/workflows/docs-pdf.yaml)
generates a PDF version of the manual and publishes it as a GitHub Release
asset.

**Triggers**

- Pushes to `main` that change `docs/`, `zensical.toml`, either documentation
  build helper, or the PDF workflow itself.
- Tags matching `v*`.
- Completion of the CI workflow on `main`.
- Manual runs through `workflow_dispatch`.

For CI-triggered runs, the workflow proceeds only if CI succeeded and was not
triggered by a pull request. It checks out the repository, fetches the latest
geometry illustrations, installs a checksum-verified Typst release and Python
documentation dependencies, then runs `utils/docs/build_pdf.py` to generate
`manual.pdf`.

- On a version tag, it publishes `g4lbnf-manual-<tag>.pdf` to that tag's
  release, creating the release or replacing the existing asset.
- On `main`, it publishes or replaces `g4lbnf-manual-latest.pdf` on the
  `latest-manual` prerelease.

This workflow needs write access to repository contents to publish release
assets and read access to workflow artifacts.
