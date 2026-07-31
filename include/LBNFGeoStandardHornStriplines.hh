#ifndef LBNFGEOSTANDARDHORNSTRIPLINES_HH
#define LBNFGEOSTANDARDHORNSTRIPLINES_HH 1

#include "LBNFGeoComponent.hh"

class G4MagneticField;
class G4FieldManager;

class LBNFGeoStandardHornStriplines : public LBNFGeoComponent {
public:
  explicit LBNFGeoStandardHornStriplines(const G4String& instanceName);

  void Construct(G4LogicalVolume* motherLV) override;
  void ConstructSDandField() override;

private:
  G4bool fIsDownstream;
  G4String fHornName;
  G4double fLength;
  std::vector<G4ThreeVector> fCorners;

  std::unique_ptr<G4MagneticField> fField;
  std::unique_ptr<G4FieldManager> fFieldManager;
};

#endif
