# Running

If setting for the first time follow [installation instructions](installation.md). Otherwise go to your g4lbnf directory:

```bash
cd PATH_TO_YOUR_G4LBNF_WORKDIR
```

and setup the environment.

```bash
source /cvmfs/dune.opensciencegrid.org/dune-spack/spack-v0.23.0-fermi/BIWG/setup-env.sh 
spacktivate g4lbnf-geant4-10-4-3-gcc-12-2-0-cxx17-prof-almalinux9-x86_64_v2
```

## Macros

The official macro is macros/OfficialEngDesignSept2021.mac. That macro shows how many of the parameters can be set. Most of it is set by default. Here is a minimal macro configuration that will still give you the same results:

```text
/LBNF/parameters/setDouble Config HornCurrent 300000 ampere
/run/initialize
/run/beamOn 1000
```

The only 3 commands that are needed are setting horn current, initializing the geometry/setup, and providing number of POTs to simulate.

## Running interactively

```bash
bin/g4lbnf macros/OfficialEngDesignSept2021.mac
```

## Running on Grid

Use submit_flux.py script. Example of submitting 10 jobs (runs 1 through 10) using OfficialEngDesignSept2021 macro as template.

```bash
python ProductionScripts/submit_flux.py -m OfficialEngDesignSept2021 -f 1 -l 10
```

To see all the available options run

```bash
python ProductionScripts/submit_flux.py -h
```

```text
usage: submit_flux.py [-h] [-d] [-J JOB_NAME] [-o OUTPUT_DIR] [--overwrite-all] [--reuse-dk2nu] [-g G4LBNF_DIR] [-V SET_VERSION] [-p PHYSICS_LIST] -m MACRO [-M MODE] -f FIRST_JOB -l LAST_JOB
                      [-n N_EVENTS] [-e EXTRAMUONS] [-x [REPLACE ...]] [-c] [-C] [-P] [-X PPFX_DIR]

Script to submit g4lbnf jobs.

optional arguments:
  -h, --help            show this help message and exit
  -d, --debug           Debug mode. Just create scripts, macros without submitting the job.
  -J JOB_NAME, --job-name JOB_NAME
                        By default is set to macro name.
  -o OUTPUT_DIR, --output-dir OUTPUT_DIR
                        Output directory (default /pnfs/dune/scratch/users/root/fluxfiles/g4lbne).
  --overwrite-all       Overwrite all existing files in output directory.
  --reuse-dk2nu         Reuse any dk2nu files if they exist in output directory. Any downstream products will still be overwritten.

g4lbnf configuration:

  -g G4LBNF_DIR, --g4lbnf-dir G4LBNF_DIR
                        Top g4lbne directory (default /workspaces/g4lbnf).
  -V SET_VERSION, --set-version SET_VERSION
                        Override the version tag (default is set to git describe). Has to be set if top dir is not git repository.
  -p PHYSICS_LIST, --physics-list PHYSICS_LIST
                        Geant4 Physics List (default QGSP_BERT).
  -m MACRO, --macro MACRO
                        Template macro file. Full path to macro or just the name of the macro. Checks in current and macros directories.
  -M MODE, --mode MODE  Mode can be neutrino or antineutrino (default neutrino).
  -f FIRST_JOB, --first-job FIRST_JOB
  -l LAST_JOB, --last-job LAST_JOB
  -n N_EVENTS, --n-events N_EVENTS
                        Number of events per job (POT) (default 100000)
  -e EXTRAMUONS, --extramuons EXTRAMUONS
                        Number of additional muons to generate for every hadronic decay with a muon decay product. Default 0. If 2 is selected, then the number of muons is tripled for instance.
  -x [REPLACE ...], --replace [REPLACE ...]
                        Replace a command in a macro with one given here. Note that if replacing horn current you need to make sure the mode is set consistently.

Histogram configuration:
  Optionally make histograms for muon studies.

  -c, --alcoves         Option for generating nu flux histos restricted to muon alcoves.
  -C, --aggregate-alcoves
                        Aggregate the 6 histo files for alcoves into a single file. Implies -c.

ppfx configuration:
  Optionally run ppfx.

  -P, --ppfx            Run ppfx.
  -X PPFX_DIR, --ppfx-dir PPFX_DIR
                        Top ppfx directory (default /workspaces/ppfx).

Examples:
submit_flux.py -m OfficialEngDesignSept2021 -f 1 -l 10
submit_flux.py -m macros/OfficialEngDesignSept2021.mac -f 1 -l 10 -M antineutrino
submit_flux.py -m OfficialEngDesignSept2021 -f 1 -l 10 -x /LBNF/parameters/setDouble Config BeamSigmaX 1 mm -J OfficialEngDesignSept2021_beam_width_1mm
```

