# Contributing to g4lbnf

Thank you for your interest in contributing! g4lbnf is DUNE's primary tool for predicting neutrino flux. We welcome contributions, bug reports, feature ideas, documentation updates, and code improvements from all collaborators using the code.

## How to Report Bugs

Before creating a bug report, please check the existing issues to avoid duplicates. When opening a new issue, include:

* **Summary:** A clear, descriptive title and brief overview of the problem.
* **Steps to reproduce:** Exact steps to trigger the issue.
* **Expected vs. actual behavior:** What should happen versus what actually happened.
* **Environment:** Where were you running and which version.

## How to Suggest Features

Open an issue and describe the feature:

* The **problem or use case** the feature solves.
* Your **proposed solution** and how you expect it to work.
* Any **alternatives** you have considered.

## Development Setup

1. If developing on a dune gpvm follow the Installation and Running instruction to clone, setup, compile and run.

    If developing locally, clone the repository:

   ```bash
   git clone git@github.com:DUNE/g4lbnf.git
   ```

    Open the directory in devcontainer. Once in the container follow the instructions to compile as if on gpvm.

2. Run the test suite to verify your setup:

   ```bash
   ctest --test-dir build
   ```

    assuming the code was built in build directory.

## Pull Request Process

1. **Discuss large changes first:** Contact Beam Interface Working Group conveners or subgroup leaders and discuss any major work and/or schedule a talk at the group meeting.
2. **Create a branch:** Branch off `main` using a descriptive name (e.g., `fix/horn-geo-overlaps` or `feat/dark-matter`).
3. **Follow style & testing rules:** Keep changes focused, add tests for new features.
4. **Update documentation:** Reflect any new macro options, flags, or behavior in the docs. (See below on updating documentation)
5. **Submit your PR:** Fill out the pull request template, link any related issues (e.g., `Closes #123`), and ensure all CI checks pass.

## Updating Documentation

g4lbnf documentation is built with Zensical from markdown files in docs/. The manual is automatically rebuilt and published after committing the markdown files to repository and merging pull request. To edit and/or add documents just edit and/or add files in docs directory. After adding a file it might be necessary to update navigation in zensical.toml and docs/index.md.
Install zensical to preview pages locally.

```bash
zensical build
zensical serve
```
