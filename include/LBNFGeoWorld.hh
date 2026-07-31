#ifndef LBNFGEOWORLD_HH
#define LBNFGEOWORLD_HH 1

#include "G4VPhysicalVolume.hh"
#include "G4LogicalVolume.hh"

class LBNFGeoWorld {
public:
    G4VPhysicalVolume* ConstructWorld();
    G4LogicalVolume*   GetWorldLogical()  const { return fWorldLV; }
    G4VPhysicalVolume* GetWorldPhysical() const { return fWorldPV; }

private:
    G4LogicalVolume*   fWorldLV = nullptr;
    G4VPhysicalVolume* fWorldPV = nullptr;
};

#endif
