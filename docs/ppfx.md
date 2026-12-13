# PPFX Setup

>[!WARNING]
>PPFX is under active development. The results and outputs using g4lbnf ntuples have not been fully checked and validated. Check with PPFX and BIWG groups on which version of ppfx is appropriate to use and for any caveats about the results.

The [Package to Predict the FluX (PPFX)](https://github.com/NuFluxSoftware/ppfx) can be used to reweight raw g4lbnf dk2nu output ntuples. The package recalculates the central value prediction and evaluates systematic variations based on external hadron production cross-section measurements.
This package is standalone and can be run on existing g4lbnf ntuples. For instructions, consult the PPFX repository and its scripts. Here, we describe how to run PPFX as part of a g4lbnf production job.

There are two options for using PPFX:

1. Compile PPFX along with g4lbnf.
2. Compile PPFX elsewhere and point the `submit_flux.py` script to the PPFX installation.

The second option might require additional changes to the PPFX `CMakeLists.txt` file to compile it in the g4lbnf environment.

> [!WARNING]
> `submit_flux.py` may fail if PPFX is not compiled in the same environment as g4lbnf.

We only discuss option 1 here.

Clone PPFX into your g4lbnf directory:

```bash
git clone https://github.com/NuFluxSoftware/ppfx
```

> [!NOTE]
> Keep the directory name as `ppfx`; otherwise, it will not be compiled along with g4lbnf.

Run the usual CMake commands to build. The g4lbnf `CMakeLists.txt` automatically includes the `ppfx` directory if it exists and compiles the relevant files.

```bash
cmake -S . -B build -G Ninja
cmake --build build
```

This should build PPFX along with g4lbnf.

To submit jobs with PPFX, add the `--ppfx` flag to the `submit_flux.py` command.

```bash
ProductionScripts/submit_flux.py -m OfficialEngDesignSept2021 -f 1 -l 10 --ppfx
```

If you rerun jobs that were previously completed without the `--ppfx` flag, you can pass `--reuse-dk2nu` to reuse their existing dk2nu files. This reruns PPFX and downstream steps without rerunning the g4lbnf production.
  
This command will produce ppfx histograms for DUNE Near Detector and Far Detector locations  in the ppfx subdirectory next to the flux subdirectory where dk2nu ntuples are.
