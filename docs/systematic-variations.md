# Systematic Variations

Use [submit_flux_systematic_variations.py](https://github.com/DUNE/g4lbnf/blob/main/ProductionScripts/submit_flux_systematic_variations.py) script to generate and submit jobs for various systematic variations. The script is a wrapper around [submit_flux.py](running.md#running-on-grid) and needs two inputs:

- A template macro, [OfficialEngDesignSept2021_sysvar.mac](https://github.com/DUNE/g4lbnf/blob/main/macros/OfficialEngDesignSept2021_sysvar.mac). It should be exactly the same as the macro used for central value MC, but it should include all the commands that will be used for systematic variations with their default values.
- A [yaml file](https://github.com/DUNE/g4lbnf/blob/main/ProductionScripts/systematic_variations.yaml) which specifies which commands need to be changed for a given systematic.

1 sigma value is calculated by comparing the value given in the yaml file and the value in the template macro.

## Submitting jobs

```bash
ProductionScripts/submit_flux_systematic_variations.py -h
```

```text
usage: submit_flux_systematic_variations.py [-h] [-d] [-D] [-L] [-y YAML_FILE] [-S SYSTEMATIC]
                                            [-s SIGMA] [-o OUTPUT_DIR] [--overwrite-all]
                                            [--reuse-dk2nu] [-V SET_VERSION] [-p PHYSICS_LIST] -m
                                            MACRO_FILE [-M MODE] -f FIRST_JOB -l LAST_JOB
                                            [-n N_EVENTS] [-e EXTRAMUONS] [-c] [-C]

Script to submit g4lbnf systematic runs.

optional arguments:
  -h, --help            show this help message and exit
  -d, --debug           Debug mode. Just print out the commands without submitting the job.
  -D, --pass-debug      Debug mode. Run the submit_flux.py commands with --debug flag.
  -L, --list-sys        List all systematics contained in the yaml file.
  -y YAML_FILE, --yaml-file YAML_FILE
                        Yaml file with systematics definitions (default /workspaces/g4lbnf/
                        ProductionScripts/systematic_variations.yaml).
  -S SYSTEMATIC, --systematic SYSTEMATIC
                        Run jobs for specified systematic. Otherwise submits jobs for all
                        systematics defined in the yaml file. Option can be given multiple times to
                        run multiple systematics.
  -s SIGMA, --sigma SIGMA
                        How many sigmas to offset each systematic. (default 1.0)

Options passed to submit_flux.py script:
  -o OUTPUT_DIR, --output-dir OUTPUT_DIR
                        Output directory.
  --overwrite-all       Overwrite all existing files in output directory.
  --reuse-dk2nu         Reuse any dk2nu files if they exist in output directory. Any downstream
                        products will still be overwritten.
  -V SET_VERSION, --set-version SET_VERSION
                        Override the version tag (default is set to git describe). Has to be set if
                        top dir is not git repository.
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
                        Number of additional muons to generate for every hadronic decay with a muon
                        decay product. Default 0. If 2 is selected, then the number of muons is
                        tripled for instance.
  -c, --alcoves         Option for generating nu flux histos restricted to muon alcoves.
  -C, --aggregate-alcoves
                        Aggregate the 6 histo files for alcoves into a single file. Implies -c.

Examples:
	List available systematics yaml file
		submit_flux_systematic_variations.py -L
	Submit 10 jobs for Beam Offset X systematic based on OfficialEngDesignSept2021_sysvar.mac macro
		submit_flux_systematic_variations.py -f 1 -l 10 -m macros/OfficialEngDesignSept2021_sysvar.mac -S "Beam Offset X"
	Submit 10 jobs for Beam Offset X systematic based on OfficialEngDesignSept2021_sysvar.mac macro with -2 sigma deviation
		submit_flux_systematic_variations.py -f 1 -l 10 -m macros/OfficialEngDesignSept2021_sysvar.mac -S "Beam Offset X" -s 2
	Submit 100 jobs for all systematics defined in yaml file, based on OfficialEngDesignSept2021_sysvar.mac
		submit_flux_systematic_variations.py -f 1 -l 100 -m macros/OfficialEngDesignSept2021_sysvar.mac
```

> [!TIP]
> Use `-d` to print the `submit_flux.py` commands (including the shifted parameter values) without submitting anything.

Each systematic is submitted as a separate `submit_flux.py` job set, with the changed commands passed through its `-x` option. The job name is built from the systematic name and the number of sigma, e.g. `Beam_Offset_X_Sigma_1.0`.

Here are the examples from the help screen for convenience and easier copy paste.
Submit 10 jobs for Beam Offset X systematic based on OfficialEngDesignSept2021_sysvar.mac macro:

```bash
ProductionScripts/submit_flux_systematic_variations.py -f 1 -l 10 -m macros/OfficialEngDesignSept2021_sysvar.mac -S "Beam Offset X"
```

Submit 10 jobs for Beam Offset X systematic based on OfficialEngDesignSept2021_sysvar.mac macro with -2 sigma deviation:

```bash
ProductionScripts/submit_flux_systematic_variations.py -f 1 -l 10 -m macros/OfficialEngDesignSept2021_sysvar.mac -S "Beam Offset X" -s 2
```

Submit 100 jobs for all systematics defined in yaml file, based on OfficialEngDesignSept2021_sysvar.mac
```bash
ProductionScripts/submit_flux_systematic_variations.py -f 1 -l 100 -m macros/OfficialEngDesignSept2021_sysvar.mac
```

## How the shift is calculated

Each systematic in the yaml file can contain two lists of commands:

- `command`: commands whose value scales with the number of sigma. The value given in the yaml file is the $+1\sigma$ value and the nominal value is taken from the template macro. For an $n\sigma$ job (`-s n`) the parameter is set to

    $$
    v(n) = v_\mathrm{nominal} + n \left( v_{1\sigma} - v_\mathrm{nominal} \right)
    $$

- `config`: commands that are applied as given, independent of the number of sigma.

Every command used in the yaml file has to be present in the template macro, with the same units in both files, and each command can be present only once in the template macro. Otherwise the script stops without submitting.

Additional optional keys for each systematic are:

| Key | Description |
| --- | --- |
| `enabled` | Jobs are not submitted if set to `False`. Assumed `True` if not specified. |
| `min_sigma` | Jobs are not submitted if the requested number of sigma is below this value. |
| `max_sigma` | Jobs are not submitted if the requested number of sigma is above this value. |

## Default parameters

The nominal values set in [OfficialEngDesignSept2021_sysvar.mac](https://github.com/DUNE/g4lbnf/blob/main/macros/OfficialEngDesignSept2021_sysvar.mac) are listed below. The parameters are set with `/LBNF/parameters/setDouble FOLDER PARAMETER VALUE UNIT` (or `setInt`, `setBool`) commands.

| Folder | Parameter | Default |
| --- | --- | --- |
| `Config` | `HornCurrent` | 300000 ampere |
| `Config` | `BeamX`, `BeamY` | 0 mm |
| `Config` | `BeamZ` | -3.6 m |
| `Config` | `BeamSigmaX`, `BeamSigmaY` | 2.7 mm |
| `Config` | `BeamAngleTheta`, `BeamAnglePhi` | 0 rad |
| `Config` | `BeamCorrectForAngle` | false |
| `Target` | `Length` | 1500 mm |
| `Target` | `OffsetX`, `OffsetY`, `OffsetZ` | 0 mm |
| `Target` | `RotX`, `RotY`, `RotZ` | 0 mrad |
| `Target` | `Density` | 1.78 g/cm3 |
| `Target` | `DensitySegment0` | 1.78 g/cm3 |
| `HornA`, `HornB`, `HornC` | `OffsetX`, `OffsetY`, `OffsetZ` | 0 mm |
| `HornA`, `HornB`, `HornC` | `RotX`, `RotY`, `RotZ` | 0 mrad |
| `HornA`, `HornB`, `HornC` | `Eccentricity` | 0 mm |
| `HornA`, `HornB`, `HornC` | `Ellipticity` | 0 mm |
| `HornA`, `HornB`, `HornC` | `WaterLayer` | 1 mm |
| `DecayPipe` | `Radius` | 2 m |
| `DecayPipe` | `Length` | 201.744 m |
| `DecayPipe` | `SemiAxisX`, `SemiAxisY` | 2 m |
| `DecayPipe` | `NSegments` | 1 |
| `DecayPipe` | `BowX`, `BowY` | 0 cm |
| `DecayPipe` | `OffsetX`, `OffsetY`, `OffsetZ` | 0 mm |
| `DecayPipe` | `RotX`, `RotY`, `RotZ` | 0 mrad |
| `DecayPipe` | `MagneticFieldEnabled` | false |
| `DecayPipe` | `MagneticFieldScaleFactor` | 0 |

The template macro sets `Config KeepDk2Nu decay ancnutime`, this results in dropping most of array variables in dk2nu output and filling the dummy values in the single element it is kept. The [decay](output-format.md#decay-class) product is kept and the neutrino time is stored in `ancestor[0].startt` . This greatly reduces the output root file size and keeps enough information to produce the neutrino energy spectrum at a given location.

## 1 sigma variations

The tables below list the systematics defined in [systematic_variations.yaml](https://github.com/DUNE/g4lbnf/blob/main/ProductionScripts/systematic_variations.yaml). The $1\sigma$ shift is the difference between the value in the yaml file and the nominal value in the template macro. A $-1\sigma$ job applies the same shift with the opposite sign.

### Proton beam

| Systematic | Parameter | Nominal | $+1\sigma$ value | $1\sigma$ shift |
| --- | --- | --- | --- | --- |
| Beam Offset X | `Config BeamX` | 0 mm | 0.5 mm | +0.5 mm |
| Beam Offset Y | `Config BeamY` | 0 mm | 0.5 mm | +0.5 mm |
| Beam Width X | `Config BeamSigmaX` | 2.7 mm | 2.97 mm | +0.27 mm |
| Beam Width Y | `Config BeamSigmaY` | 2.7 mm | 2.97 mm | +0.27 mm |
| Beam Angle X | `Config BeamAngleTheta` | 0 rad | 7.0e-5 rad | +7.0e-5 rad |
| Beam Angle Y | `Config BeamAngleTheta` | 0 rad | 7.0e-5 rad | +7.0e-5 rad |

Both beam angle systematics also set `Config BeamCorrectForAngle true`. Beam Angle Y additionally sets `Config BeamAnglePhi 1.570796326795 rad` so that the beam is tilted in the yz plane instead of the xz plane. See [Primary Generator](configuration/primary-generator.md#direction) for the description of the beam parameters.

### Baffle and bafflet scraping

These are special runs that do not scale with the number of sigma. They only contain `config` commands, so the same job is submitted for any value given with `-s` and the number of sigma is not added to the job name.

| Systematic | Parameter | Nominal | Value |
| --- | --- | --- | --- |
| Baffle Scraping X | `Config BeamSigmaX` | 2.7 mm | 0.001 mm |
| | `Config BeamSigmaY` | 2.7 mm | 0.001 mm |
| | `Config BeamX` | 0 mm | 13.55 mm |
| | `Config BeamZ` | -3.6 m | -5 m |
| Baffle Scraping Y | `Config BeamSigmaX` | 2.7 mm | 0.001 mm |
| | `Config BeamSigmaY` | 2.7 mm | 0.001 mm |
| | `Config BeamY` | 0 mm | 13.55 mm |
| | `Config BeamZ` | -3.6 m | -5 m |
| Bafflet Scraping X | `Config BeamSigmaX` | 2.7 mm | 0.001 mm |
| | `Config BeamSigmaY` | 2.7 mm | 0.001 mm |
| | `Config BeamX` | 0 mm | 8.003 mm |
| Bafflet Scraping Y | `Config BeamSigmaX` | 2.7 mm | 0.001 mm |
| | `Config BeamSigmaY` | 2.7 mm | 0.001 mm |
| | `Config BeamY` | 0 mm | 8.003 mm |

### Target

| Systematic | Parameter | Nominal | $+1\sigma$ value | $1\sigma$ shift |
| --- | --- | --- | --- | --- |
| Target Density | `Target Density` | 1.78 g/cm3 | 1.8156 g/cm3 | +0.0356 g/cm3 |
| Target Degradation | `Target DensitySegment0` | 1.78 g/cm3 | 1.5575 g/cm3 | -0.2225 g/cm3 |
| Target Length | `Target Length` | 1500 mm | 1498.5 mm | -1.5 mm |
| Target Offset X | `Target OffsetX` | 0 mm | 0.5 mm | +0.5 mm |
| Target Offset Y | `Target OffsetY` | 0 mm | 0.5 mm | +0.5 mm |
| Target Offset Z | `Target OffsetZ` | 0 mm | 2 mm | +2 mm |
| Target Tilt X | `Target RotY` | 0 mrad | 0.66 mrad | +0.66 mrad |
| Target Tilt Y | `Target RotX` | 0 mrad | 0.66 mrad | +0.66 mrad |

- Target Degradation reduces the density of the first target segment, which is 4 cm long. The $1\sigma$ value corresponds to removing 5 mm of the target, so the density of the segment is scaled by $(1 - 5\,\mathrm{mm}/40\,\mathrm{mm})$. It has `min_sigma: 0` since negative sigma does not make sense for this systematic.
- Target Density also sets `Target DensitySegment0` to the same value. The template fixes the density of the first segment, so it has to change together with the rest of the target.
- Tilt X is a rotation around the y axis (`RotY`) and Tilt Y is a rotation around the x axis (`RotX`). The same convention is used for horns and decay pipe.

### Horns

| Systematic | Parameter | Nominal | $+1\sigma$ value | $1\sigma$ shift |
| --- | --- | --- | --- | --- |
| Horn Current | `Config HornCurrent` | 300000 ampere | 303000 ampere | +3000 ampere |
| Horn Water Layer | `HornA WaterLayer` | 1 mm | 1.5 mm | +0.5 mm |
| | `HornB WaterLayer` | 1 mm | 1.5 mm | +0.5 mm |
| | `HornC WaterLayer` | 1 mm | 1.5 mm | +0.5 mm |

Horn Water Layer changes the thickness of the water layer in all three horns at the same time. It has `min_sigma: -2`, since $-2\sigma$ already corresponds to no water layer.

The remaining horn systematics are defined separately for each horn:

| Systematic | Parameter | Nominal | $+1\sigma$ value | $1\sigma$ shift | 
| --- | --- | --- | --- | --- |
| Horn A Offset X | `HornA OffsetX` | 0 mm | 0.5 mm | +0.5 mm |
| Horn A Offset Y | `HornA OffsetY` | 0 mm | 0.5 mm | +0.5 mm |
| Horn A Offset Z | `HornA OffsetZ` | 0 mm | 2 mm | +2 mm |
| Horn A Tilt X | `HornA RotY` | 0 mrad | 0.4573 mrad | +0.4573 mrad |
| Horn A Tilt Y | `HornA RotX` | 0 mrad | 0.4573 mrad | +0.4573 mrad |
| Horn A Eccentricity | `HornA Eccentricity` | 0 mm | 0.035 mm | +0.035 mm |
| Horn A Ellipticity | `HornA Ellipticity` | 0 mm | 0.12 mm | +0.12 mm |
| Horn B Offset X | `HornB OffsetX` | 0 mm | 0.5 mm | +0.5 mm |
| Horn B Offset Y | `HornB OffsetY` | 0 mm | 0.5 mm | +0.5 mm |
| Horn B Offset Z | `HornB OffsetZ` | 0 mm | 3 mm | +3 mm |
| Horn B Tilt X | `HornB RotY` | 0 mrad | 0.2093 mrad | +0.2093 mrad |
| Horn B Tilt Y | `HornB RotX` | 0 mrad | 0.2093 mrad | +0.2093 mrad |
| Horn B Eccentricity | `HornB Eccentricity` | 0 mm | 0.07 mm | +0.07 mm |
| Horn B Ellipticity | `HornB Ellipticity` | 0 mm | 0.18 mm | +0.18 mm |
| Horn C Offset X | `HornC OffsetX` | 0 mm | 0.5 mm | +0.5 mm |
| Horn C Offset Y | `HornC OffsetY` | 0 mm | 0.5 mm | +0.5 mm |
| Horn C Offset Z | `HornC OffsetZ` | 0 mm | 3 mm | +3 mm |
| Horn C Tilt X | `HornC RotY` | 0 mrad | 0.3318 mrad | +0.3318 mrad |
| Horn C Tilt Y | `HornC RotX` | 0 mrad | 0.3318 mrad | +0.3318 mrad |
| Horn C Eccentricity | `HornC Eccentricity` | 0 mm | 0.07 mm | +0.07 mm |
| Horn C Ellipticity | `HornC Ellipticity` | 0 mm | 0.18 mm | +0.18 mm |

- Horns are rotated around a point on the horn axis midway between two reference volumes, so a tilt moves the two volumes by the same amount in opposite directions. The $1\sigma$ tilt corresponds to a 1 mm relative displacement between them (0.5 mm each). For Horn A the reference volumes are the upstream flange (`HornAFlangeUpstr_P`) and the downstream outer conductor flange (`HornAOCFlangeDwnstrD_P`). For Horn B and Horn C they are the upstream and downstream cross hairs.
- Eccentricity and Ellipticity do not change the horn geometry. They add a magnetic field in the otherwise field free region inside the inner conductor, assuming that the inner surface of the conductor is shifted along the x axis (Eccentricity) or that it is elliptical (Ellipticity).

### Decay pipe

| Systematic | Parameter | Nominal | $+1\sigma$ value | $1\sigma$ shift |
| --- | --- | --- | --- | --- |
| Decay Pipe Radius | `DecayPipe Radius` | 2 m | 2.02 m | +0.02 m |
| Decay Pipe Length | `DecayPipe Length` | 201.744 m | 201.769 m | +0.025 m |
| Decay Pipe Bow X | `DecayPipe BowX` | 0 cm | 5 cm | +5 cm |
| Decay Pipe Bow Y | `DecayPipe BowY` | 0 cm | 5 cm | +5 cm |
| Decay Pipe Offset X | `DecayPipe OffsetX` | 0 mm | 25 mm | +25 mm |
| Decay Pipe Offset Y | `DecayPipe OffsetY` | 0 mm | 25 mm | +25 mm |
| Decay Pipe Tilt X | `DecayPipe RotY` | 0 mrad | 0.124 mrad | +0.124 mrad |
| Decay Pipe Tilt Y | `DecayPipe RotX` | 0 mrad | 0.124 mrad | +0.124 mrad |
| Decay Pipe Elliptical X | `DecayPipe SemiAxisX` | 2 m | 2.025 m | +0.025 m |
| Decay Pipe Elliptical Y | `DecayPipe SemiAxisY` | 2 m | 2.025 m | +0.025 m |
| Decay Pipe Magnetic Field | `DecayPipe MagneticFieldScaleFactor` | 0 | 1 | +1 |

- Decay Pipe Bow X and Y also set `DecayPipe NSegments 3`. The bow is the displacement of the middle segment relative to the first and the last segment.
- Decay Pipe Tilt X and Y keep the downstream end fixed. With the decay pipe length of 201.744 m, the $+1\sigma$ tilt of 0.124 mrad moves the upstream end by approximately 2.5 cm.
- Decay Pipe Magnetic Field also sets `DecayPipe MagneticFieldEnabled true`. The scale factor multiplies a uniform field of (0.1, -0.3, -0.07) gauss.
- Decay Pipe Radius also sets `DecayPipe SemiAxisX` and `DecayPipe SemiAxisY` to the same value. The template fixes both semi-axes, and they take precedence over the radius.

## Adding a new systematic

1. Add the command with its nominal value to the template macro, if it is not already there.
2. Add a new entry to the yaml file:

    ```yaml
    SYSTEMATIC_NAME:
      enabled: True       # Optional
      min_sigma: X        # Optional
      max_sigma: X        # Optional
      config:             # List of commands that aren't affected by sigma scaling
        - /SOME/MACRO/COMMAND [OPTIONS]
      command:            # List of commands that will have its option scaled by number of sigma
        - /SOME/MACRO/COMMAND 1_SIGMA_VALUE UNIT
    ```

3. Check the generated commands with `-d` before submitting.
