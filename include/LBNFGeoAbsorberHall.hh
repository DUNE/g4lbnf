#ifndef LBNFGEOABSORBERHALL_HH
#define LBNFGEOABSORBERHALL_HH 1

#include "LBNFGeoComponent.hh"

class LBNFGeoAbsorberHall : public LBNFGeoComponent {
public:
  explicit LBNFGeoAbsorberHall(const G4String& instanceName);
  void Construct(G4LogicalVolume* motherLV) override;

private:
  G4double fWidth; 
  G4double fHeight; 
  G4double fLength;
  G4String fGDMLFile;

  G4bool fRebuildMuMSShielding;
  G4int fAlc1ShieldingLayers;
  G4int fAlc2ShieldingLayers;
  
  G4LogicalVolume* fLogicalVolume = nullptr;
};

#endif
