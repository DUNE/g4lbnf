#ifndef LBNFGEOTRACKINGVOLUME_HH
#define LBNFGEOTRACKINGVOLUME_HH 1

#include "LBNFGeoComponent.hh"

class LBNFGeoTrackingVolume : public LBNFGeoComponent {
public:
  explicit LBNFGeoTrackingVolume(const G4String& instanceName);
  void Construct(G4LogicalVolume* motherLV) override;
    
private:
  G4double fGlobalX;
  G4double fGlobalY;
  G4double fGlobalZ;
  G4double fRadius;
  G4double fLength;
  G4double fWidth;
  G4double fHeight;
  G4String fType;
  G4String fMaterial;
};

#endif
