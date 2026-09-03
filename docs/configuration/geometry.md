# Geometry

## Building geometry
The full geometry is built by default. No special command is neccessary. However it is possible to individyally select all components. Adding these commands to the macro rebuilds the default setup. First clear what was constructed by default:
```
/LBNF/geo/clearComponents
```
Then add back all of the components:
```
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
```
/LBNF/parameters/setBool Target Enabled false
```
Note that HornA is a special case where disabling it would still create HornA mother volume so Target can still be placed in it. The horn itself will not be constructed.

## Tracking planes
A tracking plane can be added anywhere in the target hall similar to the other components. Once added an ntuple will be automatically created and data stored for that plane. The global coordinate should be given when adding the plane and attention should be paid to not overlap with any existing volumes, and that they are fully inside the mother volume. 
Few examples:
```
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

In principle any of the parameters in the parameter registry can be altered. As an example this would change the dimensions of the target hall:
```
/LBNF/parameters/setDouble TargetHall Width 18.48 m
/LBNF/parameters/setDouble TargetHall Height 49.98 m
```

## Misalignments

Each component can be offset or rotated when simulating misalignments. Couple examples to misalign HornA and HornB (the name needs to be the same as instance name when adding component):
```
/LBNF/parameters/setDouble HornA OffsetX 0.5 mm # or OffsetY, OffsetZ
/LBNF/parameters/setDouble HornB RotX 1 mrad    # or RotY or even RotZ
```

## Muon shielding

Component AbsorberHall which loads geometry from MARS gdml file by default rebuilds muon shielding to reflect recent changes. The default setup now has 4 layers of blue blocks in front of 2nd muon monitor and 6 layers in front of 3rd monitor. This can be modified with following commands:  
```
/LBNF/parameters/setInt Absorber Alc1ShieldingLayers 4
/LBNF/parameters/setInt Absorber Alc2ShieldingLayers 6
```
This can be disabled with:
```
/LBNF/parameters/setBool Absorber RebuildMuMSShielding false
```
The original shielding within the gdml file corresponds to approximately 6 layers in alcove 1 followed by 4 layers in alcove 2.
Note that muon monitor positions are adjusted when shielding is rebuilt.

