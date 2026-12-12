# Physics

The physics setup is assembled in `src/LBNFPhysicsList.cc`. `LBNFPhysicsList`
wraps a Geant4 reference physics list and applies g4lbnf-specific
modifications on top of it:

| Feature | How it is configured |
| --- | --- |
| [Reference physics list](#physics-list) | `g4lbnf --physicslist` |
| [Extra muons per decay](#extra-muons) | `g4lbnf --extramuons` |
| [Kaon decays](#kaon-decays) | `Config UseMINOSKaonDecays` |
| [Production cuts](#production-cuts) | `Config CutForGamma`, `CutForElectron`, `CutForPositron`, `CutForProton` |
| [Perfect focusing](#perfect-focusing) | `Config ZCoordForPerfectFocusing` |
| [Target z binning](#target-z-binning) | `Config NTargetZBins` |
| [Step limiter](#step-limiter) | Fixed in the code |

## Command line options

The physics list and the number of extra muons are options of the `g4lbnf`
executable. They are not macro commands and cannot be changed once `g4lbnf`
has started.

```text
bin/g4lbnf [options] [macro]
```

| Option | Default | Description |
| --- | --- | --- |
| `-p`, `--physicslist` | `QGSP_BERT` | Geant4 reference physics list |
| `-m`, `--extramuons` | `0` | Number of additional muons produced per decay |
| `-h`, `--help` | | Print the help message |

When submitting jobs with `submit_flux.py` (see
[Running on Grid](../running.md#running-on-grid)) use its `-p`/`--physics-list`
and `-e`/`--extramuons` options. They are passed to `g4lbnf` as `--physicslist`
and `--extramuons`.

> [!WARNING]
> The short options differ between the two programs. In `g4lbnf`, `-m` is the
> number of extra muons. In `submit_flux.py`, `-m` is the macro and `-e` is the
> number of extra muons.

## Physics list

Select the reference physics list with `--physicslist`:

```bash
bin/g4lbnf --physicslist FTFP_BERT macros/OfficialEngDesignSept2021.mac
```

The default is `QGSP_BERT`. The name must be a reference physics list known to
`G4PhysListFactory` in the Geant4 version that g4lbnf was built with, for
example `QGSP_BERT`, `FTFP_BERT`, `QGSP_BIC`, or `QGSP_BERT_HP`. An unknown
name stops the program with a fatal `Couldn't find physics list name` error.

The physics list name is stored at the beginning of `physcuts` in the dk2nu
metadata, and the Geant4 version in `physics` (see
[dkmetaTree](../output-format.md#dkmetatree)). `submit_flux.py` also uses the
name in the output directory and in the output file names.

## Extra muons

`--extramuons N` creates `N` additional muons for every muon produced in a
decay, for a total of `N + 1` muons per decay:

```bash
bin/g4lbnf --extramuons 2 macros/OfficialEngDesignSept2021.mac
```

The default is `0`, which leaves the process out of the physics list. For any
other value the `pMultipleMuonCreation` process is added to `mu+` and `mu-`.
Each extra muon:

- starts at the production point of the original decay muon,
- has the same momentum magnitude as the original muon in the rest frame of
  the decaying parent, with an isotropically sampled direction, and is then
  boosted to the lab frame,
- is recorded with decay code `-9999`.

The original muon is kept. 


## Macro parameters

The remaining physics settings are [configuration parameters](configuration.md)
in the `Config` folder and are set from the macro:

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| `UseMINOSKaonDecays` | bool | `false` | Use the MINOS kaon branching fractions and form factors |
| `CutForGamma` | double | 0.7 mm | Production cut for `gamma` |
| `CutForElectron` | double | 0.7 mm | Production cut for `e-` |
| `CutForPositron` | double | 0.7 mm | Production cut for `e+` |
| `CutForProton` | double | 0.7 mm | Production cut for `proton` |
| `ZCoordForPerfectFocusing` | double | about $3.8 \times 10^{26}$ m | z position at which charged pions and kaons are focused |
| `NTargetZBins` | int | `0` | Number of target z bins |

> [!WARNING]
> These parameters are read when the physics list is initialized, so set them
> before `/run/initialize`. A value set afterwards is stored in the registry
> and listed by `/LBNF/parameters/printAll`, but it is not used.

### Kaon decays

By default the kaon decay tables of the Geant4 version in use are left
unchanged. To replace the branching fractions and form factors of `kaon0L`,
`kaon+`, and `kaon-` with the values used by MINOS (MINOS-doc-1786), add:

```text
/LBNF/parameters/setBool Config UseMINOSKaonDecays true
```

The `kaon0L` branching fractions come from Table 3 of hep-ex/0512039:

| `kaon0L` decay | Branching fraction |
| --- | --- |
| $\pi^- e^+ \nu_e$ | 20.20 % |
| $\pi^+ e^- \bar{\nu}_e$ | 20.20 % |
| $\pi^0 \pi^0 \pi^0$ | 19.72 % |
| $\pi^- \mu^+ \nu_\mu$ | 13.495 % |
| $\pi^+ \mu^- \bar{\nu}_\mu$ | 13.495 % |
| $\pi^0 \pi^+ \pi^-$ | 12.53 % |

The charged kaon branching fractions come from the PDG 2005 update and
section 3.2.1 of hep-ex/0512039. The `kaon-` decays are the charge conjugates
of the `kaon+` decays:

| `kaon+` decay | Branching fraction |
| --- | --- |
| $\mu^+ \nu_\mu$ | 63.39 % |
| $\pi^+ \pi^0$ | 21.03 % |
| $\pi^+ \pi^+ \pi^-$ | 5.59 % |
| $\pi^0 e^+ \nu_e$ | 5.14 % |
| $\pi^0 \mu^+ \nu_\mu$ | 3.30 % |
| $\pi^+ \pi^0 \pi^0$ | 1.757 % |

The `KL3 Decay` channels of the same particles use $\lambda_+ = 0.0281$, with
$\xi(0)$ calculated from $\lambda_0 = 0.0164$.

The resulting decay tables are printed to the log during initialization. If a
decay channel is missing from the Geant4 decay table, the program stops with
a fatal `Couldn't find ... decay channel` error.

### Production cuts

The production cuts for `gamma`, `e-`, `e+`, and `proton` are range cuts and
default to 0.7 mm. Each one has its own parameter:

```text
/LBNF/parameters/setDouble Config CutForGamma 1 mm
/LBNF/parameters/setDouble Config CutForElectron 1 mm
/LBNF/parameters/setDouble Config CutForPositron 1 mm
/LBNF/parameters/setDouble Config CutForProton 1 mm
```

Add `/run/dumpCouples` after `/run/initialize` to print the cuts applied to
each material.

### Perfect focusing

The `pFocus` process is attached to `pi+`, `pi-`, `kaon+`, and `kaon-`. A
particle that was created upstream of `ZCoordForPerfectFocusing` is stopped at
its first step point downstream of that z position and replaced by a
secondary of the same type and momentum magnitude, moving along the z axis.
Particles created downstream of that position are not changed. The z position
is given in the global coordinate system.

The default is far beyond the end of the beamline, so the process does not
change any track. Perfect focusing takes effect when the position is set
inside the beamline:

```text
/LBNF/parameters/setDouble Config ZCoordForPerfectFocusing 25 m
```

`/LBNF/parameters/printAll` shows the default value in parsecs.

> [!WARNING]
> Do not use a negative value. It selects a different mode, in which focusing
> is triggered at a hard-coded radius of 38 mm that is not tied to the target
> geometry.

### Target z binning

Target z binning moves charged pions and kaons that leave the side of the
target to the center of a z bin. It is off by default. Set the number of bins
to switch it on:

```text
/LBNF/parameters/setInt Config NumTargetZBins 10
```

A value greater than zero adds the `pZBin` process to `pi+`, `pi-`, `kaon+`,
and `kaon-`. The target length is divided into `NumTargetZBins` equal bins
starting at `z = 0`. A pion or kaon that steps from the target material into
the surrounding helium within 0.1 mm of the target radius is stopped and
replaced by a particle of the same type and momentum at the center of its z
bin. Particles leaving through the last 1 cm of the target, including the
downstream face, are not changed.

The process reads the target dimensions from `Target Length` and
`Target Radius`, so the target component has to keep its default instance
name `Target` (see [Building Geometry](geometry.md#building-geometry)).

## Step limiter

A `G4StepLimiter` process is attached to every particle, so a maximum step
length assigned to a volume with `G4UserLimits` is applied during tracking.
It has no command line option or macro parameter.
