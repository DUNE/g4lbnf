#include "LBNEDetectorConstruction.hh"

#include "G4UIdirectory.hh"
#include "G4UIcmdWithAString.hh"
#include "G4UIcmdWithABool.hh"
#include "G4UIcmdWithAnInteger.hh"
#include "G4UIcmdWithADoubleAndUnit.hh"
#include "G4UIcmdWithoutParameter.hh"
#include "G4UnitsTable.hh"

#include "G4Material.hh"
#include "G4Box.hh"
#include "G4Tubs.hh"
#include "G4GenericPolycone.hh"
#include "G4Trap.hh"
#include "G4Cons.hh"
#include "G4Torus.hh"
#include "G4LogicalVolume.hh"
#include "G4ThreeVector.hh"
#include "G4PVPlacement.hh"
#include "G4SubtractionSolid.hh"
#include "G4UnionSolid.hh"
#include "G4VisAttributes.hh"
#include "globals.hh"
#include "G4Transform3D.hh"
#include "G4RotationMatrix.hh"
#include "G4PVReplica.hh"
#include "G4AssemblyVolume.hh"
#include "LBNEMagneticField.hh"
#include "G4PhysicalVolumeStore.hh"
#include "G4LogicalVolumeStore.hh"
#include "G4PVPlacement.hh"
#include "G4RegionStore.hh"
#include "G4SolidStore.hh"
#include "G4GeometryManager.hh"
#include "G4FieldManager.hh"

#include "LBNERunManager.hh"

#include "G4VisExtent.hh"
#include "LBNEPlacementMessenger.hh"
#include "LBNESurveyor.hh"

//---  Second file for geometry: the first one (LBNEVolumePlacements) was getting to long --// 

void LBNEVolumePlacements::PlaceFinalLBNFConceptHornA() {
    
    std::cerr << " LBNEVolumePlacements::PlaceFinalLBNFConceptHornA.. See Integration Drawing F1005890 " << std::endl;
    std::cerr << "   ........... start with upstream IO/layer.  " <<std::endl;
    
    const bool installOuterConductor = true;
    const bool installDownstreamOCFlange = true;
    const bool installInsulatorRing = true;
    const bool installDownstreamIOTransition = true;
    const bool installCurrentEqualizer = true;
    
    const double in = 25.4*CLHEP::mm;
    const LBNEVolumePlacementData *plDatMother = this->Find(G4String("LBNFConceptHornA"), "Horn1PolyM1", 
                  "LBNEVolumePlacements::PlaceFinalLBNFConceptHornA");
    G4LogicalVolume *volMother = plDatMother->fCurrent;
    const double lengthMother=plDatMother->fParams[2];
    const double zShiftMotherCoords = -0.5*lengthMother + fZShiftConceptHornAStartIC + 1.505*CLHEP::mm;
    std::cerr << " .....Mother Volume name " << volMother->GetName() 
              << "  zShiftMother " << zShiftMotherCoords << " lengthMother " <<  lengthMother << std::endl;
    const size_t nSegUpstrIO = 20;
    const double zStartUpstrIOC = -0.5*lengthMother + 1.0*CLHEP::mm; // 0.5 mm clearance, 
    const double deltaPhiUpstrIO = M_PI/nSegUpstrIO;
    const double radInnerUpstIO = 68.0*CLHEP::mm; // Drawing F10058628 
    const double radOuterUpstIO = radInnerUpstIO + 5.0*CLHEP::mm; // Drawing F10058628 
    // Out is now dfefined by the most upstream surface segment of the IO . 
    const double radInnerInner = 34.0*CLHEP::mm;
    const double thickInner = 2.5*CLHEP::mm;
    
    std::vector<double> zTmps(20, 0.); std::vector<double> rTmps(20, 0.); // more room for later
    G4ThreeVector zeroC(0., 0., 0.);
    G4Material *myAlumIC = G4Material::GetMaterial(fHorn1InnerCondMat.c_str());
    G4Material *myAlumOC = G4Material::GetMaterial(fHorn1AllCondMat.c_str());
    G4Material *myAlumina = G4Material::GetMaterial("Alumina");
    if (fHorn1AllCondMat.find("Alum") != std::string::npos) 
       myAlumina = G4Material::GetMaterial(fHorn1AllCondMat.c_str()); 
    for (size_t kPhi = 0; kPhi != nSegUpstrIO; kPhi++ ) {
      std::ostringstream aNStrStr; aNStrStr << "LBNFConceptHornAUpstrIOSect" << kPhi; 
      std::string aNStr(aNStrStr.str());
      const double phi0 = kPhi*deltaPhiUpstrIO + 1.0e-4;
      const double phi1 = (kPhi+1)*deltaPhiUpstrIO - 1.0e-4;
      zTmps[0] = zStartUpstrIOC + radOuterUpstIO - radOuterUpstIO*std::sin(phi1);
      zTmps[1] = zStartUpstrIOC + radOuterUpstIO  - radOuterUpstIO*std::sin(phi0);
      zTmps[2] = zStartUpstrIOC + radOuterUpstIO  - radInnerUpstIO*std::sin(phi0);
      zTmps[3] = zStartUpstrIOC + radOuterUpstIO  - radInnerUpstIO*std::sin(phi1);
      rTmps[0] = radInnerInner + radOuterUpstIO - radOuterUpstIO*std::cos(phi1);
      rTmps[1] = radInnerInner + radOuterUpstIO - radOuterUpstIO*std::cos(phi0);
      rTmps[2] = radInnerInner + thickInner + radInnerUpstIO - radInnerUpstIO*std::cos(phi0);
      rTmps[3] = radInnerInner + thickInner + radInnerUpstIO - radInnerUpstIO*std::cos(phi1);
//      std::cerr << " At kPhi " << kPhi << "  Phi0 " << phi0 << "  Phi1 " << phi1 << " rZVector " << std::endl;
//      for (size_t kk=0; kk != 4; kk++) std::cerr << "     " << rTmps[kk] << "      " << 
//                                          zTmps[kk] << " " << std::endl;
      G4GenericPolycone *aVolGP = new G4GenericPolycone(aNStr, 0.0, 360.0*CLHEP::degree, 4, &rTmps[0], &zTmps[0]);
      G4LogicalVolume *aVolG = new G4LogicalVolume(aVolGP, myAlumIC, aNStr);
      new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolG, aNStr + std::string("_P"),
                                                volMother, false, 1, true);
    }
    // 
    // The Inner cylindrical section around the target. 
    //
    const double lengthICCyl = 1806*CLHEP::mm - 0.005*CLHEP::mm;
    const double radInnerOuter = radInnerInner + thickInner;
    G4String aNStrTmp("LBNFConceptHornAICCyl"); 
    const double zZeroLocalCoord = zStartUpstrIOC + radOuterUpstIO;
//    std::cerr << " ............. zZeroLocalCoord " << zZeroLocalCoord << " zStartUpstrIOC " << zStartUpstrIOC << std::endl;
    G4Tubs* aVolIC0GT = new G4Tubs(aNStrTmp,  
                              radInnerInner, radInnerOuter, 0.5*lengthICCyl, 0.0, 360.0*CLHEP::degree); 
    G4LogicalVolume *aVolIC0G = new G4LogicalVolume(aVolIC0GT, myAlumIC, aNStrTmp);
    G4ThreeVector posTmp(0., 0., zZeroLocalCoord + 0.5*lengthICCyl);
    new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolIC0G, aNStrTmp + std::string("_P"),
                                                volMother, false, 1, true);
    // 
    // The Inner concical section around the target. Smooth out the connection to LBNFConceptHornAICCyl 
    // by adding an intermediate point 
    //
    const double thickInnerIC1 = 2.5*CLHEP::mm; // From measurement tool. Difference of Outer/Ineer radius. 
    zTmps[0] = zZeroLocalCoord + lengthICCyl + 0.002*CLHEP::mm;
    rTmps[0] = radInnerInner;
    zTmps[1] = zTmps[0] + 51.8*CLHEP::mm; // Minor correction, August 12 2016.., from 56 to this  
    rTmps[1] = 37.16*CLHEP::mm;
    // August 2016, Adding intermediate points  
    zTmps[2] = zTmps[0] + 118.*CLHEP::mm;
    rTmps[2] = 44.21*CLHEP::mm; 
    zTmps[3] = zTmps[0] + 148.3*CLHEP::mm;
    rTmps[3] = 47.5*CLHEP::mm; 
    zTmps[4] = zTmps[0] + 948.4*CLHEP::mm;
    rTmps[4] = 138.25*CLHEP::mm; // Using Parameter 31 (p31) of Sketch_000, = 34 + 902.9*sin(180 - 173.57206) 
    // Now using the measuring tool .. 
    // where this angle is p261 
    const double zICDownstrNom = zTmps[4] +0.001*CLHEP::mm;
    const double rICDownstrNomII = rTmps[4];
    zTmps[5] = zTmps[4];
    rTmps[5] = rTmps[4] + thickInnerIC1;
    const double rICDownstrNomIO = rTmps[5];
    
    zTmps[6] = zTmps[3];
    rTmps[6] = rTmps[3] + thickInnerIC1 - 0.5*CLHEP::mm;
    zTmps[7] = zTmps[2];
    rTmps[7] = rTmps[2] + thickInnerIC1 - 0.5*CLHEP::mm; // Now nominal 2mm. 
    zTmps[8] = zTmps[1];
    rTmps[8] = rTmps[1] + thickInnerIC1 - 0.25*CLHEP::mm; // Intermediate thickness...
    zTmps[9] = zTmps[0];
    rTmps[9] = rTmps[0] + thickInnerIC1;
    aNStrTmp = G4String("LBNFConceptHornAICDPolyCL1"); 
//    std::cerr << " Dump of params for " << aNStrTmp << std::endl;
//      for (size_t kk=0; kk != 10; kk++) std::cerr << "	  " << rTmps[kk] << "	   " << 
//					  zTmps[kk] << " " << std::endl;
    
    const size_t numPtsOnFlaredIC = 10;
    G4GenericPolycone* aVolIC1GT = 
      new G4GenericPolycone(aNStrTmp, 0.0, 360.0*CLHEP::degree,
                                 static_cast<int>(numPtsOnFlaredIC), &rTmps[0], &zTmps[0]);  
    G4LogicalVolume *aVolIC1G = new G4LogicalVolume(aVolIC1GT, myAlumIC, aNStrTmp);
    new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolIC1G, aNStrTmp + std::string("_P"),
                                                volMother, false, 1, true);    
    std::vector<double> zCoordsWater(zTmps);
    std::vector<double> radsWater(rTmps);
//
// A holding ring, presumably for the spider support.  Spider support itself not included
// We are still on drawing  F10058628
//
    const double lengthRingSpiderSuppIC = 20.0*CLHEP::mm;
    const double radRingSpiderSuppICInner = radInnerInner + thickInner + 0.010*CLHEP::mm;
    const double radRingSpiderSuppICOuter = 44.0;
    aNStrTmp = std::string("LBNFConceptHornARingSuppIC0"); 
    G4Tubs* aVolIC0SGT = new G4Tubs(aNStrTmp, radRingSpiderSuppICInner,radRingSpiderSuppICOuter,
                        0.5*lengthRingSpiderSuppIC, 0.0, 360.0*CLHEP::degree); 
    G4LogicalVolume *aVolIC0SG = new G4LogicalVolume(aVolIC0SGT, myAlumIC, aNStrTmp);
    posTmp[2] = zZeroLocalCoord + 1769.8*CLHEP::mm;
    const double zSpiderSupport = posTmp[2];
    const double zEndOfWaterLayer = posTmp[2] - lengthRingSpiderSuppIC/2.0 - 1.0*CLHEP::mm;
    new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolIC0SG, aNStrTmp + std::string("_P"),
                                                volMother, false, 1, true);
//
// The weldings... 
// We are still on drawing  F10058628
//
    const double lengthWeldIC0toIC1 = 23.3*CLHEP::mm; // Took 2/3 of the smooth transition. 
    const double radRingWeldIC0toICInner = fWaterLayerThickInHorns + (46.90 + 2.25 + 0.2 )*CLHEP::mm;
    const double radRingWeldIC0toICOuter = fWaterLayerThickInHorns + 51.4*CLHEP::mm;
    // We place the weld on top of the water layer.. Unphysical, evidently, but not a big mistake.. 
    aNStrTmp = std::string("LBNFConceptHornAWeldIC0toIC1"); 
    G4Tubs* aVolIC0WGT = new G4Tubs(aNStrTmp, radRingWeldIC0toICInner, radRingWeldIC0toICOuter,
                        0.5*lengthWeldIC0toIC1, 0.0, 360.0*CLHEP::degree); 
    G4LogicalVolume *aVolIC0WG = new G4LogicalVolume(aVolIC0WGT, myAlumIC, aNStrTmp);
    posTmp[2] = zZeroLocalCoord + (1943. - 5.)*CLHEP::mm; // retract by a few mm to avoid clash.. 
    new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolIC0WG, aNStrTmp + std::string("_P"),
                                                volMother, false, 1, true);
// 
// The I/O transition, downstream.  same method as for the upstream. 
//
    const double radInnerDownstrtIO = 92.699*CLHEP::mm; // arc 3 od Sketch_000
    const double phiStartInnerDownstrtIO = 6.4728*M_PI/180.; // Deduced from parameter p261 of Sketch_000 
    const double yCenterInnerDownstrtIO =  (rICDownstrNomIO + 
                                 radInnerDownstrtIO*std::cos(phiStartInnerDownstrtIO))*CLHEP::mm; 
    const double radOuterDownstrtIO = 98.699*CLHEP::mm; // arc 4 od Sketch_000. Check with Measurement tool .
    const double yCenterOuterDownstrtIO = (rICDownstrNomII + 
                                 radOuterDownstrtIO*std::cos(phiStartInnerDownstrtIO))*CLHEP::mm; 
    const double zCenterDownstrtIO = zICDownstrNom 
       - radInnerDownstrtIO*std::sin(phiStartInnerDownstrtIO) + 0.050*CLHEP::mm;
	std::cerr << " ... zICDownstrNom " << zICDownstrNom << " zCenterDownstrtIO  " << zCenterDownstrtIO << std::endl;		 
    const size_t nSegDownstrIO = 20.;
//    const size_t nSegDownstrIO = 5.;
    const double deltaPhiDownstrIO = (M_PI - phiStartInnerDownstrtIO)/nSegDownstrIO;
    // This section is physically bigger, and is much more exposed to pion than the upstream one, make it more 
    for (size_t kPhi = 0; kPhi != nSegDownstrIO; kPhi++ ) {
      std::ostringstream aNStrStr; aNStrStr << "LBNFConceptHornADownstrIOSect" << kPhi; 
      std::string aNStr(aNStrStr.str());
      const double phi0 = phiStartInnerDownstrtIO + kPhi*deltaPhiDownstrIO + 1.0e-5;
      const double phi1 = phi0 + deltaPhiDownstrIO - 2.0e-5;
      zTmps[0] = zCenterDownstrtIO + radInnerDownstrtIO*std::sin(phi0);
      zTmps[1] = zCenterDownstrtIO + radOuterDownstrtIO*std::sin(phi0);
      zTmps[2] = zCenterDownstrtIO + radOuterDownstrtIO*std::sin(phi1);
      zTmps[3] = zCenterDownstrtIO + radInnerDownstrtIO*std::sin(phi1);
      rTmps[0] = yCenterInnerDownstrtIO - radInnerDownstrtIO*std::cos(phi0);
      rTmps[1] = yCenterOuterDownstrtIO - radOuterDownstrtIO*std::cos(phi0);
      rTmps[2] = yCenterOuterDownstrtIO - radOuterDownstrtIO*std::cos(phi1);
      rTmps[3] = yCenterInnerDownstrtIO - radInnerDownstrtIO*std::cos(phi1);
//      std::cerr << " At kPhi " << kPhi << "  Phi0 " << phi0 << "  Phi1 " << phi1 << " rZVector " << std::endl;
//      for (size_t kk=0; kk != 4; kk++) std::cerr << "	  " << rTmps[kk] << "	   " << 
//					  zTmps[kk] << " " << std::endl;
      if (!installDownstreamIOTransition) continue; 
      G4GenericPolycone *aVolGP = new G4GenericPolycone(aNStr, 0.0, 360.0*CLHEP::degree, 4, &rTmps[0], &zTmps[0]);
      G4LogicalVolume *aVolG = new G4LogicalVolume(aVolGP, myAlumIC, aNStr);
      new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolG, aNStr + std::string("_P"),
                                                volMother, false, 1, true);
    }
// 
// The flanges and connection to the current equalizer sections. 
//
    const double radOuterFlangesUsptr = 325.5*CLHEP::mm;
    const double radInnerFlangesUsptr = (180.0 + 0.250) *CLHEP::mm; // with 250 micron clearance. 
    const double thickFlangesUsptr = 25.0*CLHEP::mm; // Includes the connecting plate slightly (few mm ) upstream 
    // of zZeroLocalCoord.. Approximation.. 
    posTmp[0] = 0.; posTmp[1] = 0.; posTmp[2] = zZeroLocalCoord + 0.5*thickFlangesUsptr + 0.002*CLHEP::mm;
    aNStrTmp = std::string("LBNFConceptHornAFlangeUsptr"); 
    if (installCurrentEqualizer) {
      G4Tubs* aVolFlUG = new G4Tubs(aNStrTmp, radInnerFlangesUsptr, radOuterFlangesUsptr,
                        0.5*thickFlangesUsptr, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolFlUGL = new G4LogicalVolume(aVolFlUG, myAlumOC, aNStrTmp);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolFlUGL, aNStrTmp + std::string("_P"),
                                                volMother, false, 1, true);
    } 		      
    const double radOuterFlangesDownstr = 380.5*CLHEP::mm;
    const double radInnerFlangesDownstr = (325. + 0.250) *CLHEP::mm; // with 250 micron clearance. 
    const double thickFlangesDownstr = 25.0*CLHEP::mm; 
    posTmp[2] = zCenterDownstrtIO - 0.5*thickFlangesDownstr - 0.002*CLHEP::mm;
    std::cerr << " Z Position LBNFConceptHornAFlangeDownstr " << posTmp[2] 
              << " Thickness " << thickFlangesDownstr << std::endl;
    const double zCoordEndOCFlange = posTmp[2] + 0.5*thickFlangesDownstr + 0.050*CLHEP::mm;
    aNStrTmp = std::string("LBNFConceptHornAFlangeDownstr"); 
    if (installCurrentEqualizer) {
      G4Tubs* aVolFlDG = new G4Tubs(aNStrTmp, radInnerFlangesDownstr, radOuterFlangesDownstr,
                        0.5*thickFlangesDownstr, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolFlDGL = new G4LogicalVolume(aVolFlDG, myAlumOC, aNStrTmp);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolFlDGL, aNStrTmp + std::string("_P"),
                                                volMother, false, 1, true);
    }
//
// We now install the Outer conductor. Start with it's upstream flange. 
// We neglect the big ceramic ring, upstream of Z-Global = 0 (start of IC, start of target. ) 
//
    const double thickFlangeOC = 27.0*CLHEP::mm;
    const double radOuterFlangesOCUsptr = 442.5*CLHEP::mm;
    const double radInnerFlangesOCUsptr = 325.*CLHEP::mm; 
    posTmp[2] = zZeroLocalCoord + thickFlangesUsptr + 0.5*thickFlangeOC + 0.1*CLHEP::mm + 82.0*CLHEP::mm;
    // This last quantity leaves room for the interconnect with the current equalizer sections, and ceramic disk  
    // see below 
    aNStrTmp = std::string("LBNFConceptHornAFlangeOCUpstr"); 
    if (installOuterConductor) { 
      G4Tubs* aVolFlUOCG = new G4Tubs(aNStrTmp, radInnerFlangesOCUsptr, radOuterFlangesOCUsptr,
                        0.5*thickFlangeOC, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolFlUOCGL = new G4LogicalVolume(aVolFlUOCG, myAlumOC, aNStrTmp);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolFlUOCGL, aNStrTmp + std::string("_P"),
                                                volMother, false, 1, true);
    }
//
// The main body of OC 
//
    const double lengthOC = (2547. - 0.2)*CLHEP::mm;
    const double radOuterOC = 335.0*CLHEP::mm;
    const double radInnerOC = 325.*CLHEP::mm; // with 250 micron clearance. 
    posTmp[2] +=  0.5*lengthOC + 0.5*thickFlangeOC + 0.1*CLHEP::mm;
    aNStrTmp = std::string("LBNFConceptHornAOC"); 
    if (installOuterConductor) { 
      G4Tubs* aVolOCG = new G4Tubs(aNStrTmp, radInnerOC, radOuterOC, 
                        0.5*lengthOC, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolOCGL = new G4LogicalVolume(aVolOCG, myAlumOC, aNStrTmp);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolOCGL, aNStrTmp + std::string("_P"),
                                                volMother, false, 1, true);
    }
// 
// The downstream Flange. 						
//    						
    const double radOuterFlangesOCDwnstr = 388.*CLHEP::mm;
    const double radInnerFlangesOCDwnstr = 335.*CLHEP::mm; 
    posTmp[2] += 0.5*lengthOC + 0.5*thickFlangeOC + 0.050*CLHEP::mm;
    std::cerr << " Z Position LBNFConceptHornAFlangeOCDwnstr " << posTmp[2] 
              << " Thickness " << thickFlangeOC << std::endl;
    aNStrTmp = std::string("LBNFConceptHornAFlangeOCDwnstr"); 
    if (installDownstreamOCFlange) { 
      G4Tubs* aVolFlDOCG = new G4Tubs(aNStrTmp, radInnerFlangesOCDwnstr, radOuterFlangesOCDwnstr, 
                        0.5*thickFlangeOC, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolFlDOCGL = new G4LogicalVolume(aVolFlDOCG, myAlumOC, aNStrTmp);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolFlDOCGL, aNStrTmp + std::string("_P"),
                         volMother, false, 1, true); 
    }
//
//  The insulator ring.  Alumina 
//                                                
    const double lengthInsulRing = 70.0 - 0.050*CLHEP::mm;
    const double radOuterInsulRing = 385.0*CLHEP::mm;
    const double radInnerInsulRing = 325.*CLHEP::mm; // with 250 micron clearance. 
    posTmp[2] =   zZeroLocalCoord + thickFlangesUsptr + 0.5*lengthInsulRing + 0.0125*CLHEP::mm;
    aNStrTmp = std::string("LBNFConceptHornAInsulRing"); 
    if (installInsulatorRing) { 
      G4Tubs* aVolInSulG = new G4Tubs(aNStrTmp, radInnerInsulRing, radOuterInsulRing, 
                        0.5*lengthInsulRing, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolInSulGL = new G4LogicalVolume(aVolInSulG, myAlumina, aNStrTmp);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolInSulGL, aNStrTmp + std::string("_P"),
                                                volMother, false, 1, true);
   }
