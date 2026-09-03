#ifndef LBNFGEODECAYPIPESIMPLE_HH
#define LBNFGEODECAYPIPESIMPLE_HH 1

#include "LBNFGeoComponent.hh"

class G4FieldManager;

class LBNFGeoDecayPipeSimple : public LBNFGeoComponent {
public:
  explicit LBNFGeoDecayPipeSimple(const G4String& instanceName);
  void Construct(G4LogicalVolume* motherLV) override;
  void ConstructSDandField() override;
    
private:
  G4double fRadius;
  G4double fLength;
  G4double fSteelWallThick;
  G4double fAirGap;
  G4double fConcreteShieldThick;

  std::unique_ptr<G4FieldManager> fFieldManager;
  G4bool fMagneticFieldEnabled;
  G4double fMagneticFieldScaleFactor;
  
};

#endif
