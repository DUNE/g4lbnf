#ifndef LBNFGEOCANTILEVERTARGET_HH
#define LBNFGEOCANTILEVERTARGET_HH

#include "LBNFGeoComponent.hh"

class LBNFGeoCantileverTarget : public LBNFGeoComponent {
public:
  explicit LBNFGeoCantileverTarget(const G4String& instanceName);

  void Construct(G4LogicalVolume* motherLV) override;

private:
  G4double fRadius;
  G4double fLength;
  G4double fTargetContainerUSThick;
  G4double fTargetContainerMidThick;
  G4double fTargetContainerDSThick;
  G4double fTargetLengthGap;
  G4double fCantileverFinHoleFrac;
  G4bool fUseCantileverFins;
  G4int fNumCantileverFins;
};

#endif