//
// The spider support. Borrowed code from NuMI/LBNE, written 3 years ago or so..  
// 
// The ring is already defined above. 
//The connecting piece ring to the hangers.. There are three of them, at 120 degrees from each other. 
//  
  const std::string nameStrH("LBNFConceptHornASpSupp");
  G4String nameStr2(nameStrH); nameStr2 += G4String("Riser");
  const double heightRiser = 0.333*in - 0.020*CLHEP::mm;
  const double widthH = 1.5*in; // See drawing 8875.112-MD 363115
  const double thickH = 0.184*2*in; 
  G4Box *aBoxRiser = new G4Box(nameStr2, widthH/2., heightRiser/2.0, thickH/2.0);  
  G4LogicalVolume *pCurrentRiser = 
    new G4LogicalVolume(aBoxRiser, myAlumOC, nameStr2);
    
  G4String nameStr3(nameStrH); nameStr3 += G4String("Hanger");
  const double heightH = radInnerOC - radRingSpiderSuppICOuter - 1.0*CLHEP::mm - heightRiser;
  const double widthH2 = 1.0*in; // 363115 Note: we collapsed both hanger along the horizontal, transverse 
                                // direction. 
  const double thickH2 = 0.031*in; 
  G4Box *aBoxHanger = new G4Box(nameStr3, widthH2/2., heightH/2.0, thickH2/2.0);  
  G4LogicalVolume *pCurrentHanger = 
    new G4LogicalVolume(aBoxHanger, myAlumOC, nameStr3);
  
  posTmp[2] = zSpiderSupport;
  
  for (int iRot=0; iRot != 3; iRot++) {
    std::ostringstream rnStrStr; rnStrStr << "_" << (iRot+1);
    G4String rnStr(rnStrStr.str());
  // Same Z position as above... 
    G4RotationMatrix * rMatPr = 0;
     if (iRot == 1) {
      rMatPr = new G4RotationMatrix; 
      rMatPr->rotateZ(2.0*M_PI/3.);
    } else if (iRot == 2) {
      rMatPr = new G4RotationMatrix; 
      rMatPr->rotateZ(-2.0*M_PI/3.);
    }
    
    const double dHRiser = radRingSpiderSuppICOuter + 0.010*CLHEP::mm + heightRiser/2.;
    posTmp[0] = 0.;  posTmp[1] = dHRiser;
    if (iRot != 0) {
      posTmp[0] = dHRiser*rMatPr->xy();
      posTmp[1] = dHRiser*rMatPr->yy();
    }
    if (iRot == 0) { 
       new G4PVPlacement(rMatPr, posTmp, pCurrentRiser, nameStr2 + std::string("_P") + rnStr, 
  		     volMother, false, iRot, fCheckVolumeOverLapWC);
    } else {
       new G4PVPlacement(G4Transform3D(*rMatPr, posTmp), pCurrentRiser, nameStr2 + std::string("_P") + rnStr, 
  		     volMother, false, iRot, true);
    }
// Now the hanger it self 
    
    const double dHHanger = radRingSpiderSuppICOuter + 0.010*CLHEP::mm + 0.5*CLHEP::mm + heightRiser + heightH/2.;
    posTmp[0] = 0.;  posTmp[1] = dHHanger;
    if (iRot != 0) {
      posTmp[0] = dHHanger*rMatPr->xy();
      posTmp[1] = dHHanger*rMatPr->yy();
    }
  // Same Z position as above... 
    if (iRot == 0) { 
       new G4PVPlacement(rMatPr, posTmp, pCurrentHanger, nameStr3 + std::string("_P") + rnStr, 
  		     volMother, false, iRot, fCheckVolumeOverLapWC);    
     } else {
       new G4PVPlacement(G4Transform3D(*rMatPr, posTmp), pCurrentHanger, nameStr3 + std::string("_P") + rnStr, 
  		     volMother, false, iRot, true);
     } 
 } // on the 120 degree symmetry point.
//
// We install 6 x 2 simple tube to simulated the mass for downstream target support 
// 
//   const double insulatingStandOffLength = 60.0*CLHEP::mm; // Part F10058998
//   const double insulatingStandOffradInner = radInnerAlumSuppORing; 
// But we make a bit fatter, larger radius, so they can fit in 90 
//
//   const double insulatingStandOffradOuter = 18.0*CLHEP::mm; 
//   const double insulatingStandOffLength = 60.0*CLHEP::mm; // Part F10058998
   const double insulatingStandOffradOuter = std::sqrt(2.)*18.0*CLHEP::mm; 
   const double insulatingStandOffLength = 0.5*60.0*CLHEP::mm; // Part F10058998, 
// modified to fit in 30 + 50  = 80 mm total length ( the root we have in Horn1PolyM1, downstream end. 
   std::string aNStrInsul("LBNFConceptHornATgtSupInsul");
   G4Tubs* aVolTgtSupInsulRG = new G4Tubs(aNStrInsul, 0.,  
                             insulatingStandOffradOuter , 0.5*insulatingStandOffLength, 0.0, 360.0*CLHEP::degree); 
   G4LogicalVolume *aVolTgtSupInsulRGL = new G4LogicalVolume(aVolTgtSupInsulRG, myAlumina,  aNStrInsul );
   
   const double connectStandOffLength = 0.5*100.0*CLHEP::mm; // Part F10058997
//   const double connectStandOffradInner = radInnerAlumSuppORing; 
   const double connectStandOffradOuter = std::sqrt(2.)*15.0*CLHEP::mm; 
   std::string aNStrConnect("LBNFConceptHornATgtSupStand");
   
   G4Tubs* aVolTgtSupConnRG = new G4Tubs(aNStrConnect, 0.,  
                             connectStandOffradOuter , 0.5*connectStandOffLength, 0.0, 360.0*CLHEP::degree); 
   G4LogicalVolume *aVolTgtSupConnRGL = new G4LogicalVolume(aVolTgtSupConnRG, myAlumOC, aNStrConnect);
   
   G4RotationMatrix* myRotSupp=0;
   const double phiSextant = 2.0*M_PI/6.;
   const double radialDistSuppORing = 363.325*CLHEP::mm;
   for (int kSide=0; kSide != 6; kSide++) {
     double phi = kSide*phiSextant;
     if (kSide != 0) {
       myRotSupp = new G4RotationMatrix();
       myRotSupp->rotateZ(phi);
     }
     std::ostringstream aNSextantStrStr; aNSextantStrStr << (kSide + 1);
     std::string aNSextantStr(aNSextantStrStr.str()); 
     G4ThreeVector posTmpInsul(0., 0., zCoordEndOCFlange);
     posTmpInsul[2] += 0.5*insulatingStandOffLength + 0.050*CLHEP::mm;
     posTmpInsul[0] = radialDistSuppORing*std::sin(phi);
     posTmpInsul[1] = radialDistSuppORing*std::cos(phi);
     new G4PVPlacement(myRotSupp, posTmpInsul, aVolTgtSupInsulRGL, aNStrInsul + aNSextantStr +  std::string("_P"),
						volMother, false, kSide + 1, true);
     G4ThreeVector posTmpAlumStd(posTmpInsul);
     posTmpAlumStd[2] +=  0.5*insulatingStandOffLength + 0.5*connectStandOffLength + 0.050*CLHEP::mm;
     new G4PVPlacement(myRotSupp, posTmpAlumStd, aVolTgtSupConnRGL, aNStrConnect + aNSextantStr +  std::string("_P"),
						volMother, false, kSide + 1, true);
  }
 // 
 // Finally, the water layer..
 //
    if (fWaterLayerThickInHorns > 1.0e-6) {
    
      // 
      // On the Inner cylindrical section around the target. 
      //
      G4Material *myWater = G4Material::GetMaterial("Water");

      const double lengthICCylW = zEndOfWaterLayer - zZeroLocalCoord;
      const double radWaterInner = radInnerInner + thickInner + 0.025;
      const double radWaterOuter = radWaterInner + fWaterLayerThickInHorns;
      G4String aNStrTmpW0("LBNFConceptHornAICCylWater"); 
      G4Tubs* aVolIC0GWT = new G4Tubs(aNStrTmpW0,  
                              radWaterInner, radWaterOuter, 0.5*lengthICCylW, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolIC0GW = new G4LogicalVolume(aVolIC0GWT, myWater, aNStrTmpW0);
      G4ThreeVector posTmpW(0., 0., zZeroLocalCoord + 0.5*lengthICCylW);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmpW, aVolIC0GW, aNStrTmpW0 + std::string("_P"),
                                                volMother, false, 1, true);
      // 
      // We neglect the small segment between the end of the cylindrical section of the the polycone. 
      //
      std::string aNStrTmpIC1W = G4String("LBNFConceptHornAICDPolyCL1Water"); 
      for (size_t k= 0; k != numPtsOnFlaredIC/2; k++) 
               radsWater[k] += thickInnerIC1 + 0.005*CLHEP::mm;
      for (size_t k= numPtsOnFlaredIC/2; k != numPtsOnFlaredIC; k++) 
               radsWater[k] += fWaterLayerThickInHorns + 0.005*CLHEP::mm;
      G4GenericPolycone* aVolIC1GWT = 
        new G4GenericPolycone(aNStrTmpIC1W, 0.0, 360.0*CLHEP::degree, 10, &radsWater[0], &zCoordsWater[0]);  
      G4LogicalVolume *aVolIC1GW = new G4LogicalVolume(aVolIC1GWT, myWater, aNStrTmpIC1W);
      new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolIC1GW, aNStrTmpIC1W + std::string("_P"),
                                                volMother, false, 1, true);    
    
    }
    std::cerr << "... Should be good to go...    " <<std::endl;
//    exit(2);	   
    return;
}
void LBNEVolumePlacements::PlaceFinalLBNFConceptTgtSupport() {
    
    const bool constructInconelSpring = true;
    const bool constructTitaniumTube = true;
    const bool constructAlumSuppRing = true;
    const bool constructAlumSuppStruts = true;
    const bool constructAlumSuppOuterRings = true;
    
    
    std::cerr << " LBNEVolumePlacements::PlaceFinalLBNFConceptTgtSupport  " <<std::endl;
    const LBNEVolumePlacementData *plDatMother = this->Find(G4String("LBNFConceptTgtSupport"), 
                     "TargetHallAndHorn1", 
                  "LBNEVolumePlacements::PlaceFinalLBNFConceptTgtSupport");
    G4LogicalVolume *volMother = plDatMother->fCurrent;
    const double lengthMother=plDatMother->fParams[2];
    // Take into account the position of the mother in global coordinate, and the total target length. 
    // Hard-coded!!! ugly...  
    const double fudgePosLongTgt = 10.0*CLHEP::mm; // Tweaked to compensate for the different implementation 
                                                 // of the NuMI target.   
    const double lengthTgtSupTube = (800. + fudgePosLongTgt - 0.150 )*CLHEP::mm; // ~150 microns for clearance 
    // Part F10059004 
    const double thickAlumSupp = 35.0*CLHEP::mm;
    const double lengthInconelSpring =  100.0*CLHEP::mm;  // Part F10059004
    const double zStartSpring =  0.5*lengthMother - lengthTgtSupTube - lengthInconelSpring - 1.0*CLHEP::cm; // 1 cm adjustable 
    std::cerr << " .....Mother Volume name " << volMother->GetName() <<  " length " << lengthMother 
              << " zStartSpring  " << zStartSpring << std::endl;
    // to get the spring to touch the end of the old (not yet adapted to this conceptual design) NuMI target.  	
    G4Material *myAlum = G4Material::GetMaterial("Aluminum");
    // not used here.. See the squabble about Horn1PolyM1 bulge 
//    G4Material *myAlumina = G4Material::GetMaterial("Alumina");
    G4Material *myInconel = G4Material::GetMaterial("Inconel718");
    G4Material *myTitanium = G4Material::GetMaterial("Titanium");
    // 
    // Our NuMI target is a few cm too short for this model. Evidently, the target itself could be refined. 
    // However, the cooling return pipe have not yet been and the tip of the Helium containment vessel 
    // not yet decided. So, we temporarely add a tube, to extend target Helium containment vessel. 
    // 
    const double radInnerTgtExtTube = 16.0*CLHEP::mm;
    const double radOuterTgtExtTube = 17.0*CLHEP::mm;
    const double lengthTgtExtTube = 2.*CLHEP::mm; // Such that it almost touch the spring. 
    // Should not be there, ultimately, it depends on the real length of the target 
    std::string aNStrExtTubeTmp = std::string("LBNFConceptHornATgtSupExtTgt");
    G4Tubs* aVolTgtSupTExG = new G4Tubs(aNStrExtTubeTmp, radInnerTgtExtTube,  
                              radOuterTgtExtTube, 0.5*lengthTgtExtTube, 0.0, 360.0*CLHEP::degree); 
    G4LogicalVolume *aVolTgtSupTExGL = new G4LogicalVolume(aVolTgtSupTExG, myTitanium, aNStrExtTubeTmp);
    G4ThreeVector posTmpTubeExtTgt(0., 0., zStartSpring + 3.0*CLHEP::mm);
    new G4PVPlacement((G4RotationMatrix *) 0, posTmpTubeExtTgt, aVolTgtSupTExGL, aNStrExtTubeTmp + std::string("_P"),
                                                volMother, false, 1, true);
    // The spring holding the downstream end of the target Part number F1005905.
    // made of inconel 
    // Upstream parts: approximated as 4 distinct polycones. 
    //
    std::vector<double> zTmps(20., 0.);
    std::vector<double> rTmps(20., 0.);
    
    const double thickSpring = 1.0*CLHEP::mm; // deduce from the set of radial measurements. 
    zTmps[0] = zStartSpring + 25.0*CLHEP::mm;
    rTmps[0] = 14.25*CLHEP::mm; // It is assume the outer radius of the outer titanium cylinder for the 
                               // target is 13 mm, plus a bit.  
    zTmps[1] = zStartSpring + 5.0*CLHEP::mm;
    rTmps[1] = 17.*CLHEP::mm;
    zTmps[2] = zStartSpring + 1.0*CLHEP::mm;
    rTmps[2] = 20.*CLHEP::mm; 
    zTmps[3] = zStartSpring;
    rTmps[3] = 25.0*CLHEP::mm; // approximate the round tip by just two sections. 
    zTmps[4] = zStartSpring + 1.0*CLHEP::mm;
    rTmps[4] = 29.0*CLHEP::mm; 
    zTmps[5] = zStartSpring + 5.0*CLHEP::mm;
    rTmps[5] = 30.9*CLHEP::mm; 
    zTmps[6] = zStartSpring + 70*CLHEP::mm;
    rTmps[6] = 36.*CLHEP::mm;
    // This was the outer coordinate. Now do the inner.  The thickness is one mm. 
    for (size_t kk = 0; kk != 7; kk++) zTmps[7+kk] = zTmps[(7 - kk - 1)];
    rTmps[7] = rTmps[6] - thickSpring/0.995; // the 0.995 is the cosine of ~10 degrees., the slope of the cone. 
    rTmps[8] = rTmps[5] - thickSpring/0.9995;
    zTmps[9] += thickSpring/0.707107; // approximate. 
    zTmps[10] += thickSpring;
    zTmps[11] += thickSpring/0.707107;// approximate
    rTmps[9] = rTmps[4] - thickSpring/0.707107; // 45 degrees. 
    rTmps[10] = rTmps[3];
    rTmps[11] = rTmps[2] + thickSpring/0.707107;
    rTmps[12] = rTmps[1] + thickSpring/0.9995;
    rTmps[13] = rTmps[0] + thickSpring/0.9995;
//    std::cerr << " Dump of params for the upstream part of the Inconel spring. " << std::endl;
//    for (size_t kk=0; kk != 14; kk++) std::cerr << "	     " << kk << "    " 
//                                                <<   rTmps[kk] << "	   " << 
//					  zTmps[kk] << " " << std::endl;
    
    double phiStartSpring = 15.*CLHEP::degree ;					  
    G4ThreeVector zeroC(0., 0., 0.);
    for (int kSide=0; kSide !=4; kSide++) {
      if (!constructInconelSpring) continue;
      std::ostringstream aNStrStr; aNStrStr << "LBNFConceptHornATgtSupSpringUsptr" << (kSide+1);
      std::string aNStrTmp(aNStrStr.str()); 
      G4GenericPolycone* aVolSupSprUG = 
        new G4GenericPolycone(aNStrTmp, phiStartSpring, 60.0*CLHEP::degree, 14, &rTmps[0], &zTmps[0]);  
      G4LogicalVolume *aVolSupSprUGL = new G4LogicalVolume(aVolSupSprUG, myInconel, aNStrTmp);
      new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolSupSprUGL, aNStrTmp + std::string("_P"),
                                                volMother, false, kSide+1, true); 
     phiStartSpring += M_PI/2.;
   }
   // 
   // The polycon over 360 degrees. 
   //
   zTmps[0] = zStartSpring + 70.0*CLHEP::mm + 0.050*CLHEP::mm ;
   rTmps[0] = 35*CLHEP::mm;  
                               // target is 13 mm, plus a bit.  
   zTmps[1] = zStartSpring + 95.5*CLHEP::mm - 0.050*CLHEP::mm ;
   rTmps[1] = 38*CLHEP::mm;
                               // target is 13 mm, plus a bit.  
   zTmps[2] = zStartSpring + lengthInconelSpring - 0.050*CLHEP::mm ;
   const double zStartTitaniumTube = zTmps[2] + 0.100*CLHEP::mm ; // a crakc of 100 microns.. unphysical.. 
   rTmps[2] = 38*CLHEP::mm; 
   zTmps[3] = zTmps[2];
   rTmps[3] = 40*CLHEP::mm;  
   zTmps[4] = zTmps[1];
   rTmps[4] = 39*CLHEP::mm;  
   zTmps[5] = zTmps[0];
   rTmps[5] = 36*CLHEP::mm;
   std::string aNStrTmp("LBNFConceptHornATgtSupSpringRing");    
   if (constructInconelSpring) { 
     G4GenericPolycone* aVolSupSprRG = 
        new G4GenericPolycone(aNStrTmp, 0., 360.0*CLHEP::degree, 6, &rTmps[0], &zTmps[0]);  
     G4LogicalVolume *aVolSupSprRGL = new G4LogicalVolume(aVolSupSprRG, myInconel, aNStrTmp);
     new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolSupSprRGL, aNStrTmp + std::string("_P"),
                                                volMother, false, 1, true); 
     std::cerr << " .... Inconel spring placed " << std::endl;
   }
   //
   // Place the titanium tube to which this spring is connected..
   //
   const double radInnerTgtSupTube = 39.0*CLHEP::mm;
   const double radOuterTgtSupTube = 40.0*CLHEP::mm;
   // Should not be there, ultimately, it depends on the real length of the target 
   G4ThreeVector posTmpTube(0., 0., zStartTitaniumTube + 0.5*lengthTgtSupTube);
   if (constructTitaniumTube) { 
     aNStrTmp = std::string("LBNFConceptHornATgtSupTitTube");
     G4Tubs* aVolTgtSupTG = new G4Tubs(aNStrTmp, radInnerTgtSupTube,  
                              radOuterTgtSupTube, 0.5*(lengthTgtSupTube - 1.5*CLHEP::mm), 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolTgtSupTGL = new G4LogicalVolume(aVolTgtSupTG, myTitanium, aNStrTmp);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmpTube, aVolTgtSupTGL, aNStrTmp + std::string("_P"),
                                                volMother, false, 1, true);
   }					
   //
   // Place the central aluminum ring to which the downstream end of the titanium tube is connected.
   // See F10058999
   //
    G4ThreeVector posTmpAlumSupp(posTmpTube);
    posTmpAlumSupp[2] += 0.5*lengthTgtSupTube - 0.5*thickAlumSupp;
    const double radInnerAlumSuppIRing = 40.10*CLHEP::mm; // Such the titanium tube is a tight fit. 
    const double radOuterAlumSuppIRing = 60.0*CLHEP::mm;
    aNStrTmp = std::string("LBNFConceptHornATgtSupAlumIRing");
   if (constructAlumSuppRing) { 
      G4Tubs* aVolTgtSupIRG = new G4Tubs(aNStrTmp, radInnerAlumSuppIRing,  
                             radOuterAlumSuppIRing , 0.5*thickAlumSupp, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolTgtSupIRGL = new G4LogicalVolume(aVolTgtSupIRG, myAlum, aNStrTmp);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmpAlumSupp, aVolTgtSupIRGL, aNStrTmp + std::string("_P"),
                                                volMother, false, 1, true);
   }					
   //
   // Place the 6 struts, the outer small rings, aluminum and alumina, and the plate 
   // (why not.. keeps me out of the street...) 
   // 
   const double strutAlumSuppWidth = 6.0*CLHEP::mm;
   const double radialDistSuppORing = 363.325*CLHEP::mm;
//   const double radInnerAlumSuppORing = 8.75*CLHEP::mm; // Such the titanium tube is a tight fit. 
   const double radOuterAlumSuppORing = 17.5*CLHEP::mm;
   const double strutAlumSuppHeight = 
                 (radialDistSuppORing - radOuterAlumSuppORing - radOuterAlumSuppIRing - 0.025)*CLHEP::mm;
   std::string aNStrORing("LBNFConceptHornATgtSupAlumORing");
   std::string aNStrStrut("LBNFConceptHornATgtSupStrut");
   G4Box* aVolStrutG = new G4Box(aNStrStrut, 0.5*strutAlumSuppWidth, 
                                  0.5*strutAlumSuppHeight, 0.5*thickAlumSupp);
   
   G4LogicalVolume *aVolStrutGL = new G4LogicalVolume(aVolStrutG, myAlum, aNStrStrut);
   
   //
   // We fill the volume.  There is likely to be a bolt joining the standoff, insulating standoff, 
   // to the end of the struts. 
   
   G4Tubs* aVolTgtSupORG = new G4Tubs(aNStrORing, 0.,  
                             radOuterAlumSuppORing , 0.5*thickAlumSupp, 0.0, 360.0*CLHEP::degree); 
   G4LogicalVolume *aVolTgtSupORGL = new G4LogicalVolume(aVolTgtSupORG, myAlum, aNStrORing);
   //
   // This is the correct geometry, but this requires a mother volume for Horn1PolyM1  with a torus-like bulge 
   // at the downstream end of HornA, and this cause GeomNav0123 errors. (or warnings.) So we place these 
   // in Horn1PolyM1. See above 
   //
//   const double insulatingStandOffLength = 60.0*CLHEP::mm; // Part F10058998
//   const double insulatingStandOffradInner = radInnerAlumSuppORing; 
//   const double insulatingStandOffradOuter = 18.0*CLHEP::mm; 
//   std::string aNStrInsul("LBNFConceptHornATgtSupInsul");
//   G4Tubs* aVolTgtSupInsulRG = new G4Tubs(aNStrInsul, 0.,  
//                           insulatingStandOffradOuter , 0.5*insulatingStandOffLength, 0.0, 360.0*CLHEP::degree); 
// G4LogicalVolume *aVolTgtSupInsulRGL = new G4LogicalVolume(aVolTgtSupInsulRG, myAlumina,aNStrInsul );
   
