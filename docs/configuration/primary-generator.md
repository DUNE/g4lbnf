# Primary Generator

The primary generator is selected with `Config BeamInput`. The default is
`Standard`. The recognized values are `Standard`, `CourantSnyder`, `Annular`,
and `Fluka`.

```text
/LBNF/parameters/setString Config BeamInput Standard
```

Parameters below belong to the `Config` folder.

## Common beam parameters

### Position

Set the mean beam position:

```text
/LBNF/parameters/setDouble Config BeamX 0 mm
/LBNF/parameters/setDouble Config BeamY 0 mm
/LBNF/parameters/setDouble Config BeamZ -3.6 m
```

The defaults are `BeamX = 0 mm`, `BeamY = 0 mm`, and `BeamZ = -3.6 m`.

### Width

Set independent Gaussian widths in the x and y directions:

```text
/LBNF/parameters/setDouble Config BeamSigmaX 2.7 mm
/LBNF/parameters/setDouble Config BeamSigmaY 2.7 mm
```

The defaults are `2.7 mm` for both. Positions outside the sampling limits are
resampled:

```text
/LBNF/parameters/setDouble Config BeamMaxX 1 m
/LBNF/parameters/setDouble Config BeamMaxY 1 m
```

The default for each limit is `1 m`, measured relative to absolute zero. This
is not an offset; for example, `BeamMaxX 1 m` accepts `-1 m <= x <= 1 m`.

### Direction

Set the beam direction using theta and phi:

```text
/LBNF/parameters/setDouble Config BeamAngleTheta 0 rad
/LBNF/parameters/setDouble Config BeamAnglePhi 0 rad
```

Theta is measured from the positive z axis. Phi is measured around the z axis.
With `phi = 0`, theta tilts the beam in the xz plane. Both angles default to
zero. Other units, such as `mrad`, may be used.

If the beam is tilted but `BeamZ` is not zero, the origin point can be shifted
so that the beam reaches the position that an untilted beam would reach:

```text
/LBNF/parameters/setBool Config BeamCorrectForAngle true
```

This option defaults to `false`.

### Momentum and particle

Set the beam momentum magnitude:

```text
/LBNF/parameters/setDouble Config BeamMomentum 120 GeV
```

The default is `120 GeV`. The corresponding kinetic energy is calculated from
the momentum and the selected particle mass.

Select a primary with its Geant4 particle name:

```text
/LBNF/parameters/setString Config BeamParticle proton
```

The default is `proton`. For example, use `geantino` to generate geantinos.

## Generator modes

### Standard

`Standard` draws x and y positions from independent Gaussian distributions
defined by `BeamSigmaX` and `BeamSigmaY`. It gives every primary unit weight,
and sends it with `BeamAngleTheta`/`BeamAnglePhi` direction and the configured
momentum.

```text
/LBNF/parameters/setString Config BeamInput Standard
```

### Courant-Snyder

`CourantSnyder` generates correlated transverse position and direction from
Twiss parameters. `BeamSigmaX` and `BeamSigmaY` are interpreted as the widths
at the waist, before propagation to `BeamZ`.

```text
/LBNF/parameters/setString Config BeamInput CourantSnyder
/LBNF/parameters/setDouble Config BeamBetaFunctionX 273.52444 m
/LBNF/parameters/setDouble Config BeamBetaFunctionY 273.52444 m
```

The beta function defaults are `273.52444 m` for both planes. The alpha
functions and the beam widths at `BeamZ` are calculated from the beta functions
and `BeamZ`; they do not have separate macro parameters.

### Annular

`Annular` generates a radial distribution around `BeamX`, `BeamY`. Set the
annular radius separately:

```text
/LBNF/parameters/setString Config BeamInput Annular
/LBNF/parameters/setDouble Config BeamAnnularRadius 2.7 mm
```

The annular radius defaults to `2.7 mm`. The radial width used by the
distribution is calculated as `sqrt(BeamSigmaX^2 + BeamSigmaY^2)`.

### FLUKA input

`Fluka` reads primary particles from a text file instead of generating a beam
distribution:

```text
/LBNF/parameters/setString Config BeamInput Fluka
/LBNF/parameters/setString Config BeamInputFile /path/to/primaries.txt
```

The file must contain one primary per line:

```text
x y z px py pz pdg
```

The values use the following units and format:

- `x`, `y`, `z`: position in cm
- `px`, `py`, `pz`: momentum components in GeV
- `pdg`: PDG particle number

The first line is treated as a header and skipped. All remaining lines use the
format above. Momentum is converted to a direction and kinetic energy using the
particle mass looked up from the PDG number.
