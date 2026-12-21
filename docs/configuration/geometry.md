# Geometry

## Building geometry

The full geometry is built by default. No special command is necessary. However it is possible to individually select all components. Adding these commands to the macro rebuilds the default setup. First clear what was constructed by default:

```text
/LBNF/geo/clearComponents
```

Then add back all of the components:

```text
#                      Component Type         Instance Name   Mother Volume 
#                                                             (defaults to world)
/LBNF/geo/addComponent TargetHall             TargetHall
/LBNF/geo/addComponent Baffle                 Baffle           TargetHall
/LBNF/geo/addComponent StandardEngHornA       HornA            TargetHall
/LBNF/geo/addComponent CantileverTarget       Target           HornA
/LBNF/geo/addComponent StandardEngHornB       HornB            TargetHall
/LBNF/geo/addComponent StandardHornStriplines HornBStripline   HornB
/LBNF/geo/addComponent StandardEngHornC       HornC            TargetHall
/LBNF/geo/addComponent StandardHornStriplines HornCStripline   HornC
/LBNF/geo/addComponent DecayPipe              DecayPipe
/LBNF/geo/addComponent AbsorberHall           AbsorberHall
```

One can omit any part or use a different model for a component type if there is alternative LBNFGeoCOMPONENTTYPE. Alternatively if one just wants to remove a component from existing setup it can be disabled. As an example this would disable Target and it wouldn't get built.

```text
/LBNF/parameters/setBool Target Enabled false
```

>[!NOTE]
> HornA is a special case where disabling it would still create HornA mother volume so Target can still be placed in it. The horn itself will not be constructed.

Currently available components are listed below.

### World volume

Always built. By default it is $60\times60\times600m^{3}$ box made out of rock material. Should be big enough to contain all other beamline components.

### TargetHall

Air filled box that can contain baffle, target, horns. By default it is 22.2m long (actually 44.4m with center at origin, so 22.m is to the end of the box). The following parameters determine the transverse dimensions:

```text
/LBNF/parameters/setDouble TargetHall Width 18.48 m
/LBNF/parameters/setDouble TargetHall Height 49.98 m
```

### Baffle

Constructs simple 2.5m long baffle with inner bore radius of 13.5mm. It has outer cooling fins and upstream and downstream cross hairs on the bottom side.
The baffle dimensions can be changed with the following parameters:

```text
/LBNF/parameters/setDouble Baffle Length 2.5 m
/LBNF/parameters/setDouble Baffle InnerR 13.5 mm
/LBNF/parameters/setDouble Baffle OuterR 76 mm
/LBNF/parameters/setDouble Baffle DuctR 225 mm
/LBNF/parameters/setDouble Baffle DuctThickness 2 mm
```

![Baffle](../images/geometry/Baffle.png)

### CantileverTarget

Detailed description of a 1.5m long cantilevered target with an 8mm radius.
The target length and radius can be changed with the following parameters:

```text
/LBNF/parameters/setDouble Target Length 1500 mm
/LBNF/parameters/setDouble Target Radius 8 mm
```

These parameters control the dimensions of the graphite part of the target.

![Target](../images/geometry/Target.png)

### StandardEngHornA


![HornA](../images/geometry/HornA.png)

### StandardEngHornB

![HornB](../images/geometry/HornB.png)

### StandardEngHornC

![HornC](../images/geometry/HornC.png)

The thickness of the water layer in each standardized horn can be changed independently with the `WaterLayer` parameter. The default thickness is 1mm.

```text
/LBNF/parameters/setDouble HornA WaterLayer 1 mm
/LBNF/parameters/setDouble HornB WaterLayer 1 mm
/LBNF/parameters/setDouble HornC WaterLayer 1 mm
```