> [!TIP]
> Take note of the output directory. This is where all the logs, macros, and output ntuples will be.

## Generating systematic variations

Use [submit_flux_systematic_variations.py](/ProductionScripts/submit_flux_systematic_variations.py) script to generate and submit jobs for various systematic variations. The script uses a template macro that should be exactly the same as the as the macro used for central value MC, but it should include all the commands that will be used for systematic variations with their default values. Additionally the script uses a [yaml file](/ProductionScripts/systematic_variations.yaml) which specifies which commands need to be changed for a given systematic. 1 sigma value is calculated by comparing the value given in the yaml file and the value in the template macro.

```bash
ProductionScripts/submit_flux_systematic_variations.py -h
```

```text
usage: submit_flux_systematic_variations.py [-h] [-d] [-L] [-y YAML_FILE] [-S SYSTEMATIC] [-s SIGMA] [-o OUTPUT_DIR] [--overwrite-all] [--reuse-dk2nu]
                                            [-p PHYSICS_LIST] -m MACRO_FILE [-M MODE] -f FIRST_JOB -l LAST_JOB [-n N_EVENTS] [-e EXTRAMUONS] [-c] [-C]

Script to submit g4lbnf systematic runs.

optional arguments:
  -h, --help            show this help message and exit
  -d, --debug           Debug mode. Just print out the commands without submitting the job.
  -L, --list-sys        List all systematics contained in the yaml file.
  -y YAML_FILE, --yaml-file YAML_FILE
                        Yaml file with systematics definitions (default
                        /exp/dune/app/users/zarko/work/github_repo/g4lbnf/ProductionScripts/systematic_variations.yaml).
  -S SYSTEMATIC, --systematic SYSTEMATIC
                        Run jobs for specified systematic. Otherwise submits jobs for all systematics defined in the yaml file. Option can be given multiple times to
                        run multiple systematics.
  -s SIGMA, --sigma SIGMA
                        How many sigmas to offset each systematic. (default 1.0)

Options passed to submit_flux.py script:
  -o OUTPUT_DIR, --output-dir OUTPUT_DIR
                        Output directory.
  --overwrite-all       Overwrite all existing files in output directory.
  --reuse-dk2nu         Reuse any dk2nu files if they exist in output directory. Any downstream products will still be overwritten.
  -p PHYSICS_LIST, --physics-list PHYSICS_LIST
                        Geant4 Physics List (default QGSP_BERT).
  -m MACRO_FILE, --macro-file MACRO_FILE
                        Template macro file.
  -M MODE, --mode MODE  Mode can be neutrino or antineutrino (default neutrino).
  -f FIRST_JOB, --first-job FIRST_JOB
  -l LAST_JOB, --last-job LAST_JOB
  -n N_EVENTS, --n-events N_EVENTS
                        Number of events per job (POT) (default 100000)
  -e EXTRAMUONS, --extramuons EXTRAMUONS
                        Number of additional muons to generate for every hadronic decay with a muon decay product. Default 0. If 2 is selected, then the number of
                        muons is tripled for instance.
  -c, --alcoves         Option for generating nu flux histos restricted to muon alcoves.
  -C, --aggregate-alcoves
                        Aggregate the 6 histo files for alcoves into a single file. Implies -c.

Examples:
        List available systematics yaml file
                submit_flux_systematic_variations.py -L
        Submit 10 jobs for Beam Offset X systematic based on OfficialEngDesignSept2021_sys_template.mac macro
                submit_flux_systematic_variations.py -f 1 -l 10 -m macros/OfficialEngDesignSept2021_sys_template.mac -S "Beam Offset X"
        Submit 10 jobs for Beam Offset X systematic based on OfficialEngDesignSept2021_sys_template.mac macro with -2 sigma deviation
                submit_flux_systematic_variations.py -f 1 -l 10 -m macros/OfficialEngDesignSept2021_sys_template.mac -S "Beam Offset X" -s 2
        Submit 100 jobs for all systematics defined in yaml file, based on OfficialEngDesignSept2021_sys_template.mac
                submit_flux_systematic_variations.py -f 1 -l 100 -m macros/OfficialEngDesignSept2021_sys_template.mac
```