//   const double connectStandOffLength = 100.0*CLHEP::mm; // Part F10058997
//   const double connectStandOffradInner = radInnerAlumSuppORing; 
//   const double connectStandOffradOuter = 15.0*CLHEP::mm; 
//   std::string aNStrConnect("LBNFConceptHornATgtSupStand");
   
//   G4Tubs* aVolTgtSupConnRG = new G4Tubs(aNStrConnect, 0.,  
//                             connectStandOffradOuter , 0.5*connectStandOffLength, 0.0, 360.0*CLHEP::degree); 
//   G4LogicalVolume *aVolTgtSupConnRGL = new G4LogicalVolume(aVolTgtSupConnRG, myAlum, aNStrConnect);
//
   G4RotationMatrix* myRotSupp=0;
   const double phiSextant = 2.0*M_PI/6.;
   const double radPosStruts = radOuterAlumSuppIRing + 0.5*strutAlumSuppHeight + 0.010*CLHEP::mm;
   const double radPosORings = radOuterAlumSuppIRing + strutAlumSuppHeight 
                                   + radOuterAlumSuppORing + 0.010*CLHEP::mm;
   for (int kSide=0; kSide != 6; kSide++) {
     double phi = kSide*phiSextant;
     if (kSide != 0) {
       myRotSupp = new G4RotationMatrix();
       myRotSupp->rotateZ(phi);
     }
     std::ostringstream aNSextantStrStr; aNSextantStrStr << (kSide + 1);
     std::string aNSextantStr(aNSextantStrStr.str()); 
     G4ThreeVector posTmpAlumStrut(posTmpAlumSupp);
     posTmpAlumStrut[0] = radPosStruts*std::sin(phi);
     posTmpAlumStrut[1] = radPosStruts*std::cos(phi);
     if (constructAlumSuppStruts) {
        new G4PVPlacement(myRotSupp, posTmpAlumStrut, aVolStrutGL, aNStrStrut + aNSextantStr + std::string("_P"),
                                                volMother, false, kSide + 1, true);
     }					
     
     if (!constructAlumSuppOuterRings) continue;
     
     G4ThreeVector posTmpAlumORings(posTmpAlumSupp);
     posTmpAlumORings[0] = radPosORings*std::sin(phi);
     posTmpAlumORings[1] = radPosORings*std::cos(phi);
     new G4PVPlacement(myRotSupp, posTmpAlumORings, aVolTgtSupORGL, aNStrORing + aNSextantStr + std::string("_P"),
                                                volMother, false, kSide + 1, true);

// 
// We will place these volumes in Horn1PolyM1., as we simplified the shape of G4GenericPolycone. 
// 
//     G4ThreeVector posTmpAluminaStd(posTmpAlumORings);
//     posTmpAluminaStd[2] -= 0.5*thickAlumSupp + 0.5*insulatingStandOffLength + 0.025*CLHEP::mm;
//     new G4PVPlacement(myRotSupp, posTmpAluminaStd, aVolTgtSupInsulRGL, aNStrInsul + aNSextantStr +  std::string("_P"),
//						volMother, false, kSide + 1, true);
//     G4ThreeVector posTmpAlumStd(posTmpAlumORings);
//     posTmpAlumStd[2] -= 0.5*thickAlumSupp + insulatingStandOffLength + 0.5*connectStandOffLength + 0.050*CLHEP::mm;
//     new G4PVPlacement(myRotSupp, posTmpAlumStd, aVolTgtSupConnRGL, aNStrConnect + aNSextantStr +  std::string("_P"),
//						volMother, false, kSide + 1, true);
   }
}   

void LBNEVolumePlacements::PlaceFinalLBNFConceptHornB() {
    
    std::cerr 
     << " LBNEVolumePlacements::PlaceFinalLBNFConceptHornB.. start with upstream IO/layer.  " 
     << std::endl;
    
    const double in = 25.4*CLHEP::mm;
    const std::string header("LBNFConceptHornB");
    const LBNEVolumePlacementData *plDatMother = this->Find(header, "LBNFSimpleHorn2Container", 
                  "LBNEVolumePlacements::PlaceFinalLBNFConceptHornB");
    G4LogicalVolume *volMother = plDatMother->fCurrent;
    const double lengthMother=plDatMother->fParams[2];
    const double zShiftMotherCoords =  0.005*CLHEP::mm; // We have little room in this case.. 
    const size_t nSegUpstrIO = 20;
    const double zStartUpstrIOC = -0.5*lengthMother + 0.025*CLHEP::mm; // small clearance, 
    const double deltaPhiUpstrIO = M_PI/nSegUpstrIO;
    const double radInnerUpstIO = 102.75*CLHEP::mm; // Drawing F10060435 
    const double radOuterUpstIO = radInnerUpstIO + 5.0*CLHEP::mm; // Drawing F10060435
    const double distUpstreamToBeginIC = radOuterUpstIO + 0.025 ; //  25 microns clearance..     
    const double radInnerInner = 191.0*CLHEP::mm;
    const double thickInner = 3.0*CLHEP::mm;
    const double zZeroLocalCoord = -0.5*lengthMother + distUpstreamToBeginIC;
    const double radInnerOC = 400.0*CLHEP::mm;
    std::cerr << " .....Mother Volume name " << volMother->GetName() 
              << "  zShiftMother " << zShiftMotherCoords << " distUpstreamToBeginIC " 
	      << distUpstreamToBeginIC << " zZeroLocalCoords " << zZeroLocalCoord << std::endl;
    
    std::vector<double> zTmps(10, 0.); std::vector<double> rTmps(10, 0.); // more room for later
    G4ThreeVector zeroC(0., 0., 0.);
    G4Material *myAlumina = G4Material::GetMaterial("Alumina");      
    G4Material *myAlumIC = G4Material::GetMaterial(fHorn2InnerCondMat.c_str());
    G4Material *myAlumOC = G4Material::GetMaterial(fHorn2AllCondMat.c_str());
    if (fHorn2AllCondMat.find("Alum") != std::string::npos) 
       myAlumina = G4Material::GetMaterial(fHorn2AllCondMat.c_str()); 
    G4Material *myWater = 0;
    if (fWaterLayerThickInHorns > 1.0e-6) myWater = G4Material::GetMaterial("Water");

    for (size_t kPhi = 0; kPhi != nSegUpstrIO; kPhi++ ) {
      std::ostringstream aNStrStr; aNStrStr <<  header << "UpstrIOSect" << kPhi; 
      std::string aNStr(aNStrStr.str());
      const double phi0 = kPhi*deltaPhiUpstrIO + 1.0e-5;
      const double phi1 = phi0 + deltaPhiUpstrIO - 2.0e-5;
      zTmps[0] = zStartUpstrIOC + radOuterUpstIO - radOuterUpstIO*std::sin(phi1);
      zTmps[1] = zStartUpstrIOC + radOuterUpstIO  - radOuterUpstIO*std::sin(phi0);
      zTmps[2] = zStartUpstrIOC + radOuterUpstIO  - radInnerUpstIO*std::sin(phi0);
      zTmps[3] = zStartUpstrIOC + radOuterUpstIO  - radInnerUpstIO*std::sin(phi1);
      rTmps[0] = radInnerInner + radOuterUpstIO - radOuterUpstIO*std::cos(phi1);
      rTmps[1] = radInnerInner + radOuterUpstIO - radOuterUpstIO*std::cos(phi0);
      rTmps[2] = radInnerInner + thickInner + radInnerUpstIO - radInnerUpstIO*std::cos(phi0);
      rTmps[3] = radInnerInner + thickInner + radInnerUpstIO - radInnerUpstIO*std::cos(phi1);
//      std::cerr << " At kPhi " << kPhi << "  Phi0 " << phi0 << "  Phi1 " << phi1 << " rZVector " << std::endl;
//      for (size_t kk=0; kk != 4; kk++) std::cerr << "     " << rTmps[kk] << "      " << 
//                                          zTmps[kk] << " " << std::endl;
      G4GenericPolycone *aVolGP = new G4GenericPolycone(aNStr, 0.0, 360.0*CLHEP::degree, 4, &rTmps[0], &zTmps[0]);
      G4LogicalVolume *aVolG = new G4LogicalVolume(aVolGP, myAlumIC, aNStr);
      new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolG, aNStr + std::string("_P"),
                                                volMother, false, 1, true);
    }
    //
    // The IC Upstream Out flange. 
    //
    {
      const double thickUpstrICFlange = 30.0;  
      const double radOuterICFl = 458*CLHEP::mm;
      const double radInnerICFl = 420.*CLHEP::mm; 
      std::string  aNStrTmp(header); aNStrTmp += std::string("ICFlU");
      G4Tubs* aVolICFlG = new G4Tubs(aNStrTmp, radInnerICFl, radOuterICFl,  
                        0.5*thickUpstrICFlange, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolICFlGL = new G4LogicalVolume(aVolICFlG, myAlumIC, aNStrTmp);
      
      G4ThreeVector posTmp(0., 0., 
          zZeroLocalCoord + 0.5*thickUpstrICFlange + 0.5*CLHEP::mm);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolICFlGL, aNStrTmp + std::string("_P"),
                                                volMother, false, 1, true);
    }  
    //
    // A cylinder (G4tubs) for the first IC segment. 
    //
    double zCoordLocalCurrent = zZeroLocalCoord; 
    {
      
      const double lengthFirstCylIC = 544.75;
      const double radInnerOuter = radInnerInner + thickInner;
      std::string  aNStrTmp(header); aNStrTmp += std::string("ICCyl0");
      G4Tubs* aVolIC0GT = new G4Tubs(aNStrTmp,  
                              radInnerInner, radInnerOuter, 0.5*lengthFirstCylIC, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolIC0G = new G4LogicalVolume(aVolIC0GT, myAlumIC, aNStrTmp);
      G4ThreeVector posTmp(0., 0., zZeroLocalCoord + 0.5*lengthFirstCylIC);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolIC0G, aNStrTmp + std::string("_P"),
                                                volMother, false, 1, true);
      zCoordLocalCurrent += lengthFirstCylIC + 0.025*CLHEP::mm;
      if (fWaterLayerThickInHorns > 1.0e-6) {
        const double lengthFirstCylICW = lengthFirstCylIC - 5.0*CLHEP::mm; // we subtract 5 mm to make room for the weld. 
	const double radInnerW = radInnerOuter + 0.010;
	const double radOuterW = radInnerW + fWaterLayerThickInHorns;
        std::string  aNStrTmpW(aNStrTmp); aNStrTmpW += std::string("Water");
        G4Tubs* aVolIC0GTW = new G4Tubs(aNStrTmpW,  
                              radInnerW, radOuterW, 0.5*lengthFirstCylICW, 0.0, 360.0*CLHEP::degree); 
        G4LogicalVolume *aVolIC0GW = new G4LogicalVolume(aVolIC0GTW, myWater, aNStrTmpW);
        G4ThreeVector posTmpW(0., 0., zZeroLocalCoord + 0.5*lengthFirstCylICW);
        new G4PVPlacement((G4RotationMatrix *) 0, posTmpW, aVolIC0GW, aNStrTmpW + std::string("_P"),
                                                volMother, false, 1, true);
	
      }
      //
      // A weld.. At the downstream end..of this cylindre.. 
      // Approximation: it is a smooth bulge, total length is 10 mm. We make 7.5 mm.  
      //
      const double lengthFirstWeld = 8.0*CLHEP::mm; // we subtract 5 mm to make room for the weld. 
      const double radInnerWeld = radInnerOuter + 0.010;
      const double radOuterWeld = radInnerWeld + 4.0; // top of the bulge at 198.5, 4.5 mm thick max. 
      std::string  aNStrTmpWeld(aNStrTmp); aNStrTmpWeld += std::string("Weld");
      G4Tubs* aVolIC0GTWe = new G4Tubs(aNStrTmpWeld,  
                              radInnerWeld, radOuterWeld, 0.5*lengthFirstWeld, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolIC0GWe = new G4LogicalVolume(aVolIC0GTWe, myAlumIC, aNStrTmpWeld);
      G4ThreeVector posTmpWeld(0., 0., zZeroLocalCoord + lengthFirstCylIC);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmpWeld, aVolIC0GWe, aNStrTmpWeld + std::string("_P"),
                                                volMother, false, 1, true);
     }
    //
    // The upstream conical section..Implemented as a G4GenericPolygon. 
    //
    const double radInnerInnerNeck = 47.0*CLHEP::mm;
    { 
      std::string aNStrTmp(header); aNStrTmp += std::string("UpstrCone");
      const double lengthUpstrCone = 710.0*CLHEP::mm; 
      zTmps[0] = zCoordLocalCurrent;
      rTmps[0] = radInnerInner;
      zTmps[1] = zCoordLocalCurrent + lengthUpstrCone;
      rTmps[1] = radInnerInnerNeck;
      zTmps[2] = zTmps[1];
      rTmps[2] = radInnerInnerNeck + thickInner;
      zTmps[3] = zCoordLocalCurrent;
      rTmps[3] = radInnerInner + thickInner;
      G4GenericPolycone *aVolGPCU = 
        new G4GenericPolycone(aNStrTmp, 0.0, 360.0*CLHEP::degree, 4, &rTmps[0], &zTmps[0]);
      G4LogicalVolume *aVolGCU = new G4LogicalVolume(aVolGPCU, myAlumIC, aNStrTmp);
      G4ThreeVector posTmpCU(0., 0., 0.);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmpCU, aVolGCU, aNStrTmp + std::string("_P"),
                                                volMother, false, 1, true);
    
      if (fWaterLayerThickInHorns > 1.0e-6) {
        std::vector<double> rTmpsW(rTmps);
	rTmpsW[0] += thickInner + 0.025*CLHEP::mm;
	rTmpsW[1] += thickInner + 0.025*CLHEP::mm + fWaterLayerThickInHorns;
	rTmpsW[2] += thickInner + 0.025*CLHEP::mm;
	rTmpsW[3] += thickInner + 0.025*CLHEP::mm + fWaterLayerThickInHorns;	
        std::vector<double> zTmpsW(zTmps);
	zTmpsW[0] += 5.0*CLHEP::mm; // we subtract 5 mm to make room for the weld.
	zTmpsW[3] += 5.0*CLHEP::mm; 
	zTmpsW[1] -= 0.1*CLHEP::mm; // we subtract a bit, it conflicts with the water layer on top of the neck
	zTmpsW[2] -= 0.1*CLHEP::mm; 
        std::string  aNStrTmpW(aNStrTmp); aNStrTmpW += std::string("Water");
        G4GenericPolycone* aVolUCGTW =
	   new G4GenericPolycone(aNStrTmpW, 0.0, 360.0*CLHEP::degree, 4, &rTmpsW[0], &zTmpsW[0]);
        G4LogicalVolume *aVolUCGW = new G4LogicalVolume(aVolUCGTW, myWater, aNStrTmpW);
        G4ThreeVector posTmpW(0., 0., 0.); 
        new G4PVPlacement((G4RotationMatrix *) 0, posTmpW, aVolUCGW, aNStrTmpW + std::string("_P"),
                                                volMother, false, 1, true);
	
      }
      zCoordLocalCurrent += lengthUpstrCone + 0.025;
     }
    const double thickNeck = 4.0*CLHEP::mm;
    
    // The neck.. 
    {
      
      const double lengthNeck = 51.0; // Approximate.  It is tapered, going fro a thickness of 3 mm to 4 mm.;
      const double radInnerOuterNeck = radInnerInnerNeck + thickNeck;
      std::string  aNStrTmp(header); aNStrTmp += std::string("Neck");
      G4Tubs* aVolNeckGT = new G4Tubs(aNStrTmp,  
                              radInnerInnerNeck, radInnerOuterNeck, 0.5*lengthNeck, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolNeckG = new G4LogicalVolume(aVolNeckGT, myAlumIC, aNStrTmp);
      G4ThreeVector posTmp(0., 0., zCoordLocalCurrent + 0.5*lengthNeck);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolNeckG, aNStrTmp + std::string("_P"),
                                                volMother, false, 1, true);
      if (fWaterLayerThickInHorns > 1.0e-6) {
        const double lengthNeckW = lengthNeck - 0.010*CLHEP::mm; //Clearance, religious...  
	const double radInnerNeckW = radInnerOuterNeck + 0.010;
	const double radOuterNeckW = radInnerNeckW + fWaterLayerThickInHorns;
        std::string  aNStrTmpW(aNStrTmp); aNStrTmpW += std::string("Water");
        G4Tubs* aVolNeckGTW = new G4Tubs(aNStrTmpW,  
                              radInnerNeckW, radOuterNeckW, 0.5*lengthNeckW, 0.0, 360.0*CLHEP::degree); 
        G4LogicalVolume *aVolNeckGW = new G4LogicalVolume(aVolNeckGTW, myWater, aNStrTmpW);
        G4ThreeVector posTmpW(posTmp); posTmpW[2] -= 0.050*CLHEP::mm;
        new G4PVPlacement((G4RotationMatrix *) 0, posTmpW, aVolNeckGW, aNStrTmpW + std::string("_P"),
                                                volMother, false, 1, true);
	
      }
      zCoordLocalCurrent += lengthNeck + 0.025*CLHEP::mm;
    }
    //
    // The downstream cone. 
    //
    { 
      const double radInnerDwnstr = 204.0*CLHEP::mm;
      std::string aNStrTmp(header); aNStrTmp += std::string("DwnstrCone");
      const double lengthDwnstrCone = 765.0*CLHEP::mm; 
      zTmps[0] = zCoordLocalCurrent;
      rTmps[0] = radInnerInnerNeck;
      zTmps[1] = zCoordLocalCurrent + lengthDwnstrCone;
      rTmps[1] = radInnerDwnstr;
      zTmps[2] = zTmps[1];
      rTmps[2] = radInnerDwnstr + thickInner;
      zTmps[3] = zCoordLocalCurrent;
      rTmps[3] = radInnerInnerNeck + thickNeck;
      G4GenericPolycone *aVolGPCD = 
        new G4GenericPolycone(aNStrTmp, 0.0, 360.0*CLHEP::degree, 4, &rTmps[0], &zTmps[0]);
      G4LogicalVolume *aVolGCD = new G4LogicalVolume(aVolGPCD, myAlumIC, aNStrTmp);
      G4ThreeVector posTmpCD(0., 0., 0.);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmpCD, aVolGCD, aNStrTmp + std::string("_P"),
                                                volMother, false, 1, true);
    
      if (fWaterLayerThickInHorns > 1.0e-6) {
        // we futz around.. For Horn A, we place the ring for the support structure above the water layer. 
	// kind of ugly.  Here, we skip the water on top of the support ring, but split the water layer 
	// into tow sections, uptrs/dwnstr of this support ring. 
        std::vector<double> rTmpsWU(rTmps);
	rTmpsWU[0] += thickNeck + 0.025*CLHEP::mm;
	rTmpsWU[1] = (70.3 + 0.025)*CLHEP::mm;
	rTmpsWU[2] = (70.3 + 0.025)*CLHEP::mm + fWaterLayerThickInHorns;
	rTmpsWU[3] += 0.025*CLHEP::mm + fWaterLayerThickInHorns;	
        std::vector<double> zTmpsWU(zTmps);
	zTmpsWU[1] = zCoordLocalCurrent + 81*CLHEP::mm; // See below
	zTmpsWU[2] = zTmpsWU[1]; 
	zTmpsWU[0] += 0.1*CLHEP::mm; // we subtract a bit, it conflicts with the water layer on top of the neck
	zTmpsWU[3] += 0.1*CLHEP::mm; 
        std::string  aNStrTmpWU(aNStrTmp); aNStrTmpWU += std::string("WaterU");
        G4GenericPolycone* aVolDCGTWU =
	   new G4GenericPolycone(aNStrTmpWU, 0.0, 360.0*CLHEP::degree, 4, &rTmpsWU[0], &zTmpsWU[0]);
        G4LogicalVolume *aVolDCGWU = new G4LogicalVolume(aVolDCGTWU, myWater, aNStrTmpWU);
        G4ThreeVector posTmpW(0., 0., 0.); 
        new G4PVPlacement((G4RotationMatrix *) 0, posTmpW, aVolDCGWU, aNStrTmpWU + std::string("_P"),
                                                volMother, false, 1, true);
	
        std::vector<double> rTmpsWD(rTmps);
	rTmpsWD[0] = (77.7 + 0.025)*CLHEP::mm;
	rTmpsWD[1] += thickInner + 0.025*CLHEP::mm;
	rTmpsWD[2] += 0.025*CLHEP::mm + fWaterLayerThickInHorns;
	rTmpsWD[3] = (77.7 +  0.025)*CLHEP::mm + fWaterLayerThickInHorns;	
        std::vector<double> zTmpsWD(zTmps);
	zTmpsWD[1] -= 5.0*CLHEP::mm; // we subtract 5 mm to make room for the weld of the downstream cylindrical section.
	zTmpsWD[2] -= 5.0*CLHEP::mm; 
	zTmpsWD[0] = zCoordLocalCurrent + 116.0*CLHEP::mm; //See below, with a one mm clearance.. 
	zTmpsWD[3] = zTmpsWD[0];  
        std::string  aNStrTmpWD(aNStrTmp); aNStrTmpWD += std::string("WaterD");
        G4GenericPolycone* aVolDCGTWD =
	   new G4GenericPolycone(aNStrTmpWD, 0.0, 360.0*CLHEP::degree, 4, &rTmpsWD[0], &zTmpsWD[0]);
        G4LogicalVolume *aVolDCGWD = new G4LogicalVolume(aVolDCGTWD, myWater, aNStrTmpWD);
        new G4PVPlacement((G4RotationMatrix *) 0, posTmpW, aVolDCGWD, aNStrTmpWD + std::string("_P"),
                                                volMother, false, 1, true);
	
      }
      //
      // We place a support structure.  Ring first. 
      //
      std::string aNStrTmpSp(aNStrTmp);  aNStrTmpSp += std::string("SuppRing");
      std::vector<double> rTmpsSR(5, 0.);
      std::vector<double> zTmpsSR(5, zCoordLocalCurrent);
      rTmpsSR[0] = (70.24 + 0.025)*CLHEP::mm;
      zTmpsSR[0] += 81.7*CLHEP::mm;
      rTmpsSR[1] = (77.60 + 0.025)*CLHEP::mm;
      zTmpsSR[1] += 114.97*CLHEP::mm;
      rTmpsSR[2] = (80. + 0.025)*CLHEP::mm;
      zTmpsSR[2] += 109.5*CLHEP::mm;
      rTmpsSR[3] = (80. + 0.025)*CLHEP::mm;
      zTmpsSR[3] += 89.55*CLHEP::mm;
      rTmpsSR[4] = (70.25 + 0.025)*CLHEP::mm;
      zTmpsSR[4] += 81.7*CLHEP::mm;
      G4GenericPolycone *aVolGPCDSp = 
        new G4GenericPolycone(aNStrTmpSp, 0.0, 360.0*CLHEP::degree, 5, &rTmpsSR[0], &zTmpsSR[0]);
      G4LogicalVolume *aVolGCDSp = new G4LogicalVolume(aVolGPCDSp, myAlumIC, aNStrTmpSp);
      G4ThreeVector posTmpCDZero(0., 0., 0.);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmpCDZero, aVolGCDSp, aNStrTmpSp + std::string("_P"),
                                                volMother, false, 1, true);
      const double radRingSpiderSuppICOuter = rTmpsSR[2] + 0.025*CLHEP::mm;
      const double zSpiderSupport = 0.5*(zTmpsSR[2] + zTmpsSR[3]); 
 //
