#ifndef LBNFGEOSTANDARDENGHORNA_HH
#define LBNFGEOSTANDARDENGHORNA_HH 1

#include "LBNFGeoComponent.hh"

class G4MagneticField;
class G4FieldManager;

class LBNFGeoStandardEngHornA : public LBNFGeoComponent {
public:
  explicit LBNFGeoStandardEngHornA(const G4String& instanceName);

  void Construct(G4LogicalVolume* motherLV) override;
  void ConstructSDandField() override;

private:
  G4double fRadius;
  G4double fLength;

  std::unique_ptr<G4MagneticField> fField;
  std::unique_ptr<G4FieldManager> fFieldManager;
};

#endif
