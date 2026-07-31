#ifndef LBNFGEOTARGETHALL_HH
#define LBNFGEOTARGETHALL_HH 1

#include "LBNFGeoComponent.hh"

class LBNFGeoTargetHall : public LBNFGeoComponent {
public:
  explicit LBNFGeoTargetHall(const G4String& instanceName);
  void Construct(G4LogicalVolume* motherLV) override;

private:
  G4double fWidth; 
  G4double fHeight; 
  G4double fLength;
};

#endif
