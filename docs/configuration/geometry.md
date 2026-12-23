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

Air filled box that contains the baffle, target, horns and the target shield pile. By default it is 22.2m long (actually 44.4m with center at origin, so 22.2m is to the end of the box, where the decay pipe volume begins). The box is centered on the beam axis and its default transverse dimensions are chosen to just fit the shield pile:

```text
/LBNF/parameters/setDouble TargetHall Width 12.2 m
/LBNF/parameters/setDouble TargetHall Height 17.2 m
```

#### Target shield pile

A simplified model of the target shield pile is built inside the target hall, from the upstream end of the chase to the downstream end of the hall. The shielding around the decay pipe snout falls under Decay Pipe volume. The dimensions follow the LBNF Beamline TDR (Table 3.15, Figs. 3.109 and 3.110) to within a couple of centimeters. It consists of:

- steel around the chase (ShieldingSteel, iron with 7.85 g/cm3): the floor, the side walls and the T-blocks that close the chase from the top,
- the steel plate and the 12in steel slab at the upstream end of the chase, with an opening for the primary beam pipe,
- the concrete bunker around the steel (floor, side walls and the 120in thick upstream wall), separated from the steel by the nitrogen gap (modelled as air),
- the hatch covers, 18in of steel under 6in of borated polyethylene (BoratedPoly), and the steel battlement wall they rest on.

The pile is made out of boxes only. Blocks separated by gaps of about a cm or less are merged, cooling panels are counted as steel, and the support structures and the penetrations for the modules and the horn supports are left out. The hall follows the beam that is pitched down by 101 mrad, while the pile is level, so most of the blocks are rotated about the x axis and they end in steps at the downstream end of the hall. The T-blocks are the exception: these are aligned with the beam, so their faces towards the chase are within about 2cm of the design, but the steps on their top side are skewed by up to 27cm.

The volumes are named TargetHallShield*GROUP*_*N* (e.g. TargetHallShieldTBlock_3, TargetHallShieldSteelWall_12). The shielding can be removed with:

```text
/LBNF/parameters/setBool TargetHall ShieldingEnabled false
```

![TargetHall](../images/geometry/TargetHall.png)

>[!NOTE]
> The shielding has to fit inside the target hall. If Width, Height or Length are too small the program stops and prints the required size. The chase is 2.2m wide (2.0m between the cooling panels) and the T-blocks come down to about 0.94m above the beam axis, so anything added to the target hall has to fit in that space. The mother volumes of HornB and HornC are boxes with a 1.8m x 1.8m cross section for the same reason.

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
/LBNF/parameters/setDouble HornATrackingPlane Width 1.8 m
/LBNF/parameters/setDouble HornATrackingPlane Height 1.8 m

/LBNF/geo/addComponent TrackingVolume HornBTrackingPlane TargetHall
/LBNF/parameters/setDouble HornBTrackingPlane GlobalZ 8.5 m
/LBNF/parameters/setDouble HornBTrackingPlane Width 1.8 m
/LBNF/parameters/setDouble HornBTrackingPlane Height 1.8 m

/LBNF/geo/addComponent TrackingVolume HornCTrackingPlane TargetHall
/LBNF/parameters/setDouble HornCTrackingPlane GlobalZ 20.6 m
/LBNF/parameters/setDouble HornCTrackingPlane Width 1.8 m
/LBNF/parameters/setDouble HornCTrackingPlane Height 1.8 m

/LBNF/geo/addComponent TrackingVolume DPEndTrackingPlane AbsorberHall
/LBNF/parameters/setDouble DPEndTrackingPlane RotX -101 mrad
/LBNF/parameters/setDouble DPEndTrackingPlane GlobalZ 224.5 m
```

The planes are 1.8m x 1.8m by default, matching the chase of the target shield pile.

Once these are added, HornATrackingPlane, HornBTrackingPlane, HornCTrackingPlane, DPEndTrackingPlane trees will be produced and saved within output root file.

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
