#include "LBNFGeoStandardEngHornB.hh"
#include "LBNFGeoComponentFactory.hh"
#include "LBNFMagFieldHorn.hh"
#include "LBNERunManager.hh"
#include "G4Material.hh"
#include "G4Tubs.hh"
#include "G4Box.hh"
#include "G4GenericPolycone.hh"
#include "G4LogicalVolume.hh"
#include "G4PVPlacement.hh"
#include "G4FieldManager.hh"

#include <iomanip>

LBNFGeoStandardEngHornB::LBNFGeoStandardEngHornB(const G4String& instanceName)
  : LBNFGeoComponent(instanceName) {
  auto& PR = LBNFParameterRegistry::Instance();
  fEnabled=PR.Register<G4bool>(fInstanceName, "Enabled", "", true);
  fWaterLayerThickInHorns=PR.Register<G4double>(fInstanceName,"WaterLayer","mm",1*CLHEP::mm);
}

void LBNFGeoStandardEngHornB::Construct(G4LogicalVolume* motherLV) {
  auto& PR = LBNFParameterRegistry::Instance();
  if (!PR.GetValue<G4bool>(fInstanceName, "Enabled") )
    return;

  G4double offset=15*CLHEP::cm;
  G4double topVolLength=5656.88*CLHEP::mm;
  G4ThreeVector topPos(0, 0, 5664.315* CLHEP::mm-offset);//fine tuned to match old g4lbnf setup
  G4RotationMatrix* topRot=new G4RotationMatrix();
  G4Transform3D nominalPos(*topRot,topPos);
  
  // Box (rather than a cylinder) so that it fits in the chase of the target shield pile,
  // which is 78in wide between the cooling panels
  auto solid = new G4Box(fInstanceName+"Solid", 90*CLHEP::cm, 90*CLHEP::cm, topVolLength/2);
  fTopLV = new G4LogicalVolume(solid, G4Material::GetMaterial("Air"), fInstanceName);
  // fTopLV is placed in motherLV at the end of this function, once the cross hair
  // positions which define the misalignment pivot point are known

  // Configure stripline variables
  PR.SetValue<G4bool>(fInstanceName+"Stripline","IsDownstream", true);
  PR.SetValue<G4String>(fInstanceName+"Stripline","HornName", fInstanceName);

  //////////////////////////////////////////////////////////////////////////////
  // Code below copy pasted from old g4lbnf setup. It was consolidated
  // from various DetectorConstruction, VolumePlacement, and Surveyor parts.
  // For provenance you need to look at the code before geometry restructure.
  // I adapted volume names so RZ finding algorithm in LBNFMagFieldHorn can
  // find the boundaries automatically. Filling RZ points here is obsolete 
  // and will be removed in future code cleanup.
  // Combination fInstanceName+"IC" and fInstanceName+"OC" reserved for inner
  // and outer conductor pieces.
  // Parameters calculated below and needed elsewhere are stored in
  // parameter registry (using PR.Register or PR.SetValue).
  //////////////////////////////////////////////////////////////////////////////
  
  LOG_INFO  << " LBNEVolumePlacements::PlaceFinalLBNFConceptHornB..Rev 2 Drawing F10071359gr...";   

  // since ripped from old g4lbnf geometry, need to define some of the parameters here 
  // to get the horn built.  
  std::vector<G4double> fZCoordCDRevisedHornB;
  std::vector<G4double> fRInCoordCDRevisedHornB;
  std::vector<G4double> fRMaxHornB;
  bool fCheckVolumeOverLapWC=true;
  G4String fHorn2InnerCondMat = G4String("Aluminum");
  G4String fHorn2AllCondMat = G4String("Aluminum");
  // G4double fRadInnerICCurrEqHorn2;
  // G4double fThickICDRevisedHornB;
  // G4double fLengthCurrEqICInMotherHorn2;
  // G4double fRadOuterICCurrEqHorn2;
  // G4double fRadInnerOCCurrEqHorn2;
  // G4double fLengthCurrEqOCInMotherHorn2;
  // G4double fRadOuterOCCurrEqHorn2;
  G4double fStandHornBOCLength = (4338.40 - 149.10)*CLHEP::mm;
  G4double fHornBOCInRad = 600.0*CLHEP::mm;
  G4double fHornBOCLength = fStandHornBOCLength;
  //done adding variables
  
  fZCoordCDRevisedHornB.clear();
  fRInCoordCDRevisedHornB.clear();
  fRMaxHornB.clear();

  // Boolean for using the standardized Horn B engineering design
  bool sB = true; //otherwise wouldn't add this component or would switch fEnabled to false
  //std::cout<<"Using standardized Horn B?"<<(int)sB<<std::endl;
    
  const double in = 25.4*CLHEP::mm;
  const std::string header(fInstanceName);
  G4LogicalVolume *volMother = fTopLV;
  const double lengthMother = topVolLength;
  // const double zShiftMotherCoords = 0.005*CLHEP::mm; // We have little room in this case.. 
  const size_t nSegUpstrIO = 20;
  const double radInnerInner = sB ? 0.5*318.01*CLHEP::mm : 159.0*CLHEP::mm;
  const double thickInner = 3.0*CLHEP::mm;
  const double thickOuter = 8.0*CLHEP::mm;
  const double radInnerOC = sB ? fHornBOCInRad : 634.0*CLHEP::mm;
  const double radOuterInner = radInnerOC + thickOuter;
  //fThickICDRevisedHornB = thickInner; // for the magnetic field accurate definition of fiducials.

  const double zStartUpstrIOC = -0.5*lengthMother + 0.025*CLHEP::mm+offset; // small clearance
  const double deltaPhiUpstrIO = M_PI/(nSegUpstrIO*1.0);
  const double radOuterUpstIO = 0.5*(radOuterInner - radInnerInner) *CLHEP::mm; // Drawing F10071359.
  const double radInnerUpstIO = 0.5*(2.0*radOuterUpstIO - thickOuter - thickInner); // Drawing F10060435
  const double distUpstreamToBeginIC = radOuterUpstIO + 0.025*CLHEP::mm; // 25 microns clearance
  const double zZeroLocalCoord = -0.5*lengthMother + distUpstreamToBeginIC+offset;
  // std::cerr << " .....Mother Volume name " << volMother->GetName() 
  //	    << "  zShiftMother " << zShiftMotherCoords << " distUpstreamToBeginIC " 
  //	    << distUpstreamToBeginIC << " zZeroLocalCoords " << zZeroLocalCoord << std::endl;
    
  std::vector<double> zTmps(20, 0.0); std::vector<double> rTmps(20, 0.0); // more room for later
  G4ThreeVector zeroC(0.0, 0.0, 0.0);
  // G4Material *myAlumina = G4Material::GetMaterial("Alumina");      
  G4Material *myAlumIC = G4Material::GetMaterial(fHorn2InnerCondMat.c_str());
  G4Material *myAlumOC = G4Material::GetMaterial(fHorn2AllCondMat.c_str());
  //if (fHorn2AllCondMat.find("Alum") != std::string::npos) {
  //  myAlumina = G4Material::GetMaterial(fHorn2AllCondMat.c_str());
  //}
  G4Material *myWater = 0;
  if (fWaterLayerThickInHorns > 1.0e-6) myWater = G4Material::GetMaterial("Water");
  size_t nSegUpstrIOBy2 = nSegUpstrIO/2;
  fZCoordCDRevisedHornB.resize(nSegUpstrIOBy2);
  fRInCoordCDRevisedHornB.resize(nSegUpstrIOBy2);
  fRMaxHornB.resize(nSegUpstrIOBy2);

  for (size_t kPhi = 0; kPhi != nSegUpstrIO; kPhi++ ) {
    std::ostringstream aNStrStr; aNStrStr <<  fInstanceName;
    if (kPhi < nSegUpstrIOBy2)
      aNStrStr << "ICUpstrIOSect" << kPhi;
    else
      aNStrStr << "OCUpstrIOSect" << kPhi;

    std::string aNStr(aNStrStr.str());

    const double phi0 = kPhi*deltaPhiUpstrIO + 1.0e-5;
    const double phi1 = phi0 + deltaPhiUpstrIO - 2.0e-5;
    zTmps[0] = zStartUpstrIOC + radOuterUpstIO - radOuterUpstIO*std::sin(phi1);
    zTmps[1] = zStartUpstrIOC + radOuterUpstIO - radOuterUpstIO*std::sin(phi0);
    zTmps[2] = zStartUpstrIOC + radOuterUpstIO - radInnerUpstIO*std::sin(phi0);
    zTmps[3] = zStartUpstrIOC + radOuterUpstIO - radInnerUpstIO*std::sin(phi1);
    rTmps[0] = radInnerInner + radOuterUpstIO - radOuterUpstIO*std::cos(phi1);
    rTmps[1] = radInnerInner + radOuterUpstIO - radOuterUpstIO*std::cos(phi0);
    rTmps[2] = radInnerInner + thickInner + radInnerUpstIO - radInnerUpstIO*std::cos(phi0);
    rTmps[3] = radInnerInner + thickInner + radInnerUpstIO - radInnerUpstIO*std::cos(phi1);

    /*std::cout << " At kPhi " << kPhi << "  Phi0 " << phi0 << "  Phi1 " << phi1 << " rZVector " << std::endl;
      for (size_t kk=0; kk != 4; kk++) {
      std::cout << "r = " << rTmps[kk] << ", z = " << zTmps[kk] << std::endl;
      }
    */

    G4GenericPolycone *aVolGP = new G4GenericPolycone(aNStr, 0.0, 360.0*CLHEP::degree, 4, &rTmps[0], &zTmps[0]);
    G4LogicalVolume *aVolG = new G4LogicalVolume(aVolGP, myAlumIC, aNStr);
    new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolG, aNStr + std::string("_P"),
		      volMother, false, 1, true);
						
    if (kPhi < nSegUpstrIOBy2) {
      fRInCoordCDRevisedHornB[nSegUpstrIOBy2 - 1 - kPhi] = rTmps[1];
      fZCoordCDRevisedHornB[nSegUpstrIOBy2 - 1 - kPhi] = zTmps[1] - zZeroLocalCoord; // with respect to zZero.
    } else {
      fRMaxHornB[kPhi - nSegUpstrIOBy2] = rTmps[2];
    }
      
  }
    
  //
  // The IC Upstream Out flange. We include a thin flange which is the transition between the 
  // IOC transition and the IC upstream outer flange. 
  //
  const double thickUpstrICFlangeTr = 10.0*CLHEP::mm;
  const double thickUpstrICFlange = 29.8*CLHEP::mm;
  const double radHeightICFl = 57.5*CLHEP::mm;
  const double radOuterICFl = radInnerOC + radHeightICFl; // 691.5*CLHEP::mm;
  {
    const double radInnerICFl = radInnerOC;
    // Approximate; exact shape is a cylinder-torus
    const double radOuterICFlTr = radInnerICFl + 10.0*(1.0 - M_PI/4.0)*CLHEP::mm;
    std::string  aNStrTmp0(fInstanceName+"OCFlUtr");

    G4Tubs* aVolICFlG0 = new G4Tubs(aNStrTmp0, radInnerICFl, radOuterICFlTr,
				    0.5*thickUpstrICFlangeTr, 0.0, 360.0*CLHEP::degree);
    G4LogicalVolume *aVolICFlGL0 = new G4LogicalVolume(aVolICFlG0, myAlumIC, aNStrTmp0);
      
    G4ThreeVector posTmp0(0.0, 0.0, zZeroLocalCoord + 0.5*thickUpstrICFlangeTr + 0.05*CLHEP::mm);
    new G4PVPlacement((G4RotationMatrix *) 0, posTmp0, aVolICFlGL0, aNStrTmp0 + std::string("_P"),
		      volMother, false, 1, true);

    std::string aNStrTmp(fInstanceName+"OCFlU");
    G4Tubs* aVolICFlG = new G4Tubs(aNStrTmp, radInnerICFl, radOuterICFl,
				   0.5*thickUpstrICFlange, 0.0, 360.0*CLHEP::degree); 
    G4LogicalVolume *aVolICFlGL = new G4LogicalVolume(aVolICFlG, myAlumIC, aNStrTmp);
      
    G4ThreeVector posTmp(0.0, 0.0, zZeroLocalCoord + thickUpstrICFlangeTr + 0.5*thickUpstrICFlange + 0.1*CLHEP::mm);
    new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolICFlGL, aNStrTmp + std::string("_P"),
		      volMother, false, 1, true);
  }  
  //
  // A cylinder (G4tubs) for the first IC segment. 
  //
  double zCoordLocalCurrent = zZeroLocalCoord;
  fZCoordCDRevisedHornB.push_back(0.0);
  fRInCoordCDRevisedHornB.push_back(radInnerInner);
  fRMaxHornB.push_back(radOuterInner);

  // Outer conductor length: standardized is nominally (4338.40 - 149.10) mm
  const double lengthOC = sB ? fHornBOCLength : (3149.2 - 0.05)*CLHEP::mm; // 2nd includes flanges with 50 micron clearance
  // Ratio of actual conductor length with nominal value (only required for standardized geometry)
  const double ratioOC = sB ? lengthOC/fStandHornBOCLength : 1.0;
  //std::cout<<"HornB OC length = "<<lengthOC<<" mm, nominal = "<<fStandHornBOCLength<<" mm, ratio = "<<ratioOC<<std::endl;

  const double lengthFirstCylIC = sB ? (1207.49 - 110.0)*ratioOC*CLHEP::mm : 1089.0*CLHEP::mm; 
  const double lengthFirstCylICWUp = lengthFirstCylIC - 126.0*CLHEP::mm; // we subtract this to make room for the 
  // spider support. 2mm clearance... 
  const double lengthSpiderWebSupportOnIC = 27.0*CLHEP::mm;
  const double lengthFirstCylICWDw = 92.0*CLHEP::mm; // with ~ one mm clearance
  const double lengthFirstWeld = 16.0*CLHEP::mm; // we subtract 5 mm to make room for the weld
  const double zOffsetFirstWeld = 36.0*CLHEP::mm;
  const double radRingSpiderHeight = 7.5*CLHEP::mm;
  std::vector<double> zPosSpiderWebSupportOnIC(3, 0.0); 
  std::vector<double> radRingSpiderSuppICOuter(3, 0.0); 
  {
    // Inner surface of cylinder
    const double radInnerOuter = radInnerInner + thickInner;
    std::string aNStrTmp(fInstanceName+"ICCyl0");
    G4Tubs* aVolIC0GT = new G4Tubs(aNStrTmp, radInnerInner, radInnerOuter, 0.5*lengthFirstCylIC,
				   0.0, 360.0*CLHEP::degree); 
    G4LogicalVolume *aVolIC0G = new G4LogicalVolume(aVolIC0GT, myAlumIC, aNStrTmp);
    G4ThreeVector posTmp(0.0, 0.0, zZeroLocalCoord + 0.5*lengthFirstCylIC);
    new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolIC0G, aNStrTmp + std::string("_P"),
		      volMother, false, 1, true);

    // Water layer along cylinder
    zCoordLocalCurrent += lengthFirstCylIC + 0.025*CLHEP::mm;
    if (fWaterLayerThickInHorns > 1.0e-6) {
      // The first cylindrical layer just before the spider web support
      const double radInnerW = radInnerOuter + 0.010*CLHEP::mm;
      const double radOuterW = radInnerW + fWaterLayerThickInHorns;
      std::string aNStrTmpWUp(fInstanceName+"WaterUpIC");
      G4Tubs* aVolIC0GTWUp = new G4Tubs(aNStrTmpWUp, radInnerW, radOuterW, 0.5*lengthFirstCylICWUp,
					0.0, 360.0*CLHEP::degree);
      G4LogicalVolume *aVolIC0GWUp = new G4LogicalVolume(aVolIC0GTWUp, myWater, aNStrTmpWUp);
      G4ThreeVector posTmpWUp(0.0, 0.0, zZeroLocalCoord + 0.5*lengthFirstCylICWUp);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmpWUp, aVolIC0GWUp, aNStrTmpWUp + std::string("_P"),
			volMother, false, 1, true);

      // The downstream end, past the spider web support.
      std::string aNStrTmpWDw(fInstanceName+"WaterDwIC");
      G4Tubs* aVolIC0GTWDw = new G4Tubs(aNStrTmpWDw, radInnerW, radOuterW, 0.5*lengthFirstCylICWDw,
					0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolIC0GWDw = new G4LogicalVolume(aVolIC0GTWDw, myWater, aNStrTmpWDw);
      G4ThreeVector posTmpWDw(0.0, 0.0, zZeroLocalCoord + lengthFirstCylIC - 0.5*lengthFirstCylICWDw);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmpWDw, aVolIC0GWDw, aNStrTmpWDw + std::string("_P"),
			volMother, false, 1, true);
    }
    //
    // A weld at the downstream end of this cylinder
    // Approximation: it is a smooth bulge, total length is 23 mm. We make it a bit shorter,   
    double radInnerWeld = radInnerOuter + 0.010*CLHEP::mm;
    double radOuterWeld = radInnerWeld + 2.0*CLHEP::mm; // top of the bulge at 165, 4.5 mm thick max.
    // place this weld on top of the water layer.. for modeling simplicity. 
    if (fWaterLayerThickInHorns > 1.0e-6) {
      radInnerWeld += 0.005*CLHEP::mm + fWaterLayerThickInHorns;
      radOuterWeld += 0.005*CLHEP::mm + fWaterLayerThickInHorns;
    }
    std::string aNStrTmpWeld(fInstanceName+"WeldIC");
    G4Tubs* aVolIC0GTWe = new G4Tubs(aNStrTmpWeld, radInnerWeld, radOuterWeld, 0.5*lengthFirstWeld,
				     0.0, 360.0*CLHEP::degree); 
    G4LogicalVolume *aVolIC0GWe = new G4LogicalVolume(aVolIC0GTWe, myAlumIC, aNStrTmpWeld);
    G4ThreeVector posTmpWeld(0.0, 0.0, zZeroLocalCoord + lengthFirstCylIC - zOffsetFirstWeld);
    new G4PVPlacement((G4RotationMatrix *) 0, posTmpWeld, aVolIC0GWe, aNStrTmpWeld + std::string("_P"),
		      volMother, false, 1, true);

    // Lastly, the attachment ring for the first spider web support
    std::string aNStrTmpSpd(fInstanceName+"SPWS");
    G4Tubs* aVolIC0GTSpd = new G4Tubs(aNStrTmpSpd, radInnerOuter+0.010*CLHEP::mm, radInnerOuter+7.5*CLHEP::mm,
				      0.5*lengthSpiderWebSupportOnIC, 0.0, 360.0*CLHEP::degree);
    G4LogicalVolume *aVolIC0GSpd = new G4LogicalVolume(aVolIC0GTSpd, myAlumIC, aNStrTmpSpd);
    G4ThreeVector posTmpSpd(0.0, 0.0, zZeroLocalCoord + lengthFirstCylICWUp + lengthFirstWeld);
    zPosSpiderWebSupportOnIC[0] = posTmpSpd[2];
    radRingSpiderSuppICOuter[0] = radInnerOuter + radRingSpiderHeight + 0.025*CLHEP::mm;
    new G4PVPlacement((G4RotationMatrix *) 0, posTmpSpd, aVolIC0GSpd, aNStrTmpSpd + std::string("_P"),
		      volMother, false, 1, true);
       					
  }
  //
  // The upstream conical section just before the neck, implemented as a G4GenericPolygon
  //
  const double radInnerInnerNeck = sB ? 0.5*162.0*CLHEP::mm : 81.0*CLHEP::mm;
  const double lengthUpstrConeSec1 = 18.23*CLHEP::mm;
  const double lengthUpstrConeSec3 = 8.98*CLHEP::mm;
  const double lengthUpstrConeSec2 = sB ? ((2095.53 - 1207.49)*CLHEP::mm - lengthUpstrConeSec1 - lengthUpstrConeSec3)*ratioOC : 851.46*CLHEP::mm;
  const double radOuterInnerNeck = radInnerInner - 0.8*CLHEP::mm; // 158.2*CLHEP::mm;
  const double lengthUpstrWaterCone = 686.0*CLHEP::mm;
  const double shiftUpstrWaterCone = lengthUpstrConeSec2 - lengthUpstrWaterCone; // 165.46
  const double tanUpstrCone = (radOuterInnerNeck - radInnerInnerNeck)/lengthUpstrConeSec2;
  const double radDownWaterCone = shiftUpstrWaterCone*tanUpstrCone + radInnerInnerNeck + 0.65*CLHEP::mm; // 96.65*CLHEP::mm;
  const double radUpstrWaterCone = radDownWaterCone + 2.62*CLHEP::mm; // 99.27*CLHEP::mm;
  const double lengthDownWaterCone = shiftUpstrWaterCone - 22.46*CLHEP::mm; // 143.0*CLHEP::mm;
  const double radSPWD = radDownWaterCone + 2.55*CLHEP::mm; // 99.20*CLHEP::mm;
  const double zOffsetSPWD = shiftUpstrWaterCone + 7.74*CLHEP::mm; // 173.2*CLHEP::mm;
  const double lengthUpstrCone = lengthUpstrConeSec1 + lengthUpstrConeSec2 + lengthUpstrConeSec3;
  {
    std::string aNStrTmp(fInstanceName+"ICUpstrCone");
    // std::cerr << " Before defining upstream conical section, zCoordLocalCurrent " 
    //	      << zCoordLocalCurrent << std::endl;
    zTmps[0] = zCoordLocalCurrent;
    rTmps[0] = radInnerInner;
    zTmps[1] = zCoordLocalCurrent + lengthUpstrConeSec1;
    rTmps[1] = radOuterInnerNeck;
    zTmps[2] = zTmps[1] + lengthUpstrConeSec2;
    rTmps[2] = radInnerInnerNeck + 0.42*CLHEP::mm;
    zTmps[3] = zTmps[2] + lengthUpstrConeSec3;
    rTmps[3] = radInnerInnerNeck;
    for (size_t kk=0; kk != 4; kk++) {
      zTmps[4+kk] = zTmps[4 - kk - 1];
      rTmps[4+kk] = rTmps[4 - kk - 1] + thickInner;
      //std::cout<<"z["<<kk<<"] = "<<zTmps[kk]<<", z["<<kk+4<<"] = "<<zTmps[4+kk]<<std::endl;
      //std::cout<<"r["<<kk<<"] = "<<rTmps[kk]<<", r["<<kk+4<<"] = "<<rTmps[4+kk]<<std::endl;
    }
    for(size_t kk=0; kk != 4; kk++) {
      fZCoordCDRevisedHornB.push_back(zTmps[kk] - zZeroLocalCoord);
      fRInCoordCDRevisedHornB.push_back(rTmps[kk]);
      fRMaxHornB.push_back(radOuterInner);
    }
    G4GenericPolycone *aVolGPCU = 
      new G4GenericPolycone(aNStrTmp, 0.0, 360.0*CLHEP::degree, 8, &rTmps[0], &zTmps[0]);
    G4LogicalVolume *aVolGCU = new G4LogicalVolume(aVolGPCU, myAlumIC, aNStrTmp);
    new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolGCU, aNStrTmp + std::string("_P"),
		      volMother, false, 1, true);

    if (fWaterLayerThickInHorns > 1.0e-6) {
      // We implement two polycones, as we have a spider web support on the way, and the distance 
      // between the downstream edge and the end of section is not negligible. 
      std::vector<double> zTmpsW(zTmps);
      std::vector<double> rTmpsW(rTmps); // Oversized. 
      for (size_t kk=0; kk != 2; kk++) {rTmpsW[kk] += thickInner + 0.025*CLHEP::mm;}
      zTmpsW[2] = zTmpsW[1] + lengthUpstrWaterCone;
      rTmpsW[2] = radUpstrWaterCone + 0.5*CLHEP::mm; // lift up because of longitudinal surface margin
      for (size_t kk=0; kk != 3; kk++) {
	zTmpsW[3+kk]  = zTmpsW[3 - kk - 1];
	rTmpsW[3+kk]  = rTmpsW[3 - kk - 1] + fWaterLayerThickInHorns;
	//std::cout<<"zW["<<kk<<"] = "<<zTmpsW[kk]<<", zW["<<kk+3<<"] = "<<zTmpsW[3+kk]<<std::endl;
	//std::cout<<"rW["<<kk<<"] = "<<rTmpsW[kk]<<", rW["<<kk+3<<"] = "<<rTmpsW[3+kk]<<std::endl;
      }
      //std::cerr << " Last Z coord for water layer, upstream cone, upstr section " << zTmpsW[2] << std::endl;
	
      std::string aNStrTmpWUp(fInstanceName+"UpstrConeWaterUp");
      G4GenericPolycone* aVolUCGTWUp =
	new G4GenericPolycone(aNStrTmpWUp, 0.0, 360.0*CLHEP::degree, 6, &rTmpsW[0], &zTmpsW[0]);
      G4LogicalVolume *aVolUCGWUp = new G4LogicalVolume(aVolUCGTWUp, myWater, aNStrTmpWUp);
      new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolUCGWUp, aNStrTmpWUp + std::string("_P"),
			volMother, false, 1, true);

      const double lengthUpstrUpstrConeW = lengthUpstrConeSec1 + lengthUpstrWaterCone;
      zTmpsW[0] = zCoordLocalCurrent + lengthUpstrUpstrConeW + lengthSpiderWebSupportOnIC + 0.5*CLHEP::mm;
      rTmpsW[0] = radDownWaterCone + 0.6*CLHEP::mm;
      zTmpsW[1] = zTmpsW[0] + lengthDownWaterCone;
      rTmpsW[1] = radInnerInnerNeck + thickInner + 0.6*CLHEP::mm; // lift up again to avoid clash with IC
      zTmpsW[2] = zTmpsW[1];
      rTmpsW[2] = rTmpsW[1] + fWaterLayerThickInHorns;
      zTmpsW[3] = zTmpsW[0];
      rTmpsW[3] = rTmpsW[0] + fWaterLayerThickInHorns;
      //std::cerr << " Last zCoord for LBNFConceptHornBUpstrConeWaterDw "
      //	<< zTmpsW[1] << " lengthUpstrUpstrConeW " <<lengthUpstrUpstrConeW
      //	<< " zCoordLocalCurrent " << zCoordLocalCurrent << std::endl;
      std::string  aNStrTmpWDw(fInstanceName+"UpstrConeWaterDw");
      G4GenericPolycone* aVolUCGTWDw =
	new G4GenericPolycone(aNStrTmpWDw, 0.0, 360.0*CLHEP::degree, 4, &rTmpsW[0], &zTmpsW[0]);
      G4LogicalVolume *aVolUCGWDw = new G4LogicalVolume(aVolUCGTWDw, myWater, aNStrTmpWDw);
      new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolUCGWDw, aNStrTmpWDw + std::string("_P"),
			volMother, false, 1, true);
      
	
    }
    //
    // Lastly, we place a Spider web support attachment ring 
    //
    std::string aNStrTmpSpd(fInstanceName+"UpstrConeSPWS");
    G4Tubs* aVolICodGTSpd = new G4Tubs(aNStrTmpSpd, radSPWD + 0.050*CLHEP::mm,
				       radSPWD + 0.050*CLHEP::mm + radRingSpiderHeight,
				       0.5*lengthSpiderWebSupportOnIC, 0.0, 360.0*CLHEP::degree); 
    G4LogicalVolume *aVolICodGSpd = new G4LogicalVolume(aVolICodGTSpd, myAlumIC, aNStrTmpSpd);
    G4ThreeVector posTmpSpd(0.0, 0.0, zCoordLocalCurrent + lengthUpstrCone - zOffsetSPWD +
			    0.5*lengthSpiderWebSupportOnIC + 0.1*CLHEP::mm);
    zPosSpiderWebSupportOnIC[1] = posTmpSpd[2];
    radRingSpiderSuppICOuter[1] = radSPWD + 0.050*CLHEP::mm + radRingSpiderHeight + 0.025*CLHEP::mm;
    new G4PVPlacement((G4RotationMatrix *) 0, posTmpSpd, aVolICodGSpd, aNStrTmpSpd + std::string("_P"),
		      volMother, false, 1, true);

    zCoordLocalCurrent += lengthUpstrCone + 0.025*CLHEP::mm;
    //std::cerr << " Last Z coord for upstr. cone " << zCoordLocalCurrent << std::endl;

  }

  // The neck
  const double thickNeck = 3.0*CLHEP::mm;
  const double lengthNeck = sB ? 49.52*ratioOC*CLHEP::mm : 62.4*CLHEP::mm;
  {
    const double radInnerOuterNeck = radInnerInnerNeck + thickNeck;
    std::string aNStrTmp(fInstanceName+"ICNeck");
    G4Tubs* aVolNeckGT = new G4Tubs(aNStrTmp, radInnerInnerNeck, radInnerOuterNeck,
				    0.5*lengthNeck, 0.0, 360.0*CLHEP::degree); 
    G4LogicalVolume *aVolNeckG = new G4LogicalVolume(aVolNeckGT, myAlumIC, aNStrTmp);
    G4ThreeVector posTmp(0.0, 0.0, zCoordLocalCurrent + 0.5*lengthNeck);
    new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolNeckG, aNStrTmp + std::string("_P"),
		      volMother, false, 1, true);

    // Water layer
    if (fWaterLayerThickInHorns > 1.0e-6) {
      const double lengthNeckW = lengthNeck;
      const double radInnerNeckW = radInnerOuterNeck + 0.010*CLHEP::mm;
      const double radOuterNeckW = radInnerNeckW + fWaterLayerThickInHorns;
      std::string  aNStrTmpW(fInstanceName+"NeckWater");
      G4Tubs* aVolNeckGTW = new G4Tubs(aNStrTmpW, radInnerNeckW, radOuterNeckW,
				       0.5*lengthNeckW, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolNeckGW = new G4LogicalVolume(aVolNeckGTW, myWater, aNStrTmpW);
      G4ThreeVector posTmpW(posTmp); 
      new G4PVPlacement((G4RotationMatrix *) 0, posTmpW, aVolNeckGW, aNStrTmpW + std::string("_P"),
			volMother, false, 1, true);
	
    }
    zCoordLocalCurrent += lengthNeck + 0.025*CLHEP::mm;
    fZCoordCDRevisedHornB.push_back(zCoordLocalCurrent - zZeroLocalCoord);
    fRInCoordCDRevisedHornB.push_back(radInnerInnerNeck);
    fRMaxHornB.push_back(radOuterInner);
    //std::cerr << " Last Z coord for upstr. cone and neck " << zCoordLocalCurrent << std::endl;
  }
  //
  // The downstream cone just after the neck
  //
  const double dzDwnstCL = sB ? (2820.44 - 2095.53 - lengthNeck)*ratioOC*CLHEP::mm : 662.68*CLHEP::mm;
  const double zDwnstCL1 = 22.3*CLHEP::mm;    
  const double zDwnstCL3 = 44.63*CLHEP::mm;
  const double zDwnstCL2 = dzDwnstCL - zDwnstCL1 - zDwnstCL3; // 595.75*CLHEP::mm;
  const double rDwnstCL1 = 83.6*CLHEP::mm;
  const double rDwnstCL2 = 219.9*CLHEP::mm;
  const double rDwnstCL3 = sB ? 0.5*449.99*CLHEP::mm : 225.0*CLHEP::mm;
  {
    std::string aNStrTmp(fInstanceName+"ICDwnstrCone");
    zTmps[0] = zCoordLocalCurrent;
    rTmps[0] = radInnerInnerNeck;
    zTmps[1] = zTmps[0] + zDwnstCL1;
    rTmps[1] = rDwnstCL1;
    zTmps[2] = zTmps[1] + zDwnstCL2;
    rTmps[2] = rDwnstCL2;
    zTmps[3] = zTmps[2] + zDwnstCL3;
    rTmps[3] = rDwnstCL3;
    for (size_t kk=0; kk != 4; kk++) {
      zTmps[4+kk] = zTmps[4 - kk - 1];
      rTmps[4+kk] = rTmps[4 - kk - 1] + thickInner;
    }
    G4GenericPolycone *aVolGPCD = 
      new G4GenericPolycone(aNStrTmp, 0.0, 360.0*CLHEP::degree, 8, &rTmps[0], &zTmps[0]);
    G4LogicalVolume *aVolGCD = new G4LogicalVolume(aVolGPCD, myAlumIC, aNStrTmp);
    new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolGCD, aNStrTmp + std::string("_P"),
		      volMother, false, 1, true);

    for(size_t kk=0; kk != 4; kk++) {
      fZCoordCDRevisedHornB.push_back(zTmps[kk] - zZeroLocalCoord);
      fRInCoordCDRevisedHornB.push_back(rTmps[kk]);
      fRMaxHornB.push_back(radOuterInner);
    }

    if (fWaterLayerThickInHorns > 1.0e-6) {
      std::vector<double> rTmpsW(rTmps);
      for (size_t kk=0; kk != 4; kk++) {rTmpsW[kk] = rTmps[8-kk-1] + 0.025*CLHEP::mm;}
      for (size_t kk=0; kk != 4; kk++) {rTmpsW[kk+4] = rTmpsW[4-kk-1] + fWaterLayerThickInHorns;}
      std::vector<double> zTmpsW(zTmps);
      std::string  aNStrTmpW(fInstanceName+"DwnstrConeWater");
      G4GenericPolycone* aVolDCGTW =
	new G4GenericPolycone(aNStrTmpW, 0.0, 360.0*CLHEP::degree, 8, &rTmpsW[0], &zTmpsW[0]);
      G4LogicalVolume *aVolDCGW = new G4LogicalVolume(aVolDCGTW, myWater, aNStrTmpW);
      new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolDCGW, aNStrTmpW + std::string("_P"),
			volMother, false, 1, true);
	
    }
    zCoordLocalCurrent += zDwnstCL1 + zDwnstCL2 + zDwnstCL3 + 0.025*CLHEP::mm;
    //std::cerr << " zCoordLocalCurrent, just before defining downstream cylinder "
    //	      << zCoordLocalCurrent << std::endl;
      
  }
  // 
  // The downstream cylinder. 
  //
  const double lengthICDwnstrCyl = sB ? (3842.28 - 2820.44)*ratioOC*CLHEP::mm : (1042.82 - 0.1)*CLHEP::mm;
  const double radInnerInnerDw = rDwnstCL3;
  const double lengthICDwnCylICWUp = 101.5*CLHEP::mm - 1.0*CLHEP::mm;
  const double length2ndWeld = 16.0*CLHEP::mm;
  const double zOffset2ndWeld = 48.5*CLHEP::mm;
  {      
    const double radInnerOuterDw = radInnerInnerDw + thickInner;
    std::string aNStrTmp(fInstanceName+"ICCyl1");
    G4Tubs* aVolIC0GT = new G4Tubs(aNStrTmp, radInnerInnerDw, radInnerOuterDw,
				   0.5*lengthICDwnstrCyl, 0.0, 360.0*CLHEP::degree); 
    G4LogicalVolume *aVolIC0G = new G4LogicalVolume(aVolIC0GT, myAlumIC, aNStrTmp);
    G4ThreeVector posTmp(0.0, 0.0, zCoordLocalCurrent + 0.5*lengthICDwnstrCyl);
    //std::cerr << " Long. Position of downstream cylinder " << posTmp[2] << " length "
    //	      << lengthICDwnstrCyl<< std::endl; 
    new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolIC0G, aNStrTmp + std::string("_P"),
		      volMother, false, 1, true);

    if (fWaterLayerThickInHorns > 1.0e-6) {
      // First short section, upstream of the spider support. Includes the weld.  
      const double radInnerW = radInnerOuterDw + 0.010*CLHEP::mm;
      const double radOuterW = radInnerW + fWaterLayerThickInHorns;
      std::string aNStrTmpWUp(fInstanceName+"Cyl1WaterUp");
      G4Tubs* aVolIC0GTWUp = new G4Tubs(aNStrTmpWUp, radInnerW, radOuterW,
					0.5*lengthICDwnCylICWUp, 0.0, 360.0*CLHEP::degree); 

      G4LogicalVolume *aVolIC0GWUp = new G4LogicalVolume(aVolIC0GTWUp, myWater, aNStrTmpWUp);
      G4ThreeVector posTmpWUp(0.0, 0.0, zCoordLocalCurrent + 0.5*lengthICDwnCylICWUp + 0.5*CLHEP::mm);
	
      //std::cerr << " Long. Position of downstream cylinder water layer, upstream " 
      //	<< posTmpWUp[2] << " Length " << lengthICDwnCylICWUp << std::endl; 
      new G4PVPlacement((G4RotationMatrix *) 0, posTmpWUp, aVolIC0GWUp, aNStrTmpWUp + std::string("_P"),
			volMother, false, 1, true);

      // The downstream end, past the spider web support
      const double lengthICDwnCylICWDw = lengthICDwnstrCyl - lengthICDwnCylICWUp -
	lengthSpiderWebSupportOnIC - 1.0*CLHEP::mm;
      std::string aNStrTmpWDw(fInstanceName+"Cyl1WaterDw");
      G4Tubs* aVolIC0GTWDw = new G4Tubs(aNStrTmpWDw, radInnerW, radOuterW,
					0.5*lengthICDwnCylICWDw, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolIC0GWDw = new G4LogicalVolume(aVolIC0GTWDw, myWater, aNStrTmpWDw);
      G4ThreeVector posTmpWDw(0.0, 0.0, zCoordLocalCurrent + lengthICDwnCylICWUp + 
			      lengthSpiderWebSupportOnIC + 0.5*lengthICDwnCylICWDw + 1.0*CLHEP::mm);

      //std::cerr << " Long. Position of downstream cylinder water layer, downsstream " 
      //	<< posTmpWDw[2] << " Length " << lengthICDwnCylICWDw << std::endl; 
      new G4PVPlacement((G4RotationMatrix *) 0, posTmpWDw, aVolIC0GWDw, aNStrTmpWDw + std::string("_P"),
			volMother, false, 1, true);
    }
    //
    // We place a weld on top of the water layer, if there. 
    //      
    double radInnerWeld = radInnerOuterDw + 0.010*CLHEP::mm;
    double radOuterWeld = radInnerWeld + 2.0*CLHEP::mm; // top of the bulge at 165, 4.5 mm thick max.
    // place this weld on top of the water layer.. for modeling simplicity. 
    if (fWaterLayerThickInHorns > 1.0e-6) {
      radInnerWeld += 0.005*CLHEP::mm + fWaterLayerThickInHorns;
      radOuterWeld += 0.005*CLHEP::mm + fWaterLayerThickInHorns;
    }
    std::string aNStrTmpWeld(fInstanceName+"Cyl1Weld");
    G4Tubs* aVolIC0GTWe = new G4Tubs(aNStrTmpWeld, radInnerWeld, radOuterWeld,
				     0.5*length2ndWeld, 0.0, 360.0*CLHEP::degree); 
    G4LogicalVolume *aVolIC0GWe = new G4LogicalVolume(aVolIC0GTWe, myAlumIC, aNStrTmpWeld);
    G4ThreeVector posTmpWeld(0.0, 0.0, zCoordLocalCurrent + zOffset2ndWeld + 0.5*length2ndWeld);
    new G4PVPlacement((G4RotationMatrix *) 0, posTmpWeld, aVolIC0GWe, aNStrTmpWeld + std::string("_P"),
		      volMother, false, 1, true);
    //
    // Lastly, we place a Spider web support attachment ring
    //
    std::string aNStrTmpSpd(fInstanceName+"Cyl1SPWS");
    G4Tubs* aVolIC1GTSpd = new G4Tubs(aNStrTmpSpd, radInnerOuterDw + 0.010*CLHEP::mm,
				      radInnerOuterDw + radRingSpiderHeight,
				      0.5*lengthSpiderWebSupportOnIC, 0.0, 360.0*CLHEP::degree); 
    G4LogicalVolume *aVolIC1GSpd = new G4LogicalVolume(aVolIC1GTSpd, myAlumIC, aNStrTmpSpd);
    G4ThreeVector posTmpSpd(0.0, 0.0, zCoordLocalCurrent + lengthICDwnCylICWUp + 1.0*CLHEP::mm +
			    0.5*lengthSpiderWebSupportOnIC);
    zPosSpiderWebSupportOnIC[2] = posTmpSpd[2];
    radRingSpiderSuppICOuter[2] = radInnerOuterDw + radRingSpiderHeight + 0.025*CLHEP::mm;
    //std::cerr << " Long. Position of last spider web support ring  " 
    //	      << posTmpSpd[2] << " Length " << lengthSpiderWebSupportOnIC << std::endl; 
    new G4PVPlacement((G4RotationMatrix *) 0, posTmpSpd, aVolIC1GSpd, aNStrTmpSpd + std::string("_P"),
		      volMother, false, 1, true);
       					
    zCoordLocalCurrent += lengthICDwnstrCyl + 0.025*CLHEP::mm;
    fZCoordCDRevisedHornB.push_back(zCoordLocalCurrent - zZeroLocalCoord);
    fRInCoordCDRevisedHornB.push_back(radInnerInnerDw);
    fRMaxHornB.push_back(radOuterInner);

    //std::cerr << " Distance between the downstream end of IC and zZeroLocal Coord " 
    //	      << zCoordLocalCurrent - zZeroLocalCoord << std::endl;
     
  } // Downstream IC cylinder. 
  //
  // The spider web support themselves. 
  //
  for (size_t iCs=0; iCs != 3; iCs++) {

    const double zSpiderSupport = zPosSpiderWebSupportOnIC[iCs]; 
    // The spider support, almost same code as for HornA.  
    // There are three of them, at 120 degrees from each other
    std::string nameStrH(fInstanceName+"Spider");
    std::ostringstream osstrTmp; osstrTmp << iCs; 
    nameStrH += osstrTmp.str() + std::string("Support");
    G4String nameStr2(nameStrH); nameStr2 += G4String("Riser");
    const double heightRiser = 0.333*in - 0.020*CLHEP::mm;
    const double widthH = 1.5*in; // See drawing 8875.112-MD 363115
    const double thickH = 0.184*2*in; 
    G4Box *aBoxRiser = new G4Box(nameStr2, widthH/2.0, heightRiser/2.0, thickH/2.0);  
    G4LogicalVolume *pCurrentRiser = new G4LogicalVolume(aBoxRiser, myAlumIC, nameStr2);
    
    G4String nameStr3(nameStrH); nameStr3 += G4String("Hanger");
    const double heightH = radInnerOC - radRingSpiderSuppICOuter[iCs] - 1.0*CLHEP::mm - heightRiser;
    const double widthH2 = 1.0*in; // 363115 Note: we collapsed both hanger along the horizontal transverse direction
    const double thickH2 = 0.031*in; 
    G4Box *aBoxHanger = new G4Box(nameStr3, widthH2/2.0, heightH/2.0, thickH2/2.0);  
    G4LogicalVolume *pCurrentHanger = new G4LogicalVolume(aBoxHanger, myAlumIC, nameStr3);
  
    G4ThreeVector posTmp(0.0, 0.0, zSpiderSupport); 
  
    for (int iRot=0; iRot != 3; iRot++) {
      std::ostringstream rnStrStr; rnStrStr << "_" << (iRot+1);
      G4String rnStr(rnStrStr.str());
      // Same Z position as above... 
      G4RotationMatrix *rMatPr = 0;
      if (iRot == 1) {
	rMatPr = new G4RotationMatrix; 
	rMatPr->rotateZ(2.0*M_PI/3.0);
      } else if (iRot == 2) {
	rMatPr = new G4RotationMatrix; 
	rMatPr->rotateZ(-2.0*M_PI/3.0);
      }
    
      const double dHRiser = radRingSpiderSuppICOuter[iCs] + 0.010*CLHEP::mm + heightRiser/2.0;
      posTmp[0] = 0.0; posTmp[1] = dHRiser;
      if (iRot != 0) {
	posTmp[0] = dHRiser*rMatPr->xy();
	posTmp[1] = dHRiser*rMatPr->yy();
      }
      if (iRot == 0) { 
	new G4PVPlacement(rMatPr, posTmp, pCurrentRiser, nameStr2 + std::string("_P") + rnStr, 
			  volMother, false, iRot, fCheckVolumeOverLapWC);
      } else {
	new G4PVPlacement(G4Transform3D(*rMatPr, posTmp), pCurrentRiser,
			  nameStr2 + std::string("_P") + rnStr, 
			  volMother, false, iRot, true);
      }

      // Now the hanger itself
      const double dHHanger = radRingSpiderSuppICOuter[iCs] + 0.010*CLHEP::mm + 0.5*CLHEP::mm +
	heightRiser + heightH/2.0;
      posTmp[0] = 0.0; posTmp[1] = dHHanger;
      if (iRot != 0) {
	posTmp[0] = dHHanger*rMatPr->xy();
	posTmp[1] = dHHanger*rMatPr->yy();
      }
      // Same Z position as above... 
      if (iRot == 0) {
	new G4PVPlacement(rMatPr, posTmp, pCurrentHanger, nameStr3 + std::string("_P") + rnStr, 
			  volMother, false, iRot, fCheckVolumeOverLapWC);    
      } else {
	new G4PVPlacement(G4Transform3D(*rMatPr, posTmp), pCurrentHanger,
			  nameStr3 + std::string("_P") + rnStr, 
			  volMother, false, iRot, true);
      } 
    } // on the 120 degree symmetry point
  } // Spider support number
    //
    // the Outer conductor.
    //
  double zLocalDwnstrOCFlange = 0.0; // to connect to the outer current equalizer section. 
  //double zLocalStartICEQ = 0.0;
  //double zLocalStartOCEQ = 0.0;
  const double thickUpstrFlange = (28.0 - 1.5)*CLHEP::mm;  
  const double spacerUstrFlange = 67.0*CLHEP::mm; // distance between the beginning of IC and the flange. 
  const double thickOuterOC = sB ? 25.4*CLHEP::mm : 16.0*CLHEP::mm;
  const double radOuterOC = radInnerOC + thickOuterOC; // 650.0*CLHEP::mm;
  const double radInnerOCFl = radInnerOC; // 634.0*CLHEP::mm;
  const double thickOuterOCFl = 54.0*CLHEP::mm;
  const double radOuterOCFl = radInnerOC + thickOuterOCFl; // 688.0*CLHEP::mm;
  {
    std::string aNStrTmp(fInstanceName+"OC");
    G4Tubs* aVolOCG = new G4Tubs(aNStrTmp, radInnerOC, radOuterOC, 
				 0.5*lengthOC, 0.0, 360.0*CLHEP::degree); 
    G4LogicalVolume *aVolOCGL = new G4LogicalVolume(aVolOCG, myAlumOC, aNStrTmp);
    G4ThreeVector posTmp(0.0, 0.0, zZeroLocalCoord + spacerUstrFlange + 0.5*lengthOC + 0.010*CLHEP::mm);
    //std::cerr << " Position of Outer Conductor main cylinder " << posTmp[2] << " length " 
    //	      << lengthOC << std::endl;
    new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolOCGL, aNStrTmp + std::string("_P"),
		      volMother, false, 1, true);
      						
    zLocalDwnstrOCFlange += posTmp[2] + 0.5*lengthOC + 0.010*CLHEP::mm;
    //std::cerr << " Z position of the start of the OC  " << posTmp[2] - 0.5*lengthOC << std::endl;
    //std::cerr << " Z position of the start of the OC downstream flange and drain connect "
    //	      << zLocalDwnstrOCFlange << std::endl;
    //
    // The OC upstream flange 
    //
    std::string aNStrTmp2(fInstanceName+"OCFlU1");
    G4Tubs* aVolOCFlG = new G4Tubs(aNStrTmp2, radInnerOCFl, radOuterOCFl,  
				   0.5*thickUpstrFlange, 0.0, 360.0*CLHEP::degree); 
    G4LogicalVolume *aVolOCFlGL = new G4LogicalVolume(aVolOCFlG, myAlumOC, aNStrTmp);
      
    G4ThreeVector posTmp2(0.0, 0.0, zZeroLocalCoord + 39.5*CLHEP::mm + 0.5*thickUpstrFlange + 0.5*CLHEP::mm);
    new G4PVPlacement((G4RotationMatrix *) 0, posTmp2, aVolOCFlGL, aNStrTmp2 + std::string("_P"),
		      volMother, false, 1, true); 
  } // End of Outer Conductor 
  
    // The remaining downstream I/O conductor & stripline volumes for the standardized design
  if (sB) {

    // S-shaped IC section just after first downstream cylinder (after the neck and its expanding cone)
    const double radICSShapedCyl = 0.5*1014.93*CLHEP::mm;
    const double thickTotal = 12.70*CLHEP::mm;
    //std::cout<<"Curved IC section just after first downstream cylinder after neck+cone"<<std::endl;       
    {
      const size_t nSegDownstrIO = 20;
      const size_t nSegDownstrIOBy2 = nSegDownstrIO/2;
	    
      const double radOuterDownstrtIO = 0.5*(radICSShapedCyl + thickTotal - radInnerInnerDw)*CLHEP::mm;
      const double thickTotalBy2 = thickTotal*0.5;
      const double radInnerDownstrtIO = radOuterDownstrtIO - 0.5*(thickTotal + thickInner);
      const double phiStartInnerDownstrtIO = 0.0;
      const double yCenterInnerDownstrtIO = radInnerInnerDw + thickInner + radInnerDownstrtIO; 
      const double yCenterOuterDownstrtIO = radInnerInnerDw + radOuterDownstrtIO; 
      const double zCenterDownstrtIO = zCoordLocalCurrent;
      //std::cout<<"zCenterDownstrtIO = "<<zCenterDownstrtIO<<std::endl;
      //std::cout<<"radInnerDownstrtIO = "<<radInnerDownstrtIO<<std::endl;
      //std::cout<<"radOuterDownstrtIO = "<<radOuterDownstrtIO<<std::endl;
      const double deltaPhiDownstrIO = (M_PI*0.5 - phiStartInnerDownstrtIO)/nSegDownstrIOBy2;
      const double zOuterLengthDownstrtIO2 = 0.5*(4183.07 - 3842.28)*ratioOC*CLHEP::mm; // half length
      const double zInnerLengthDownstrtIO2 = zOuterLengthDownstrtIO2 - thickTotalBy2;
      const double zEndDownstrtIO = zCenterDownstrtIO + 2.0*zOuterLengthDownstrtIO2;
	    
      for (size_t kPhi = 0; kPhi != nSegDownstrIO; kPhi++) {

	std::ostringstream aNStrStr; aNStrStr << fInstanceName << "ICDownstrIOSect" << kPhi;
	std::string aNStr(aNStrStr.str());

	const double phi0 = phiStartInnerDownstrtIO + kPhi*deltaPhiDownstrIO + 1.0e-5;
	const double phi1 = phi0 + deltaPhiDownstrIO - 2.0e-5;

	if (kPhi < nSegDownstrIOBy2) {
	  zTmps[0] = zCenterDownstrtIO + zInnerLengthDownstrtIO2*std::sin(phi0);
	  zTmps[1] = zCenterDownstrtIO + zOuterLengthDownstrtIO2*std::sin(phi0);
	  zTmps[2] = zCenterDownstrtIO + zOuterLengthDownstrtIO2*std::sin(phi1);
	  zTmps[3] = zCenterDownstrtIO + zInnerLengthDownstrtIO2*std::sin(phi1);
	} else {
	  zTmps[0] = zEndDownstrtIO - zInnerLengthDownstrtIO2*std::sin(phi0) - thickTotalBy2;
	  zTmps[1] = zEndDownstrtIO - zOuterLengthDownstrtIO2*std::sin(phi0) - thickTotalBy2;
	  zTmps[2] = zEndDownstrtIO - zOuterLengthDownstrtIO2*std::sin(phi1) - thickTotalBy2;
	  zTmps[3] = zEndDownstrtIO - zInnerLengthDownstrtIO2*std::sin(phi1) - thickTotalBy2;
	}

	rTmps[0] = yCenterInnerDownstrtIO - radInnerDownstrtIO*std::cos(phi0);
	rTmps[1] = yCenterOuterDownstrtIO - radOuterDownstrtIO*std::cos(phi0);
	rTmps[2] = yCenterOuterDownstrtIO - radOuterDownstrtIO*std::cos(phi1);
	rTmps[3] = yCenterInnerDownstrtIO - radInnerDownstrtIO*std::cos(phi1);		

	if (kPhi == nSegDownstrIOBy2-1) {
	  rTmps[3] = rTmps[2];
	} else if (kPhi == nSegDownstrIOBy2) {
	  rTmps[0] = rTmps[1];
	}

	if (kPhi == nSegDownstrIO-1) {
	  zTmps[2] = zEndDownstrtIO;
	  zTmps[3] = zTmps[2];
	}
		
	/*std::cout << "At kPhi " << kPhi << "  Phi0 " << phi0 << "  Phi1 " << phi1 << " rZVector " << std::endl;
	  for (size_t kk=0; kk != 4; kk++) {
	  std::cout << "r = "<< rTmps[kk] << ", z = " << zTmps[kk] << std::endl;
	  }
	*/
		
	G4GenericPolycone *aVolGP = new G4GenericPolycone(aNStr, 0.0, 360.0*CLHEP::degree, 4,
							  &rTmps[0], &zTmps[0]);
	G4LogicalVolume *aVolG = new G4LogicalVolume(aVolGP, myAlumIC, aNStr);
	new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolG, aNStr + std::string("_P"),
			  volMother, false, 1, true);

	fRInCoordCDRevisedHornB.push_back(rTmps[1]);
	fZCoordCDRevisedHornB.push_back(zTmps[0] - zZeroLocalCoord); // with respect to zZero. 
	fRMaxHornB.push_back(radOuterInner);

      } // kPhi loop

      // Keep track of downstream length, with a small shift
      zCoordLocalCurrent += 2.0*zOuterLengthDownstrtIO2 + 0.025*CLHEP::mm;
	    
    }
    // IC cylinder just after downstream S-shape curve
    const double lengthICCurrEq = (4595.27 - 224.99 + 111.0 - 4183.07)*ratioOC*CLHEP::mm;
    {
      const double lengthICCurrEqO2 = lengthICCurrEq*0.5;
      const double radInnerICCurrEq = radICSShapedCyl;
      const double radOuterICCurrEq = radInnerICCurrEq + thickTotal;
      std::string aNStr(fInstanceName+"ICCurrEq");
	    
      G4Tubs* aVolICCurrEq = new G4Tubs(aNStr, radInnerICCurrEq, radOuterICCurrEq,
					lengthICCurrEqO2, 0.0, 360.0*CLHEP::degree);
      G4LogicalVolume* aVolICCurrEqL = new G4LogicalVolume(aVolICCurrEq, myAlumIC, aNStr);

      G4ThreeVector pos(0.0, 0.0, zCoordLocalCurrent + lengthICCurrEqO2);
      new G4PVPlacement((G4RotationMatrix *) 0, pos, aVolICCurrEqL, aNStr + std::string("_P"),
			volMother, false, 1, true);

      // Start, mid and end points along the cylinder
      fRInCoordCDRevisedHornB.push_back(radOuterICCurrEq);
      fZCoordCDRevisedHornB.push_back(zCoordLocalCurrent - zZeroLocalCoord);
      fRMaxHornB.push_back(radOuterInner);

      fRInCoordCDRevisedHornB.push_back(radOuterICCurrEq);
      fZCoordCDRevisedHornB.push_back(zCoordLocalCurrent + lengthICCurrEqO2 - zZeroLocalCoord);
      fRMaxHornB.push_back(radOuterInner);

      fRInCoordCDRevisedHornB.push_back(radOuterICCurrEq);
      fZCoordCDRevisedHornB.push_back(zCoordLocalCurrent + lengthICCurrEq - zZeroLocalCoord);
      fRMaxHornB.push_back(radOuterInner);

      // Update local z location
      zCoordLocalCurrent = pos[2] + lengthICCurrEqO2 + 0.025*CLHEP::mm;

    }
    // OC downstream bend around ceramic ring: use 3 cylinders
    const double radiusOCB1 = radOuterOC + 97.22*CLHEP::mm; // 692.62*CLHEP::mm;
    const double radiusOCB2 = radOuterOC + 71.82*CLHEP::mm; // 667.22*CLHEP::mm;
    const double radiusOCB3 = radOuterOC + 189.3*CLHEP::mm; // 784.70*CLHEP::mm;
    const double thickOCB1 = 41.27*CLHEP::mm;
    // Scale this to avoid upstream overlaps if varying the OC length
    const double thickOCB2 = ratioOC < 1.0 ? 138.11*ratioOC*CLHEP::mm : 138.11*CLHEP::mm;
    const double thickOCB3 = 25.4*CLHEP::mm;
    //const double OCEndZStart = zZeroLocalCoord + spacerUstrFlange + lengthOC + 0.010*CLHEP::mm;
    {
      // Extend radially
      std::string aNStr1(fInstanceName+"OCDSBend1");
      G4Tubs* aVol1 = new G4Tubs(aNStr1, radInnerOC, radiusOCB1, 0.5*thickOCB1,
				 0.0, 360.0*CLHEP::degree);

      G4LogicalVolume* aVol1L = new G4LogicalVolume(aVol1, myAlumOC, aNStr1);
      G4ThreeVector pos1(0.0, 0.0, zLocalDwnstrOCFlange + thickOCB1*0.5);
      new G4PVPlacement((G4RotationMatrix*) 0, pos1, aVol1L, aNStr1 + std::string("_P"),
			volMother, false, 1, true);

      // Extend longitudinally
      std::string aNStr2(fInstanceName+"OCDSBend2");
      G4Tubs* aVol2 = new G4Tubs(aNStr2, radiusOCB2, radiusOCB1, 0.5*thickOCB2,
				 0.0, 360.0*CLHEP::degree);

      G4LogicalVolume* aVol2L = new G4LogicalVolume(aVol2, myAlumOC, aNStr2);
      G4ThreeVector pos2(0.0, 0.0, zLocalDwnstrOCFlange + thickOCB1 + thickOCB2*0.5);
      new G4PVPlacement((G4RotationMatrix*) 0, pos2, aVol2L, aNStr2 + std::string("_P"),
			volMother, false, 1, true);

      // Extend radially again
      std::string aNStr3(fInstanceName+"OCDSBend3");
      G4Tubs* aVol3 = new G4Tubs(aNStr3, radiusOCB2, radiusOCB3, 0.5*thickOCB3,
				 0.0, 360.0*CLHEP::degree);

      G4LogicalVolume* aVol3L = new G4LogicalVolume(aVol3, myAlumOC, aNStr3);
      G4ThreeVector pos3(0.0, 0.0, zLocalDwnstrOCFlange + thickOCB1 + thickOCB2 + thickOCB3*0.5);
      new G4PVPlacement((G4RotationMatrix*) 0, pos3, aVol3L, aNStr3 + std::string("_P"),
			volMother, false, 1, true);
	    
    }	
    // Short downstream inner conductor radial equalization section
    const double endICEqLength = 28.58*ratioOC*CLHEP::mm;
    {
      // Extend radially
      std::string aNStr(fInstanceName+"EndICEq");
      G4Tubs* aVol = new G4Tubs(aNStr, radICSShapedCyl, radInnerOC, 0.5*endICEqLength,
				0.0, 360.0*CLHEP::degree);

      G4LogicalVolume* aVolL = new G4LogicalVolume(aVol, myAlumIC, aNStr);
      G4ThreeVector pos(0.0, 0.0, zCoordLocalCurrent + 0.5*endICEqLength);
      new G4PVPlacement((G4RotationMatrix*) 0, pos, aVolL, aNStr + std::string("_P"),
			volMother, false, 1, true);
    }
    // Ceramic ring, assume alumina i.e. aluminium oxide (Al2O3)
    const double radiusCeramic = radInnerOC + 51.19*CLHEP::mm;
    const double thickCeramic = zCoordLocalCurrent - zLocalDwnstrOCFlange - thickOCB1;
    //std::cout<<"thickCeramic = "<<zCoordLocalCurrent<<" - "<<zLocalDwnstrOCFlange<<" - "
    //         <<thickOCB1<<" = "<<thickCeramic<<std::endl;
    G4Material* alumina = G4Material::GetMaterial("Alumina");
    {
      std::string aNStr(fInstanceName+"Ceramic");
      G4Tubs* aVol = new G4Tubs(aNStr, radInnerOC, radiusCeramic, 0.5*thickCeramic,
				0.0, 360.0*CLHEP::degree);

      G4LogicalVolume* aVolL = new G4LogicalVolume(aVol, alumina, aNStr);
      G4ThreeVector pos(0.0, 0.0, zLocalDwnstrOCFlange + thickOCB1 + 0.5*thickCeramic);
      new G4PVPlacement((G4RotationMatrix*) 0, pos, aVolL, aNStr + std::string("_P"),
			volMother, false, 1, true);
    }
    // Flange sections after ceramic ring for stripline connection; use outer conductor aluminium
    const double radiusConn3 = radiusCeramic + 20.83*CLHEP::mm;
    const double lengthConn3End = 25.4*CLHEP::mm;
    const double lengthConn3 = 115.89*CLHEP::mm; // don't subtract lengthConn3End to give gap with OC
    const double zConn3 = zLocalDwnstrOCFlange + thickOCB1 + thickCeramic - lengthConn3End + 0.5*lengthConn3;
    const double lengthConn4 = 25.4*CLHEP::mm;
    // Assume same radial extent as outer conductor end piece, starting from ceramic outer radius
    const double radiusConn4 = radiusCeramic + (radiusOCB3 - radiusOCB2);
    {
      std::string aNStr1(fInstanceName+"Conn1");
      G4Tubs* aVol1 = new G4Tubs(aNStr1, radInnerOC, radiusCeramic, 0.5*endICEqLength,
				 0.0, 360.0*CLHEP::degree);

      G4LogicalVolume* aVol1L = new G4LogicalVolume(aVol1, myAlumOC, aNStr1);
      G4ThreeVector pos1(0.0, 0.0, zCoordLocalCurrent + 0.5*endICEqLength);
      new G4PVPlacement((G4RotationMatrix*) 0, pos1, aVol1L, aNStr1 + std::string("_P"),
			volMother, false, 1, true);

      std::string aNStr2(fInstanceName+"Conn2");
      G4Tubs* aVol2 = new G4Tubs(aNStr2, radICSShapedCyl, radiusCeramic, 0.5*endICEqLength,
				 0.0, 360.0*CLHEP::degree);

      G4LogicalVolume* aVol2L = new G4LogicalVolume(aVol2, myAlumOC, aNStr2);
      G4ThreeVector pos2(0.0, 0.0, zCoordLocalCurrent + 1.5*endICEqLength);
      new G4PVPlacement((G4RotationMatrix*) 0, pos2, aVol2L, aNStr2 + std::string("_P"),
			volMother, false, 1, true);

      std::string aNStr3(fInstanceName+"Conn3");
      G4Tubs* aVol3 = new G4Tubs(aNStr3, radiusCeramic, radiusConn3, 0.5*lengthConn3,
				 0.0, 360.0*CLHEP::degree);

      G4LogicalVolume* aVol3L = new G4LogicalVolume(aVol3, myAlumOC, aNStr3);
      G4ThreeVector pos3(0.0, 0.0, zConn3);
      new G4PVPlacement((G4RotationMatrix*) 0, pos3, aVol3L, aNStr3 + std::string("_P"),
			volMother, false, 1, true);

      std::string aNStr4(fInstanceName+"Conn4");
      G4Tubs* aVol4 = new G4Tubs(aNStr4, radiusCeramic, radiusConn4, 0.5*lengthConn4,
				 0.0, 360.0*CLHEP::degree);

      G4LogicalVolume* aVol4L = new G4LogicalVolume(aVol4, myAlumOC, aNStr4);
      G4ThreeVector pos4(0.0, 0.0, zConn3 + 0.5*lengthConn3 + 0.5*lengthConn4);
      new G4PVPlacement((G4RotationMatrix*) 0, pos4, aVol4L, aNStr4 + std::string("_P"),
			volMother, false, 1, true);

      // Track starting z location and radii for the striplines
      PR.Register(fInstanceName, "ZStartEngStripL", "", pos4[2] + 0.5*lengthConn4);
      PR.Register(fInstanceName, "RInStartEngStripL", "", radICSShapedCyl);
      PR.Register(fInstanceName, "ROutStartEngStripL", "", radiusConn4);
    }

  }

  for (size_t k=0; k != fZCoordCDRevisedHornB.size(); k++) {
    fZCoordCDRevisedHornB[k] += distUpstreamToBeginIC + 0.050*CLHEP::mm;
  }

  //NuMI cross hairs are: offset 2.5mm to the side, 1mm wide in horizontal dir
  //the nubs are 1mm wide in vertical and extend 3.5mm toward the center of beam
  //6mm downstream and 18mm upstream
  //make both 18mm 
  //from Cory's Horn B&C Horn Cross Hair design
  G4Box* aVerUp=new G4Box("HornBXHairUpstreamV",0.5*CLHEP::mm,400*CLHEP::mm,9*CLHEP::mm);
  G4Box* aHorUp=new G4Box("HornBXHairUpstreamH",13./2.0*CLHEP::mm,0.5*CLHEP::mm,9*CLHEP::mm);
  
  G4Material *matXHairBe = G4Material::GetMaterial(std::string("Beryllium"));
  G4Material *matXHairAl = G4Material::GetMaterial(fHorn2AllCondMat.c_str());
  G4LogicalVolume *aVerUpL = new G4LogicalVolume(aVerUp, matXHairBe, "HornBXHairUpstreamV_L");
  G4LogicalVolume *aHorUpL = new G4LogicalVolume(aHorUp, matXHairBe, "HornBXHairUpstreamH_L");
  
  const G4double zXHairUp=-lengthMother/2.+70*CLHEP::mm;
  new G4PVPlacement((G4RotationMatrix *) 0, G4ThreeVector(-18*CLHEP::mm,0,zXHairUp),
		    aVerUpL,"HornBXHairUpstreamV_P",volMother,
		    false, 1, true);
  new G4PVPlacement((G4RotationMatrix *) 0, G4ThreeVector((-18+13./2.+0.5)*CLHEP::mm,18*CLHEP::mm,zXHairUp),
		    aHorUpL,"HornBXHairUpstreamH_P",volMother,
		    false, 1, true);
       
  //downstream
  G4Box* aVerDown=new G4Box("HornBXHairDownstreamV",0.5*CLHEP::mm,470*CLHEP::mm,9*CLHEP::mm);
  G4Box* aHorDown=new G4Box("HornBXHairDownstreamH",13./2.0*CLHEP::mm,0.5*CLHEP::mm,9*CLHEP::mm);
  G4LogicalVolume *aVerDownL = new G4LogicalVolume(aVerDown, matXHairAl, "HornBXHairDownstreamV_L");
  G4LogicalVolume *aHorDownL = new G4LogicalVolume(aHorDown, matXHairAl, "HornBXHairDownstreamH_L");
      
  //from OC conductor:
  //measured 227mm in wired
  const G4double zXHairDown=zZeroLocalCoord + spacerUstrFlange + lengthOC + 0.010*CLHEP::mm-10*CLHEP::mm+227*CLHEP::mm;
  new G4PVPlacement((G4RotationMatrix *) 0, G4ThreeVector(18*CLHEP::mm,0,zXHairDown),
		    aVerDownL,"HornBXHairDownstreamV_P",volMother,
		    false, 1, true);
  new G4PVPlacement((G4RotationMatrix *) 0, G4ThreeVector((18-13./2.-0.5)*CLHEP::mm,-18*CLHEP::mm,zXHairDown),
		    aHorDownL,"HornBXHairDownstreamH_P",volMother,
		    false, 1, true);

  // Misalignment pivot is on the horn axis, midway in z between the upstream and
  // downstream cross hairs, so that tilting the horn (RotX, RotY) shifts them by
  // the same amount in opposite directions
  // note that volMother is the same as fTopLV
  SetupMisalignmentTransform(topPos+G4ThreeVector(0,0,0.5*(zXHairUp+zXHairDown)));
  new G4PVPlacement(ApplyMisalignment(nominalPos), fTopLV,
		    fInstanceName, motherLV, false, 0, true);

  // Store coordinate transform
  G4Transform3D motherTrans=PR.GetValue<G4Transform3D>(motherLV->GetName(),"Global2Local");
  PR.Register<G4Transform3D>(fInstanceName,"Global2Local","",ApplyMisalignment(nominalPos)*motherTrans);
  
  //
  // Check the exact R/Z coordinates...
  //
  //std::cerr << " Dump of the R/Z map, accurate, for the magnetic field " << std::endl; 
  //for (size_t k=0; k != fZCoordCDRevisedHornB.size(); k++) {
  //  std::cerr << "  " << k << " " << fRInCoordCDRevisedHornB[k] << " " << fZCoordCDRevisedHornB[k] << std::endl;
  //}

}

void LBNFGeoStandardEngHornB::ConstructSDandField() {
  fField = std::make_unique<LBNFMagFieldHorn>(fInstanceName);
  fFieldManager = std::make_unique<G4FieldManager>();
  fFieldManager->SetDetectorField(fField.get());
  fFieldManager->CreateChordFinder(fField.get());
 
  fTopLV->SetFieldManager(fFieldManager.get(), true);
}


// Makes this builder selectable from a macro as /LBNF/geo/addComponent StandardEngHornB HornB TargetHall
REGISTER_GEOMETRY_COMPONENT(LBNFGeoStandardEngHornB, "StandardEngHornB")
