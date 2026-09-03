#ifndef LBNFGEODECAYPIPE_HH
#define LBNFGEODECAYPIPE_HH 1

#include "LBNFGeoComponent.hh"

class G4FieldManager;

class LBNFGeoDecayPipe : public LBNFGeoComponent {
public:
  explicit LBNFGeoDecayPipe(const G4String& instanceName);
  void Construct(G4LogicalVolume* motherLV) override;
  void ConstructSDandField() override;
    
private:
  G4double fRadius;
  G4double fSemiAxisX;
  G4double fSemiAxisY;
  G4double fLength;
  G4int    fNSegments;
  G4double fStaggerX;
  G4double fStaggerY;
  
  G4double fSteelWallThick;
  G4double fAirGap;
  G4double fConcreteShieldThick;

  std::unique_ptr<G4FieldManager> fFieldManager;
  G4bool fMagneticFieldEnabled;
  G4double fMagneticFieldScaleFactor;
  
};

#endif
