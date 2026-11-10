#ifndef LBNFGEOBAFFLE_HH
#define LBNFGEOBAFFLE_HH

#include "LBNFGeoComponent.hh"

class LBNFGeoBaffle : public LBNFGeoComponent {
public:
  explicit LBNFGeoBaffle(const G4String& instanceName);

  void Construct(G4LogicalVolume* motherLV) override;


private:
  G4double fLength;
  G4double fInnerR;
  G4double fOuterR;
  G4double fDuctR;
  G4double fDuctThick;
};

#endif
