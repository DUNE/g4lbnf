#include "LBNFGeoDecayPipe.hh"
#include "LBNFGeoComponentFactory.hh"
#include "LBNFLogger.hh"
#include "G4UniformMagField.hh"
#include "G4FieldManager.hh"
#include "G4Material.hh"
#include "G4Tubs.hh"
#include "G4Sphere.hh"
#include "G4Polycone.hh"
#include "G4CutTubs.hh"
#include "G4EllipticalTube.hh"
#include "G4LogicalVolume.hh"
#include "G4PVPlacement.hh"
#include "G4Vector3D.hh"

LBNFGeoDecayPipe::LBNFGeoDecayPipe(const G4String& instanceName)
  : LBNFGeoComponent(instanceName) {
  auto& PR = LBNFParameterRegistry::Instance();
  fEnabled = PR.Register<G4bool>(fInstanceName, "Enabled", "", true);
  fRadius  = PR.Register<G4double>(instanceName, "Radius", "m",  2.0 * CLHEP::m);
  fSteelWallThick = PR.Register<G4double>(instanceName, "SteelWallThick", "mm",  12.5 * CLHEP::mm);
  //old simulation had concrete shield with rin=2.245m and rout=8m
  fConcreteShieldThick = PR.Register<G4double>(instanceName, "ConcreteShieldThick", "m",  5.575 * CLHEP::m);
  fAirGap  = PR.Register<G4double>(instanceName, "AirGap",  "cm",  20. * CLHEP::cm);
  fLength  = PR.Register<G4double>(instanceName, "Length", "m", 201.744* CLHEP::m);
  fNSegments = PR.Register<G4int>(instanceName, "NSegments","", 1);
  fBowX = PR.Register<G4double>(instanceName, "BowX", "cm", 0*CLHEP::cm);
  fBowY = PR.Register<G4double>(instanceName, "BowY", "cm", 0*CLHEP::cm);
  
  fMagneticFieldEnabled = PR.Register<G4bool>(instanceName, "MagneticFieldEnabled", "", false);
  fMagneticFieldScaleFactor = PR.Register<G4double>(instanceName, "MagneticFieldScaleFactor", "", 1.0);
}

