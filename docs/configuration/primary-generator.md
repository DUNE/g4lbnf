# Primary Generator

## Beam position

Beam initial X, Y, Z position:

```text
/LBNF/parameters/setDouble BeamX 0. mm
/LBNF/parameters/setDouble BeamY 0. mm
/LBNF/parameters/setDouble BeamZ -3.6 m
```

## Beam width

```text
/LBNF/parameters/setDouble BeamX 2.7 mm
/LBNF/parameters/setDouble BeamY 2.7 mm
```

## Beam direction

Direction is specified by giving angle theta and phi of the primary beam.
Angle theta tilts in xz plane when phi=0.

```text
/LBNF/parameters/setDouble BeamAngleTheta 0 mrad
/LBNF/parameters/setDouble BeamAnglePhi 0 mrad
```

Beam is tilted from its origin point. If only angle is provided it will not hit
the target at the center. If it is desired that beam stays on target, the initial position
should be correcte. Providing:

```text
/LBNF/parameters/setBool Config BeamCorrectForAngle true
```

will automatically adjust the initial position to hit where beam without angle would hit.

## Primary momentum

Setting primary momentum:

```text
/LBNF/parameters/setDouble BeamMomentum 120.0 GeV
```

## Primary type

Use geant4 particle name to select the primary:

```text
/LBNF/parameters/setString BeamParticle geantino
```
