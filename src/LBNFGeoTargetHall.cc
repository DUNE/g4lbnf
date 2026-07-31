#include "LBNFGeoTargetHall.hh"
#include "LBNFGeoComponentFactory.hh"
#include "G4Material.hh"
#include "G4Box.hh"
#include "G4LogicalVolume.hh"
#include "G4PVPlacement.hh"

LBNFGeoTargetHall::LBNFGeoTargetHall(const G4String& instanceName)
    : LBNFGeoComponent(instanceName) {
  auto& PR = LBNFParameterRegistry::Instance();
  fEnabled=PR.Register<G4bool>(fInstanceName, "Enabled", "", true);
  fWidth  = PR.Register<G4double>(instanceName, "Width",  "m",   5.0 * CLHEP::m);
  fHeight = PR.Register<G4double>(instanceName, "Height", "m",   5.0 * CLHEP::m);
  fLength = PR.Register<G4double>(instanceName, "Length", "m", 22.22 * CLHEP::m); // actual box is twice as long, this should be distance to beginning of decay pipe volume
}

void LBNFGeoTargetHall::Construct(G4LogicalVolume* motherLV) {
  auto& PR = LBNFParameterRegistry::Instance();

  auto solid = new G4Box(fInstanceName+"Solid", fWidth/2., fHeight/2., fLength); // box twice as long so it is centered at z=0
  fTopLV = new G4LogicalVolume(solid, G4Material::GetMaterial("Air"), fInstanceName);
  G4ThreeVector topPos(0, 0, 0); 
  G4RotationMatrix* topRot=new G4RotationMatrix();
  G4Transform3D nominalPos(*topRot, topPos);
  new G4PVPlacement(nominalPos, fTopLV,
		    fInstanceName, motherLV, false, 0, true);

  // Target hall placed in world volume which is aligned, so no need to look up its alignment 
  PR.Register<G4Transform3D>(fInstanceName,"Global2Local","",nominalPos);
  // target hall set such that origin matches global origin
  //PR.Register<G4double>(fInstanceName, "OriginX", "m", 0);
  //PR.Register<G4double>(fInstanceName, "OriginY", "m", 0);
  //PR.Register<G4double>(fInstanceName, "OriginZ", "m", 0);
}
 
// Makes this builder selectable from a macro as /LBNF/geo/addComponent TargetHall TargetHall
REGISTER_GEOMETRY_COMPONENT(LBNFGeoTargetHall, "TargetHall")
