#include "LBNFGeoTrackingVolume.hh"
#include "LBNFGeoComponentFactory.hh"
#include "LBNFLogger.hh"
#include "G4Material.hh"
#include "G4Box.hh"
#include "G4Tubs.hh"
#include "G4LogicalVolume.hh"
#include "G4PVPlacement.hh"

LBNFGeoTrackingVolume::LBNFGeoTrackingVolume(const G4String& instanceName)
    : LBNFGeoComponent(instanceName) {
  auto& PR = LBNFParameterRegistry::Instance();
  fEnabled  = PR.Register<G4bool>(fInstanceName, "Enabled", "", true);
  fType     = PR.Register<G4String>(fInstanceName, "Type", "", "Box");
  fMaterial = PR.Register<G4String>(fInstanceName, "Material", "", "Air");
}

void LBNFGeoTrackingVolume::Construct(G4LogicalVolume* motherLV) {
  if (!fEnabled)
    return;
  
  auto& PR = LBNFParameterRegistry::Instance();
  G4VSolid* solid = nullptr;
  fGlobalX = PR.Register<G4double>(fInstanceName,"GlobalX","m",0);
  fGlobalY = PR.Register<G4double>(fInstanceName,"GlobalY","m",0);
  fGlobalZ = PR.GetValue<G4double>(fInstanceName,"GlobalZ");// x, y can be skipped, but z needs to be defined in macro
  fRotX = PR.Register<G4double>(fInstanceName,"RotX","mrad",0);
  fRotY = PR.Register<G4double>(fInstanceName,"RotY","mrad",0);
  fRotZ = PR.Register<G4double>(fInstanceName,"RotZ","mrad",0);
  if (fType == "Box") {
    fLength = PR.Register<G4double>(fInstanceName,"Length","mm",1*CLHEP::mm);
    fWidth  = PR.Register<G4double>(fInstanceName,"Width","m",1.8*CLHEP::m);
    fHeight = PR.Register<G4double>(fInstanceName,"Height","m",1.8*CLHEP::m);
    solid = new G4Box(fInstanceName+"S", fWidth/2., fHeight/2., fLength/2.);
  } else if (fType == "Tubs") {
    fRadius = PR.Register<G4double>(fInstanceName,"Radius","cm",5*CLHEP::cm);
    fLength = PR.Register<G4double>(fInstanceName,"Length","m",0.2*CLHEP::m);
    solid = new G4Tubs(fInstanceName+"S", 0, fRadius, fLength/2., 0, 360*CLHEP::deg);
  } else {
    G4Exception("LBNFGeoTrackingVolume::Construct", "Geom001", FatalException,
		("Unknown solid type " + fType + ". Available types are Box and Tubs.").c_str());
  }

  G4Transform3D g2l=PR.GetValue<G4Transform3D>(motherLV->GetName(),"Global2Local");
  
  G4RotationMatrix* rot=new G4RotationMatrix();
  rot->rotateX(fRotX);
  rot->rotateY(fRotY);
  rot->rotateZ(fRotZ);
  G4ThreeVector pos(fGlobalX,fGlobalY,fGlobalZ);
  G4Transform3D finalTransf=g2l.inverse()*G4Transform3D(*rot,pos);

  G4LogicalVolume* lv = new G4LogicalVolume(solid, G4Material::GetMaterial(fMaterial), fInstanceName);
  new G4PVPlacement(finalTransf, lv,
		    fInstanceName, motherLV, false, 0, true);
}

// Makes this builder selectable from a macro as /LBNF/geo/addComponent TrackingVolume TrackingVolume
REGISTER_GEOMETRY_COMPONENT(LBNFGeoTrackingVolume, "TrackingVolume")