void LBNFGeoDecayPipe::Construct(G4LogicalVolume* motherLV) {
  if (!fEnabled)
    return;
  
  auto& PR = LBNFParameterRegistry::Instance();
  //Assuming Decay Pipe is going to world, so not looking up world volume transformation
  G4double tgtHallLength=PR.GetValue<G4double>("TargetHall","Length");
  G4ThreeVector topVolPos(0, 0, tgtHallLength+fLength/2.); 
  G4RotationMatrix* topVolRot=new G4RotationMatrix();
  PR.Register<G4Transform3D>(fInstanceName,"Global2Local","",G4Transform3D(*topVolRot,topVolPos));
  SetupMisalignmentTransform(G4ThreeVector(0,0,fLength/2.)); //pivot around downstream part

  // Top Volume
  G4double rIn = 0;
  G4double rOut = fRadius + fSteelWallThick + fAirGap + fSteelWallThick + fConcreteShieldThick + 20*CLHEP::cm; //pad by 20cm to accomodate misalignments 
  auto solid = new G4Tubs(fInstanceName+"S", rIn, rOut, fLength/2., 0, 360*CLHEP::deg);
  fTopLV = new G4LogicalVolume(solid, G4Material::GetMaterial("Air"), fInstanceName);
  new G4PVPlacement(topVolRot, topVolPos, fTopLV,
		    fInstanceName, motherLV, false, 0, true);

  G4double subVolLength=fLength - 4*CLHEP::cm; //subvols made shorter by 4cm to allow for misalignments of decay pipe

  // Make decay pipe out of N subVolLength/N segments
  // First segment will contain upstream window and snout. Assuming segments will be longer than 8m so can easily
  // fit snout and window
  fSemiAxisX = PR.HasParameter(fInstanceName, "SemiAxisX") ? PR.GetValue<G4double>(fInstanceName,"SemiAxisX") : fRadius;
  fSemiAxisY = PR.HasParameter(fInstanceName, "SemiAxisY") ? PR.GetValue<G4double>(fInstanceName,"SemiAxisY") : fRadius;
  
  G4double segLength = subVolLength/G4double(fNSegments);
  for (int iseg=0; iseg<fNSegments; iseg++) {  
    // concrete shielding
    G4String volName=fInstanceName+"Concrete"+std::to_string(iseg);
    G4double rX = fSemiAxisX + fSteelWallThick +fAirGap + fSteelWallThick + fConcreteShieldThick;
    G4double rY = fSemiAxisY + fSteelWallThick +fAirGap + fSteelWallThick + fConcreteShieldThick;
    auto concreteS  = new G4EllipticalTube(volName, rX, rY, segLength/2.);
    auto concreteLV = new G4LogicalVolume(concreteS, G4Material::GetMaterial("Concrete"), volName+"LV");
    
    double scale = 0;
    if (fNSegments>1)
      scale = 0.5 - std::abs(2.0 * double(iseg)/double(fNSegments-1) - 1.0);
    G4ThreeVector pos(fBowX*scale,fBowY*scale,-subVolLength/2.+(2*iseg+1)*segLength/2.);
    new G4PVPlacement(ApplyMisalignment(nullptr, pos), concreteLV, volName, fTopLV, false, 0, true);
    
    // steel wall
    volName=fInstanceName+"OuterWall"+std::to_string(iseg);
    rX = fSemiAxisX + fSteelWallThick +fAirGap + fSteelWallThick;
    rY = fSemiAxisY + fSteelWallThick +fAirGap + fSteelWallThick;
    auto outerWallS  = new G4EllipticalTube(volName, rX, rY, segLength/2.);
    auto outerWallLV = new G4LogicalVolume(outerWallS, G4Material::GetMaterial("Steel316"), volName+"LV");
    new G4PVPlacement(nullptr, G4ThreeVector(0,0,0), outerWallLV, volName, concreteLV, false, 0, true);
    
    // airgap
    volName=fInstanceName+"AirGap"+std::to_string(iseg);
    rX = fSemiAxisX + fSteelWallThick +fAirGap;
    rY = fSemiAxisY + fSteelWallThick +fAirGap;
    auto airGapS  = new G4EllipticalTube(volName, rX, rY, segLength/2.);
    auto airGapLV = new G4LogicalVolume(airGapS, G4Material::GetMaterial("Air"), volName+"LV");
    new G4PVPlacement(nullptr, G4ThreeVector(0,0,0), airGapLV, volName, outerWallLV, false, 0, true);
    G4double lSnoutMV=0;
    if (iseg == 0) {
      // Upstream window 
      G4double curveR=2.5*CLHEP::m;
      G4double winR=1.680/2.*CLHEP::m;
      G4double flangeR=1.812/2.*CLHEP::m;
      G4double winThick=3*CLHEP::mm;
      G4double flangeThick=50.8*CLHEP::mm;
      G4double dpFlangeR=2.134/2.*CLHEP::m;
      G4double dpFlangeThick=76*CLHEP::mm;
      G4double tolerance=3.*CLHEP::mm;
      
      // Wedge connecting snout and window
      G4double wedgeR = 88.8*CLHEP::cm;
      G4double wedgeLength = 8*CLHEP::cm;
      G4double wedgeOffset = 37*CLHEP::cm; // offset from begining of decay pipe to leave room for window

      // Snout
      // made out of tube + cone + tube + cone
      G4double lTube1 = 15*CLHEP::cm;
      G4double lCone1 = 92*CLHEP::cm; 
      G4double lTube2 = 378*CLHEP::cm;
      G4double rTube2 = 105*CLHEP::cm;
      G4double lCone2 = 282*CLHEP::cm;
      G4double lSnout = lTube1 + lCone1 + lTube2 + lCone2;

      // first construct mother volume for snout part
      lSnoutMV = wedgeOffset+wedgeLength+lSnout;
      volName = fInstanceName+"SnoutMotherVolume";
      rX = fSemiAxisX + fSteelWallThick + fAirGap;
      rY = fSemiAxisY + fSteelWallThick + fAirGap;
      auto snoutMVS = new G4EllipticalTube(volName+"S", rX, rY, lSnoutMV/2.);
      auto snoutMVLV = new G4LogicalVolume(snoutMVS, G4Material::GetMaterial("DecayPipeGas"), volName+"LV");
      new G4PVPlacement(nullptr, G4ThreeVector(0,0,-segLength/2.+lSnoutMV/2.),snoutMVLV,volName, airGapLV, false, 1, true);
	
      // Upstream window 
      LOG_DEBUG<<"Constructing Upstream Decay Pipe Window "<<winThick/CLHEP::mm<<" mm thick";
      volName=fInstanceName+"USWin";
      G4Tubs* sUSDPWinFlange=new G4Tubs(volName+"InFlangeS",winR,flangeR,flangeThick/2.,0,360*CLHEP::degree);
      G4Sphere* sUSDPInnerWin=new G4Sphere(volName+"S",curveR,curveR+winThick,0,360*CLHEP::degree,M_PI-asin((winR-winThick-5*tolerance)/(curveR+winThick))*CLHEP::rad,M_PI);
      G4Tubs* sUSDPFlange=new G4Tubs(volName+"OutFlangeS",winR,dpFlangeR,dpFlangeThick/2.,0,360*CLHEP::degree);
  
      G4LogicalVolume* lvUSDPWinFlange=new G4LogicalVolume(sUSDPWinFlange,G4Material::GetMaterial("Aluminum"),volName+"InFlangeLV");
      G4LogicalVolume* lvUSDPInnerWin=new G4LogicalVolume(sUSDPInnerWin,G4Material::GetMaterial("Aluminum"),volName+"LV");
      G4LogicalVolume* lvUSDPFlange=new G4LogicalVolume(sUSDPFlange,G4Material::GetMaterial("Aluminum"),volName+"OutFlangeLV");

      auto beamRot = new G4RotationMatrix(0,101*CLHEP::mrad,0);
      G4double zpos=-lSnoutMV/2.+flangeThick/2.+0.5*CLHEP::cm;
      G4ThreeVector inFlangePos(0,0,zpos+curveR-sqrt(curveR*curveR-winR*winR));
      new G4PVPlacement(G4Transform3D(*beamRot, inFlangePos), lvUSDPWinFlange,volName+"InFlange", snoutMVLV, false, 1, true);
      G4ThreeVector winPos(0,0,zpos);
      winPos = winPos + (*beamRot)*G4Vector3D(0,0,curveR);
      new G4PVPlacement(G4Transform3D(*beamRot, winPos), lvUSDPInnerWin,volName, snoutMVLV, false, 1, true);
      G4ThreeVector outFlangePos(0,0,zpos+flangeThick/2.+dpFlangeThick/2.+curveR-sqrt(curveR*curveR-winR*winR)+tolerance);
      new G4PVPlacement(G4Transform3D(*beamRot, outFlangePos), lvUSDPFlange,volName+"Flange", snoutMVLV, false, 1, true);
      LOG_DEBUG<<"rotated window "<<(*beamRot)*G4Vector3D(0,0,curveR);
      
      // Wedge connecting snout and window
      volName=fInstanceName+"Wedge";
      auto wedgeS=new G4CutTubs(volName+"S",wedgeR,wedgeR+fSteelWallThick,wedgeLength,0,360*CLHEP::deg,
				(*beamRot)*G4Vector3D(0,0,-1),G4ThreeVector(0,0,1));
      auto wedgeLV=new G4LogicalVolume(wedgeS, G4Material::GetMaterial("Steel316"),volName+"LV");
      G4ThreeVector wedgePos=G4ThreeVector(0,0,-lSnoutMV/2.+wedgeOffset);
      new G4PVPlacement(nullptr, wedgePos, wedgeLV, volName, snoutMVLV, false, 1, true);			    

      // Snout
      G4double zSnout[]   = {0     , lTube1, lTube1+lCone1, lTube1+lCone1+lTube2, lSnout};
      G4double rInSnout[] = {wedgeR, wedgeR, rTube2       , rTube2              , std::min(fSemiAxisX, fSemiAxisY)};
      G4double rOutSnout[5];
      for (int i=0;i<5;i++) rOutSnout[i]=rInSnout[i]+fSteelWallThick;

      volName=fInstanceName+"Snout";
      auto snoutS = new G4Polycone(volName+"S",0, 360*CLHEP::deg, 5, zSnout, rInSnout, rOutSnout);
      auto snoutLV = new G4LogicalVolume(snoutS, G4Material::GetMaterial("Steel316"),volName+"LV");
      G4ThreeVector snoutPos=wedgePos+G4ThreeVector(0,0,wedgeLength);
      new G4PVPlacement(nullptr, snoutPos, snoutLV, volName, snoutMVLV, false, 1, true);

      volName=fInstanceName+"SnoutShield";
      G4double rInSnoutShield[5];
      G4double rOutSnoutShield[5];
      for (int i=0;i<5;i++) {
	rInSnoutShield[i]  = rOutSnout[i]+1*CLHEP::cm;
	rOutSnoutShield[i] = std::min(fSemiAxisX,fSemiAxisY)+fAirGap+fSteelWallThick-1*CLHEP::cm;
      }
      auto snoutShieldS = new G4Polycone(volName+"S",0,360*CLHEP::deg, 5, zSnout, rInSnoutShield, rOutSnoutShield);
      auto snoutShieldLV = new G4LogicalVolume(snoutShieldS, G4Material::GetMaterial("Steel316"), volName+"LV");
      new G4PVPlacement(nullptr, snoutPos, snoutShieldLV, volName, snoutMVLV, false, 0, true);
    }
    G4double innerLength = iseg==0 ? segLength-lSnoutMV : segLength;    
    G4ThreeVector innerPos(0,0,(segLength-innerLength)/2.);

    // steel wall
    volName=fInstanceName+"InnerWall"+std::to_string(iseg);
    rX = fSemiAxisX + fSteelWallThick;
    rY = fSemiAxisY + fSteelWallThick;
    auto innerWallS  = new G4EllipticalTube(volName, rX, rY, innerLength/2.);
    auto innerWallLV = new G4LogicalVolume(innerWallS, G4Material::GetMaterial("Steel316"), volName+"LV");
    new G4PVPlacement(nullptr, innerPos, innerWallLV, volName, airGapLV, false, 0, true);
    
    // decay pipe gas
    volName=fInstanceName+"Volume"+std::to_string(iseg);
    rX = fSemiAxisX; 
    rY = fSemiAxisY; 
    auto dpVolS  = new G4EllipticalTube(volName, rX, rY, innerLength/2.);
    auto dpVolLV = new G4LogicalVolume(dpVolS, G4Material::GetMaterial("DecayPipeGas"), volName+"LV");
    new G4PVPlacement(nullptr, G4ThreeVector(0,0,0), dpVolLV, volName, innerWallLV, false, 0, true);
  }
}

void LBNFGeoDecayPipe::ConstructSDandField() {
  auto& PR=LBNFParameterRegistry::Instance();
  if (!PR.GetValue<G4bool>(fInstanceName,"MagneticFieldEnabled"))
    return;
  
  G4ThreeVector magFieldVector(0.1 * CLHEP::gauss, -0.3*CLHEP::gauss, -0.07*CLHEP::gauss);
  magFieldVector*=PR.GetValue<G4double>(fInstanceName,"MagneticFieldScaleFactor");
  LOG_INFO<<"Attaching magnetic field to decay pipe "<<magFieldVector/CLHEP::gauss<<" gauss";
  G4UniformMagField* magField = new G4UniformMagField(magFieldVector);
  
  fFieldManager = std::make_unique<G4FieldManager>();
  fFieldManager->SetDetectorField(magField);
  fFieldManager->CreateChordFinder(magField);
 
  fTopLV->SetFieldManager(fFieldManager.get(), true);
}

// Makes this builder selectable from a macro as /LBNF/geo/addComponent DecayPipe DecayPipe
REGISTER_GEOMETRY_COMPONENT(LBNFGeoDecayPipe, "DecayPipe")
