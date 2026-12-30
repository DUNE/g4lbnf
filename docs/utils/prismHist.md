# prismHist

prismHist makes the DUNE-PRISM flux histograms from dk2nu files, in *one pass* 🚀 over the files:

- Near Detector (ND): flux against neutrino energy and off-axis position,
- Far Detector (FD): flux against neutrino energy.

Each is made for the four neutrino flavors, and also split by neutrino parent and by the particle that left the first proton interaction. The flux is calculated as in [beamHist](beamHist.md). prismHist is meant to replace the flux part of `makeFluxHistogramsPrismL`. It is built together with g4lbnf and placed in `bin/`.

## Running

Each run makes the histograms of one detector:

```bash
bin/prismHist --detector ND -i "/path/to/g4lbne_*.dk2nu.root" -o flux_ND.root
bin/prismHist --detector FD -i "/path/to/g4lbne_*.dk2nu.root" -o flux_FD.root
```

| Option | Default | Description |
| --- | --- | --- |
| `--detector` | required | `ND` or `FD`. The far detector is at (0, 0, 129700000) cm |
| `-i`, `--input` | required | dk2nu files |
| `-o`, `--output` | `prismHist.root` | Output file |
| `--z`, `--y` | 57400, 0 | ND only: z and y of the off-axis positions in cm (`makeFluxHistogramsPrismL` has z = 56211.79) |
| `--height` | off | ND only: also make the flux averaged over this detector height in cm, centered at `--y` |
| `--decay-position` | off | Also make the flux against the z position of the decay |
| `--angle` | off | ND only: also make the flux against the off-axis angle of the neutrino |

`bin/prismHist --help` lists all options. Among them are spectra at other positions (`--point`), event rates (`--xsec-graph-file`), and the binning.

## Input

- dk2nu files of g4lbnf, given after `-i` as file names or as quoted patterns. `/pnfs` paths are read through xrootd, which needs a valid token.
- The POT is read from the `dkmetaTree` of the files, so there is no POT option. A file that cannot be read or has no POT stops the run, unless `--skip-bad-files` is given.

> [!NOTE]
> dk2nu files written without the ancestor chain, as by the template macro of the [systematic variations](../systematic-variations.md) (`Config KeepDk2Nu decay ancnutime`), give the complete flux and parents, but the split by the particle from the first proton interaction has everything in `other`. prismHist prints a warning.

## Output

`<detector>` is `DUNEPRISM_LAr_center` in the ND file, where the histograms are 2-D (neutrino energy against off-axis position), and `DUNEFD` in the FD file, where they are 1-D (neutrino energy). `<flavor>` is `numu`, `numubar`, `nue`, or `nuebar`.

| Histogram | Content |
| --- | --- |
| `Unosc_<flavor>_flux_<detector>` | Flux |
| `Unosc_<flavor>_flux_parent_<parent>_<detector>` | Flux by neutrino parent: `piplus`, `piminus`, `kplus`, `kminus`, `k0l`, `muplus`, `muminus`, `other` |
| `Unosc_<flavor>_flux_secondary_<particle>_<detector>` | Flux by the particle that left the first proton interaction: the names of the parents, `p`, and `n` |
| `Unosc_<flavor>_flux_height_average_<detector>` | Flux averaged over the detector height (ND, with `--height`) |
| `Unosc_<flavor>_prod_zloc_<detector>` | Flux against the z position of the decay in place of the energy (with `--decay-position`) |
| `Unosc_<flavor>_flux_vsTheta_<detector>` | Flux summed over the off-axis bins, against neutrino energy and off-axis angle: the angle between the beam axis and the path of the neutrino from its decay to the bin (ND, with `--angle`) |

| Axis | Bins |
| --- | --- |
| Neutrino energy | 5 MeV up to 60 GeV, then 25 MeV up to 120 GeV. In the ND histograms by parent, by particle and by angle: 0.1 GeV |
| Off-axis position | 5 cm, from -4 to 36.95 m |
| Off-axis angle | 0.05 degrees, from -3 to 8 degrees |
| Decay position | 0.5 m, from -10 to 250 m |

- Contents are neutrinos / m^2 / POT in each bin: they are not divided by the bin width. `Scale(1, "width")` gives a spectrum per GeV; at the ND, apply it to the projection of an off-axis bin on the energy axis, not to the 2-D histogram.
- The flux is calculated at the center of each off-axis bin. Off-axis position *p* (m) is the beam-frame point (-100 *p*, *y*, *z*) cm, so positive off-axis positions are at negative *x*.
- All off-axis bins are filled by the same decays, so the statistical errors of neighboring bins are correlated.
- Every file also has `total_pots`, `nfiles`, `potperfile`, and a `MetaTree` with one entry per job: first input file, POT, number of files and decays, and the settings.

## Running on Grid

`prismHistJobSubmit.sh` submits the jobs, and `prismHistMerge.sh` merges their outputs. The build copies both to `bin/`. Run them on a dunegpvm, with the [g4lbnf environment](../running.md) set up and a valid token:

```bash
bash bin/prismHistJobSubmit.sh -d BOTH -v v4.0.0 -m OfficialEngDesignSept2021 -c neutrino
bash bin/prismHistMerge.sh -d BOTH -v v4.0.0 -m OfficialEngDesignSept2021 -c neutrino
```

| Option | Description |
| --- | --- |
| `-d` | `ND`, `FD`, or `BOTH` for both detectors in the same job |
| `-v` | Version directory of the dk2nu files |
| `-m` | Macro name, or the job name if `submit_flux.py` was given one with `-J` |
| `-c` | `neutrino` or `antineutrino` |

Each job runs `prismHist --raw` on its dk2nu files. `prismHistMerge.sh` checks that the outputs of all jobs are there, adds them with `hadd`, and divides by the total POT with `prismHist --finalize`. The final files are already divided by their POT and must not be added with `hadd`.

With `<sample>` for `<version>/<physics list>/<job name>/<mode>`, as in the output directory of [submit_flux.py](../running.md#running-on-grid):

| Files | Directory |
| --- | --- |
| dk2nu files | `/pnfs/dune/scratch/users/<user>/fluxfiles/g4lbne/<sample>/flux/` |
| Job outputs | `/pnfs/dune/scratch/users/<user>/fluxfiles/g4lbne/<sample>/prismHist/` |
| Final files, `prismHist_g4lbne_..._ND.root` and `..._FD.root` | `/exp/dune/data/users/<user>/prismHist/<sample>/` |

By default, dk2nu files 1 to 5000 are split into 200 jobs of 25 files; `--total-files` and `--chunk` change this, in both scripts. `--dry-run` prints the submission without sending it, and `--test` submits a single job that writes to its own directory. Options for prismHist itself are passed with `--nd-args` and `--fd-args`, for example `--nd-args "--height 300 --decay-position --angle"`. Use `-h` for all options.

> [!TIP]
> If jobs failed, `prismHistMerge.sh` lists the missing ones and prints the command that resubmits them.


```text
     /\        /\                    +    .    *    .    +
    / /        \ \                 .-''''''''''''''''''''-.
   ( (          ) )             .-'                        '-.
    \ \________/ /             /       \ /          \ /       \
     |          |             |         X            X         |
     |  @@  @@  |             |        / \          / \        |
     |  @@  @@  |             |                                |
      \        /         .     \            ______            /
       '------'           \     '.         /      \         .'
        /    \--|=====>    )      '-.                    .-'
       /_/\/\_\           /          '-..____________..-'
         |  |            '
      prismHist                       5000 dk2nu files

                    [DONE] Merge completed.
                    >>>>> yuriphestos <<<<<
```