//   The spider support. almost same code as for HornA.  
//   The connecting piece ring to the hangers.. There are three of them, at 120 degrees from each other. 
//  
     std::string nameStrH(header);  nameStrH+= std::string("Spider1Supp");
     G4String nameStr2(nameStrH); nameStr2 += G4String("Riser");
     const double heightRiser = 0.333*in - 0.020*CLHEP::mm;
     const double widthH = 1.5*in; // See drawing 8875.112-MD 363115
     const double thickH = 0.184*2*in; 
     G4Box *aBoxRiser = new G4Box(nameStr2, widthH/2., heightRiser/2.0, thickH/2.0);  
     G4LogicalVolume *pCurrentRiser = 
              new G4LogicalVolume(aBoxRiser, myAlumIC, nameStr2);
    
     G4String nameStr3(nameStrH); nameStr3 += G4String("Hanger");
     const double heightH = radInnerOC - radRingSpiderSuppICOuter - 1.0*CLHEP::mm - heightRiser;
     const double widthH2 = 1.0*in; // 363115 Note: we collapsed both hanger along the horizontal, transverse 
                                // direction. 
     const double thickH2 = 0.031*in; 
     G4Box *aBoxHanger = new G4Box(nameStr3, widthH2/2., heightH/2.0, thickH2/2.0);  
     G4LogicalVolume *pCurrentHanger = 
          new G4LogicalVolume(aBoxHanger, myAlumIC, nameStr3);
  
     G4ThreeVector posTmp(0., 0., zSpiderSupport); 
  
     for (int iRot=0; iRot != 3; iRot++) {
       std::ostringstream rnStrStr; rnStrStr << "_" << (iRot+1);
       G4String rnStr(rnStrStr.str());
  // Same Z position as above... 
       G4RotationMatrix * rMatPr = 0;
       if (iRot == 1) {
        rMatPr = new G4RotationMatrix; 
        rMatPr->rotateZ(2.0*M_PI/3.);
       } else if (iRot == 2) {
        rMatPr = new G4RotationMatrix; 
        rMatPr->rotateZ(-2.0*M_PI/3.);
      }
    
      const double dHRiser = radRingSpiderSuppICOuter + 0.010*CLHEP::mm + heightRiser/2.;
      posTmp[0] = 0.;  posTmp[1] = dHRiser;
      if (iRot != 0) {
        posTmp[0] = dHRiser*rMatPr->xy();
        posTmp[1] = dHRiser*rMatPr->yy();
      }
      if (iRot == 0) { 
         new G4PVPlacement(rMatPr, posTmp, pCurrentRiser, nameStr2 + std::string("_P") + rnStr, 
  		     volMother, false, iRot, fCheckVolumeOverLapWC);
      } else {
         new G4PVPlacement(G4Transform3D(*rMatPr, posTmp), pCurrentRiser, nameStr2 + std::string("_P") + rnStr, 
  		     volMother, false, iRot, true);
      }
// Now the hanger it self 
    
      const double dHHanger = radRingSpiderSuppICOuter + 0.010*CLHEP::mm + 0.5*CLHEP::mm + heightRiser + heightH/2.;
      posTmp[0] = 0.;  posTmp[1] = dHHanger;
      if (iRot != 0) {
        posTmp[0] = dHHanger*rMatPr->xy();
        posTmp[1] = dHHanger*rMatPr->yy();
      }
  // Same Z position as above... 
      if (iRot == 0) { 
         new G4PVPlacement(rMatPr, posTmp, pCurrentHanger, nameStr3 + std::string("_P") + rnStr, 
  		     volMother, false, iRot, fCheckVolumeOverLapWC);    
       } else {
         new G4PVPlacement(G4Transform3D(*rMatPr, posTmp), pCurrentHanger, nameStr3 + std::string("_P") + rnStr, 
  		     volMother, false, iRot, true);
       } 
     } // on the 120 degree symmetry point.
     
     zCoordLocalCurrent += lengthDwnstrCone + 0.025*CLHEP::mm;
   }
   //
   // The last IC part, Downstream cylinder. 
   //
   const double radInner2ndCyl = 204.; // same as RadInnerDownstr... O.K. 
   {
      const double length2ndCylIC = 1078.7;
      const double radInnerOuter2ndCyl = radInner2ndCyl + thickInner; // still 3 mm thick. 
      std::string  aNStrTmp(header); aNStrTmp += std::string("ICCyl1");
      G4Tubs* aVolIC1GT = new G4Tubs(aNStrTmp,  
                              radInner2ndCyl, radInnerOuter2ndCyl, 0.5*length2ndCylIC, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolIC1G = new G4LogicalVolume(aVolIC1GT, myAlumIC, aNStrTmp);
      G4ThreeVector posTmp(0., 0.,  zCoordLocalCurrent + 0.5*length2ndCylIC);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolIC1G, aNStrTmp + std::string("_P"),
                                                volMother, false, 1, true);
      if (fWaterLayerThickInHorns > 1.0e-6) {
        const double length2ndCylICW = length2ndCylIC - 13.0*CLHEP::mm; // we subtract 5 mm to make room for the weld. 
	const double radInner2ndCylW = radInnerOuter2ndCyl + 0.010;
	const double radOuter2ndCylW = radInner2ndCylW + fWaterLayerThickInHorns;
        std::string  aNStrTmpW(aNStrTmp); aNStrTmpW += std::string("Water");
        G4Tubs* aVolIC1GTW = new G4Tubs(aNStrTmpW,  
                              radInner2ndCylW, radOuter2ndCylW, 0.5*length2ndCylICW, 0.0, 360.0*CLHEP::degree); 
        G4LogicalVolume *aVolIC1GW = new G4LogicalVolume(aVolIC1GTW, myWater, aNStrTmpW);
        G4ThreeVector posTmpW(0., 0.,  zCoordLocalCurrent + 0.5*length2ndCylICW + 12.950*CLHEP::mm); // ~ 10 mm without water. 
	// But it is on a bump... 
        new G4PVPlacement((G4RotationMatrix *) 0, posTmpW, aVolIC1GW, aNStrTmpW + std::string("_P"),
                                                volMother, false, 1, true);
      }
      //
      // An other weld.. At the upstream  end of this cylinder..  Make it same as the first, 
      // although we redeclare some variables... (Perhaps in some later version, they will be different) . 
      // Approximation: it is a smooth bulge, total length is 10 mm. We make 7.5 mm.  
      //
      const double lengthSecondWeld = 8.0*CLHEP::mm; // we subtract 5 mm to make room for the weld. 
      const double radInnerWeld = radInnerOuter2ndCyl + 0.010;
      const double radOuterWeld = radInnerWeld + 4.0; // top of the bulge at 198.5, 4.5 mm thick max. 
      std::string  aNStrTmpWeld(aNStrTmp); aNStrTmpWeld += std::string("Weld");
      G4Tubs* aVolIC1GTWe = new G4Tubs(aNStrTmpWeld,  
                              radInnerWeld, radOuterWeld, 0.5*lengthSecondWeld, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolIC1GWe = new G4LogicalVolume(aVolIC1GTWe, myAlumIC, aNStrTmpWeld);
      G4ThreeVector posTmpWeld(0., 0., zCoordLocalCurrent + 4.0*CLHEP::mm + 0.5*lengthSecondWeld);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmpWeld, aVolIC1GWe, aNStrTmpWeld + std::string("_P"),
                                                volMother, false, 1, true);
      zCoordLocalCurrent += length2ndCylIC + 0.025*CLHEP::mm;
    }
    // 
    // The downstream I/O section. Again, adapted from HornA. 
    //
     { 
      const double radInnerDownstrtIO = 33.5*CLHEP::mm; //Direct measurement on Drawing of IC, F10040635
      const double radOuterDownstrtIO = 40.0*CLHEP::mm; 
      const double phiStartInnerDownstrtIO = 0.; // Deduced from parameter p261 of Sketch_000 
      const double yCenterInnerDownstrtIO = radInner2ndCyl + thickInner + radInnerDownstrtIO; 
      const double yCenterOuterDownstrtIO = radInner2ndCyl + radOuterDownstrtIO; 
      const double zCenterDownstrtIO = zCoordLocalCurrent;
      const size_t nSegDownstrIO = 20.;
//    const size_t nSegDownstrIO = 5.;
      const double deltaPhiDownstrIO = (M_PI - phiStartInnerDownstrtIO)/nSegDownstrIO;
    // This section is physically bigger, and is much more exposed to pion than the upstream one, make it more 
      for (size_t kPhi = 0; kPhi != nSegDownstrIO; kPhi++ ) {
        std::ostringstream aNStrStr; aNStrStr << header << "DownstrIOSect" << kPhi; 
        std::string aNStr(aNStrStr.str());
        const double phi0 = phiStartInnerDownstrtIO + kPhi*deltaPhiDownstrIO + 1.0e-5;
        const double phi1 = phi0 + deltaPhiDownstrIO - 2.0e-5;
        zTmps[0] = zCenterDownstrtIO + radInnerDownstrtIO*std::sin(phi0);
        zTmps[1] = zCenterDownstrtIO + radOuterDownstrtIO*std::sin(phi0);
        zTmps[2] = zCenterDownstrtIO + radOuterDownstrtIO*std::sin(phi1);
        zTmps[3] = zCenterDownstrtIO + radInnerDownstrtIO*std::sin(phi1);
        rTmps[0] = yCenterInnerDownstrtIO - radInnerDownstrtIO*std::cos(phi0);
        rTmps[1] = yCenterOuterDownstrtIO - radOuterDownstrtIO*std::cos(phi0);
        rTmps[2] = yCenterOuterDownstrtIO - radOuterDownstrtIO*std::cos(phi1);
        rTmps[3] = yCenterInnerDownstrtIO - radInnerDownstrtIO*std::cos(phi1);
//      std::cerr << " At kPhi " << kPhi << "  Phi0 " << phi0 << "  Phi1 " << phi1 << " rZVector " << std::endl;
//      for (size_t kk=0; kk != 4; kk++) std::cerr << "	  " << rTmps[kk] << "	   " << 
//					  zTmps[kk] << " " << std::endl;
        G4GenericPolycone *aVolGP = new G4GenericPolycone(aNStr, 0.0, 360.0*CLHEP::degree, 4, &rTmps[0], &zTmps[0]);
        G4LogicalVolume *aVolG = new G4LogicalVolume(aVolGP, myAlumIC, aNStr);
        new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolG, aNStr + std::string("_P"),
                                                volMother, false, 1, true);
      }
    }
    //
    // The IC Downstream flange. 
    //
    double zLocalDwnstrICFlange = 0.;
    {
      const double thickDwnstrICFlangeI = 27*CLHEP::mm;  
      const double radOuterICFlI = 343*CLHEP::mm;
      const double radInnerICFlI = 275.*CLHEP::mm; 
      std::string  aNStrTmp(header); aNStrTmp += std::string("ICFlD1");
      G4Tubs* aVolICFlIG = new G4Tubs(aNStrTmp, radInnerICFlI, radOuterICFlI,  
                        0.5*thickDwnstrICFlangeI, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolICFlIGL = new G4LogicalVolume(aVolICFlIG, myAlumOC, aNStrTmp);
      
      zLocalDwnstrICFlange = zCoordLocalCurrent +  0.5*thickDwnstrICFlangeI - 18.0*CLHEP::mm; 
      // Adjusted by hand, wit h~ mm clearance.   
      G4ThreeVector posTmp(0., 0.,  zCoordLocalCurrent -  0.5*thickDwnstrICFlangeI - 5.0*CLHEP::mm);
      // 5 mm is apprixmate.. 
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolICFlIGL, aNStrTmp + std::string("_P"),
                                                 volMother, false, 1, true);
      //
      // One more....
      //
      const double thickDwnstrICFlangeO = 25*CLHEP::mm;  
      const double radInnerICFlO = 343.050*CLHEP::mm;
      const double radOuterICFlO = 395.*CLHEP::mm; 
      std::string  aNStrTmp2(header); aNStrTmp2 += std::string("ICFlD2");
      G4Tubs* aVolICFlOG = new G4Tubs(aNStrTmp2, radInnerICFlO, radOuterICFlO,  
                        0.5*thickDwnstrICFlangeO, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolICFlOGL = new G4LogicalVolume(aVolICFlOG, myAlumOC, aNStrTmp2);
      
      G4ThreeVector posTmp2(0., 0.,  zCoordLocalCurrent -  0.5*thickDwnstrICFlangeO - 5.0*CLHEP::mm);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp2, aVolICFlOGL, aNStrTmp2 + std::string("_P"),
                                                 volMother, false, 1, true);
      std::cerr << " .... Z Position of " << aNStrTmp2 << " = " << posTmp2[2] << " Thickness " 
                                     << thickDwnstrICFlangeO << std::endl;
    }  
    //
    // the Outer conductor. 
    //
    double zLocalOut = 0.;
    {
      const double thickUpstrFlange = 27.0;  // 26.7 + some more for the weld.. 
//      const double thickWeldUpstr = 43.7 - 26.7; 
      const double spacerUstrFlange = 31.5; // distance between the beginning of IC and the flange. 
      const double lengthOC = (3002  - 0.5)*CLHEP::mm; //including the flanges. with 500 microns clearance 
      const double radOuterOC = 416*CLHEP::mm;
      std::string  aNStrTmp(header); aNStrTmp += std::string("OC");
      G4Tubs* aVolOCG = new G4Tubs(aNStrTmp, radInnerOC, radOuterOC, 
                        0.5*lengthOC, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolOCGL = new G4LogicalVolume(aVolOCG, myAlumOC, aNStrTmp);
      zLocalOut = zZeroLocalCoord + spacerUstrFlange + 0.5*lengthOC;
      G4ThreeVector posTmp(0., 0., zZeroLocalCoord + spacerUstrFlange + 0.5*lengthOC);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolOCGL, aNStrTmp + std::string("_P"),
                                                volMother, false, 1, true);
      						
      zLocalOut = posTmp[2] + 0.5*lengthOC;
    //
    // The OC upstream flange 
    //
      const double radInnerOCFl = 416*CLHEP::mm;
      const double radOuterOCFl = 454.*CLHEP::mm; 
      std::string  aNStrTmp2(header); aNStrTmp2 += std::string("OCFlU1");
      G4Tubs* aVolOCFlG = new G4Tubs(aNStrTmp2, radInnerOCFl, radOuterOCFl,  
                        0.5*thickUpstrFlange, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolOCFlGL = new G4LogicalVolume(aVolOCFlG, myAlumOC, aNStrTmp);
      
      G4ThreeVector posTmp2(0., 0., zZeroLocalCoord + spacerUstrFlange + 0.5*thickUpstrFlange);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp2, aVolOCFlGL, aNStrTmp2 + std::string("_P"),
                                                 volMother, false, 1, true);
   
    }
    
    // The OC Downstream flanges. 
    //
    double zLocalDwnstrOCFlange = 0.; // to connect to the outer current equalizer section. 
    {
      const double thickDwnstrOCFlangeI = 48*CLHEP::mm;  
      const double radInnerOCFlI = 416.050*CLHEP::mm; // It include the thickness of the OC 
      const double radOuterOCFlI = 465.*CLHEP::mm; 
      std::string  aNStrTmp(header); aNStrTmp += std::string("OCFlD1");
      G4Tubs* aVolOCFlIG = new G4Tubs(aNStrTmp, radInnerOCFlI, radOuterOCFlI,  
                        0.5*thickDwnstrOCFlangeI, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolOCFlIGL = new G4LogicalVolume(aVolOCFlIG, myAlumOC, aNStrTmp);
      zLocalDwnstrOCFlange = zLocalOut - 0.5* thickDwnstrOCFlangeI +  0.5*CLHEP::mm; // Approximate, got to ~ mm
      G4ThreeVector posTmp(0., 0.,  zLocalOut - 0.5* thickDwnstrOCFlangeI - 1.0*CLHEP::mm);
      // 1 mm is apprixomate.. 
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolOCFlIGL, aNStrTmp + std::string("_P"),
                                                 volMother, false, 1, true);
      //
      //  And one more....
      //
      const double thickDwnstrOCFlangeO = 32*CLHEP::mm;
      const double deltaThick = thickDwnstrOCFlangeI -  thickDwnstrOCFlangeO; 
      const double radInnerOCFlO = 465.050*CLHEP::mm;
      const double radOuterOCFlO = 521.*CLHEP::mm; 
      std::string  aNStrTmp2(header); aNStrTmp2 += std::string("OCFlD2");
      G4Tubs* aVolOCFlOG = new G4Tubs(aNStrTmp2, radInnerOCFlO, radOuterOCFlO,  
                        0.5*thickDwnstrOCFlangeO, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolOCFlOGL = new G4LogicalVolume(aVolOCFlOG, myAlumOC, aNStrTmp2);
      
      G4ThreeVector posTmp2(0., 0., zLocalOut - 0.5* thickDwnstrOCFlangeO - deltaThick);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp2, aVolOCFlOGL, aNStrTmp2 + std::string("_P"),
                                                 volMother, false, 1, true);
      zLocalDwnstrOCFlange = posTmp2[2] + thickDwnstrOCFlangeO - 0.5*deltaThick;
      std::cerr << " .... zLocalOut after installation of the OC flanges .. " << zLocalOut << std::endl; 
    }  
    // 
    // The insulator ring  Drawing/part F10060437
    //
    {
      const double thickInsulator = (70.0 - 0.050)*CLHEP::mm;  
      const double radInnerInsul = 401.050*CLHEP::mm; // 50 microns clearance. 
      const double radOuterInsul = 460.0*CLHEP::mm; 
      std::string  aNStrTmp(header); aNStrTmp += std::string("Insul");
      G4Tubs* aVolOCInsulG = new G4Tubs(aNStrTmp, radInnerInsul, radOuterInsul,  
                        0.5*thickInsulator, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolOCInsulGL = new G4LogicalVolume(aVolOCInsulG, myAlumina, aNStrTmp);
      // 
      G4ThreeVector posTmp(0., 0.,  zLocalOut + 0.5*thickInsulator  + 0.025*CLHEP::mm);
      // 1 mm is apprixomate.. 
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolOCInsulGL, aNStrTmp + std::string("_P"),
                                                 volMother, false, 1, true);
    
      zLocalOut += thickInsulator + 0.050*CLHEP::mm; // for the insulator ring. 
    }
    std::cerr << " .... zLocalOut after installation of the insulator ring .. " << zLocalOut << std::endl; 
    // 
    // The Connecting flanges.  Two of them, although they are only one piece in drawing F10060445
    // This piece is holding together the Inne and Outer conductor. 
    //
    {
      const double thickCon1 = 25.*CLHEP::mm;  
      const double thickCon2 = (53. - 0.050)*CLHEP::mm;
      const double deltaThick =  thickCon2 - thickCon1;
      const double radInnerCon1 = 350.05*CLHEP::mm; // 50 microns clearance. 
      const double radOuterCon1 = 395.0*CLHEP::mm; 
      const double radInnerCon2 = radOuterCon1 + 0.050*CLHEP::mm; // 50 microns clearance. 
      const double radOuterCon2 = 461.0*CLHEP::mm; 
      std::string  aNStrTmp1(header); aNStrTmp1 += std::string("Con1");
      G4Tubs* aVolOC1G = new G4Tubs(aNStrTmp1, radInnerCon1, radOuterCon1,  
                        0.5*thickCon1, 0.0, 360.0*CLHEP::degree); 
      std::string  aNStrTmp2(header); aNStrTmp2 += std::string("Con2");
      G4Tubs* aVolOC2G = new G4Tubs(aNStrTmp2, radInnerCon2, radOuterCon2,  
                        0.5*thickCon2, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolOC1GL = new G4LogicalVolume(aVolOC1G, myAlumOC, aNStrTmp1);
      G4LogicalVolume *aVolOC2GL = new G4LogicalVolume(aVolOC2G, myAlumOC, aNStrTmp2);
      
      G4ThreeVector posTmp1(0., 0.,  zLocalOut + 0.5*thickCon1  + 0.025*CLHEP::mm + deltaThick + 14*CLHEP::mm); 
      //
      // 14.0 mm is coming from slightly inexact length of Outer conductor.    
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp1, aVolOC1GL, aNStrTmp1 + std::string("_P"),
                                                 volMother, false, 1, true);
      std::cerr << " Z position of the connecting flange, inner  " << posTmp1[2] << std::endl;					 
      G4ThreeVector posTmp2(0., 0.,  zLocalOut + 0.5*thickCon2  + 0.025*CLHEP::mm + 5.5*CLHEP::mm); 
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp2, aVolOC2GL, aNStrTmp2 + std::string("_P"),
                                                 volMother, false, 1, true);
      std::cerr << " Z position of the connecting flange, outer  " << posTmp2[2] << std::endl;					 
    
    }
    //
    // The current equalizer sections, subsection that are include in the mother volume.  
    // Drawing F10060456.  Start with the IC one. 
    //
    fLengthCurrEqICInMotherHorn2 = 0.5*lengthMother - zLocalDwnstrICFlange - 0.050*CLHEP::mm;
    std::cerr << " ... Installing the current equalizer section for IC , Starting at Z " << 
             zLocalDwnstrICFlange << " (In Horn2 coord sys.),  " << std::endl 
	     << " .....  length of mother " << lengthMother << 
	     " fLengthCurrEqICInMotherHorn2 = " << fLengthCurrEqICInMotherHorn2 << std::endl;
    
     {
      const double thickTub1 = 30.*CLHEP::mm;  
      const double thickTub2 = (fLengthCurrEqICInMotherHorn2)*CLHEP::mm;  
      const double radInnerTub1 = 305.*CLHEP::mm; 
      const double radOuterTub1 = 337.95*CLHEP::mm; 
      const double radInnerTub2 = 338.0; // 50 microns clearance. 
      const double radOuterTub2 = 348.0*CLHEP::mm;
      fRadInnerICCurrEqHorn2 =  radInnerTub2;
      fRadOuterICCurrEqHorn2 =  radOuterTub2;
      std::string  aNStrTmp1(header); aNStrTmp1 += std::string("ICCurrEqFl");
      G4Tubs* aVolOC1G = new G4Tubs(aNStrTmp1, radInnerTub1, radOuterTub1,  
                        0.5*thickTub1, 0.0, 360.0*CLHEP::degree); 
      std::string  aNStrTmp2(header); aNStrTmp2 += std::string("ICCurrEq");
      G4Tubs* aVolOC2G = new G4Tubs(aNStrTmp2, radInnerTub2, radOuterTub2,  
                        0.5*thickTub2, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolOC1GL = new G4LogicalVolume(aVolOC1G, myAlumOC, aNStrTmp1);
      G4LogicalVolume *aVolOC2GL = new G4LogicalVolume(aVolOC2G, myAlumOC, aNStrTmp2);
      
      G4ThreeVector posTmp(0., 0.,  zLocalDwnstrICFlange + 0.5*thickTub1  + 0.025*CLHEP::mm); // ..
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolOC1GL, aNStrTmp1 + std::string("_P"),
                                                 volMother, false, 1, true);
      G4ThreeVector posTmp2(0., 0.,  zLocalDwnstrICFlange + 0.050*CLHEP::mm + 0.5*thickTub2); // ..
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp2, aVolOC2GL, aNStrTmp2 + std::string("_P"),
                                                 volMother, false, 1, true);
    
    }
     //
    // The outer current equalizer sections, subsection that are include in the mother volume.  
    // Drawing F10060469.   
    //
    fLengthCurrEqOCInMotherHorn2 = 0.5*lengthMother - zLocalDwnstrOCFlange - 0.050*CLHEP::mm;
    std::cerr << " ... Installing the current equalizer section for oC , Starting at Z " << 
             zLocalDwnstrOCFlange << " (In Horn2 coord sys.),  " << std::endl 
	     << " .....  length of mother " << lengthMother << 
	     " fLengthCurrEqOCInMotherHorn2 = " << fLengthCurrEqOCInMotherHorn2 << std::endl;
    
     {
      const double thickTub1 = 32.*CLHEP::mm;  
      const double thickTub2 = (fLengthCurrEqOCInMotherHorn2)*CLHEP::mm;  
      const double radInnerTub1 = 480.*CLHEP::mm; 
      const double radOuterTub1 = 510.950*CLHEP::mm; 
      const double radInnerTub2 = 511.0; // 50 microns clearance. 
      const double radOuterTub2 = 521.0*CLHEP::mm;
      fRadInnerOCCurrEqHorn2 =  radInnerTub2;
      fRadOuterOCCurrEqHorn2 =  radOuterTub2;
      std::string  aNStrTmp1(header); aNStrTmp1 += std::string("OCCurrEqFl");
      G4Tubs* aVolOC1G = new G4Tubs(aNStrTmp1, radInnerTub1, radOuterTub1,  
                        0.5*thickTub1, 0.0, 360.0*CLHEP::degree); 
      std::string  aNStrTmp2(header); aNStrTmp2 += std::string("OCCurrEq");
      G4Tubs* aVolOC2G = new G4Tubs(aNStrTmp2, radInnerTub2, radOuterTub2,  
                        0.5*thickTub2, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolOC1GL = new G4LogicalVolume(aVolOC1G, myAlumOC, aNStrTmp1);
      G4LogicalVolume *aVolOC2GL = new G4LogicalVolume(aVolOC2G, myAlumOC, aNStrTmp2);
      
      G4ThreeVector posTmp(0., 0.,  zLocalDwnstrOCFlange + 0.5*thickTub1  + 0.025*CLHEP::mm); // ..
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolOC1GL, aNStrTmp1 + std::string("_P"),
                                                 volMother, false, 1, true);
      G4ThreeVector posTmp2(0., 0.,  zLocalDwnstrOCFlange + 0.050*CLHEP::mm + 0.5*thickTub2); // ..
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp2, aVolOC2GL, aNStrTmp2 + std::string("_P"),
                                                 volMother, false, 1, true);
    
    }
   
    
    return;
}
void LBNEVolumePlacements::PlaceFinalLBNFConceptStripLinesConnectHornB() {
  
    std::string header("LBNFConceptHornBStrpL");
    const LBNEVolumePlacementData *plDatMotherTunnel = this->Find(header, "Tunnel", 
                  "LBNEVolumePlacements::PlaceFinalLBNFConceptStripLinesConnectHornB");
    const LBNEVolumePlacementData *plDatMotherHorn2 = this->Find(header, "LBNFSimpleHorn2Container", 
                  "LBNEVolumePlacements::PlaceFinalLBNFConceptHornB");
	  
    const double lengthHornB = plDatMotherHorn2->fParams[2];
    const double lengthStripZone = 870.25; // Drawing F10060435
    const double lengthStripZoneEff = lengthStripZone - fLengthCurrEqOCInMotherHorn2; // Already placed, see above. 
    const double zPosStripZone = plDatMotherHorn2->fPosition[2] + 0.5*lengthHornB 
                                  + 0.5*lengthStripZoneEff + 0.1*CLHEP::mm;    		  
    G4Material *myAlum = G4Material::GetMaterial("Aluminum");
    G4Material *myAir = G4Material::GetMaterial("Air");
    // A mother volume for convenience of top/down declaration of the geometry. 
    const double halfWidthZone = 561. + 47.5*CLHEP::mm;  // Clearance of 45 + 2.5 mm  , for the container box of rotate olumes 
    const double halfHeightZone = 0.5*(1560. + 0.5*CLHEP::mm);  // set by thetotal height of the strip line system.  
    std::string aNStrTmp1(header); aNStrTmp1 += std::string("Mother");
    G4Box* aVolM = new G4Box(aNStrTmp1, halfWidthZone, halfHeightZone, 0.5*lengthStripZoneEff);  
    G4LogicalVolume *volMotherLoc = new G4LogicalVolume(aVolM, myAir, aNStrTmp1);
    G4ThreeVector posTmpM(0., 0.,  zPosStripZone); // ..
    G4LogicalVolume *volMother = plDatMotherTunnel->fCurrent;
    new G4PVPlacement((G4RotationMatrix *) 0, posTmpM, volMotherLoc, aNStrTmp1 + std::string("_P"),
                                                 volMother, false, 1, true);
    bool doInstallCurrEq = true;
    bool doInstallStrplConn = true;
    bool doInstallStrpl = true;
    //
    // The remaining of the current equalizer sections. 
    //
    const double lengthCurrEqOC = 501.0*mm;
    const double lengthCurrEqOCHere = lengthCurrEqOC - fLengthCurrEqOCInMotherHorn2 - 0.050*CLHEP::mm;
    double zLocalCurrent = -0.5*lengthStripZoneEff + 0.025*CLHEP::mm;    
    std::cerr << " .... zLocalCurrent Before placing Current eq " 
              << zLocalCurrent << " lengthCurrEqOCHere " << lengthCurrEqOCHere << std::endl;
    if (doInstallCurrEq) {
       std::string aNStr1(header); aNStr1 += std::string("OCCurrEq");
       G4Tubs* aVolOC1G = new G4Tubs(aNStr1, fRadInnerOCCurrEqHorn2, fRadOuterOCCurrEqHorn2,  
                        0.5*lengthCurrEqOCHere, 0.0, 360.0*CLHEP::degree); 
       G4LogicalVolume *aVolOC1GL = new G4LogicalVolume(aVolOC1G, myAlum, aNStr1);
       G4ThreeVector posTmp1(0., 0.,  zLocalCurrent+ 0.5*lengthCurrEqOCHere); 
       new G4PVPlacement((G4RotationMatrix *) 0, posTmp1, aVolOC1GL, aNStr1 + std::string("_P"),
                                                volMotherLoc , false, 1, true);
 
       std::string aNStr2(header); aNStr2 += std::string("ICCurrEq");
       G4Tubs* aVolIC2G = new G4Tubs(aNStr2, fRadInnerICCurrEqHorn2, fRadOuterICCurrEqHorn2,  
                        0.5*lengthCurrEqOCHere, 0.0, 360.0*CLHEP::degree); // No typo, length are now the same 
       G4LogicalVolume *aVolIC2GL = new G4LogicalVolume(aVolIC2G, myAlum, aNStr2);
       new G4PVPlacement((G4RotationMatrix *) 0, posTmp1, aVolIC2GL, aNStr2 + std::string("_P"),
                                                volMotherLoc , false, 1, true);
       zLocalCurrent = posTmp1[2] + 0.5*lengthCurrEqOCHere + 0.025*CLHEP::mm;
       std::cerr << " .... zLocalCurrent after placing Current eq " << zLocalCurrent << std::endl;
       //
       // Two flanges.
       // 
       const double thickFlg = 25.0*CLHEP::mm;
       zLocalCurrent -= 0.5*thickFlg; 					
       std::string aNStr3(header); aNStr3 += std::string("OCCurrEqFl");
       G4Tubs* aVolOC3G = new G4Tubs(aNStr3, fRadOuterOCCurrEqHorn2+0.025*CLHEP::mm, 561.*CLHEP::mm,  
                        0.5*thickFlg, 0.0, 360.0*CLHEP::degree); 
       G4LogicalVolume *aVolOC3GL = new G4LogicalVolume(aVolOC3G, myAlum, aNStr3);
       G4ThreeVector posTmp3(0., 0.,  zLocalCurrent); 
       new G4PVPlacement((G4RotationMatrix *) 0, posTmp3, aVolOC3GL, aNStr3 + std::string("_P"),
                                                volMotherLoc , false, 1, true);
 
       std::string aNStr4(header); aNStr4 += std::string("ICCurrEqFl");
       G4Tubs* aVolIC4G = new G4Tubs(aNStr4, fRadOuterICCurrEqHorn2+0.025*CLHEP::mm, 388.*CLHEP::mm,  
                        0.5*thickFlg, 0.0, 360.0*CLHEP::degree); // No typo, length are now the same 
       G4LogicalVolume *aVolIC4GL = new G4LogicalVolume(aVolIC4G, myAlum, aNStr4);
       new G4PVPlacement((G4RotationMatrix *) 0, posTmp3, aVolIC4GL, aNStr4 + std::string("_P"),
                                                volMotherLoc , false, 1, true);
       zLocalCurrent += 0.5*thickFlg  + 0.025*CLHEP::mm;
       std::cerr << " After installing current equal downstream flanges , zLocalCurrent " 
                 << zLocalCurrent << std::endl;
   }
   //
   // The connection stripline to flange of current equalizer. Drawing F10061024
   //
   const double thickConnPlate = 9.52*CLHEP::mm;
   if (doInstallStrplConn) {
     //
     // We two kinds : the flat plate that terminate the sripline, flushed with the dowstream face 
     // of the  OC/IC flange, and, a 90 section of tube, curved section 
     //  
     // First, these flat plates. They have cut corners, which we neglect, however, the total volume is correct
     //
     const double widthConnPlate = 200.0*CLHEP::mm;
     const double heightConnPlateO = 56.875*CLHEP::mm; // the flull value is 58, but the surface 
     const double heightConnPlateI = 48.75*CLHEP::mm; // the flull value is 50, but the surface 
      // taken by the cut corner is 15 x 15 mm sq. 
     std::string aNStr1OO(header); aNStr1OO += std::string("ConnFlatO");
     G4Box* aVol1OOG = new G4Box(aNStr1OO, 0.5*widthConnPlate, 0.5*heightConnPlateO, 0.5*thickConnPlate);   
     G4LogicalVolume *aVol1OOGL = new G4LogicalVolume(aVol1OOG, myAlum, aNStr1OO);
     std::string aNStr1II(header); aNStr1II += std::string("ConnFlatI");
     G4Box* aVol1IIG = new G4Box(aNStr1II, 0.5*widthConnPlate, 0.5*heightConnPlateI, 0.5*thickConnPlate);   
     G4LogicalVolume *aVol1IIGL = new G4LogicalVolume(aVol1IIG, myAlum, aNStr1II);
      const double radInnerCurveConnPlate = 45.0*CLHEP::mm;
     const double radOuterCurveConnPlate = radInnerCurveConnPlate + thickConnPlate + 0.025*CLHEP::mm;
     
     const double radLocConnPlateOC = 0.5*(1122. - heightConnPlateO)*CLHEP::mm;
     const double radLocConnPlateIC = 0.5*(662.3 + heightConnPlateI - 1.5)*CLHEP::mm; // a bit more room for the curved section
     // Trick to get the right dimensions.. 
     const double radLocConnCurvedOC = 0.5*(1005. - 0.050)*CLHEP::mm - 0.5*radOuterCurveConnPlate;
     const double radLocConnCurvedIC = 0.5*(871.42  - radOuterCurveConnPlate + 1.5)*CLHEP::mm; // tight fit, to be adjusted..
     zLocalCurrent += 0.5*thickConnPlate + 0.025*CLHEP::mm;
     std::cerr << " Before installing ConnFlat, zLocalCurrent " << zLocalCurrent << std::endl;
     for (int kPhi=0; kPhi != 4; kPhi++) {
        std::ostringstream phiOCStrStr; phiOCStrStr << (kPhi+1);
        std::ostringstream phiICStrStr; phiICStrStr << (kPhi+5);
        fRotHornBStrpLineConnFlat[kPhi] = new G4RotationMatrix;
	const double anglePhiPlate = (kPhi+1)*M_PI/2. - M_PI/4.; 
	fRotHornBStrpLineConnFlat[kPhi]->rotateZ(anglePhiPlate);
	double xLocalPlateOC = radLocConnPlateOC*std::cos(anglePhiPlate);
	double yLocalPlateOC = radLocConnPlateOC*std::sin(anglePhiPlate);
        G4ThreeVector posTmp1OC(xLocalPlateOC,  yLocalPlateOC, zLocalCurrent); 
        new G4PVPlacement(fRotHornBStrpLineConnFlat[kPhi], posTmp1OC, 
	                     aVol1OOGL, aNStr1OO + phiOCStrStr.str() + std::string("_P"),
                                                volMotherLoc , false, kPhi+1, true);
	double xLocalPlateIC = radLocConnPlateIC*std::cos(anglePhiPlate);
	double yLocalPlateIC = radLocConnPlateIC*std::sin(anglePhiPlate);
        G4ThreeVector posTmp1IC(xLocalPlateIC,  yLocalPlateIC, zLocalCurrent); 
        new G4PVPlacement(fRotHornBStrpLineConnFlat[kPhi], posTmp1IC, 
	                     aVol1IIGL, aNStr1II + phiICStrStr.str() + std::string("_P"),
                                                volMotherLoc , false, kPhi+1, true);
     }
     //
     // Now the curved one. We install first a 1/4 (phi) tube section in a box, the tube is rotated in the box, 
     // and then we place the box 2x2 times around.  The rotations can not be combined, since the origin of 
     // axis of rotation are spatially disctinct. We need to define the 1/4 tube in two distinct quadrant..
     //
     
     std::string aNStr2Q1(header); aNStr2Q1 += std::string("ConnCurvQ1");
     G4Tubs* aVolTQ1G = new G4Tubs(aNStr2Q1, radInnerCurveConnPlate, 
                        radInnerCurveConnPlate + thickConnPlate, 0.5*widthConnPlate, 180.*CLHEP::degree, 90.0*CLHEP::degree);   
     G4LogicalVolume *aVolTQ1GL = new G4LogicalVolume(aVolTQ1G, myAlum, aNStr2Q1);
     std::string aNStr2Q1M(aNStr2Q1); aNStr2Q1M += std::string("M");
     G4Box* aVolTQ1MG = new G4Box(aNStr2Q1M, 
                                0.5*(widthConnPlate + 0.025*CLHEP::mm), 
				0.5*(radOuterCurveConnPlate + 0.025*CLHEP::mm), 
				0.5*(radOuterCurveConnPlate + 0.025*CLHEP::mm));  
     G4LogicalVolume *aVolTQ1MGL = new G4LogicalVolume(aVolTQ1MG, myAir, aNStr2Q1M);
     G4ThreeVector posTmpQ1MOC(0., 0.5*(radOuterCurveConnPlate-0.0125*CLHEP::mm), 
	                             0.5*(radOuterCurveConnPlate-0.0125*CLHEP::mm));
     fRotHornBStrpLineRotY = new G4RotationMatrix();
     fRotHornBStrpLineRotY->rotateY(M_PI/2.);
     new G4PVPlacement(fRotHornBStrpLineRotY, posTmpQ1MOC, 
	                     aVolTQ1GL, aNStr2Q1 + std::string("_P"),
                                               aVolTQ1MGL  , false, 1, true);
//
// 2nd quadrant. 
//    
     std::string aNStr2Q2(header); aNStr2Q2 += std::string("ConnCurvQ2");
     G4Tubs* aVolTQ2G = new G4Tubs(aNStr2Q2, radInnerCurveConnPlate, 
                        radInnerCurveConnPlate + thickConnPlate, 0.5*widthConnPlate, 90.*CLHEP::degree, 90.0*CLHEP::degree);   
     G4LogicalVolume *aVolTQ2GL = new G4LogicalVolume(aVolTQ2G, myAlum, aNStr2Q2);
     std::string aNStr2Q2M(aNStr2Q2); aNStr2Q2M += std::string("M");
     G4Box* aVolTQ2MG = new G4Box(aNStr2Q2M, 
                                0.5*(widthConnPlate + 0.025*CLHEP::mm), 
				0.5*(radOuterCurveConnPlate + 0.025*CLHEP::mm), 
				0.5*(radOuterCurveConnPlate + 0.025*CLHEP::mm));  
     G4LogicalVolume *aVolTQ2MGL = new G4LogicalVolume(aVolTQ2MG, myAir, aNStr2Q2M);
     G4ThreeVector posTmpQ2MOC(0., -0.5*(radOuterCurveConnPlate-0.0125*CLHEP::mm), 
	                             0.5*(radOuterCurveConnPlate-0.0125*CLHEP::mm));
     new G4PVPlacement(fRotHornBStrpLineRotY, posTmpQ2MOC, 
	                     aVolTQ2GL, aNStr2Q1 + std::string("_P"),
                                               aVolTQ2MGL  , false, 1, true);
     
//     zLocalCurrent += radInnerCurveConnPlate - thickConnPlate + 0.025*CLHEP::mm;
     zLocalCurrent += -0.5*thickConnPlate + 0.5*radOuterCurveConnPlate + 0.025*CLHEP::mm;
     std::cerr << " After installing ConnFlat, zLocalCurrent " << zLocalCurrent << std::endl;
     for (int kPhi=0; kPhi != 4; kPhi++) {
     
        std::ostringstream phiOCStrStr; phiOCStrStr << (kPhi+1);
	const double anglePhiCurve = (kPhi + 1)*M_PI/2. - M_PI/4.; // Oriented right (hopefully) 
	double xLocalCurvedOC = radLocConnCurvedOC*std::cos(anglePhiCurve);
	double yLocalCurvedOC = radLocConnCurvedOC*std::sin(anglePhiCurve);
        G4ThreeVector posTmp1OC(xLocalCurvedOC,  yLocalCurvedOC, zLocalCurrent);
	if ((kPhi == 0) || (kPhi ==2)) {
           new G4PVPlacement(fRotHornBStrpLineConnFlat[kPhi], posTmp1OC, 
	                     aVolTQ1MGL, aNStr2Q1M + phiOCStrStr.str() + std::string("_P"),
                                                volMotherLoc , false, kPhi + 1, true);
	} else { 
	
           new G4PVPlacement(fRotHornBStrpLineConnFlat[kPhi], posTmp1OC, 
	                     aVolTQ2MGL, aNStr2Q2M + phiOCStrStr.str() + std::string("_P"),
                                                volMotherLoc , false, kPhi + 1, true);
	
	}
						
    }
     
     for (int kPhi=0; kPhi != 4; kPhi++) {
     
        std::ostringstream phiICStrStr; phiICStrStr << (kPhi+5);
	const double anglePhiCurve = (kPhi + 1)*M_PI/2. - M_PI/4.; // Oriented right (hopefully) 
	double xLocalCurvedIC = radLocConnCurvedIC*std::cos(anglePhiCurve);
	double yLocalCurvedIC = radLocConnCurvedIC*std::sin(anglePhiCurve);
        G4ThreeVector posTmp1IC(xLocalCurvedIC,  yLocalCurvedIC, zLocalCurrent);
	if ((kPhi == 0) || (kPhi ==2)) {
           new G4PVPlacement(fRotHornBStrpLineConnFlat[kPhi], posTmp1IC, 
	                     aVolTQ2MGL, aNStr2Q2M + phiICStrStr.str() + std::string("_P"),
                                                volMotherLoc , false, kPhi + 1, true);
	} else {
           new G4PVPlacement(fRotHornBStrpLineConnFlat[kPhi], posTmp1IC, 
	                     aVolTQ1MGL, aNStr2Q1M + phiICStrStr.str() + std::string("_P"),
                                                volMotherLoc , false, kPhi + 1, true);
	}
    }
    zLocalCurrent += 0.5*radOuterCurveConnPlate + 0.025*CLHEP::mm;
  }
   
   std::cerr << " Before installing 45 degree stripline plates, zLocalCurrent " << zLocalCurrent << std::endl;
   if (doInstallStrpl) {
     //
     // We start with the 45 (+- 90, +180) degree plate that are oriented along the beam direction. 
     // Same roration matrices as the connector plates. 
     // 
     const double length45Deg = 275.0*CLHEP::mm;
     const double width45Deg = 200*CLHEP::mm; 
     std::string aNStr45D(header); aNStr45D += std::string("45D");
     G4Box* aVol45DG = new G4Box(aNStr45D, 0.5*width45Deg, 0.5*thickConnPlate, 0.5*length45Deg);   
     G4LogicalVolume *aVol45DGL = new G4LogicalVolume(aVol45DG, myAlum, aNStr45D);
     const double radLoc45DegOC = 0.5*896.82*CLHEP::mm + 0.5*thickConnPlate;
     const double radLoc45DegIC = 0.5*871.45*CLHEP::mm - 0.5*thickConnPlate;
     zLocalCurrent += 0.5*length45Deg + 0.025*CLHEP::mm;
     std::cerr << " Before installing 45 degree stripline section, 2nd check, zLocalCurrent " << zLocalCurrent << std::endl;
     for (int kPhi=0; kPhi != 4; kPhi++) {
        std::ostringstream phiOCStrStr; phiOCStrStr << (kPhi+1);
        std::ostringstream phiICStrStr; phiICStrStr << (kPhi+5);
	const double anglePhiPlate = (kPhi+1)*M_PI/2. - M_PI/4.; 
	double xLocalPlateOC = radLoc45DegOC*std::cos(anglePhiPlate);
	double yLocalPlateOC = radLoc45DegOC*std::sin(anglePhiPlate);
        G4ThreeVector posTmp1OC(xLocalPlateOC,  yLocalPlateOC, zLocalCurrent); 
        new G4PVPlacement(fRotHornBStrpLineConnFlat[kPhi], posTmp1OC, 
	                     aVol45DGL, aNStr45D + phiOCStrStr.str() + std::string("_P"),
                                                volMotherLoc , false, 1, true);
	double xLocalPlateIC = radLoc45DegIC*std::cos(anglePhiPlate);
	double yLocalPlateIC = radLoc45DegIC*std::sin(anglePhiPlate);
        G4ThreeVector posTmp1IC(xLocalPlateIC,  yLocalPlateIC, zLocalCurrent); 
        new G4PVPlacement(fRotHornBStrpLineConnFlat[kPhi], posTmp1IC, 
	                     aVol45DGL, aNStr45D + phiICStrStr.str() + std::string("_P"),
                                                volMotherLoc , false, 1, true);
     }
     //
     // We move further downstream. This time, we simplify quite a bit.  The 45/2 bends that are up down 
     // neglected, instead, we just extend the flat part of the strip at bit longer, such that the mount of material 
     // is almost conserved.  No rotation.. Note: we are moving further radially...  
     //
     const double lengthLateral = 200.0*CLHEP::mm;
     const double widthLateral = 195*CLHEP::mm; //Approximate... Total length including arcs is ~242, 
          //   but some of it will go to the vertical 
     const double widthTopConn = 98.43*CLHEP::mm;
     std::string aNStrLat(header); aNStrLat += std::string("Lat");
     G4Box* aVolLatG = new G4Box(aNStrLat, 0.5*widthLateral, 0.5*thickConnPlate, 0.5*lengthLateral);   
     G4LogicalVolume *aVolLatGL = new G4LogicalVolume(aVolLatG, myAlum, aNStrLat);
     const double xLocalLatOC = 0.5*widthTopConn + 0.5*widthLateral;
     const double yLocalLatOC = 0.5*814. + 0.5*thickConnPlate;
     G4ThreeVector posLatOC(xLocalLatOC,  yLocalLatOC, zLocalCurrent); 
     new G4PVPlacement((G4RotationMatrix*) 0, posLatOC, 
	                     aVolLatGL, aNStrLat + std::string("OCTopR_P"),
                                                volMotherLoc , false, 1, true);
     posLatOC[0] *= -1.;					
     new G4PVPlacement((G4RotationMatrix*) 0, posLatOC, 
	                     aVolLatGL, aNStrLat + std::string("OCTopL_P"),
                                                volMotherLoc , false, 2, true);
     posLatOC[1] *= -1.;					
     posLatOC[0] *= -1.;					
     new G4PVPlacement((G4RotationMatrix*) 0, posLatOC, 
	                     aVolLatGL, aNStrLat + std::string("OCBotL_P"),
                                                volMotherLoc , false, 3, true);
     posLatOC[0] *= -1.;					
     new G4PVPlacement((G4RotationMatrix*) 0, posLatOC, 
	                     aVolLatGL, aNStrLat + std::string("OCBotR_P"),
                                                volMotherLoc , false, 4, true);
    
     const double xLocalLatIC = 22.2*CLHEP::mm + 0.5*widthLateral;
     const double yLocalLatIC = 0.5*770.5 + 0.5*thickConnPlate;
     G4ThreeVector posLatIC(xLocalLatIC,  yLocalLatIC, zLocalCurrent); 
     new G4PVPlacement((G4RotationMatrix*) 0, posLatIC, 
	                     aVolLatGL, aNStrLat + std::string("ICTopR_P"),
                                                volMotherLoc , false, 5, true);
     posLatIC[0] *= -1.;					
     new G4PVPlacement((G4RotationMatrix*) 0, posLatIC, 
	                     aVolLatGL, aNStrLat + std::string("ICTopL_P"),
                                                volMotherLoc , false, 6, true);
    
     posLatIC[0] *= -1.;					
     posLatIC[1] *= -1.;					
     new G4PVPlacement((G4RotationMatrix*) 0, posLatIC, 
	                     aVolLatGL, aNStrLat + std::string("ICBotR_P"),
                                                volMotherLoc , false, 7, true);
     posLatIC[0] *= -1.;					
     new G4PVPlacement((G4RotationMatrix*) 0, posLatIC, 
	                     aVolLatGL, aNStrLat + std::string("ICBotL_P"),
                                                volMotherLoc , false, 8, true);
    //
    // 8 vertical slabs.  All same height. 
    //
    const double heightLateral = 230.*CLHEP::mm; //Approximate... Include some of the length above and 
    // and below the top/bottom connector plates. 
     std::string aNStrVert(header); aNStrVert += std::string("Vert");
     G4Box* aVolVertG = new G4Box(aNStrVert, 0.5*thickConnPlate, 0.5*heightLateral, 0.5*lengthLateral);   
     G4LogicalVolume *aVolVertGL = new G4LogicalVolume(aVolVertG, myAlum, aNStrVert);
     const double xLocalVertOC = 0.5*98.425*CLHEP::mm - 0.5*thickConnPlate;
     const double xLocalVertIC = 0.5*54.*CLHEP::mm - 0.5*thickConnPlate;
     const double yLocalVertAll = 0.5*1282 - 0.5*heightLateral + 10.0*CLHEP::mm; //literally cutting corners a bit. 
     G4ThreeVector posVertOC(xLocalVertOC,  yLocalVertAll, zLocalCurrent); 
     new G4PVPlacement((G4RotationMatrix*) 0, posVertOC, 
	                     aVolVertGL, aNStrVert + std::string("OCTopR_P"),
                                                volMotherLoc , false, 1, true);
     posVertOC[0] *= -1.0;
     new G4PVPlacement((G4RotationMatrix*) 0, posVertOC, 
	                     aVolVertGL, aNStrVert + std::string("OCTopL_P"),
                                                volMotherLoc , false, 2, true);
     posVertOC[1] *= -1.0;
     posVertOC[0] *= -1.0;
     new G4PVPlacement((G4RotationMatrix*) 0, posVertOC, 
	                     aVolVertGL, aNStrVert + std::string("OCBotR_P"),
                                                volMotherLoc , false, 3, true);
     posVertOC[0] *= -1.0;
     new G4PVPlacement((G4RotationMatrix*) 0, posVertOC, 
	                     aVolVertGL, aNStrVert + std::string("OCBotL_P"),
                                                volMotherLoc , false, 4, true);
						
     G4ThreeVector posVertIC(xLocalVertIC,  yLocalVertAll, zLocalCurrent); 
     new G4PVPlacement((G4RotationMatrix*) 0, posVertIC, 
	                     aVolVertGL, aNStrVert + std::string("ICTopR_P"),
                                                volMotherLoc , false, 5, true);
     posVertIC[0] *= -1.0;
     new G4PVPlacement((G4RotationMatrix*) 0, posVertIC, 
	                     aVolVertGL, aNStrVert + std::string("ICTopL_P"),
                                                volMotherLoc , false, 6, true);
     posVertIC[1] *= -1.0;
     posVertIC[0] *= -1.0;
     new G4PVPlacement((G4RotationMatrix*) 0, posVertIC, 
	                     aVolVertGL, aNStrVert + std::string("ICBotR_P"),
                                                volMotherLoc , false, 7, true);
     posVertIC[0] *= -1.0;
     new G4PVPlacement((G4RotationMatrix*) 0, posVertIC, 
	                     aVolVertGL, aNStrVert + std::string("ICBotL_P"),
                                                volMotherLoc , false, 8, true);
     //
     // The jumper block 
     //
     const double widthJumpBlck = 98.5*CLHEP::mm;
     const double heightJumpBlck = 145.0*CLHEP::mm;
     const double lengthJumpBlck = 20.0*CLHEP::mm;
     const double yLocJumpBlck = 0.5*1215.0 - 0.5*heightJumpBlck;
     std::string aNStrJmp(header); aNStrJmp += std::string("JmpB");
     G4Box* aVolJmpG = new G4Box(aNStrJmp, 0.5*widthJumpBlck, 0.5*heightJumpBlck, 0.5*lengthJumpBlck);   
     G4LogicalVolume *aVolJmpGL = new G4LogicalVolume(aVolJmpG, myAlum, aNStrJmp);
     const double offZJmp =  0.5*lengthLateral + 0.5*lengthJumpBlck + 5.0*CLHEP::mm;
     G4ThreeVector posJmpTopFr(0.,  yLocJumpBlck, zLocalCurrent - offZJmp);
     new G4PVPlacement((G4RotationMatrix*) 0, posJmpTopFr, 
	                     aVolJmpGL, aNStrJmp + std::string("TopFr"),
                                                volMotherLoc , false, 1, true);
     G4ThreeVector posJmpTopBck(0.,  yLocJumpBlck, zLocalCurrent + offZJmp); 
     new G4PVPlacement((G4RotationMatrix*) 0, posJmpTopBck, 
	                     aVolJmpGL, aNStrJmp + std::string("TopBck"),
                                                volMotherLoc , false, 1, true);
     G4ThreeVector posJmpBotFr(0.,  -1.0*yLocJumpBlck, zLocalCurrent - offZJmp); 
     new G4PVPlacement((G4RotationMatrix*) 0, posJmpBotFr, 
	                     aVolJmpGL, aNStrJmp + std::string("BotFr"),
                                                volMotherLoc , false, 1, true);
     G4ThreeVector posJmpBotBck(0.,  -1.0*yLocJumpBlck, zLocalCurrent + offZJmp); 
     new G4PVPlacement((G4RotationMatrix*) 0, posJmpBotBck, 
	                     aVolJmpGL, aNStrJmp + std::string("BotBck"),
                                                volMotherLoc , false, 1, true);
     //
     // good enough for now.. 
     //
     
   }
}
void LBNEVolumePlacements::PlaceFinalLBNFConceptHornC() {

    std::cerr << " LBNEVolumePlacements::PlaceFinalLBNFConceptHornC In progress...Drawing F10061179  " <<std::endl; 
    const double in = 25.4*CLHEP::mm;
    const std::string header("LBNFConceptHornC");
    const LBNEVolumePlacementData *plDatMother = this->Find(header, "LBNFSimpleHorn3Container", 
                  "LBNEVolumePlacements::PlaceFinalLBNFConceptHornC");
    G4LogicalVolume *volMother = plDatMother->fCurrent;
    const double lengthMother=plDatMother->fParams[2];
    const double zShiftMotherCoords =  0.005*CLHEP::mm; // We have little room in this case.. 
    const size_t nSegUpstrIO = 20;
    const double distUpstreamToBeginIC = (39.5 + 0.0500)*CLHEP::mm; //  250 microns clearance.. 
    const double zStartUpstrIOC = -0.5*lengthMother + 0.015*CLHEP::mm; // small clearance, 
    const double deltaPhiUpstrIO = M_PI/nSegUpstrIO;
    const double radOuterUpstIO = 39.5*CLHEP::mm; // 
    const double radInnerUpstIO = 32.5*CLHEP::mm; // Drawing F10061161 accurate to 500 microns  
    const double thickUpstrICFlangeTr = 14.8*CLHEP::mm;  
    // The volume associated with thickUpstrICFlangeTr  is curved.. 
    const double radInnerInner = 398.0*CLHEP::mm;
    const double thickInner = 4.0*CLHEP::mm;
    const double zZeroLocalCoord = -0.5*lengthMother + distUpstreamToBeginIC + 0.010*CLHEP::mm;
    const double radInnerOC = 643.0*CLHEP::mm;
    std::cerr << " .....Mother Volume name " << volMother->GetName() 
              << "  zShiftMother " << zShiftMotherCoords << " distUpstreamToBeginIC " 
	      << distUpstreamToBeginIC << " zZeroLocalCoords " << zZeroLocalCoord << std::endl;
    
    std::vector<double> zTmps(10, 0.); std::vector<double> rTmps(10, 0.); // more room for later
    G4ThreeVector zeroC(0., 0., 0.);
    G4Material *myAlumina = G4Material::GetMaterial("Alumina");      
    G4Material *myAlumIC = G4Material::GetMaterial(fHorn3InnerCondMat.c_str());
    G4Material *myAlumOC = G4Material::GetMaterial(fHorn3AllCondMat.c_str());
    if (fHorn3AllCondMat.find("Alum") != std::string::npos) 
       myAlumina = G4Material::GetMaterial(fHorn3AllCondMat.c_str()); 
    G4Material *myWater = 0;
    if (fWaterLayerThickInHorns > 1.0e-6) myWater = G4Material::GetMaterial("Water");

    for (size_t kPhi = 0; kPhi != nSegUpstrIO; kPhi++ ) {
      std::ostringstream aNStrStr; aNStrStr <<  header << "UpstrIOSect" << kPhi; 
      std::string aNStr(aNStrStr.str());
      const double phi0 = kPhi*deltaPhiUpstrIO + 1.0e-5;
      const double phi1 = phi0 + deltaPhiUpstrIO - 2.0e-5;
      zTmps[0] = zStartUpstrIOC + radOuterUpstIO - radOuterUpstIO*std::sin(phi1);
      zTmps[1] = zStartUpstrIOC + radOuterUpstIO  - radOuterUpstIO*std::sin(phi0);
      zTmps[2] = zStartUpstrIOC + radOuterUpstIO  - radInnerUpstIO*std::sin(phi0);
      zTmps[3] = zStartUpstrIOC + radOuterUpstIO  - radInnerUpstIO*std::sin(phi1);
      rTmps[0] = radInnerInner + radOuterUpstIO - radOuterUpstIO*std::cos(phi1);
      rTmps[1] = radInnerInner + radOuterUpstIO - radOuterUpstIO*std::cos(phi0);
      rTmps[2] = radInnerInner + thickInner + radInnerUpstIO - radInnerUpstIO*std::cos(phi0);
      rTmps[3] = radInnerInner + thickInner + radInnerUpstIO - radInnerUpstIO*std::cos(phi1);
//      std::cerr << " At kPhi " << kPhi << "  Phi0 " << phi0 << "  Phi1 " << phi1 << " rZVector " << std::endl;
//      for (size_t kk=0; kk != 4; kk++) std::cerr << "     " << rTmps[kk] << "      " << 
//                                          zTmps[kk] << " " << std::endl;
      G4GenericPolycone *aVolGP = new G4GenericPolycone(aNStr, 0.0, 360.0*CLHEP::degree, 4, &rTmps[0], &zTmps[0]);
      G4LogicalVolume *aVolG = new G4LogicalVolume(aVolGP, myAlumIC, aNStr);
      new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolG, aNStr + std::string("_P"),
                                                volMother, false, 1, true);
    }
    //
    // The IC Upstream Out transition flange, nicely curved in the real model... We approximate 
    //
    const double radOuterICFlTr = 477.*CLHEP::mm; 
    const double radInnerICFlTr = radOuterICFlTr - 13.5*CLHEP::mm;
    {
      std::string  aNStrTmp(header); aNStrTmp += std::string("ICFlUTr");
      G4Tubs* aVolICFlG = new G4Tubs(aNStrTmp, radInnerICFlTr, radOuterICFlTr,  
                        0.5*thickUpstrICFlangeTr, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolICFlGL = new G4LogicalVolume(aVolICFlG, myAlumIC, aNStrTmp);
      
      G4ThreeVector posTmp(0., 0., zZeroLocalCoord + 0.5*thickUpstrICFlangeTr + 5.05*CLHEP::mm);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolICFlGL, aNStrTmp + std::string("_P"),
                                                volMother, false, 1, true);
    }
    
      
     //
    // The IC Upstream Out flange. 
    //
    {
      const double thickUpstrICFlange = 20.0*CLHEP::mm;  
      const double radOuterICFl = (588 - 0.050)*CLHEP::mm;
      const double radInnerICFl = radInnerICFlTr + 5.0*CLHEP::mm; // Approximate.. 
      std::string  aNStrTmp(header); aNStrTmp += std::string("ICFlU");
      G4Tubs* aVolICFlG = new G4Tubs(aNStrTmp, radInnerICFl, radOuterICFl,  
                        0.5*thickUpstrICFlange, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolICFlGL = new G4LogicalVolume(aVolICFlG, myAlumIC, aNStrTmp);
      
      G4ThreeVector posTmp(0., 0., zZeroLocalCoord + 45.0*CLHEP::mm
                                   - 0.5*thickUpstrICFlange -0.0125*CLHEP::mm);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolICFlGL, aNStrTmp + std::string("_P"),
                                                volMother, false, 1, true);
    }
    //
    //
    // The inner conductor per-se.  
    // We differ from hornB here, implement the whole thing as a Polycone.
    //
    double zEndOfIC = 0.;
    { 
      size_t numPtsRinThickZ = fHornsPolyListRinThickZVects[2].size();
      size_t numPtsIC = 2*(numPtsRinThickZ-4); 
      // First point skipped, last 2 points are for the  IOC transition, downstream. 
      std::vector<double> zc(numPtsIC);  
      std::vector<double> rc(numPtsIC);
      std::vector<G4ThreeVector>::const_iterator iRZPtr = fHornsPolyListRinThickZVects[2].begin();
      iRZPtr++; iRZPtr++; // Skip the first two. 
      for (size_t iPt = 0; iPt != numPtsIC; iPt++) {
        if (iPt < numPtsIC/2) { 
          zc[iPt] = -0.5*lengthMother + iRZPtr->z() + 0.025*CLHEP::mm; // one mm offset for this point. 
	  rc[iPt] = iRZPtr->x();
	} else {
	  size_t iPtBack = numPtsIC - iPt -1;
          zc[iPt] = zc[iPtBack];
	  rc[iPt] = rc[iPtBack] + thickInner;
	}
        iRZPtr++;
      }
      zEndOfIC = zc[numPtsIC/2 - 1];
//      std::cerr << " Dump of the IC Polygon .... zEndOfIC  " << zEndOfIC << " From start of IC " << 
//                      zEndOfIC - zZeroLocalCoord << std::endl;
//      for (size_t k=0; k != rc.size(); k++) {
//        std::cerr << " " << k << " " << zc[k] << "  " << zc[k] - zZeroLocalCoord << " " << rc[k] << std::endl;
//      }
      std::string  aNStrTmp(header); aNStrTmp += std::string("ICPoly");
      G4GenericPolycone *aVolGP = 
        new G4GenericPolycone(aNStrTmp, 0.0, 360.0*CLHEP::degree, numPtsIC, &rc[0], &zc[0]);
      G4LogicalVolume *aVolG = new G4LogicalVolume(aVolGP, myAlumIC, aNStrTmp);
      new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolG, aNStrTmp + std::string("_P"),
                                                volMother, false, 1, true);
            
    }
    //
    // The water layers 
    //
    if (fWaterLayerThickInHorns > 1.0e-6*CLHEP::mm) { 
      const double radInnerUW1 = radInnerInner + thickInner + 0.025*CLHEP::mm;
      const double radOuterUW1 = radInnerUW1 + fWaterLayerThickInHorns;
      const double lengthUW1 = (891.80 - 0.100)*CLHEP::mm;
      std::string  aNStrUW1(header); aNStrUW1 += std::string("ICU1Water");
      G4Tubs* aVolUW1 = new G4Tubs(aNStrUW1, radInnerUW1, radOuterUW1, 0.5*lengthUW1, 0., 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolUW1L = new G4LogicalVolume(aVolUW1, myWater, aNStrUW1);
      G4ThreeVector posUW1(0., 0., zZeroLocalCoord + 0.5*lengthUW1 + 0.025);
      new G4PVPlacement((G4RotationMatrix *) 0, posUW1, aVolUW1L, aNStrUW1 + std::string("_P"),
                                                volMother, false, 1, true);
      //
      // we skip over the weld. Put a ploycone over a section of IC polycone.  
      //
       size_t numPtsUW2 = 2*(3+fLBNFOptimConceptDesignHornCNumStepIC[1]+1);
      // a bit dangerous, I am relying on the geometry coded up in 
      // PreparePolyconForConceptHornC
      std::vector<double> zc(numPtsUW2);  
      std::vector<double> rc(numPtsUW2);
      std::vector<G4ThreeVector>::const_iterator iRZPtr = fHornsPolyListRinThickZVects[2].begin();
      iRZPtr++; iRZPtr++; iRZPtr++; // From the geometry of the IC... 
      zc[0] = zZeroLocalCoord + (924 + 3.0)*CLHEP::mm;
      rc[0] = iRZPtr->x() + thickInner + 0.025*CLHEP::mm;
      zc[1] = zZeroLocalCoord + iRZPtr->z() - 0.1*CLHEP::mm;
      std::cerr << " .... First polygonal water layer, 2nd pt, zZeroLocalCoord " 
                << zZeroLocalCoord << " Z local " << zc[1] << " Z IC pre " << iRZPtr->z() << std::endl;
      rc[1] = rc[0];
      for (size_t iPtUW2 = 2; iPtUW2 != numPtsUW2/2-1; iPtUW2++) {
        zc[iPtUW2] = -0.5*lengthMother + iRZPtr->z() + 0.025*CLHEP::mm;
	rc[iPtUW2] = iRZPtr->x() + thickInner + 0.025*CLHEP::mm;
        iRZPtr++;
      }
      zc[numPtsUW2/2-1] = zZeroLocalCoord + (1321.5  - 0.5)*CLHEP::mm;
      rc[numPtsUW2/2-1] = (131.06 + 0.1)*CLHEP::mm;
      for (size_t iPtUW2 = numPtsUW2/2; iPtUW2 != numPtsUW2; iPtUW2++) {
        size_t iPtUW2R = numPtsUW2 - iPtUW2 -1;
        zc[iPtUW2] = zc[iPtUW2R];
	rc[iPtUW2] = rc[iPtUW2R] + fWaterLayerThickInHorns ;
      }
      std::string  aNStrUW2(header); aNStrUW2 += std::string("ICU2Water");
//      std::cerr << " Dump of the upstream Water Polygon ICU2Water " << std::endl;
//      for (size_t k=0; k != rc.size(); k++) {
//        std::cerr << " " << k << " " << zc[k] << "  " << zc[k] - zZeroLocalCoord << " " << rc[k] << std::endl;
//      }
      G4GenericPolycone *aVolGPUW2 = 
        new G4GenericPolycone(aNStrUW2, 0.0, 360.0*CLHEP::degree, numPtsUW2, &rc[0], &zc[0]);
      G4LogicalVolume *aVolGUW2L = new G4LogicalVolume(aVolGPUW2, myAlumIC, aNStrUW2);
      new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolGUW2L , aNStrUW2 + std::string("_P"),
                                                volMother, false, 1, true);
      //
      // We skip the spider support, Put a ploycone over a section of IC polycone. up to the downstream weld 
      //     
      size_t numPtsCW0 = 2*(1 + fLBNFOptimConceptDesignHornCNumStepIC[3] 
                             + fLBNFOptimConceptDesignHornCNumStepIC[4]
			     + fLBNFOptimConceptDesignHornCNumStepIC[5]
			     + fLBNFOptimConceptDesignHornCNumStepIC[6] 
			     + fLBNFOptimConceptDesignHornCNumStepIC[7] + 2);
      zc.resize(numPtsCW0);  
      rc.resize(numPtsCW0);
      iRZPtr = fHornsPolyListRinThickZVects[2].begin();
      for (size_t k=0; k!= 4 + fLBNFOptimConceptDesignHornCNumStepIC[1]; k++) iRZPtr++;
      // Again, if the IC description changes, this be must re-adjusted. (the 3 in the line above). 
      zc[0] = zZeroLocalCoord + (1352.21 + 0.1)*CLHEP::mm;
      rc[0] = (107.0 + 0.025)*CLHEP::mm;
      for (size_t iPtCW0 = 1; iPtCW0 != numPtsCW0/2-1; iPtCW0++) {
        zc[iPtCW0] = -0.5*lengthMother + iRZPtr->z() + 0.025*CLHEP::mm;
	rc[iPtCW0] = iRZPtr->x() + thickInner + 0.025*CLHEP::mm;
        iRZPtr++;
      }
      zc[numPtsCW0/2-1] = zZeroLocalCoord + (1711.77  - 0.1)*CLHEP::mm;
      rc[numPtsCW0/2-1] = 310.0*CLHEP::mm + thickInner + 0.025*CLHEP::mm; // return back loop 
      for (size_t iPtCW0 = numPtsCW0/2; iPtCW0 != numPtsCW0; iPtCW0++) {
        size_t iPtCW0R = numPtsCW0 - iPtCW0 -1;
        zc[iPtCW0] = zc[iPtCW0R];
	rc[iPtCW0] = rc[iPtCW0R] + fWaterLayerThickInHorns ;
      }
//      std::cerr << " Dump of the upstream Water Polygon ICC0Water " << std::endl;
//      for (size_t k=0; k != rc.size(); k++) {
//        std::cerr << " " << k << " " << zc[k] << "  " << zc[k] - zZeroLocalCoord << " " << rc[k] << std::endl;
//      }
      std::string  aNStrCW0(header); aNStrCW0 += std::string("ICC0Water");
      G4GenericPolycone *aVolGPCW0 = 
        new G4GenericPolycone(aNStrCW0, 0.0, 360.0*CLHEP::degree, numPtsCW0, &rc[0], &zc[0]);
      G4LogicalVolume *aVolGCW0L = new G4LogicalVolume(aVolGPCW0, myAlumIC, aNStrCW0);
      new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolGCW0L, aNStrCW0 + std::string("_P"),
                                                volMother, false, 1, true);
      //
      // Skip the weld again.. 
      // 					
      const double radInnerDW2 = 310.0*CLHEP::mm + thickInner + 0.025*CLHEP::mm;
      const double radOuterDW2 = radInnerDW2 + fWaterLayerThickInHorns;
      const double lengthDW2 = (952.0 - 0.100)*CLHEP::mm;
      std::string  aNStrDW2(header); aNStrDW2 += std::string("ICD1Water");
      G4Tubs* aVolDW2 = new G4Tubs(aNStrDW2, radInnerDW2, radOuterDW2, 0.5*lengthDW2, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolDW2L = new G4LogicalVolume(aVolDW2, myWater, aNStrDW2);
      G4ThreeVector posDW2(0., 0., zZeroLocalCoord + 1736.3  +
                                   0.5*lengthDW2 + 0.025*CLHEP::mm);
      new G4PVPlacement((G4RotationMatrix *) 0, posDW2, aVolDW2L, aNStrDW2 + std::string("_P"),
                                                volMother, false, 1, true);
    }
    //
    // The welds, aluminum. 
    //
    {
      const double lengthFirstWeld = 8.0*CLHEP::mm; // we subtract ~5 mm on both sides..  
      const double radInnerWeld = radInnerInner + thickInner + 0.010;
      const double radOuterWeld = radInnerWeld + 4.0; // top of the bulge at 198.5, 4.5 mm thick max.
      // Approximate.. 
      std::string  aNStrTmpWeld(header); aNStrTmpWeld += std::string("WeldUp");
      G4Tubs* aVolIC0GTWe = new G4Tubs(aNStrTmpWeld,  
                              radInnerWeld, radOuterWeld, 0.5*lengthFirstWeld, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolIC0GWe = new G4LogicalVolume(aVolIC0GTWe, myAlumIC, aNStrTmpWeld);
      G4ThreeVector posTmpWeld(0., 0., zZeroLocalCoord +  908.1*CLHEP::mm);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmpWeld, aVolIC0GWe, aNStrTmpWeld + std::string("_P"),
                                                volMother, false, 1, true);
    }
    {
      const double lengthFirstWeld = 8.0*CLHEP::mm; // we subtract 5 mm to make room for the weld. 
      const double radInnerWeld = 310.0*CLHEP::mm + thickInner + 0.010*CLHEP::mm;
      const double radOuterWeld = radInnerWeld + 4.0; // top of the bulge at 198.5, 4.5 mm thick max. 
      std::string  aNStrTmpWeld(header); aNStrTmpWeld += std::string("WeldDw");
      G4Tubs* aVolIC0GTWe = new G4Tubs(aNStrTmpWeld,  
                              radInnerWeld, radOuterWeld, 0.5*lengthFirstWeld, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolIC0GWe = new G4LogicalVolume(aVolIC0GTWe, myAlumIC, aNStrTmpWeld);
      G4ThreeVector posTmpWeld(0., 0., zZeroLocalCoord  + 1723.0*CLHEP::mm);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmpWeld, aVolIC0GWe, aNStrTmpWeld + std::string("_P"),
                                                volMother, false, 1, true);
    }
    //
    // The spider support.. Again, this is HornC Mostly cloned from HornB, with 
    // geometrical data updated. Fist a polygon 
    //
    double zCoordLocalCurrent = zZeroLocalCoord + (2.0+ 1321.4558)*CLHEP::mm; // minor push of 2 mm. 
    {
      std::string aNStrTmpSp(header);  aNStrTmpSp += std::string("SuppRing");
      std::vector<double> rTmpsSR(6, 0.);
      std::vector<double> zTmpsSR(6, zCoordLocalCurrent);
      rTmpsSR[0] = (131.0641 + 0.025 - 0.1)*CLHEP::mm; // minor adjustements.. 
      rTmpsSR[1] = (130. + 0.025)*CLHEP::mm;
      zTmpsSR[1] += 3.0836*CLHEP::mm;
      rTmpsSR[2] = (130. + 0.025)*CLHEP::mm;
      zTmpsSR[2] += 20.*CLHEP::mm;
      rTmpsSR[3] = (122. + 0.025)*CLHEP::mm;
      zTmpsSR[3] += 22.*CLHEP::mm;
      rTmpsSR[4] = (106.9732 + 0.025 + 0.1)*CLHEP::mm;
      zTmpsSR[4] += 27.77*CLHEP::mm;
      rTmpsSR[5] = (rTmpsSR[0] - 0.0125)*CLHEP::mm;
      G4GenericPolycone *aVolGPCDSp = 
        new G4GenericPolycone(aNStrTmpSp, 0.0, 360.0*CLHEP::degree, 6, &rTmpsSR[0], &zTmpsSR[0]);
      G4LogicalVolume *aVolGCDSp = new G4LogicalVolume(aVolGPCDSp, myAlumIC, aNStrTmpSp);
      G4ThreeVector posTmpCDZero(0., 0., 0.);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmpCDZero, aVolGCDSp, aNStrTmpSp + std::string("_P"),
                                                volMother, false, 1, true);
      const double radRingSpiderSuppICOuter = rTmpsSR[2] + 0.025*CLHEP::mm;
      const double zSpiderSupport = 0.5*(zTmpsSR[1] + zTmpsSR[2]); 
 //
