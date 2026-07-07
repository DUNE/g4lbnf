# Geometry

## Removing subvolumes of particular volume
Command can be added multiple times for removing multiple volumes
Example:
```
/LBNE/det/removeVolume TargetHallAndHorn1
/LBNE/det/removeVolume LBNFSimpleHorn2Container
```

## Muon shielding

When useParameterizedMuonShielding is set to true alc1ShieldingLayers and alc2ShieldingLayers are used to generate given number of layers of vertically stacked blue blocks in front of corresponding muon monitor. If it is set to false, the shielding layers commands are ignored and default shielding given in TOP.gdml is used.
Default shielding roughly corresponds to alc1ShieldingLayers=6 and alc2ShieldingLayers=4.
Example:
```
/LBNE/det/useParameterizedMuonShielding true
/LBNE/det/alc1ShieldingLayers 4
/LBNE/det/alc2ShieldingLayers 6
```
