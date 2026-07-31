#include "LBNFGeoBaffle.hh"
#include "LBNFGeoComponentFactory.hh"
#include "G4Material.hh"
#include "G4Tubs.hh"
#include "G4Box.hh"
#include "G4LogicalVolume.hh"
#include "G4PVPlacement.hh"

LBNFGeoBaffle::LBNFGeoBaffle(const G4String& instanceName)
    : LBNFGeoComponent(instanceName) {
    auto& PR = LBNFParameterRegistry::Instance();
    //fHalfLength = PR.Register<G4double>(instanceName, "halfLength", "cm", 30.0 * cm);
    //fMaterialName = params.Register<G4String>(instanceName, "material", "", G4String("G4_AIR"));
    fLength    = PR.Register<G4double>(fInstanceName, "Length",         "m", 2.5*CLHEP::m);
    fInnerR    = PR.Register<G4double>(fInstanceName, "InnerR",         "mm", 5*2.7*CLHEP::mm);
    fOuterR    = PR.Register<G4double>(fInstanceName, "OuterR",         "mm", 76*CLHEP::mm);
    fDuctR     = PR.Register<G4double>(fInstanceName, "DuctR",          "mm", 225*CLHEP::mm);
    fDuctThick = PR.Register<G4double>(fInstanceName, "DuctThickness",  "mm", 2*CLHEP::mm);
}

void LBNFGeoBaffle::Construct(G4LogicalVolume* motherLV) {  
  G4ThreeVector pos(0,0,-4.5*CLHEP::m+fLength/2.);
  G4RotationMatrix* rot=nullptr;
  SetupMisalignmentTransform(G4ThreeVector(0,0,0));

  G4double finH=72*CLHEP::mm;
  G4double finW=12*CLHEP::mm;
  
  auto solid = new G4Tubs(fInstanceName+"Duct", 0, fDuctR, fLength/2.+0.1*CLHEP::mm, 0., 360.*CLHEP::degree);
  fTopLV = new G4LogicalVolume(solid, G4Material::GetMaterial("Aluminum"), fInstanceName);
  new G4PVPlacement(ApplyMisalignment(rot, pos), fTopLV,
		    fInstanceName, motherLV, false, 0, true);

  G4Tubs* ductAir = new G4Tubs(fInstanceName+"DuctAir", 0, fDuctR-fDuctThick, fLength/2.+0.1*CLHEP::mm, 0., 360.*CLHEP::degree);
  G4LogicalVolume* ductAirLV=new G4LogicalVolume(ductAir, G4Material::GetMaterial("Air"), fInstanceName+"DuctAirLV");
  new G4PVPlacement((G4RotationMatrix *) 0, G4ThreeVector(0,0,0), ductAirLV, fInstanceName+"DuctAir_P",fTopLV, false, 0, true);

  G4Tubs* baffleTube = new G4Tubs(fInstanceName+"Core", fInnerR, fOuterR, fLength/2., 0., 360.*CLHEP::degree);
  G4LogicalVolume* baffleLV=new G4LogicalVolume(baffleTube, G4Material::GetMaterial("GraphiteBaffle"), fInstanceName+"Core"); 
  new G4PVPlacement((G4RotationMatrix *) 0, G4ThreeVector(0,0,0), baffleLV, fInstanceName+"Core_P", ductAirLV, false, 0, true);

  G4Box* baffleFin= new G4Box(fInstanceName+"Fin",finH/2.,finW/2.,fLength/2.);
  G4double finAngle=360.*CLHEP::degree/12;
  for (int ifin=0;ifin<12;ifin++) {
    G4LogicalVolume* finLV=new G4LogicalVolume(baffleFin, G4Material::GetMaterial("GraphiteBaffle"), fInstanceName+"Fin_"+std::to_string(ifin));
    G4RotationMatrix* finRM=new G4RotationMatrix();
    finRM->rotateZ(finAngle*ifin+finAngle/2.);
    G4ThreeVector finPos=G4ThreeVector(-(fOuterR+finH/2.)*cos(finAngle*ifin+finAngle/2.),
                                       (fOuterR+finH/2.)*sin(finAngle*ifin+finAngle/2.),
                                       0.);
    new G4PVPlacement(finRM, finPos, finLV, fInstanceName+"Fin_"+std::to_string(ifin)+"_P",ductAirLV, false, 0, true);
  }
  
  G4double xhairL=141*CLHEP::mm; //length of the feature
  G4double xhairW=6*CLHEP::mm; //width of the feature
  G4double xhairHorW=8*CLHEP::mm; //how much horizontal nub extends
  G4double xhairH=120*CLHEP::mm-fOuterR+xhairW+xhairHorW/2.; //feature centered when baffle lifted 120mm 

  G4Box* vertX=new G4Box(fInstanceName+"XHairVS",xhairW/2.,xhairH/2,xhairL/2.);
  G4Box* horX=new G4Box(fInstanceName+"XHairHS",xhairHorW/2.,xhairW/2,xhairL/2.);
  G4LogicalVolume* vertXLV=new G4LogicalVolume(vertX,G4Material::GetMaterial("GraphiteBaffle"),fInstanceName+"XHairV");
  G4LogicalVolume* horXLV=new G4LogicalVolume(horX,G4Material::GetMaterial("GraphiteBaffle"),fInstanceName+"XHairH");

  new G4PVPlacement((G4RotationMatrix*) 0, 
                    G4ThreeVector(xhairHorW/2.+xhairW/2.,-fOuterR-xhairH/2.,-fLength/2.+xhairL/2.), 
                    vertXLV, fInstanceName+"UpstreamXHairV",ductAirLV, false, 0, true);
  new G4PVPlacement((G4RotationMatrix*) 0, 
                    G4ThreeVector( 0,-fOuterR-xhairH+xhairW/2.,-fLength/2.+xhairL/2.), 
                    horXLV, fInstanceName+"UpstreamXHairH",ductAirLV, false, 0, true);
  new G4PVPlacement((G4RotationMatrix*) 0, 
                    G4ThreeVector(-xhairHorW/2.-xhairW/2.,-fOuterR-xhairH/2.,fLength/2.-xhairL/2.), 
                    vertXLV, fInstanceName+"DownstreamXHairV",ductAirLV, false, 0, true);
  new G4PVPlacement((G4RotationMatrix*) 0, 
                    G4ThreeVector( 0,-fOuterR-xhairH+xhairW/2.+xhairHorW+xhairW,fLength/2.-xhairL/2.), 
                    horXLV, fInstanceName+"DownstreamXHairH",ductAirLV, false, 0, true);

}
 
// Makes this builder selectable from a macro as /LBNF/geo/addComponent Target
REGISTER_GEOMETRY_COMPONENT(LBNFGeoBaffle, "Baffle")