//   The spider support. almost same code as for HornA.  
//   The connecting piece ring to the hangers.. There are three of them, at 120 degrees from each other. 
//  
     std::string nameStrH(header);  nameStrH+= std::string("Spider1Supp");
     G4String nameStr2(nameStrH); nameStr2 += G4String("Riser");
     const double heightRiser = 0.333*in - 0.020*CLHEP::mm;
     const double widthH = 1.5*in; // See drawing 8875.112-MD 363115
     const double thickH = 0.184*2*in; 
     G4Box *aBoxRiser = new G4Box(nameStr2, widthH/2., heightRiser/2.0, thickH/2.0);  
     G4LogicalVolume *pCurrentRiser = 
              new G4LogicalVolume(aBoxRiser, myAlumIC, nameStr2);
    
     G4String nameStr3(nameStrH); nameStr3 += G4String("Hanger");
     const double heightH = radInnerOC - radRingSpiderSuppICOuter - 1.0*CLHEP::mm - heightRiser;
     const double widthH2 = 1.0*in; // 363115 Note: we collapsed both hanger along the horizontal, transverse 
                                // direction. 
     const double thickH2 = 0.031*in; 
     G4Box *aBoxHanger = new G4Box(nameStr3, widthH2/2., heightH/2.0, thickH2/2.0);  
     G4LogicalVolume *pCurrentHanger = 
          new G4LogicalVolume(aBoxHanger, myAlumIC, nameStr3);
  
     std::cerr << " ..... zSpiderSupport " << zSpiderSupport << std::endl;
     G4ThreeVector posTmp(0., 0., zSpiderSupport); 
  
     for (int iRot=0; iRot != 3; iRot++) {
       std::ostringstream rnStrStr; rnStrStr << "_" << (iRot+1);
       G4String rnStr(rnStrStr.str());
  // Same Z position as above... 
       G4RotationMatrix * rMatPr = 0;
       if (iRot == 1) {
        rMatPr = new G4RotationMatrix; 
        rMatPr->rotateZ(2.0*M_PI/3.);
       } else if (iRot == 2) {
        rMatPr = new G4RotationMatrix; 
        rMatPr->rotateZ(-2.0*M_PI/3.);
      }
    
      const double dHRiser = radRingSpiderSuppICOuter + 0.010*CLHEP::mm + heightRiser/2.;
      posTmp[0] = 0.;  posTmp[1] = dHRiser;
      if (iRot != 0) {
        posTmp[0] = dHRiser*rMatPr->xy();
        posTmp[1] = dHRiser*rMatPr->yy();
      }
      if (iRot == 0) { 
         new G4PVPlacement(rMatPr, posTmp, pCurrentRiser, nameStr2 + std::string("_P") + rnStr, 
  		     volMother, false, iRot, fCheckVolumeOverLapWC);
      } else {
         new G4PVPlacement(G4Transform3D(*rMatPr, posTmp), pCurrentRiser, nameStr2 + std::string("_P") + rnStr, 
  		     volMother, false, iRot, true);
      }
// Now the hanger it self 
    
      const double dHHanger = radRingSpiderSuppICOuter + 0.010*CLHEP::mm 
                               + 0.5*CLHEP::mm + heightRiser + heightH/2.;
      posTmp[0] = 0.;  posTmp[1] = dHHanger;
      if (iRot != 0) {
        posTmp[0] = dHHanger*rMatPr->xy();
        posTmp[1] = dHHanger*rMatPr->yy();
      }
  // Same Z position as above... 
      if (iRot == 0) { 
         new G4PVPlacement(rMatPr, posTmp, pCurrentHanger, nameStr3 + std::string("_P") + rnStr, 
  		     volMother, false, iRot, fCheckVolumeOverLapWC);    
       } else {
         new G4PVPlacement(G4Transform3D(*rMatPr, posTmp), pCurrentHanger, nameStr3 + std::string("_P") + rnStr, 
  		     volMother, false, iRot, true);
       } 
     } // on the 120 degree symmetry point.
     
   }
   //
   // The Inner Outer transition region, downstream.. 
   //
     { 
      const double radInnerDownstrtIO = 164.5*CLHEP::mm; //Direct measurement on Drawing of IC, F10061161
      const double radOuterDownstrtIO = 171.5*CLHEP::mm; 
      const double phiStartInnerDownstrtIO = 0.; 
      const double yCenterInnerDownstrtIO = 310.0*CLHEP::mm + thickInner + radInnerDownstrtIO; 
      const double yCenterOuterDownstrtIO = 310.0*CLHEP::mm + radOuterDownstrtIO; 
      const double zCenterDownstrtIO = zEndOfIC + 0.5*CLHEP::mm; // a bit of clearance needed..
      const size_t nSegDownstrIO = 30.;
      const double deltaPhiDownstrIO = (M_PI - phiStartInnerDownstrtIO)/nSegDownstrIO;
    // This section is physically bigger, and is much more exposed to pion than the upstream one, 
    // make it more accurate..
      for (size_t kPhi = 0; kPhi != nSegDownstrIO; kPhi++ ) {
        std::ostringstream aNStrStr; aNStrStr << header << "DownstrIOSect" << kPhi; 
        std::string aNStr(aNStrStr.str());
        const double phi0 = phiStartInnerDownstrtIO + kPhi*deltaPhiDownstrIO + 1.0e-5;
        const double phi1 = phi0 + deltaPhiDownstrIO - 2.0e-5;
        zTmps[0] = zCenterDownstrtIO + radInnerDownstrtIO*std::sin(phi0);
        zTmps[1] = zCenterDownstrtIO + radOuterDownstrtIO*std::sin(phi0);
        zTmps[2] = zCenterDownstrtIO + radOuterDownstrtIO*std::sin(phi1);
        zTmps[3] = zCenterDownstrtIO + radInnerDownstrtIO*std::sin(phi1);
        rTmps[0] = yCenterInnerDownstrtIO - radInnerDownstrtIO*std::cos(phi0);
        rTmps[1] = yCenterOuterDownstrtIO - radOuterDownstrtIO*std::cos(phi0);
        rTmps[2] = yCenterOuterDownstrtIO - radOuterDownstrtIO*std::cos(phi1);
        rTmps[3] = yCenterInnerDownstrtIO - radInnerDownstrtIO*std::cos(phi1);
//        std::cerr << " At kPhi " << kPhi << "  Phi0 " << phi0 << "  Phi1 " << phi1 << " rZVector " << std::endl;
//        for (size_t kk=0; kk != 4; kk++) std::cerr << "	  " << rTmps[kk] << "	   " << 
//					  zTmps[kk] << " " << std::endl;
        G4GenericPolycone *aVolGP = new G4GenericPolycone(aNStr, 0.0, 360.0*CLHEP::degree,
	                                                   4, &rTmps[0], &zTmps[0]);
        G4LogicalVolume *aVolG = new G4LogicalVolume(aVolGP, myAlumIC, aNStr);
        new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolG, aNStr + std::string("_P"),
                                                volMother, false, 1, true);
      }
    }
    //
    // IC IO Flange, downstream.. 
    // 
    {
      const double radOuterICFlDwnTr = (653. + 2.5)*CLHEP::mm; 
      const double radInnerICFlDwnTr = radInnerOC;
      const double thickDwnICFlangeTr = 10.0*CLHEP::mm;  
     
      std::string  aNStrTmp(header); aNStrTmp += std::string("ICFlDTr");
      G4Tubs* aVolICFlTrG = new G4Tubs(aNStrTmp, radInnerICFlDwnTr, radOuterICFlDwnTr,  
                        0.5*thickDwnICFlangeTr, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolICFlTrGL = new G4LogicalVolume(aVolICFlTrG, myAlumIC, aNStrTmp);
      
      G4ThreeVector posTmp(0., 0., zEndOfIC - 0.5*thickDwnICFlangeTr - 0.050*CLHEP::mm);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolICFlTrGL, aNStrTmp + std::string("_P"),
                                                volMother, false, 1, true);
     //
    // The IC Upstream Out flange. 
    //
      const double thickDwnICFlange = 25.0*CLHEP::mm;  
      const double radOuterICFl = (701 - 0.050)*CLHEP::mm;
      const double radInnerICFl = radInnerOC; 
      std::string  aNStrTmp2(header); aNStrTmp2 += std::string("ICFlD");
      G4Tubs* aVolICFlG = new G4Tubs(aNStrTmp2, radInnerICFl, radOuterICFl,  
                        0.5*thickDwnICFlange, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolICFlGL = new G4LogicalVolume(aVolICFlG, myAlumIC, aNStrTmp2);
      
      G4ThreeVector posTmp2(0., 0., 
          zEndOfIC - thickDwnICFlangeTr -0.5*thickDwnICFlange - 0.050*CLHEP::mm);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp2, aVolICFlGL, aNStrTmp2 + std::string("_P"),
                                                volMother, false, 1, true);
    }
    //
    // ------------ O.K., the IC and its content, and IO transitions are complete. 
    //  Moving to the Outer Conductor, three tubes. (body + two flanges.)  
    //
    {
      const double radOuterOC = 668.*CLHEP::mm; 
      const double lengthOCBody = 2461.750 - 0.250*CLHEP::mm; //Too much clearance ??
      
      std::string  aNStrTmpB(header); aNStrTmpB += std::string("OC");
      G4Tubs* aVolOCbG = new G4Tubs(aNStrTmpB, radInnerOC, radOuterOC, 
                        0.5*lengthOCBody, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolOCbGL = new G4LogicalVolume(aVolOCbG, myAlumOC, aNStrTmpB);
      
      G4ThreeVector posTmp(0., 0.,  zZeroLocalCoord + 0.5*lengthOCBody + 158*CLHEP::mm);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolOCbGL, aNStrTmpB + std::string("_P"),
                                                volMother, false, 1, true);
      
      const double radOuterOCFlU2 = 723.38*CLHEP::mm; 
      const double radICOCFlU2 = 595.*CLHEP::mm; // Approximate.  There is curvature. 
      const double lengthOCFlU2 = (25.0 - 0.025)*CLHEP::mm; // needs clearance..  
      
      std::string  aNStrTmpFlU2(header); aNStrTmpFlU2 += std::string("OCFlU2");
      G4Tubs* aVolOCU2G = new G4Tubs(aNStrTmpFlU2, radICOCFlU2, radOuterOCFlU2, 
                        0.5*lengthOCFlU2, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolOCU2GL = new G4LogicalVolume(aVolOCU2G, myAlumOC, aNStrTmpFlU2);
      
      G4ThreeVector posTmpU2(0., 0.,  zZeroLocalCoord + 0.5*lengthOCFlU2 + (133.0 - 0.0125)*CLHEP::mm);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmpU2, aVolOCU2GL, aNStrTmpFlU2 + std::string("_P"),
                                                volMother, false, 1, true);
   
      const double radOuterOCFlU1 = 653.38*CLHEP::mm; 
      const double radICOCFlU1 = 593.75*CLHEP::mm; // Approximate.  There is curvature. 
      const double lengthOCFlU1 = (15.0 - 0.025)*CLHEP::mm; // needs clearance..  
      
      std::string  aNStrTmpFlU1(header); aNStrTmpFlU1 += std::string("OCFlU1");
      G4Tubs* aVolOCU1G = new G4Tubs(aNStrTmpFlU1, radICOCFlU1, radOuterOCFlU1, 
                        0.5*lengthOCFlU1, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolOCU1GL = new G4LogicalVolume(aVolOCU1G, myAlumOC, aNStrTmpFlU1);
      
      G4ThreeVector posTmpU1(0., 0.,  zZeroLocalCoord 
                                         + 0.5*lengthOCFlU1 + (115.0 - 0.030)*CLHEP::mm);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmpU1, aVolOCU1GL, aNStrTmpFlU1 + std::string("_P"),
                                                volMother, false, 1, true);

      const double radOuterOCFlD1 = 697.8*CLHEP::mm; 
      const double radICOCFlD1 = radInnerOC; // Approximate.  There is curvature. 
      const double lengthOCFlD1 = (20.0 - 0.025)*CLHEP::mm; // needs clearance..  
      
      std::string  aNStrTmpFlD1(header); aNStrTmpFlD1 += std::string("OCFlD1");
      G4Tubs* aVolOCD1G = new G4Tubs(aNStrTmpFlD1, radICOCFlD1, radOuterOCFlD1, 
                        0.5*lengthOCFlD1, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolOCD1GL = new G4LogicalVolume(aVolOCD1G, myAlumOC, aNStrTmpFlD1);
      
      G4ThreeVector posTmpD1(0., 0.,  
             zZeroLocalCoord  + lengthOCBody + 0.5*lengthOCFlD1 + 158.1*CLHEP::mm);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmpD1, aVolOCD1GL, aNStrTmpFlD1 + std::string("_P"),
                                                volMother, false, 1, true);
   }
   //
   // The Insulator ring (part F10060693 ) 
   //
   {
      const double radOuterIns = 653.*CLHEP::mm; 
      const double radInnerIns = 594.*CLHEP::mm;
      const double thickIns = 69.0 - 0.060*CLHEP::mm; // cheat a tiny bit.. clearance.  
     
      std::string  aNStrTmp(header); aNStrTmp += std::string("InsulR");
      G4Tubs* aVolInsG = new G4Tubs(aNStrTmp,radInnerIns , radOuterIns,  
                        0.5*thickIns, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolInsGL = new G4LogicalVolume(aVolInsG, myAlumina, aNStrTmp);
      
      G4ThreeVector posTmp(0., 0., zZeroLocalCoord + 0.5*thickIns + (45. + 0.025)*CLHEP::mm);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolInsGL, aNStrTmp + std::string("_P"),
                                                volMother, false, 1, true);
   
   }
   //
   // Connecting IC to OC flange (part 10060712)
   // Although it is a single flange, we split it as two concentric tubs. 
   // of different thickness. 
   {
      const double radOuterIOC1 = 656.*CLHEP::mm; 
      const double radInnerIOC1 = (588.5 + 0.0125)*CLHEP::mm;
      const double radOuterIOC2 = radInnerIOC1 - 0.025*CLHEP::mm; 
      const double radInnerIOC2 = (543. )*CLHEP::mm;
      const double thickIOC1 = (48.- 0.0125)*CLHEP::mm; // cheat a tiny bit.. clearance.  
      const double thickIOC2 = (23.- 0.0125)*CLHEP::mm; // cheat a tiny bit.. clearance.  
     
      std::string  aNStrTmp1(header); aNStrTmp1 += std::string("IOC1");
      G4Tubs* aVolIOC1G = new G4Tubs(aNStrTmp1,radInnerIOC1 , radOuterIOC1,  
                        0.5*thickIOC1, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolIOC1GL = new G4LogicalVolume(aVolIOC1G, myAlumOC, aNStrTmp1);
      
      G4ThreeVector posTmp1(0., 0., 
           zZeroLocalCoord - 0.5*thickIOC1 + 46.*CLHEP::mm - 1.0*mm); // 1 mm offset for mother
	   //  volume.? 
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp1, aVolIOC1GL, aNStrTmp1 + std::string("_P"),
                                                volMother, false, 1, true);
      std::string  aNStrTmp2(header); aNStrTmp2 += std::string("IOC2");
      G4Tubs* aVolIOC2G = new G4Tubs(aNStrTmp2,radInnerIOC2 , radOuterIOC2,  
                        0.5*thickIOC2, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolIOC2GL = new G4LogicalVolume(aVolIOC2G, myAlumOC, aNStrTmp2);
      
      G4ThreeVector posTmp(0., 0., 
           zZeroLocalCoord - 0.5*thickIOC2 + 25.*CLHEP::mm - 1.0*mm);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolIOC2GL, aNStrTmp2 + std::string("_P"),
                                                volMother, false, 1, true);
   
   }
   //
   // The Current Equalizer sections.  At least, the downstream section that fits into
   // the mother volume contain all of the above (in this method) 
   // Implemented as 4 tubes. 
   //
   {
      const double radOuterICEQ1 = 541.5*CLHEP::mm; 
      const double radInnerICEQ1 = 498.5*CLHEP::mm;
      const double radOuterICEQ2 = radOuterICEQ1; 
      const double radInnerICEQ2 = 531.5*CLHEP::mm;
      fRadOuterICCurrEqHornC = radOuterICEQ2;
      fRadInnerICCurrEqHornC = radInnerICEQ2;
      const double thickICEQ1 = (25.- 0.0125)*CLHEP::mm; // cheat a tiny bit.. clearance.  
      const double thickICEQ2 = 
         distUpstreamToBeginIC + 18.- 0.050*CLHEP::mm - thickICEQ1 - 1.0*CLHEP::mm; 
	    // up to the upstream face of the HornC mother volume.  
      std::string  aNStrTmp1(header); aNStrTmp1 += std::string("ICEQFlDw");
      G4Tubs* aVol1G = new G4Tubs(aNStrTmp1,radInnerICEQ1, radOuterICEQ1,  
                        0.5*thickICEQ1, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVol1GL = new G4LogicalVolume(aVol1G, myAlumIC, aNStrTmp1);
      
      G4ThreeVector posTmp1(0., 0., 
           zZeroLocalCoord + 18. - 0.5*thickICEQ1 - 0.0125*CLHEP::mm);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp1, aVol1GL, aNStrTmp1 + std::string("_P"),
                                                volMother, false, 1, true);
 
      std::string  aNStrTmp2(header); aNStrTmp2 += std::string("ICEQbodyDw");
      G4Tubs* aVol2G = new G4Tubs(aNStrTmp2,radInnerICEQ2, radOuterICEQ2,  
                        0.5*thickICEQ2, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVol2GL = new G4LogicalVolume(aVol2G, myAlumIC, aNStrTmp2);
      
      G4ThreeVector posTmp2(0., 0., 
           -0.5*lengthMother + 0.5*thickICEQ2 + 0.0125);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp2, aVol2GL, aNStrTmp2 + std::string("_P"),
                                                volMother, false, 1, true);
      fHorn3ICQLengthIntoHornMother = thickICEQ2;
     //
     // Same for the Outer Current Equalizer section. Part F10060721
     //
      const double radOuterOCEQ1 = 723.*CLHEP::mm; 
      const double radInnerOCEQ1 = 685.*CLHEP::mm;
      const double radOuterOCEQ2 = radOuterOCEQ1;
      fRadOuterOCCurrEqHornC = radOuterOCEQ2;
      const double radInnerOCEQ2 = 713.*CLHEP::mm;
      fRadInnerOCCurrEqHornC = radInnerOCEQ2;
      const double thickOCEQ1 = (25.- 0.0125)*CLHEP::mm; // cheat a tiny bit.. clearance.  
      const double thickOCEQ2 = 
         distUpstreamToBeginIC + 131.- 0.050*CLHEP::mm - thickOCEQ1; 
	    // up to the upstream face of the HornC mother volume.  
      std::string  aNStrTmp3(header); aNStrTmp3 += std::string("OCEQFlDw");
      G4Tubs* aVol3G = new G4Tubs(aNStrTmp3,radInnerOCEQ1, radOuterOCEQ1,  
                        0.5*thickOCEQ1, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVol3GL = new G4LogicalVolume(aVol3G, myAlumOC, aNStrTmp3);
      
      G4ThreeVector posTmp3(0., 0., 
           zZeroLocalCoord + 131. - 0.5*thickOCEQ1 - 0.0125*CLHEP::mm);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp3, aVol3GL, aNStrTmp3 + std::string("_P"),
                                                volMother, false, 1, true);
 
      std::string  aNStrTmp4(header); aNStrTmp4 += std::string("OCEQbodyDw");
      G4Tubs* aVol4G = new G4Tubs(aNStrTmp4,radInnerOCEQ2, radOuterOCEQ2,  
                        0.5*thickOCEQ2, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVol4GL = new G4LogicalVolume(aVol4G, myAlumOC, aNStrTmp4);
      
      G4ThreeVector posTmp4(0., 0., 
           -0.5*lengthMother + 0.5*thickOCEQ2 + 0.0125);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp4, aVol4GL, aNStrTmp4 + std::string("_P"),
                                                volMother, false, 1, true);
      fHorn3OCQLengthIntoHornMother = thickOCEQ2;
      
    } 
    return;
}
void LBNEVolumePlacements::PreparePolyconForConceptHornC() {
//
// The current magnetic field map used the optimized, simple, polycone representation of the 
// inner conductor. We might as well doing it a bit more precisely than for Horn B, since the curved 
// section are a bit longer. If successul, we'll got back to HornB, at a later stage 
//  

     SetUseHornsPolyNumInnerPts(3, 36); /// Obtained by counting the number of instance of 
                                       //  SetUseHornsPolyNumInnerPts
     const double outRadMax = (723.5 + 2.0); // Drawing F10061179.  with 2 mm clearance 
     // Includes the upstream and downstream Inner to Outer transition. 
     // Also (the ~ 2 cm ) the thickness of the downstream flange, and the upstream few cm length of the 
     // current transition sections.  does not includes the downstream section of these. 
     const double distUpstreamToBeginIC = (39.5 + 0.025)*CLHEP::mm;      
     G4ThreeVector v1(outRadMax, 0.05,  0.00);
     SetHornsPolyInnerThreeVect(3, 0, v1);
     const double inRadMin = 398.0; // Inner Inner radius.  Exact, Clearance of 150 microns or so in Horn1PolyM1  
      //  declaration...    See Drawing F10061179
     G4ThreeVector v2(inRadMin,  4.000,  1.00);
     SetHornsPolyInnerThreeVect(3, 1, v2);
     
     G4ThreeVector v2b(inRadMin,  4.000, distUpstreamToBeginIC );
     SetHornsPolyInnerThreeVect(3, 2, v2b);
     
     double zzTmp = 941.13 + distUpstreamToBeginIC; 
     G4ThreeVector v3(inRadMin,  4.0,  zzTmp); // Inner Rad starts increasing. 
     int iNumPt = 3;
     SetHornsPolyInnerThreeVect(3, iNumPt, v3);
     fLBNFOptimConceptDesignHornCNumStepIC[0] = 3;
     //
     // A radial curve., up to a distance off  
     const double distZPtU1 = 59.21*CLHEP::mm;
     const double deltaRU1 = inRadMin - 377.57*CLHEP::mm;
     const double thetaArcU1 = std::atan(deltaRU1/(0.5*distZPtU1));
     const double outRadU1 = distZPtU1/std::sin(thetaArcU1);
     const int numStepU1 = 8; // should be fine enough
     const double thetaStepU1 = thetaArcU1/numStepU1;
     for (int iStepU1 = 0.; iStepU1 != numStepU1; iStepU1++) {
       const double thU1 = thetaStepU1*(iStepU1+1);
       const double rrU1 = inRadMin - outRadU1 * (1.0 - std::cos(thU1));
       const double dzU1 = outRadU1*std::sin(thU1);
       G4ThreeVector vTmpU1(rrU1,  4.0,  zzTmp + dzU1);
       iNumPt++;
       SetHornsPolyInnerThreeVect(3, iNumPt, vTmpU1);
     }
     fLBNFOptimConceptDesignHornCNumStepIC[1] = numStepU1;
     
     zzTmp = 1408.5214 + distUpstreamToBeginIC; ; //Now we go straight to the next intersection.
     const double distZPtU2 = 37*CLHEP::mm; 
     const double inRadMinU2 = 57.8; 
     G4ThreeVector vU1ToU2(inRadMinU2,  4.000, zzTmp); iNumPt++;
     SetHornsPolyInnerThreeVect(3, iNumPt, vU1ToU2);
     fLBNFOptimConceptDesignHornCNumStepIC[2] = 1;
     const double innerRadNeck = 45.0;
     const double deltaRadMinU32 = inRadMinU2 - innerRadNeck;
     const double distZPtU2byHalf = 0.5*distZPtU2;      
     const double thetaArcU2 = std::atan(deltaRadMinU32/(distZPtU2byHalf));
     const int numStepU2 = 6; // should be fine enough 
     const double thetaStepU2 = thetaArcU2/numStepU2;
     const double outRad2 = distZPtU2/std::sin(thetaArcU2);
     double thetaCurrU2 = thetaArcU2;  
     for (int iStepU2 = 0.; iStepU2 != numStepU2; iStepU2++) {
       thetaCurrU2 -= thetaStepU2;
       const double drrU2 = outRad2*(1.0-std::cos(thetaCurrU2));
       const double dzU2 = outRad2*std::sin(thetaCurrU2);
       G4ThreeVector vTmpU2(innerRadNeck + drrU2,  4.0,  zzTmp + distZPtU2 - dzU2);
       iNumPt++;
       SetHornsPolyInnerThreeVect(3, iNumPt, vTmpU2);
     }
      zzTmp += distZPtU2;
     fLBNFOptimConceptDesignHornCNumStepIC[3] = numStepU2;
     //
     // Next we have the Neck. 
     // 
     zzTmp += 27.7109*CLHEP::mm; 
     G4ThreeVector vNeckD(innerRadNeck,  4.000, zzTmp); iNumPt++;
     SetHornsPolyInnerThreeVect(3, iNumPt, vNeckD);
     fLBNFOptimConceptDesignHornCNumStepIC[4] = 1;
     //
     // Neck to downstream cone transition. 
     const double distZPtD1 = 52.99*CLHEP::mm;
     const double innerRadD1 = 76.8478*CLHEP::mm;
     const double deltaInnerRadD1 =  innerRadD1 - innerRadNeck;
//     const double thetaArcD1 = std::atan(deltaInnerRadD1/distZPtD1byHalf);
     // theta is a bit bigger than the other case... refine
     const double outRad3 =  (distZPtD1*distZPtD1 + deltaInnerRadD1*deltaInnerRadD1)/(2.0*deltaInnerRadD1);
     const double thetaArcD1 = std::asin(distZPtD1/outRad3);
     const int numStepD1 = 6; 
     const double thetaStepD1 = thetaArcD1/numStepD1;
     double thetaCurrD1 = 0.;  
     for (int iStepD1 = 0.; iStepD1 != numStepD1; iStepD1++) {
       thetaCurrD1 += thetaStepD1;
       const double drrD1 = outRad3*(1.0-std::cos(thetaCurrD1));
       const double dzD1 = outRad3*std::sin(thetaCurrD1);
       G4ThreeVector vTmpD1(innerRadNeck + drrD1,  4.0,  zzTmp + dzD1);
       iNumPt++;
       SetHornsPolyInnerThreeVect(3, iNumPt, vTmpD1);
     }
     zzTmp += distZPtD1;
     fLBNFOptimConceptDesignHornCNumStepIC[5] = numStepD1;
     //
     // The downstream cone. 
     //
     const double innerRadD2 = 280.2754*CLHEP::mm;
     const double distZPtD2 = 108.09*CLHEP::mm;
     zzTmp += distZPtD2;
     G4ThreeVector vTmpD2(innerRadD2,  4.0,  zzTmp);
     iNumPt++;
     SetHornsPolyInnerThreeVect(3, iNumPt, vTmpD2);
     fLBNFOptimConceptDesignHornCNumStepIC[6] = 1;
     //
     // The last curve section. 
     //
     const double distZPtD3 = 49.453*CLHEP::mm;
     const double distZPtD3byHalf = 0.5*distZPtD3;
     const double innerRadD3 = 310*CLHEP::mm;
     const double deltaInnerRadD3 =  innerRadD3 - innerRadD2;
     const double thetaArcD3 = std::atan(deltaInnerRadD3/distZPtD3byHalf);
     const int numStepD3 = 6; 
     const double thetaStepD3 = thetaArcD3/numStepD3;
     const double outRad5 = distZPtD3/std::sin(thetaArcD3);
     double thetaCurrD3 = thetaArcD3;  
     for (int iStepD3 = 0.; iStepD3 != numStepD3; iStepD3++) {
       thetaCurrD3 -= thetaStepD3;
       const double drrD3 = outRad5*(1.0-std::cos(thetaCurrD3));
       const double dzD3 = outRad5*std::sin(thetaCurrD3);
       G4ThreeVector vTmpD3(innerRadD3 - drrD3,  4.0,  zzTmp + distZPtD3 - dzD3);
       iNumPt++;
       SetHornsPolyInnerThreeVect(3, iNumPt, vTmpD3);
     }
     zzTmp += distZPtD3;
     fLBNFOptimConceptDesignHornCNumStepIC[7] = numStepD3;
     // The downstream tube.. 
     zzTmp += 1007.*CLHEP::mm;
     G4ThreeVector vTmpD5(innerRadD3,  4.0,  zzTmp);
     iNumPt++;
     SetHornsPolyInnerThreeVect(3, iNumPt, vTmpD5);
     // We add a 45 degree section for to the downstream torus 
     
     zzTmp += 181.2*CLHEP::mm; //10 mm clearance... 
     // The downstream tube.. 
     G4ThreeVector vTmpD6(innerRadD3,  4.0,  zzTmp);
     iNumPt++;
     SetHornsPolyInnerThreeVect(3, iNumPt, vTmpD6);
     // Going up to the inner radius of the outer conductor 
     zzTmp += 0.5*CLHEP::mm;
     G4ThreeVector vTmpD7(701.0*CLHEP::mm,  4.0,  zzTmp);
     iNumPt++;
     SetHornsPolyInnerThreeVect(3, iNumPt, vTmpD7);
     fLBNFOptimConceptDesignHornCNumStepIC[8] = 1;
         
     SetHornsPolyOuterRadius(3, outRadMax);
     //
     // Now we print the result... 
     //
//     std::ofstream fOut("./HornCRZ.txt");
//     fOut << " Z ZfIC R " << std::endl;
//     for(std::vector<G4ThreeVector>::const_iterator itD = fHornsPolyListRinThickZVects[2].begin();
//	   itD != fHornsPolyListRinThickZVects[2].end(); itD++) {
//	 fOut << " " << itD->z() << " " << itD->z() - distUpstreamToBeginIC << " " << itD->x() << std::endl;
//     }
//     fOut.close();
     
}
void LBNEVolumePlacements::PlaceFinalLBNFConceptStripLinesConnectHornC() {
  
    bool doInstallCurrEq = true;
    bool doInstallStrplFlange = false;
    bool doInstallStrpltwoArc = true; // these two flags must have opposite values. 
    
    std::string header("LBNFConceptHornCStrpL");
    const LBNEVolumePlacementData *plDatMotherTunnel = this->Find(header, "Tunnel", 
                  "LBNEVolumePlacements::PlaceFinalLBNFConceptStripLinesConnectHornC");
    const LBNEVolumePlacementData *plDatMotherHorn3 = this->Find(header, "LBNFSimpleHorn3Container", 
                  "LBNEVolumePlacements::PlaceFinalLBNFConceptHornB");
	  
    const double lengthHornC = plDatMotherHorn3->fParams[2];
    const double lengthStripZone = 944.; // part F10060928, F10060721, F10060719.
    const double lengthStripZoneEff = lengthStripZone -
                                  fHorn3OCQLengthIntoHornMother ; // Already placed, see above. 
    const double zPosStripZone = plDatMotherHorn3->fPosition[2] - 0.5*lengthHornC 
                                  - 0.5*lengthStripZoneEff - 0.1*CLHEP::mm;    		  
    G4Material *myAlum = G4Material::GetMaterial("Aluminum");
    G4Material *myAir = G4Material::GetMaterial("Air");
    // A mother volume for convenience of top/down declaration of the geometry. 
    const double halfWidthZone = 763. + 15.5*CLHEP::mm;  // Approximate.. Stripline 
     // model dependent.. 
    const double halfHeightZone = 0.5*(1560. + 0.5*CLHEP::mm);  
               // set by thetotal height of the strip line system.  
    std::string aNStrTmp1(header); aNStrTmp1 += std::string("Mother");
    G4Box* aVolM = new G4Box(aNStrTmp1, halfWidthZone, halfHeightZone, 0.5*lengthStripZoneEff);  
    G4LogicalVolume *volMotherLoc = new G4LogicalVolume(aVolM, myAir, aNStrTmp1);
    G4ThreeVector posTmpM(0., 0.,  zPosStripZone); // ..
    G4LogicalVolume *volMother = plDatMotherTunnel->fCurrent;
    new G4PVPlacement((G4RotationMatrix *) 0, posTmpM, volMotherLoc, aNStrTmp1 + std::string("_P"),
                                                 volMother, false, 1, true);
    //
    // The remaining of the current equalizer sections. 
    //
    
    const double lengthCurrEqOC = 578*CLHEP::mm;
    const double lengthCurrEqOCHere = lengthCurrEqOC - fHorn3OCQLengthIntoHornMother - 0.050*CLHEP::mm;
    const double lengthCurrEqIC = 340*CLHEP::mm;
    const double lengthCurrEqICHere = lengthCurrEqIC - fHorn3ICQLengthIntoHornMother - 0.050*CLHEP::mm;
    double zLocalCurrent = 0.5*lengthStripZoneEff - 0.025*CLHEP::mm; // Measure thing from downstream to 
    // to upstream, except for the stip lines themselves.     
    std::cerr << " .... zLocalCurrent Before placing Current eq " 
              << zLocalCurrent << " lengthCurrEqOCHere " << lengthCurrEqOCHere << std::endl;
    if (doInstallCurrEq) {
       std::string aNStr1(header); aNStr1 += std::string("OCCurrEq");
       G4Tubs* aVolOC1G = new G4Tubs(aNStr1, fRadInnerOCCurrEqHornC, fRadOuterOCCurrEqHornC,  
                        0.5*lengthCurrEqOCHere, 0.0, 360.0*CLHEP::degree); 
       G4LogicalVolume *aVolOC1GL = new G4LogicalVolume(aVolOC1G, myAlum, aNStr1);
       G4ThreeVector posTmp1(0., 0.,  zLocalCurrent - 0.5*lengthCurrEqOCHere); 
       new G4PVPlacement((G4RotationMatrix *) 0, posTmp1, aVolOC1GL, aNStr1 + std::string("_P"),
                                                volMotherLoc , false, 1, true);
       
       
       std::string aNStr2(header); aNStr2 += std::string("ICCurrEq");
       G4Tubs* aVolIC2G = new G4Tubs(aNStr2, fRadInnerICCurrEqHornC, fRadOuterICCurrEqHornC,  
                        0.5*lengthCurrEqICHere, 0.0, 360.0*CLHEP::degree); // No typo, length are now the same 
       G4LogicalVolume *aVolIC2GL = new G4LogicalVolume(aVolIC2G, myAlum, aNStr2);
       G4ThreeVector posTmpIC(0., 0., zLocalCurrent - 0.5*lengthCurrEqICHere - 0.050*CLHEP::mm);
       new G4PVPlacement((G4RotationMatrix *) 0, posTmpIC, aVolIC2GL, aNStr2 + std::string("_P"),
                                                volMotherLoc , false, 1, true);
       std::cerr << " .... zLocalCurrent after placing Current eq " << zLocalCurrent << std::endl;
       //
       // Two flanges.
       // 
       const double thickFlg = 25.0*CLHEP::mm;
       zLocalCurrent -= 0.5*thickFlg; 					
       std::string aNStr3(header); aNStr3 += std::string("OCCurrEqFl");
       G4Tubs* aVolOC3G = new G4Tubs(aNStr3, fRadInnerOCCurrEqHornC+0.025*CLHEP::mm, 763.*CLHEP::mm,  
                        0.5*thickFlg, 0.0, 360.0*CLHEP::degree); 
       G4LogicalVolume *aVolOC3GL = new G4LogicalVolume(aVolOC3G, myAlum, aNStr3);
       G4ThreeVector posTmp3(0., 0.,  zLocalCurrent - lengthCurrEqOCHere - 0.050*CLHEP::mm); 
       new G4PVPlacement((G4RotationMatrix *) 0, posTmp3, aVolOC3GL, aNStr3 + std::string("_P"),
                                                volMotherLoc , false, 1, true);
 
       std::string aNStr4(header); aNStr4 += std::string("ICCurrEqFl");
       G4Tubs* aVolIC4G = new G4Tubs(aNStr4, fRadInnerICCurrEqHornC, 581.5*CLHEP::mm,  
                        0.5*thickFlg, 0.0, 360.0*CLHEP::degree); // No typo, length are now the same 
       G4LogicalVolume *aVolIC4GL = new G4LogicalVolume(aVolIC4G, myAlum, aNStr4);
       G4ThreeVector posTmp4(0., 0.,  zLocalCurrent - lengthCurrEqICHere - 0.050*CLHEP::mm); 
       new G4PVPlacement((G4RotationMatrix *) 0, posTmp4, aVolIC4GL, aNStr4 + std::string("_P"),
                                                volMotherLoc , false, 1, true);
       zLocalCurrent += 0.5*thickFlg  + 0.025*CLHEP::mm;
       std::cerr << " After installing current equal downstream flanges , zLocalCurrent " 
                 << zLocalCurrent << std::endl;
   }
   //
   // The connection striplines to flange of current equalizer. Drawing F10060928
   // We heavily model the thing.. Unlike for HornB 
   // Based on a total volume comprise in a radius of 763 mm of 2.1786 10^7 mm^3
   // e-mail from Cory C., July 13 2016.
   //
   const double radOuterStrpl = 763.*CLHEP::mm; 
   const double radInnerStrpl = 468.*CLHEP::mm;
   const double thickStrpl = 19.1*CLHEP::mm; // Volume divide by the annulus surface.  
   if (doInstallStrplFlange) {
   
      std::string  aNStrTmp(header); aNStrTmp += std::string("ConnDisk");
      G4Tubs* aVolG = new G4Tubs(aNStrTmp, radInnerStrpl, radOuterStrpl,  
                        0.5*thickStrpl, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolGL = new G4LogicalVolume(aVolG, myAlum, aNStrTmp);
      
      G4ThreeVector posTmp(0., 0., 225.*CLHEP::mm); // guessed position O.K. within ~20 cm only.
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolGL, aNStrTmp + std::string("_P"),
                                                volMotherLoc, false, 1, true);
   
   }
   if (doInstallStrpltwoArc) {
   
      std::string  aNStrTmpUp(header); aNStrTmpUp += std::string("ConnDiskUp");
      G4Tubs* aVolUpG = new G4Tubs(aNStrTmpUp, radInnerStrpl, radOuterStrpl,  
                        thickStrpl, 45.0*CLHEP::degree, 90.*CLHEP::degree); // twice as thick then above.  
      G4LogicalVolume *aVolUpGL = new G4LogicalVolume(aVolUpG, myAlum, aNStrTmpUp);
      
      G4ThreeVector posTmp(0., 0., -0.5*lengthStripZoneEff + 225.*CLHEP::mm); 
                  // guessed position O.K. within ~20 cm only.
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolUpGL, aNStrTmpUp + std::string("_P"),
                                                volMotherLoc, false, 1, true);
   
       std::string  aNStrTmpDw(header); aNStrTmpDw += std::string("ConnDiskDw");
      G4Tubs* aVolDwG = new G4Tubs(aNStrTmpDw, radInnerStrpl, radOuterStrpl,  
                        thickStrpl, (180.0+45.0)*CLHEP::degree, 90.*CLHEP::degree); 
			  // twice as thick then above.  
      G4LogicalVolume *aVolDwGL = new G4LogicalVolume(aVolDwG, myAlum, aNStrTmpDw);
      
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolDwGL, aNStrTmpDw + std::string("_P"),
                                                volMotherLoc, false, 1, true);
  }
}