The pictures above show each component on its own, with a quarter cut away and without the gas volumes (air, helium). The target is built inside of Horn A, but the two are drawn separately. Horn B and Horn C are drawn with their striplines. On the web pages the pictures can be turned into 3D models that can be rotated. See [Visualization](../utils/visualization.md#3d-models-of-components) for how they are made.

### StandardHornStriplines

Striplines can be included with Horn B and Horn C. StandardEngHornB and StandardEngHornC define in their construction boolean parameter IsDownstream (in InstanceNameStripline folder) that is used in construction to determine the orientation of the built stripline.

### DecayPipeSimple

The simple description of the decay pipe as a tube of given length and radius. It assumes the pipe is made of steel with an air gap between the two steel walls and outer concrete shielding. The parameters are given with

```text
/LBNF/parameters/setDouble DecayPipe Length 201.744 m
/LBNF/parameters/setDouble DecayPipe Radius 2 m
/LBNF/parameters/setDouble DecayPipe SteelWallThick 12.5 mm
/LBNF/parameters/setDouble DecayPipe AirGap 20 cm
/LBNF/parameters/setDouble DecayPipe ConcreteShieldThick 5.575 m
```

### DecayPipe

This is a more detailed description of the decay region. Same base parameters as for DecayPipeSimple are used, including the default length and radius:

```text
/LBNF/parameters/setDouble DecayPipe Length 201.744 m
/LBNF/parameters/setDouble DecayPipe Radius 2 m
```

The more detailed geometry includes the upstream decay pipe window and the decay pipe snout. Elliptical profile of the tube can defined by specifying independently X and Y semi-axis:

```text
/LBNF/parameters/setDouble DecayPipe SemiAxisX 2 m
/LBNF/parameters/setDouble DecayPipe SemiAxisY 2 m
```

The decay pipe can also be broken in multiple segments:

```text
/LBNF/parameters/setInt DecayPipe NSegments 3
```

The individual segments can be bowed in either X or Y direction for systematic studies:

```text
/LBNF/parameters/setDouble DecayPipe BowX 10 cm
/LBNF/parameters/setDouble DecayPipe BowY 5 cm
```

this will shift segments such that the end segments and the middle segments are separated by the given Bow parameter along the given axis.

### AbsorberHall

Imports MARS gdml file with the description of the absorber and the muon alcoves. By default the muon shielding is rebuilt to reflect recent changes. The default setup now has 4 layers of blue blocks in front of 2nd muon monitor and 6 layers in front of 3rd monitor. This can be modified with following commands:

```text
/LBNF/parameters/setInt Absorber Alc1ShieldingLayers 4
/LBNF/parameters/setInt Absorber Alc2ShieldingLayers 6
```

Rebuilding of the muon shielding can be disabled with:

```text
/LBNF/parameters/setBool Absorber RebuildMuMSShielding false
```

The original shielding within the gdml file corresponds to approximately 6 layers in alcove 1 followed by 4 layers in alcove 2.

>[!NOTE]
> Muon monitors positions are adjusted when shielding is rebuilt.

### Tracking planes

A tracking plane can be added anywhere in the target hall similar to the other components. Once added an ntuple will be automatically created and data stored for that plane. The global coordinate should be given when adding the plane and attention should be paid to not overlap with any existing volumes, and that they are fully inside the mother volume.
Few examples:

```text
/LBNF/geo/addComponent TrackingVolume HornATrackingPlane TargetHall
/LBNF/parameters/setDouble HornATrackingPlane GlobalZ 2.65 m

/LBNF/geo/addComponent TrackingVolume HornBTrackingPlane TargetHall
/LBNF/parameters/setDouble HornBTrackingPlane GlobalZ 8.5 m

/LBNF/geo/addComponent TrackingVolume HornCTrackingPlane TargetHall
/LBNF/parameters/setDouble HornCTrackingPlane GlobalZ 20.6 m

/LBNF/geo/addComponent TrackingVolume DPEndTrackingPlane AbsorberHall
/LBNF/parameters/setDouble DPEndTrackingPlane RotX -101 mrad
/LBNF/parameters/setDouble DPEndTrackingPlane GlobalZ 224.5 m
```

Once these are add HornATrackingPlane, HornBTrackingPlane, HornCTrackingPlane, DPEndTrackingPlane trees will be produced and saved within output root file.

## Changing geometry parameters

Some of the available parameters are listed above with description of each geometry component. In principle any of the parameters in the parameter registry can be altered. One can see all the parameter by printing all the configuration parameters from the macro (see [configuration](configuration.md) section).

>[!WARNING]
> There are no checks on the parameters. The geometry will be built with whatever parameters are provided. Check the log files and use visualization tools to make sure there are no overlaps.

## Misalignments

Each component can be offset or rotated when simulating misalignments. Couple examples to misalign HornA and HornB (the name needs to be the same as instance name when adding component):

```text
/LBNF/parameters/setDouble HornA OffsetX 0.5 mm # or OffsetY, OffsetZ
/LBNF/parameters/setDouble HornB RotX 1 mrad    # or RotY or even RotZ
```

Rotations are applied around a pivot point defined by each component. For horns the pivot is on the horn axis, midway between two reference volumes, so a tilt moves them by the same amount in opposite directions. The reference volumes are the upstream flange and the downstream outer conductor flange for HornA, and the upstream and downstream cross hairs for HornB and HornC.

HornA and Target are misaligned independently, even though the target is placed in the HornA volume. Changing `HornA` parameters moves only the horn, and changing `Target` parameters moves only the target.
