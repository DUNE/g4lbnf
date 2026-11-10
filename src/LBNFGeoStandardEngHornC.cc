#include "LBNFGeoStandardEngHornC.hh"
#include "LBNFGeoComponentFactory.hh"
#include "LBNFMagFieldHorn.hh"
#include "LBNERunManager.hh"
#include "G4Material.hh"
#include "G4Tubs.hh"
#include "G4Box.hh"
#include "G4Cons.hh"
#include "G4GenericPolycone.hh"
#include "G4LogicalVolume.hh"
#include "G4PVPlacement.hh"
#include "G4FieldManager.hh"

LBNFGeoStandardEngHornC::LBNFGeoStandardEngHornC(const G4String& instanceName)
  : LBNFGeoComponent(instanceName) {
  auto& PR = LBNFParameterRegistry::Instance();
  fEnabled=PR.Register<G4bool>(fInstanceName, "Enabled", "", true);
}

void LBNFGeoStandardEngHornC::Construct(G4LogicalVolume* motherLV) {
  auto& PR = LBNFParameterRegistry::Instance();
  if (!PR.GetValue<G4bool>(fInstanceName, "Enabled") )
    return;

  G4double topVolLength = 4283.82*CLHEP::mm;
  G4ThreeVector topPos(0, 0, 18358.512*CLHEP::mm); //fine tune to match old g4lbnf setup
  G4RotationMatrix* topRot=new G4RotationMatrix();
  G4Transform3D nominalPos(*topRot, topPos);
  SetupMisalignmentTransform(topPos); // pivot point (here we misalign horn top vol)
  
  auto solid = new G4Tubs(fInstanceName+"Solid", 0, 120*CLHEP::cm,
			  topVolLength/2., 0, 360*CLHEP::deg);
  fTopLV = new G4LogicalVolume(solid, G4Material::GetMaterial("Air"), fInstanceName);
  new G4PVPlacement(ApplyMisalignment(nominalPos), fTopLV,
		    fInstanceName, motherLV, false, 0, true);

  // Configure stripline variables and store coordinate transform
  PR.SetValue<G4bool>(fInstanceName+"Stripline","IsDownstream", false);
  PR.SetValue<G4String>(fInstanceName+"Stripline","HornName", fInstanceName);
  G4Transform3D motherTrans=PR.GetValue<G4Transform3D>(motherLV->GetName(),"Global2Local");
  PR.Register<G4Transform3D>(fInstanceName,"Global2Local","",ApplyMisalignment(nominalPos)*motherTrans);

  //////////////////////////////////////////////////////////////////////////////
  // Code below copy pasted from old g4lbnf setup. It was consolidated
  // from various DetectorConstruction, VolumePlacement, and Surveyor parts
  // For provenance you need to look at the code before geometry restructure.
  // I adapted volume names so RZ finding algorithm in LBNFMagFieldHorn can
  // find the boundaries automatically. Filling RZ points here is obsolete 
  // and will be removed in future code cleanup.
  // Combination fInstanceName+"IC" and fInstanceName+"OC" reserved for inner
  // and outer conductor pieces.
  // Parameters calculated below and needed elsewhere are stored in
  // parameter registry (using PR.Register or PR.SetValue).
  //////////////////////////////////////////////////////////////////////////////

  std::vector<G4double> fZCoordCDRevisedHornC;
  std::vector<G4double> fRInCoordCDRevisedHornC;
  std::vector<G4double> fRMaxHornC;
  std::vector<std::string> fHorn3IC;
  G4double fWaterLayerThickInHorns=1*CLHEP::mm;
  bool fCheckVolumeOverLapWC=true;
  //G4double fThickICDRevisedHornC=4.0*CLHEP::mm;
  G4double fHornCOCInRad = 600.0*CLHEP::mm;
  G4double fStandHornCOCLength=(2696.96 - 28.58 - 611.19 + 406.4 + 150.0)*CLHEP::mm;;
  G4double fHornCOCLength=fStandHornCOCLength;
  G4String fHorn3InnerCondMat= G4String("Aluminum");
  G4String fHorn3AllCondMat = G4String("Aluminum");
  G4String header=GetInstanceName();
  size_t fLBNFOptimConceptDesignHornCNumStepIC[10]; // number of major subsections of of the inner conductor.

  fHornsPolyListRinThickZVects.resize(3);
  fUseHornsPolyNumInnerPts.resize(3);
  fMotherHornsAllLengths.resize(3);
  fMotherHornsAllRads.resize(3);
  fHornsPolyOuterRadius.resize(3);
  fHornsPolyZStartPos.resize(3);
  {
     SetUseHornsPolyNumInnerPts(3, 33); /// Obtained by counting the number of instance of SetUseHornsPolyNumInnerPts
     const double outRadMax = (811.5 + 2.0)*CLHEP::mm; // Drawing F10071771.  with 2 mm clearance

     // Driven by the upstream Current Equalizer section outer, upstream flange.  
     // Includes the upstream and downstream Inner to Outer transition. 
     // Also (the ~ 2 cm ) the thickness of the downstream flange, and the upstream few cm length of the 
     // current transition sections.  does not includes the downstream section of these. 
     const double distUpstreamIOToBeginIC = (237.451 - 106.0479 + 0.025)*CLHEP::mm;
     const double distUpstrCurrEQToBeginIC = (926.0 + 0.025)*CLHEP::mm;
     G4ThreeVector v1(outRadMax, 0.05, 0.00);
     SetHornsPolyInnerThreeVect(3, 0, v1);
     const double inRadMinCurrEq = (707.0 - 1.0)*CLHEP::mm;
     G4ThreeVector v2(inRadMinCurrEq, 4.000, 1.00);
     SetHornsPolyInnerThreeVect(3, 1, v2);
     bool sC = true; // GetUseStandardEngHornC();
     const double inRadMin = sC ? 270.0*CLHEP::mm : 284.0*CLHEP::mm; // Inner inner radius. Exact, clearance of 150 microns or so in Horn1PolyM1
                                                                     // declaration; see Drawing F10071765
     G4ThreeVector v2a(inRadMinCurrEq, 4.000, distUpstrCurrEQToBeginIC - 1.0*CLHEP::mm - distUpstreamIOToBeginIC);
     SetHornsPolyInnerThreeVect(3, 2, v2a);
     
     G4ThreeVector v2b(inRadMin, 4.000, distUpstrCurrEQToBeginIC - 1.0*CLHEP::mm);
     SetHornsPolyInnerThreeVect(3, 3, v2b);
     
     double zzTmp = (336.8430*CLHEP::mm + distUpstrCurrEQToBeginIC);
     G4ThreeVector v3(inRadMin, 4.0, zzTmp); // Inner radius starts increasing
     int iNumPt = 4;
     SetHornsPolyInnerThreeVect(3, iNumPt, v3);
     fLBNFOptimConceptDesignHornCNumStepIC[0] = 3;
     //
     // A radial curve
     const double distZPtU1 = (398.2670 - 336.8430)*CLHEP::mm;
     const double deltaRU1 = inRadMin - 262.9119*CLHEP::mm;
     const double thetaArcU1 = std::atan(deltaRU1/(0.5*distZPtU1));
     const double outRadU1 = distZPtU1/std::sin(thetaArcU1);
     const int numStepU1 = 8; // should be fine enough
     const double thetaStepU1 = thetaArcU1/numStepU1;
     for (int iStepU1 = 0; iStepU1 != numStepU1; iStepU1++) {
       const double thU1 = thetaStepU1*(iStepU1+1);
       const double rrU1 = inRadMin - outRadU1 * (1.0 - std::cos(thU1));
       const double dzU1 = outRadU1*std::sin(thU1);
       G4ThreeVector vTmpU1(rrU1, 4.0, zzTmp + dzU1);
       iNumPt++;
       SetHornsPolyInnerThreeVect(3, iNumPt, vTmpU1);
     }
     fLBNFOptimConceptDesignHornCNumStepIC[1] = numStepU1;
     zzTmp += 216.2623*CLHEP::mm; // Now we go straight to the next intersection
     const double distZPtU2 = (586.2743 - 553.1053)*CLHEP::mm; 
     const double inRadMinU2 = 142.3876*CLHEP::mm; 
     G4ThreeVector vU1ToU2(inRadMinU2, 4.000, zzTmp); iNumPt++;
     SetHornsPolyInnerThreeVect(3, iNumPt, vU1ToU2);
     fLBNFOptimConceptDesignHornCNumStepIC[2] = 1;
     const double innerRadNeck = 131.0*CLHEP::mm;
     const double deltaRadMinU32 = inRadMinU2 - innerRadNeck;
     const double distZPtU2byHalf = 0.5*distZPtU2;
     const double thetaArcU2 = std::atan(deltaRadMinU32/(distZPtU2byHalf));
     const int numStepU2 = 6; // should be fine enough 
     const double thetaStepU2 = thetaArcU2/numStepU2;
     const double outRad2 = distZPtU2/std::sin(thetaArcU2);
     double thetaCurrU2 = thetaArcU2;  
     for (int iStepU2 = 0; iStepU2 != numStepU2; iStepU2++) {
       thetaCurrU2 -= thetaStepU2;
       const double drrU2 = outRad2*(1.0-std::cos(thetaCurrU2));
       const double dzU2 = outRad2*std::sin(thetaCurrU2);
       G4ThreeVector vTmpU2(innerRadNeck + drrU2, 4.0, zzTmp + distZPtU2 - dzU2);
       iNumPt++;
       SetHornsPolyInnerThreeVect(3, iNumPt, vTmpU2);
     }
     zzTmp += distZPtU2;
     fLBNFOptimConceptDesignHornCNumStepIC[3] = numStepU2;
     //
     // Next we have the neck
     // 
     if (sC) {
	 zzTmp += (778.16 - 650.8)*CLHEP::mm;
     } else {
	 zzTmp += 118.9697*CLHEP::mm;
     }
     G4ThreeVector vNeckD(innerRadNeck, 4.000, zzTmp); iNumPt++;
     SetHornsPolyInnerThreeVect(3, iNumPt, vNeckD);
     fLBNFOptimConceptDesignHornCNumStepIC[4] = 1;
     //
     // Neck to downstream cone transition
     const double distZPtD1 = (147.8974 - 118.9697)*CLHEP::mm;
     const double innerRadD1 = 135.4465*CLHEP::mm;
     const double deltaInnerRadD1 = innerRadD1 - innerRadNeck;
     // const double thetaArcD1 = std::atan(deltaInnerRadD1/distZPtD1byHalf);
     // theta is a bit bigger than the other case... refine
     const double outRad3 = (distZPtD1*distZPtD1 + deltaInnerRadD1*deltaInnerRadD1)/(2.0*deltaInnerRadD1);
     const double thetaArcD1 = std::asin(distZPtD1/outRad3);
     const int numStepD1 = 4;
     const double thetaStepD1 = thetaArcD1/numStepD1;
     double thetaCurrD1 = 0.0;
     for (int iStepD1 = 0; iStepD1 != numStepD1; iStepD1++) {
       thetaCurrD1 += thetaStepD1;
       const double drrD1 = outRad3*(1.0-std::cos(thetaCurrD1));
       const double dzD1 = outRad3*std::sin(thetaCurrD1);
       G4ThreeVector vTmpD1(innerRadNeck + drrD1, 4.0, zzTmp + dzD1);
       iNumPt++;
       SetHornsPolyInnerThreeVect(3, iNumPt, vTmpD1);
     }
     zzTmp += distZPtD1;
     fLBNFOptimConceptDesignHornCNumStepIC[5] = numStepD1;
     //
     // The downstream cone. 
     //
     const double innerRadD2 = 357.7245*CLHEP::mm;
     const double distZPtD2 = sC ? (1565.69 - 778.16)*CLHEP::mm : 735.5382*CLHEP::mm;
     zzTmp += distZPtD2;
     G4ThreeVector vTmpD2(innerRadD2, 4.0, zzTmp);
     iNumPt++;
     SetHornsPolyInnerThreeVect(3, iNumPt, vTmpD2);
     fLBNFOptimConceptDesignHornCNumStepIC[6] = 1;
     //
     // The last curve section.
     //
     const double distZPtD3 = 28.9277*CLHEP::mm;
     const double distZPtD3byHalf = 0.5*distZPtD3;
     const double innerRadD3 = 362.0*CLHEP::mm;
     const double deltaInnerRadD3 = innerRadD3 - innerRadD2;
     const double thetaArcD3 = std::atan(deltaInnerRadD3/distZPtD3byHalf);
     const int numStepD3 = 4;
     const double thetaStepD3 = thetaArcD3/numStepD3;
     const double outRad5 = distZPtD3/std::sin(thetaArcD3);
     double thetaCurrD3 = thetaArcD3;
     for (int iStepD3 = 0; iStepD3 != numStepD3; iStepD3++) {
       thetaCurrD3 -= thetaStepD3;
       const double drrD3 = outRad5*(1.0-std::cos(thetaCurrD3));
       const double dzD3 = outRad5*std::sin(thetaCurrD3);
       G4ThreeVector vTmpD3(innerRadD3 - drrD3, 4.0, zzTmp + distZPtD3 - dzD3);
       iNumPt++;
       SetHornsPolyInnerThreeVect(3, iNumPt, vTmpD3);
     }
     zzTmp += distZPtD3;
     fLBNFOptimConceptDesignHornCNumStepIC[7] = numStepD3;
     // The downstream tube..
     if (sC) {
	 zzTmp += (2123.87 - 1565.69)*CLHEP::mm;
     } else {
	 zzTmp += 554.3802*CLHEP::mm;
     }
     G4ThreeVector vTmpD5(innerRadD3, 4.0, zzTmp);
     iNumPt++;
     SetHornsPolyInnerThreeVect(3, iNumPt, vTmpD5);
     // We add a 45 degree section for to the downstream torus 
     zzTmp += 138.0*CLHEP::mm; // with 10 mm clearance... 
     // The downstream tube.. 
     G4ThreeVector vTmpD6(innerRadD3, 4.0, zzTmp);
     iNumPt++;
     SetHornsPolyInnerThreeVect(3, iNumPt, vTmpD6);
     // Going up to the inner radius of the outer conductor 
     zzTmp += 0.5*CLHEP::mm;
     G4ThreeVector vTmpD7(701.0*CLHEP::mm, 4.0, zzTmp);
     iNumPt++;
     SetHornsPolyInnerThreeVect(3, iNumPt, vTmpD7);
     fLBNFOptimConceptDesignHornCNumStepIC[8] = 1;
     SetHornsPolyOuterRadius(3, outRadMax);
     //const double zStartHorn3SetUser = this->GetHornsPolyZStartPos(3);
     const double zStartHorn3Set = this->GetHornsPolyZStartPos(3) - distUpstrCurrEQToBeginIC + 0.5*131.254*CLHEP::mm;
     // last number is the radius of the upstream I/O transition. 
     this->SetHornsPolyZStartPos(3, zStartHorn3Set);
      //Place it such that the start of the effective field region is 1/2 way between the start of 
      // of the upstream IO trnasition, and the beginning of the IC at the same location as 
     //std::cerr << " Shifting start of Horn3 magnetic field region from " << zStartHorn3SetUser 
     //        << " to " << zStartHorn3Set << " to take into account current Eq and  I/O transition. " << std::endl;
  }

  // Boolean for using the standardized Horn C engineering design
  bool sC = true; //GetUseStandardEngHornC();
  
  const double in = 25.4*CLHEP::mm;

  //const double zShiftMotherCoords = 0.005*CLHEP::mm; // We have little room in this case.. 

  const size_t nSegUpstrIO = 20;
  const double distUpstrCurrEQToBeginIC = sC ? 1340.0*CLHEP::mm : (926.0 + 0.025)*CLHEP::mm;

  // Ad-hoc z shift correction to align polygons for the standardized Horn C, since
  // PreparePolyconForConceptHornC() assumes dimensions and positions that are different
  const double zMotherShift = (926.0*CLHEP::mm - distUpstrCurrEQToBeginIC);

  const double deltaPhiUpstrIO = M_PI/nSegUpstrIO;
  const double radOuterUpstIO = 131.254*CLHEP::mm; // Drawing F10071765 accurate to ~100 microns 
  const double radInnerUpstIO = 125.25*CLHEP::mm; //
  const double radInnerInner = sC ? 270.0*CLHEP::mm : 284.0*CLHEP::mm;
  const double thickInner = 4.0*CLHEP::mm;
  //  fThickICDRevisedHornC = thickInner; // for the magnetic field accurate definition of fiducials.

  const double zZeroLocalCoord = -0.5*topVolLength + distUpstrCurrEQToBeginIC + 0.010*CLHEP::mm;
  const double zStartUpstrIOC = zZeroLocalCoord - radOuterUpstIO - 1.050*CLHEP::mm; // 1 mm from the clearance def. in mother volume
    
  // Variables for the upstream sections for the standardized horn that are used in various places
  const double lengthICCurrEq = (549.28 - 225.09)*CLHEP::mm;
  const double lengthICCurrEqO2 = lengthICCurrEq*0.5;
  const double radICSShapedCyl = 507.47*CLHEP::mm;
  const double thickTotal = 12.70*CLHEP::mm;
  const double radInnerICCurrEq = radICSShapedCyl;
  const double radOuterICCurrEq = radInnerICCurrEq + thickTotal;

  const double zStartUpstrIO = zZeroLocalCoord - 1.0*CLHEP::mm;
  const double zOuterLengthUpstrIO2 = 0.5*(225.09 + 90.31)*CLHEP::mm; // half length of S-shape
  const double zEndUpstrIO = zStartUpstrIO - 2.0*zOuterLengthUpstrIO2;

  // Outer conductor radii and length
  const double radInnerOC = sC ? fHornCOCInRad : 634.0*CLHEP::mm;
  const double radOuterOC = sC ? radInnerOC + 25.4*CLHEP::mm : 650.0*CLHEP::mm;
  const double lengthOCBody = sC ? fHornCOCLength : (1682.606 - 0.250)*CLHEP::mm;
  // Ratio of actual conductor length with nominal value. Ignore the upstream inner conductor (IC) S-shape
  // region, which remains fixed for all OC lengths, and rescale the rest of the downstream IC sections
  const double deltaL = lengthICCurrEq + 2.0*zOuterLengthUpstrIO2;
  const double ratioOC = sC ? (lengthOCBody - deltaL)/(fStandHornCOCLength - deltaL) : 1.0;
  //  std::cout<<"HornC OC length = "<<lengthOCBody<<" mm, nominal = "<<fStandHornCOCLength
  //	   <<" mm, deltaL = "<<deltaL<<" mm, ratio = "<<ratioOC<<std::endl;
    
  //std::cerr << " .....Mother Volume name " << fTopLV->GetName() << "  zShiftMother "
  //	    << zShiftMotherCoords << ", zZeroLocalCoord " << zZeroLocalCoord << std::endl;
    
  std::vector<double> zTmps(10, 0.0); std::vector<double> rTmps(10, 0.0); // more room for later
  G4ThreeVector zeroC(0.0, 0.0, 0.0);
    
  G4Material *myAlumina = G4Material::GetMaterial("Alumina");      
  G4Material *myAlumIC = G4Material::GetMaterial(fHorn3InnerCondMat.c_str());
  G4Material *myAlumOC = G4Material::GetMaterial(fHorn3AllCondMat.c_str());
  if (fHorn3AllCondMat.find("Alum") != std::string::npos) {
    myAlumina = G4Material::GetMaterial(fHorn3AllCondMat.c_str());
  }
  G4Material *myWater = 0;
  if (fWaterLayerThickInHorns > 1.0e-6) {myWater = G4Material::GetMaterial("Water");}

  const size_t nSegUpstrIOBy2 = nSegUpstrIO/2;

  // Original conceptual design
  if (!sC) {

    fZCoordCDRevisedHornC.resize(nSegUpstrIOBy2);
    fRInCoordCDRevisedHornC.resize(nSegUpstrIOBy2);
    fRMaxHornC.resize(nSegUpstrIOBy2);

    for (size_t kPhi = 0; kPhi != nSegUpstrIO; kPhi++ ) {
      std::ostringstream aNStrStr; aNStrStr <<  header << "UpstrIOSect" << kPhi; 
      std::string aNStr(aNStrStr.str());
      fHorn3IC.push_back(aNStr);      // Added 20220210 -Pierce Weatherly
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
      // std::cerr << " At kPhi " << kPhi << "  Phi0 " << phi0 << "  Phi1 " << phi1 << " rZVector " << std::endl;
      // for (size_t kk=0; kk != 4; kk++) std::cerr << "     " << rTmps[kk] << "      " <<
      // zTmps[kk] << " " << std::endl;
      G4GenericPolycone *aVolGP = new G4GenericPolycone(aNStr, 0.0, 360.0*CLHEP::degree, 4, &rTmps[0], &zTmps[0]);
      G4LogicalVolume *aVolG = new G4LogicalVolume(aVolGP, myAlumIC, aNStr);
      new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolG, aNStr + std::string("_P"),
			fTopLV, false, 1, true);
      if (kPhi < nSegUpstrIO/2) {
	fRInCoordCDRevisedHornC[nSegUpstrIOBy2 - 1 - kPhi] = rTmps[1];
	fZCoordCDRevisedHornC[nSegUpstrIOBy2 - 1 - kPhi] = zTmps[1] - zZeroLocalCoord; // with respect to zZero.
	fRMaxHornC[nSegUpstrIOBy2 - 1 - kPhi] = radOuterOC;
	// In local coordinate of the mother volume.  
      }					
    }
    //
    // The IC Upstream Out transition flange, nicely curved in the real model... We approximate
    // by a polycone. 
    //
    const double radOuterICFlTr = 628.0*CLHEP::mm; 
    const double radInnerICFlTr = 538.5*CLHEP::mm;
    {
      zTmps.resize(20); rTmps.resize(20);
      const double radInnerBig = 40.0*CLHEP::mm;
      const double radOuterSmall = 15.0*CLHEP::mm;
      const size_t numPtsBig = 8; 
      const size_t numPtsSmall = 4;
      const double phiStepBig = (M_PI/2)/numPtsBig;
      const double phiStepSmall = (M_PI/2)/numPtsSmall;
      for (size_t i=0; i!= numPtsBig+1; i++) {
	const double phiC = i*phiStepBig;
	zTmps[i] = radInnerBig*std::sin(phiC);
	rTmps[i] = radInnerICFlTr + radInnerBig - radInnerBig*std::cos(phiC);
      }
      zTmps[numPtsBig+1] = zTmps[numPtsBig];
      rTmps[numPtsBig+1] = radOuterICFlTr;
      zTmps[numPtsBig+2] = 15.0*CLHEP::mm;
      rTmps[numPtsBig+2] = radOuterICFlTr;
      for (size_t i=0; i != (numPtsSmall+1); i++) {
        const double phiC = i*phiStepSmall;
        zTmps[numPtsBig+3+i] = radOuterSmall*std::cos(phiC);
        rTmps[numPtsBig+3+i] = radInnerICFlTr + thickInner + radOuterSmall*(1.0 - std::sin(phiC));
      }
      for (size_t i=0; i != zTmps.size(); i++) {
	zTmps[i] += zZeroLocalCoord + 0.050*CLHEP::mm;  // possible collision with I/O section
      }
      const size_t numPtsFinal = numPtsBig + 3 + numPtsSmall + 1;
      /*
	std::ofstream fOutTmp("./RZICUpstrFl.txt");					
	std::cerr << " Dump of Polycon for IC Upstream Flange " << std::endl; 
	fOutTmp  << " i Z R " << std::endl;					
	for(size_t i=0; i != numPtsFinal; i++) {
        fOutTmp << " " << i << " " << zTmps[i] << " " << rTmps[i] << std::endl;
	}
	std::cerr << " And Quit ... " << std::endl; exit(2);
	fOutTmp.close();
      */					
      std::string aNStrTmp(header); aNStrTmp += std::string("ICFlUTr");
      G4GenericPolycone *aVolICFlG = new G4GenericPolycone(aNStrTmp, 0.0, 360.0*CLHEP::degree, 
							   numPtsFinal, &rTmps[0], &zTmps[0]);
      G4LogicalVolume *aVolICFlGL = new G4LogicalVolume(aVolICFlG, myAlumIC, aNStrTmp);
      
      new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolICFlGL, aNStrTmp + std::string("_P"),
			fTopLV, false, 1, true);
    }
  } else {

    // Standardized Horn C. Use 3 points for the first cylinder then
    // nSegUpstrIO for the S-curve
    fZCoordCDRevisedHornC.resize(nSegUpstrIO+3);
    fRInCoordCDRevisedHornC.resize(nSegUpstrIO+3);
    fRMaxHornC.resize(nSegUpstrIO+3);
	
    std::string aNStr(fInstanceName+"ICCurrEq");  // Add fHorn3IC? 20220210 -Pierce Weatherly
    fHorn3IC.push_back(aNStr);    
    G4Tubs* aVolICCurrEq = new G4Tubs(aNStr, radInnerICCurrEq, radOuterICCurrEq,
				      lengthICCurrEqO2, 0.0, 360.0*CLHEP::degree);
    G4LogicalVolume* aVolICCurrEqL = new G4LogicalVolume(aVolICCurrEq, myAlumIC, aNStr);

    G4ThreeVector pos(0.0, 0.0, zEndUpstrIO - lengthICCurrEqO2);
    new G4PVPlacement((G4RotationMatrix *) 0, pos, aVolICCurrEqL, aNStr + std::string("_P"),
		      fTopLV, false, 1, true);
       	
    // Start, mid and end points along the cylinder
    fRInCoordCDRevisedHornC[0] = radOuterICCurrEq;
    fZCoordCDRevisedHornC[0] = pos[2] - lengthICCurrEqO2 - zZeroLocalCoord;
    fRMaxHornC[0] = radOuterOC;
	
    fRInCoordCDRevisedHornC[1] = radOuterICCurrEq;
    fZCoordCDRevisedHornC[1] = pos[2] - zZeroLocalCoord;
    fRMaxHornC[1] = radOuterOC;
	
    fRInCoordCDRevisedHornC[2] = radOuterICCurrEq;
    fZCoordCDRevisedHornC[2] = pos[2] + lengthICCurrEqO2 - zZeroLocalCoord;
    fRMaxHornC[2] = radOuterOC;

    // Upstream inner conductor S-shape for the standardized horn design
    const double radInnerInnerDw = 270.0*CLHEP::mm;
    //std::cout<<"Curved Horn C upstream IC section"<<std::endl;
	    
    const double radOuterUpstrIO = 0.5*(radICSShapedCyl + thickTotal - radInnerInnerDw)*CLHEP::mm;
    const double thickTotalBy2 = thickTotal*0.5;
    const double radInnerUpstrIO = radOuterUpstrIO - 0.5*(thickTotal + thickInner);
    const double phiStartInnerUpstrIO = 0.0;
    const double yCenterInnerUpstrIO = radInnerInnerDw + thickInner + radInnerUpstrIO; 
    const double yCenterOuterUpstrIO = radInnerInnerDw + radOuterUpstrIO; 
    //std::cout<<"zStartUpstrIO = "<<zStartUpstrIO<<std::endl;
    //std::cout<<"radInnerUpstrIO = "<<radInnerUpstrIO<<std::endl;
    //std::cout<<"radOuterUpstrIO = "<<radOuterUpstrIO<<std::endl;
    const double dPhiUpstrIO = (M_PI*0.5 - phiStartInnerUpstrIO)/nSegUpstrIOBy2;
    const double zInnerLengthUpstrIO2 = zOuterLengthUpstrIO2 - thickTotalBy2;
	
    for (size_t kPhi = 0; kPhi != nSegUpstrIO; kPhi++) {
	    
      std::ostringstream aNStrStr; aNStrStr << fInstanceName << "ICUpstrSect" << kPhi;  // Add fHorn3IC? 20220210 -Pierce Weatherly
      std::string aNStrPhi(aNStrStr.str());
	    
      const double phi0 = phiStartInnerUpstrIO + kPhi*dPhiUpstrIO + 1.0e-5;
      const double phi1 = phi0 + dPhiUpstrIO - 2.0e-5;
	    
      if (kPhi < nSegUpstrIOBy2) {
	zTmps[0] = zStartUpstrIO - zInnerLengthUpstrIO2*std::sin(phi0);
	zTmps[1] = zStartUpstrIO - zOuterLengthUpstrIO2*std::sin(phi0);
	zTmps[2] = zStartUpstrIO - zOuterLengthUpstrIO2*std::sin(phi1);
	zTmps[3] = zStartUpstrIO - zInnerLengthUpstrIO2*std::sin(phi1);
      } else {
	zTmps[0] = zEndUpstrIO + zInnerLengthUpstrIO2*std::sin(phi0) + thickTotalBy2;
	zTmps[1] = zEndUpstrIO + zOuterLengthUpstrIO2*std::sin(phi0) + thickTotalBy2;
	zTmps[2] = zEndUpstrIO + zOuterLengthUpstrIO2*std::sin(phi1) + thickTotalBy2;
	zTmps[3] = zEndUpstrIO + zInnerLengthUpstrIO2*std::sin(phi1) + thickTotalBy2;
      }
	    
      rTmps[0] = yCenterInnerUpstrIO - radInnerUpstrIO*std::cos(phi0);
      rTmps[1] = yCenterOuterUpstrIO - radOuterUpstrIO*std::cos(phi0);
      rTmps[2] = yCenterOuterUpstrIO - radOuterUpstrIO*std::cos(phi1);
      rTmps[3] = yCenterInnerUpstrIO - radInnerUpstrIO*std::cos(phi1);		
	    
      if (kPhi == nSegUpstrIOBy2-1) {
	rTmps[3] = rTmps[2];
      } else if (kPhi == nSegUpstrIOBy2) {
	rTmps[0] = rTmps[1];
      }
	    
      if (kPhi == nSegUpstrIO-1) {
	zTmps[2] = zEndUpstrIO;
	zTmps[3] = zTmps[2];
      }
	    
      /*std::cout << "At kPhi " << kPhi << "  Phi0 " << phi0 << "  Phi1 "
	<< phi1 << " rZVector " << std::endl;
	for (size_t kk = 0; kk != 4; kk++) {
	std::cout << "r = "<< rTmps[kk] << ", z = " << zTmps[kk] << std::endl;
	}
      */
	    
      G4GenericPolycone *aVolGP = new G4GenericPolycone(aNStrPhi, 0.0, 360.0*CLHEP::degree, 4,
							&rTmps[0], &zTmps[0]);
      G4LogicalVolume *aVolG = new G4LogicalVolume(aVolGP, myAlumIC, aNStrPhi);
      new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolG, aNStrPhi + std::string("_P"),
			fTopLV, false, 1, true);

      size_t index = nSegUpstrIO - kPhi + 2; // Field order = reversed geometry order
      fRInCoordCDRevisedHornC[index] = rTmps[1];
      fZCoordCDRevisedHornC[index] = zTmps[0] - zZeroLocalCoord; // with respect to zZero
      fRMaxHornC[index] = radOuterOC; // same for all points
	    	    
    } // kPhi loop

  }
    
  // Extend the conductor length from here if we need to using ratioOC.  
  // Here, the inner conductor is represented as a polygon with parameters that are specified
  // by PreparePolyconForConceptHornC() which is called *before* we can change the length
  // of the outer conductor by a macro command; we could try to call this function later, but
  // it drastically changes the mother volume position, since it depends on its parameters.
  // So we need to adjust the downstream sections as we extract the polygon z coordinates
  // to scale with any change to the outer conductor length

  double zEndOfIC = 0.0;
  { 
    size_t numPtsRinThickZ = fHornsPolyListRinThickZVects[2].size();
    size_t numPtsIC = 2*(numPtsRinThickZ - 5);
    // First point skipped, last 2 points are for the IOC transition, downstream
    std::vector<double> zc(numPtsIC);
    std::vector<double> rc(numPtsIC);
    double zValPrev(0.0), scaledZPrev(0.0);
    std::vector<G4ThreeVector>::const_iterator iRZPtr = fHornsPolyListRinThickZVects[2].begin();
    iRZPtr++; iRZPtr++; iRZPtr++; // Skip the first three
    for (size_t iPt = 0; iPt != numPtsIC; iPt++) {
      if (iPt < numPtsIC/2) {
	double zVal = -0.5*topVolLength + iRZPtr->z() + 0.025*CLHEP::mm; // small offset tune to avoid small overlap
	// Corrections for standardized Horn, with potential scaling owing to OC length
	if (sC) {
	  zVal -= zMotherShift;
	  double scaledZ(zVal);
	  if (iPt > 0) {
	    scaledZ = scaledZPrev + (zVal - zValPrev)*ratioOC;
	  }
	  zc[iPt] = scaledZ;
	  scaledZPrev = scaledZ;
	  //std::cout<<"iPt = "<<iPt<<", zc = "<<zc[iPt]<<", zVal = "<<zVal<<", zValPrev = "<<zValPrev
	  //	 <<", scaledZ = "<<scaledZ<<", scaledZPrev = "<<scaledZPrev<<std::endl;
	} else {
	  zc[iPt] = zVal;
	}
	zValPrev = zVal;
	rc[iPt] = iRZPtr->x();
	fZCoordCDRevisedHornC.push_back(zc[iPt] - zZeroLocalCoord);
	fRInCoordCDRevisedHornC.push_back(rc[iPt]);
	fRMaxHornC.push_back(radOuterOC);
      } else {
	size_t iPtBack = numPtsIC - iPt - 1;
	zc[iPt] = zc[iPtBack];
	rc[iPt] = rc[iPtBack] + thickInner;
      }
      iRZPtr++;
    }
    zEndOfIC = zc[numPtsIC/2 - 1];
    //std::cerr << " Dump of the IC Polygon .... zEndOfIC  " << zEndOfIC << " From start of IC " << 
    //  zEndOfIC - zZeroLocalCoord << std::endl;
    //for (size_t k=0; k != rc.size(); k++) {
    //  std::cerr << " " << k << " " << zc[k] << "  " << zc[k] - zZeroLocalCoord << " " << rc[k] << std::endl;
    //}
    std::string aNStrTmp(fInstanceName+"ICPoly");
    G4GenericPolycone *aVolGP = new G4GenericPolycone(aNStrTmp, 0.0, 360.0*CLHEP::degree,
						      numPtsIC, &rc[0], &zc[0]);
    G4LogicalVolume *aVolG = new G4LogicalVolume(aVolGP, myAlumIC, aNStrTmp);
    new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolG, aNStrTmp + std::string("_P"),
		      fTopLV, false, 1, true);
            
  }
  //
  // The water layers 
  //
  if (fWaterLayerThickInHorns > 1.0e-6*CLHEP::mm) { 

    const double radInnerUW1 = radInnerInner + thickInner + 0.025*CLHEP::mm;
    const double radOuterUW1 = radInnerUW1 + fWaterLayerThickInHorns;
    const double lengthUW1 = (286.0 - 0.100)*ratioOC*CLHEP::mm;
    std::string aNStrUW1(fInstanceName+"U1Water");
    G4Tubs* aVolUW1 = new G4Tubs(aNStrUW1, radInnerUW1, radOuterUW1, 0.5*lengthUW1, 0.0, 360.0*CLHEP::degree); 
    G4LogicalVolume *aVolUW1L = new G4LogicalVolume(aVolUW1, myWater, aNStrUW1);
    G4ThreeVector posUW1(0.0, 0.0, zZeroLocalCoord + 0.5*lengthUW1 + 0.025);
    new G4PVPlacement((G4RotationMatrix *) 0, posUW1, aVolUW1L, aNStrUW1 + std::string("_P"),
		      fTopLV, false, 1, true);

    //
    // we skip over the first weld. Put a polycone over a section of IC polycone.
    // This goes up to the spider support
    //
    if (!sC) {

      size_t numPtsUW2SumTmp = 0;
      for (size_t kkk=1; kkk != 6; kkk++) {numPtsUW2SumTmp += fLBNFOptimConceptDesignHornCNumStepIC[kkk];}
      size_t numPtsUW2 = 2*(2 + numPtsUW2SumTmp + 1);
      // a bit dangerous, I am relying on the geometry coded up in 
      // PreparePolyconForConceptHornC
      std::vector<double> zc(numPtsUW2);  
      std::vector<double> rc(numPtsUW2);
      std::vector<G4ThreeVector>::const_iterator iRZPtr = fHornsPolyListRinThickZVects[2].begin();
      for (int i=0; i != 4; i++) iRZPtr++; // From the geometry of the IC... We skip one more, as we already have one layer. 
      zc[0] = zZeroLocalCoord + (310.0 + 3.0)*CLHEP::mm;
      rc[0] = iRZPtr->x() + thickInner + 0.025*CLHEP::mm;
      for (size_t iPtUW2 = 1; iPtUW2 != numPtsUW2/2-1; iPtUW2++) {
	zc[iPtUW2] = -0.5*topVolLength + iRZPtr->z() + 0.025*CLHEP::mm;
	rc[iPtUW2] = iRZPtr->x() + thickInner + 0.025*CLHEP::mm;
	iRZPtr++;
      }
      std::vector<G4ThreeVector>::const_iterator iRZPtrBefDwnstrCone = iRZPtr;
      iRZPtrBefDwnstrCone--;
      //std::cerr << " Last iRZ point, beginning of downnstream cone, Z  " << iRZPtr->z() 
      //	<< " R " << iRZPtr->x() << std::endl;
      zc[numPtsUW2/2-1] = zZeroLocalCoord + (866.0 - 0.6)*CLHEP::mm; // up to spider support.
      rc[numPtsUW2/2-1] = (179.2558 + 0.1)*CLHEP::mm;
      for (size_t iPtUW2 = numPtsUW2/2; iPtUW2 != numPtsUW2; iPtUW2++) {
	size_t iPtUW2R = numPtsUW2 - iPtUW2 - 1;
	zc[iPtUW2] = zc[iPtUW2R];
	rc[iPtUW2] = rc[iPtUW2R] + fWaterLayerThickInHorns;
      }
      std::string aNStrUW2(fInstanceName+"U2Water");
      //std::cerr << " Dump of the upstream Water Polygon ICU2Water " << std::endl;
      //for (size_t k=0; k != rc.size(); k++) {
      //	std::cerr << " " << k << " " << zc[k] << "  " << zc[k] - zZeroLocalCoord << " " << rc[k] << std::endl;
      //}
	  
      G4GenericPolycone *aVolGPUW2 = new G4GenericPolycone(aNStrUW2, 0.0, 360.0*CLHEP::degree,
							   numPtsUW2, &rc[0], &zc[0]);
      G4LogicalVolume *aVolGUW2L = new G4LogicalVolume(aVolGPUW2, myAlumIC, aNStrUW2);
      new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolGUW2L, aNStrUW2 + std::string("_P"),
			fTopLV, false, 1, true);
	  
      //
      // We skip the spider support, Put a polycone over a section of IC polycone. Up to the downstream weld 
      //
      size_t numPtsCW0 = 2*(1 + fLBNFOptimConceptDesignHornCNumStepIC[7] + 1);
      std::cerr << " Number of pst water layer, numPtsCW0 " << numPtsCW0 << std::endl; 
      zc.resize(numPtsCW0);
      rc.resize(numPtsCW0);
      iRZPtr = iRZPtrBefDwnstrCone;
      iRZPtr++;// This should be the beginning of the last curve.
      // Again, if the IC description changes, this be must re-adjusted. (the 3 in the line above). 
      zc[0] = zZeroLocalCoord + (893.8916 + 0.1)*CLHEP::mm;
      rc[0] = (187.9 + thickInner + 0.025)*CLHEP::mm;
      for (size_t iPtCW0 = 1; iPtCW0 != numPtsCW0/2-1; iPtCW0++) {
	zc[iPtCW0] = -0.5*topVolLength + iRZPtr->z() + 0.025*CLHEP::mm;
	rc[iPtCW0] = iRZPtr->x() + thickInner + 0.025*CLHEP::mm;
	iRZPtr++;
      }
      zc[numPtsCW0/2-1] = zZeroLocalCoord + (1525.9205 - 0.1)*CLHEP::mm;
      rc[numPtsCW0/2-1] = 366.0*CLHEP::mm + thickInner + 0.025*CLHEP::mm; // return back loop 
      for (size_t iPtCW0 = numPtsCW0/2; iPtCW0 != numPtsCW0; iPtCW0++) {
	size_t iPtCW0R = numPtsCW0 - iPtCW0 - 1;
	zc[iPtCW0] = zc[iPtCW0R];
	rc[iPtCW0] = rc[iPtCW0R] + fWaterLayerThickInHorns;
      }
      //std::cerr << " Dump of the upstream Water Polygon ICDw0Water " << std::endl;
      //for (size_t k=0; k != rc.size(); k++) {
      //	std::cerr << " " << k << " " << zc[k] << "  " << zc[k] - zZeroLocalCoord << " " << rc[k] << std::endl;
      //}
      std::string aNStrCW0(fInstanceName+"Dw0Water");
      G4GenericPolycone *aVolGPCW0 = new G4GenericPolycone(aNStrCW0, 0.0, 360.0*CLHEP::degree,
							   numPtsCW0, &rc[0], &zc[0]);
      G4LogicalVolume *aVolGCW0L = new G4LogicalVolume(aVolGPCW0, myAlumIC, aNStrCW0);
      new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolGCW0L, aNStrCW0 + std::string("_P"),
			fTopLV, false, 1, true);
      //
      // Skip the weld again.. 
      // 					
      const double radInnerDW2 = 366.0*CLHEP::mm + 0.025*CLHEP::mm;
      const double radOuterDW2 = radInnerDW2 + fWaterLayerThickInHorns;
      const double lengthDW2 = (504.50 - 0.2)*CLHEP::mm;
      std::string aNStrDW2(header); aNStrDW2 += std::string("ICD1Water");
      G4Tubs* aVolDW2 = new G4Tubs(aNStrDW2, radInnerDW2, radOuterDW2, 0.5*lengthDW2, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolDW2L = new G4LogicalVolume(aVolDW2, myWater, aNStrDW2);
      G4ThreeVector posDW2(0.0, 0.0, zZeroLocalCoord + 1549.7 + 0.5*lengthDW2 - 0.025*CLHEP::mm);
      new G4PVPlacement((G4RotationMatrix *) 0, posDW2, aVolDW2L, aNStrDW2 + std::string("_P"),
			fTopLV, false, 1, true);
    } else {

      // Standardized horn water layer after first weld. Use the inner conductor polygon and only
      // consider points between the weld and up to the spider support
      size_t numPtsRinThickZ = fHornsPolyListRinThickZVects[2].size();
      size_t numPtsIC = 2*(numPtsRinThickZ-5);

      double zValPrev(0.0), scaledZPrev(0.0);
      std::vector<G4ThreeVector>::const_iterator iRZPtr = fHornsPolyListRinThickZVects[2].begin();
      iRZPtr++; iRZPtr++; iRZPtr++;// Skip the first three
      std::vector<double> rcWater, zcWater;
      std::vector<double> zc(numPtsIC);
      std::vector<double> rc(numPtsIC);
      // Hardcoded limits to specify z limits; not ideal but works
      const double zwStart = 312.0*CLHEP::mm*ratioOC + zZeroLocalCoord;
      const double zwEnd   = zwStart + 500.0*ratioOC*CLHEP::mm;
      for (size_t iPt = 0; iPt != numPtsIC; iPt++) {
	if (iPt < numPtsIC/2) { 
	  double zVal = -0.5*topVolLength + iRZPtr->z() + 0.025*CLHEP::mm;
	  // Corrections for standardized Horn
	  if (sC) {
	    zVal -= zMotherShift;
	    double scaledZ(zVal);
	    if (iPt > 0) {
	      scaledZ = scaledZPrev + (zVal - zValPrev)*ratioOC;
	    }
	    zc[iPt] = scaledZ;
	    scaledZPrev = scaledZ;
	    //std::cout<<"W: iPt = "<<iPt<<", zc = "<<zc[iPt]<<", zVal = "<<zVal<<", zValPrev = "<<zValPrev
	    //<<", scaledZ = "<<scaledZ<<", scaledZPrev = "<<scaledZPrev<<std::endl;		      
	  } else {
	    zc[iPt] = zVal;
	  }
	  zValPrev = zVal;
	  rc[iPt] = iRZPtr->x() + thickInner;
	} else {
	  size_t iPtBack = numPtsIC - iPt - 1;
	  zc[iPt] = zc[iPtBack];
	  rc[iPt] = rc[iPtBack] + fWaterLayerThickInHorns;
	}
	iRZPtr++;
	if (zc[iPt] > zwStart && zc[iPt] < zwEnd) {
	  rcWater.push_back(rc[iPt]);
	  zcWater.push_back(zc[iPt]);
	}
      }

      // Small section going back to first weld, otherwise there is too much of a gap
      const double radInnerUW1b = rcWater[0];
      const double radOuterUW1b = radInnerUW1b + fWaterLayerThickInHorns;
      const double lengthUW1b = 35.0*ratioOC*CLHEP::mm;
      std::string aNStrUW1b(fInstanceName+"U1bWater");
      G4Tubs* aVolUW1b = new G4Tubs(aNStrUW1b, radInnerUW1b, radOuterUW1b, 0.5*lengthUW1b,
				    0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolUW1Lb = new G4LogicalVolume(aVolUW1b, myWater, aNStrUW1b);
      G4ThreeVector posUW1b(0.0, 0.0, zcWater[0] - 0.5*lengthUW1b);
      new G4PVPlacement((G4RotationMatrix *) 0, posUW1b, aVolUW1Lb, aNStrUW1b + std::string("_P"),
			fTopLV, false, 1, true);

      // Main polygon
      std::string aNStrUW2(fInstanceName+"U2Water");
      G4GenericPolycone *aVolGPUW2 = new G4GenericPolycone(aNStrUW2, 0.0, 360.0*CLHEP::degree,
							   rcWater.size(), &rcWater[0], &zcWater[0]);
      G4LogicalVolume *aVolGUW2L = new G4LogicalVolume(aVolGPUW2, myAlumIC, aNStrUW2);
      new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolGUW2L, aNStrUW2 + std::string("_P"),
			fTopLV, false, 1, true);

      // Conic water layer going up from the neck region to the spider support
      std::string aNStrUW3(fInstanceName+"U3Water");
      size_t indexUW3 = zcWater.size()/2 - 1;
      const double radInnerUW3In  = rcWater[indexUW3];
      const double radInnerUW3Out = radInnerUW3In + fWaterLayerThickInHorns;
      const double radOuterUW3In  = 174.0*CLHEP::mm;
      const double radOuterUW3Out = radOuterUW3In + fWaterLayerThickInHorns;
      const double lengthUW3      = 120.0*ratioOC*CLHEP::mm;
      G4Cons* aVolUW3 = new G4Cons(aNStrUW3, radInnerUW3In, radInnerUW3Out, radOuterUW3In,
				   radOuterUW3Out, 0.5*lengthUW3, 0.0, 360.0*CLHEP::degree);
      G4LogicalVolume* aVolUW3L = new G4LogicalVolume(aVolUW3, myWater, aNStrUW3);
      // Using z information from spider support implemented later on
      const double zUW3 = zcWater[indexUW3] + 0.5*lengthUW3;
      G4ThreeVector posUW3(0.0, 0.0, zUW3);
      new G4PVPlacement((G4RotationMatrix *) 0, posUW3, aVolUW3L, aNStrUW3 + std::string("_P"),
			fTopLV, false, 1, true);


      // Downstream water layers after spider support for the standardized design.
      // Just use a cone and a cylinder, since the above polycones assume various
      // dimensions that are not compatible
      std::string aNStrCW0(fInstanceName+"Dw0Water");
      const double radInnerW0In  = 181.45*CLHEP::mm;
      const double radInnerW0Out = radInnerW0In + fWaterLayerThickInHorns;
      const double radOuterW0In  = 362.0*CLHEP::mm + thickInner;
      const double radOuterW0Out = radOuterW0In + fWaterLayerThickInHorns;
      const double lengthW0      = 655.0*ratioOC*CLHEP::mm;
      G4Cons* aVolW0 = new G4Cons(aNStrCW0, radInnerW0In, radInnerW0Out, radOuterW0In,
				  radOuterW0Out, 0.5*lengthW0, 0.0, 360.0*CLHEP::degree);
      G4LogicalVolume* aVolW0L = new G4LogicalVolume(aVolW0, myWater, aNStrCW0);
      // Using z information from spider support implemented later on
      const double zW0 = zZeroLocalCoord + 0.5*lengthW0 + (866.4702 + 22.05 + 1.0)*ratioOC*CLHEP::mm;
      G4ThreeVector posW0L(0.0, 0.0, zW0);
      new G4PVPlacement((G4RotationMatrix *) 0, posW0L, aVolW0L, aNStrCW0 + std::string("_P"),
			fTopLV, false, 1, true);

      // Cylinder section
      std::string aNStrDW2(fInstanceName+"D1Water");
      const double lengthDW2 = (2123.87 - 1565.69 + 15.0)*ratioOC*CLHEP::mm - 0.5*CLHEP::mm;
      G4Tubs* aVolDW2 = new G4Tubs(aNStrDW2, radOuterW0In, radOuterW0Out, 0.5*lengthDW2,
				   0.0, 360.0*CLHEP::degree);
      G4LogicalVolume *aVolDW2L = new G4LogicalVolume(aVolDW2, myWater, aNStrDW2);
      G4ThreeVector posDW2(0.0, 0.0, zW0 + 0.5*(lengthW0 + lengthDW2));
      new G4PVPlacement((G4RotationMatrix *) 0, posDW2, aVolDW2L, aNStrDW2 + std::string("_P"),
			fTopLV, false, 1, true);
	      
    }

  } // End of water layer. 
    //
    // The welds, aluminum. 
    //
  {
    const double lengthFirstWeld = 8.0*CLHEP::mm; // we subtract ~5 mm on both sides..  
    const double radInnerWeld = radInnerInner + thickInner + 0.010;
    const double radOuterWeld = radInnerWeld + 4.0; // top of the bulge at 198.5, 4.5 mm thick max.
    // Approximate.. 
    std::string aNStrTmpWeld(fInstanceName+"WeldUp");
    G4Tubs* aVolIC0GTWe = new G4Tubs(aNStrTmpWeld, radInnerWeld, radOuterWeld,
				     0.5*lengthFirstWeld, 0.0, 360.0*CLHEP::degree); 
    G4LogicalVolume *aVolIC0GWe = new G4LogicalVolume(aVolIC0GTWe, myAlumIC, aNStrTmpWeld);
    G4ThreeVector posTmpWeld(0.0, 0.0, zZeroLocalCoord + 0.5*lengthFirstWeld + 288.5*ratioOC*CLHEP::mm);
    new G4PVPlacement((G4RotationMatrix *) 0, posTmpWeld, aVolIC0GWe, aNStrTmpWeld + std::string("_P"),
		      fTopLV, false, 1, true);
  }
  if (!sC) {
    const double length2ndWeld = 8.0*CLHEP::mm; // we subtract 5 mm to make room for the weld. 
    const double radInnerWeld = 366.0*CLHEP::mm + 0.010*CLHEP::mm;
    const double radOuterWeld = radInnerWeld + 4.0; // top of the bulge at 198.5, 4.5 mm thick max. 
    std::string aNStrTmpWeld(fInstanceName+"WeldDw");
    G4Tubs* aVolIC0GTWe = new G4Tubs(aNStrTmpWeld, radInnerWeld, radOuterWeld, 0.5*length2ndWeld,
				     0.0, 360.0*CLHEP::degree); 
    G4LogicalVolume *aVolIC0GWe = new G4LogicalVolume(aVolIC0GTWe, myAlumIC, aNStrTmpWeld);
    G4ThreeVector posTmpWeld(0.0, 0.0, zZeroLocalCoord + 0.5*length2ndWeld + 1527.5*CLHEP::mm);
    // added 1.5 mm from beginning.. 
    new G4PVPlacement((G4RotationMatrix *) 0, posTmpWeld, aVolIC0GWe, aNStrTmpWeld + std::string("_P"),
		      fTopLV, false, 1, true);
  }
  //
  // The spider support.. Again, this is HornC Mostly cloned from HornB, with 
  // geometrical data updated. First a polygon 
  //
  double zCoordLocalCurrent = zZeroLocalCoord + (866.4702 - 1.0)*ratioOC*CLHEP::mm;
  {
    std::string aNStrTmpSp(fInstanceName+"SuppRing");
    std::vector<double> rTmpsSR(5, 0.0);
    std::vector<double> zTmpsSR(5, zCoordLocalCurrent);
    rTmpsSR[0] = sC ? 175.0*CLHEP::mm : (179.35 + 0.050)*CLHEP::mm;
    rTmpsSR[1] = rTmpsSR[0] + 11.97*CLHEP::mm; // (191.32 + 0.050)*CLHEP::mm;
    rTmpsSR[2] = rTmpsSR[1]; // (191.32 + 0.050)*CLHEP::mm;
    rTmpsSR[3] = sC ? rTmpsSR[0] + 7.0*CLHEP::mm : rTmpsSR[0] + 6.65*CLHEP::mm; // (186.0 + 0.050)*CLHEP::mm;
    rTmpsSR[4] = (rTmpsSR[0] - 0.0125)*CLHEP::mm;
    if (sC) {
      zTmpsSR[1] += 3.55*ratioOC*CLHEP::mm;
      zTmpsSR[2] += 20.0*ratioOC*CLHEP::mm;
      zTmpsSR[3] += 22.0*ratioOC*CLHEP::mm;
    } else {
      zTmpsSR[1] += 3.55*CLHEP::mm;
      zTmpsSR[2] += 20.0*CLHEP::mm;
      zTmpsSR[3] += 22.0*CLHEP::mm;
    }
    G4GenericPolycone *aVolGPCDSp = new G4GenericPolycone(aNStrTmpSp, 0.0, 360.0*CLHEP::degree,
							  5, &rTmpsSR[0], &zTmpsSR[0]);
    G4LogicalVolume *aVolGCDSp = new G4LogicalVolume(aVolGPCDSp, myAlumIC, aNStrTmpSp);
    G4ThreeVector posTmpCDZero(0.0, 0.0, 0.0);
    new G4PVPlacement((G4RotationMatrix *) 0, posTmpCDZero, aVolGCDSp, aNStrTmpSp + std::string("_P"),
		      fTopLV, false, 1, true);
    const double radRingSpiderSuppICOuter = rTmpsSR[2] + 0.025*CLHEP::mm;
    const double zSpiderSupport = 0.5*(zTmpsSR[1] + zTmpsSR[2]); 
    //
    // The spider support. almost same code as for HornA & HornB  
    // The connecting piece ring to the hangers.. There are three of them, at 120 degrees from each other. 
    //  
    std::string nameStrH(fInstanceName+"Spider1Supp");
    G4String nameStr2(nameStrH); nameStr2 += G4String("Riser");
    const double heightRiser = 0.333*in - 0.020*CLHEP::mm;
    const double widthH = 1.5*in; // See drawing 8875.112-MD 363115
    const double thickH = 0.184*2*in;
    G4Box *aBoxRiser = new G4Box(nameStr2, widthH/2.0, heightRiser/2.0, thickH/2.0);  
    G4LogicalVolume *pCurrentRiser = new G4LogicalVolume(aBoxRiser, myAlumIC, nameStr2);
    
    G4String nameStr3(nameStrH); nameStr3 += G4String("Hanger");
    const double heightH = radInnerOC - radRingSpiderSuppICOuter - 1.0*CLHEP::mm - heightRiser;
    const double widthH2 = 1.0*in; // 363115 Note: we collapsed both hanger along the horizontal, transverse direction
    const double thickH2 = 0.031*in; 
    G4Box *aBoxHanger = new G4Box(nameStr3, widthH2/2.0, heightH/2.0, thickH2/2.0);
    G4LogicalVolume *pCurrentHanger = new G4LogicalVolume(aBoxHanger, myAlumIC, nameStr3);
  
    // std::cerr << " ..... zSpiderSupport " << zSpiderSupport << std::endl;
    G4ThreeVector posTmp(0.0, 0.0, zSpiderSupport); 
  
    for (int iRot=0; iRot != 3; iRot++) {
      std::ostringstream rnStrStr; rnStrStr << "_" << (iRot+1);
      G4String rnStr(rnStrStr.str());
      // Same Z position as above... 
      G4RotationMatrix * rMatPr = 0;
      if (iRot == 1) {
        rMatPr = new G4RotationMatrix; 
        rMatPr->rotateZ(2.0*M_PI/3.0);
      } else if (iRot == 2) {
        rMatPr = new G4RotationMatrix; 
        rMatPr->rotateZ(-2.0*M_PI/3.0);
      }
    
      const double dHRiser = radRingSpiderSuppICOuter + 0.010*CLHEP::mm + heightRiser/2.0;
      posTmp[0] = 0.0;  posTmp[1] = dHRiser;
      if (iRot != 0) {
        posTmp[0] = dHRiser*rMatPr->xy();
        posTmp[1] = dHRiser*rMatPr->yy();
      }
      if (iRot == 0) { 
	new G4PVPlacement(rMatPr, posTmp, pCurrentRiser, nameStr2 + std::string("_P") + rnStr, 
			  fTopLV, false, iRot, fCheckVolumeOverLapWC);
      } else {
	new G4PVPlacement(G4Transform3D(*rMatPr, posTmp), pCurrentRiser, nameStr2 + std::string("_P") + rnStr, 
			  fTopLV, false, iRot, true);
      }
      // Now the hanger it self    
      const double dHHanger = radRingSpiderSuppICOuter + 0.010*CLHEP::mm + 0.5*CLHEP::mm + heightRiser + heightH/2.0;
      posTmp[0] = 0.0; posTmp[1] = dHHanger;
      if (iRot != 0) {
        posTmp[0] = dHHanger*rMatPr->xy();
        posTmp[1] = dHHanger*rMatPr->yy();
      }
      // Same Z position as above... 
      if (iRot == 0) { 
	new G4PVPlacement(rMatPr, posTmp, pCurrentHanger, nameStr3 + std::string("_P") + rnStr, 
			  fTopLV, false, iRot, fCheckVolumeOverLapWC);    
      } else {
	new G4PVPlacement(G4Transform3D(*rMatPr, posTmp), pCurrentHanger, nameStr3 + std::string("_P") + rnStr, 
			  fTopLV, false, iRot, true);
      } 
    } // on the 120 degree symmetry point.
     
  } // End of spider support 
  //
  // The Inner Outer transition region, downstream.. 
  //
  { 
    //Direct measurement on Drawing of IC, F10061161
    const double radInnerDownstrtIO = sC ? 0.5*(fHornCOCInRad - 362.0*CLHEP::mm - thickInner) : 122.1*CLHEP::mm;
    const double radOuterDownstrtIO = sC ? radInnerDownstrtIO + 6.5*CLHEP::mm : 128.1*CLHEP::mm;
    const double phiStartInnerDownstrtIO = 0.0;
    const double yCenterInnerDownstrtIO = 362.0*CLHEP::mm + thickInner + radInnerDownstrtIO; 
    const double yCenterOuterDownstrtIO = 362.0*CLHEP::mm + radOuterDownstrtIO; 
    const double zCenterDownstrtIO = zEndOfIC + 0.5*CLHEP::mm; // a bit of clearance needed..
    const size_t nSegDownstrIO = 30;
    const size_t nSegDownstrIOBy2 = nSegDownstrIO/2;
    const double deltaPhiDownstrIO = (M_PI - phiStartInnerDownstrtIO)/nSegDownstrIO;

    // Vector to keep track of outer radii
    std::vector<double> outerIORadVect;
    // This section is physically bigger, and is much more exposed to pion than the upstream one, 
    // make it more accurate..
    for (size_t kPhi = 0; kPhi != nSegDownstrIO; kPhi++) {
      std::ostringstream aNStrStr; aNStrStr << fInstanceName;
      if (kPhi < nSegDownstrIOBy2) 
	aNStrStr<<"ICDownstrIOSect" << kPhi;
      else
	aNStrStr<<"OCDownstrIOSect" << kPhi;
      std::string aNStr(aNStrStr.str());
      fHorn3IC.push_back(aNStr);	//added 20220210 -Pierce Weatherly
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
      // std::cerr << " At kPhi " << kPhi << "  Phi0 " << phi0 << "  Phi1 " << phi1 << " rZVector " << std::endl;
      // for (size_t kk=0; kk != 4; kk++) std::cerr << "	  " << rTmps[kk] << "	   " << 
      // zTmps[kk] << " " << std::endl;
      G4GenericPolycone *aVolGP = new G4GenericPolycone(aNStr, 0.0, 360.0*CLHEP::degree,
							4, &rTmps[0], &zTmps[0]);
      G4LogicalVolume *aVolG = new G4LogicalVolume(aVolGP, myAlumIC, aNStr);
      new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolG, aNStr + std::string("_P"),
			fTopLV, false, 1, true);
      if (kPhi < nSegDownstrIOBy2) {
	fZCoordCDRevisedHornC.push_back(zTmps[1] - zZeroLocalCoord);
	fRInCoordCDRevisedHornC.push_back(rTmps[1]);
      } else {
	outerIORadVect.push_back(rTmps[2]);
      }
    } // kPhi loop
      // Set field outer radius limits
    for (size_t kPhi = 0; kPhi < nSegDownstrIOBy2; kPhi++) {
      const double radVal = outerIORadVect[nSegDownstrIOBy2 - kPhi - 1];
      fRMaxHornC.push_back(radVal);
    }
      
  }
  //
  // IC IO Flange, downstream.. 
  // 
  const double radInnerICFlDwnTr = sC ? fHornCOCInRad : 614.0*CLHEP::mm;
  const double thickDwnICFlangeTr = sC ? 25.4*CLHEP::mm : 25.2*CLHEP::mm;
  {
    const double radOuterICFlDwnTr = sC ? radInnerICFlDwnTr + 62.97*CLHEP::mm : 671.1*CLHEP::mm;
     
    std::string aNStrTmp(fInstanceName+"OCFlDTr");
    G4Tubs* aVolICFlTrG = new G4Tubs(aNStrTmp, radInnerICFlDwnTr, radOuterICFlDwnTr,  
				     0.5*thickDwnICFlangeTr, 0.0, 360.0*CLHEP::degree); 
    G4LogicalVolume *aVolICFlTrGL = new G4LogicalVolume(aVolICFlTrG, myAlumIC, aNStrTmp);
      
    G4ThreeVector posTmp(0.0, 0.0, zEndOfIC - 0.5*thickDwnICFlangeTr - 0.050*CLHEP::mm);
    new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolICFlTrGL, aNStrTmp + std::string("_P"),
		      fTopLV, false, 1, true);
  }
  //
  // ------------ O.K., the IC and its content, and IO transitions are complete. 
  //  Moving to the Outer Conductor, 3 tubes. (body + two flanges)  
  //      + downstream polygonal, for drainage bulge + flange.  
  //
  {
    // Upstream inner conductor dimensions, repeated here
    // Exclude the downstream polygonal section for the water drainage for original design
    std::string aNStrTmpB(fInstanceName+"OC");
    G4Tubs* aVolOCbG = new G4Tubs(aNStrTmpB, radInnerOC, radOuterOC,
				  0.5*lengthOCBody, 0.0, 360.0*CLHEP::degree); 
    G4LogicalVolume *aVolOCbGL = new G4LogicalVolume(aVolOCbG, myAlumOC, aNStrTmpB);
      
    G4ThreeVector posTmp(0.0, 0.0, 0.0);
    if (sC) {
      posTmp[2] = zEndOfIC - thickDwnICFlangeTr - 0.5*lengthOCBody - 0.10*CLHEP::mm;
    } else {
      posTmp[2] = zZeroLocalCoord + 0.5*lengthOCBody + 151.0*CLHEP::mm;
    }
    new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolOCbGL, aNStrTmpB + std::string("_P"),
		      fTopLV, false, 1, true);

    if (!sC) {
      const double radOuterOCFlU2 = 766.5*CLHEP::mm; 
      const double radICOCFlU2 = radInnerOC; // Approximate.  There is curvature. 
      const double lengthOCFlU2 = (30.0 - 0.025)*CLHEP::mm; // needs clearance..  
      
      std::string aNStrTmpFlU2(fInstanceName+"OCFlU2");
      G4Tubs* aVolOCU2G = new G4Tubs(aNStrTmpFlU2, radICOCFlU2, radOuterOCFlU2, 
				     0.5*lengthOCFlU2, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolOCU2GL = new G4LogicalVolume(aVolOCU2G, myAlumOC, aNStrTmpFlU2);
      
      G4ThreeVector posTmpU2(0.0, 0.0, zZeroLocalCoord + 0.5*lengthOCFlU2 + (120.5 - 0.0125)*CLHEP::mm);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmpU2, aVolOCU2GL, aNStrTmpFlU2 + std::string("_P"),
			fTopLV, false, 1, true);
   
      const double radOuterOCFlU1 = 697.*CLHEP::mm;
      const double radICOCFlU1 = radInnerOC; 
      const double lengthOCFlU1 = (15.0 - 0.025)*CLHEP::mm; // needs clearance..  
      
      std::string aNStrTmpFlU1(fInstanceName+"OCFlU1");
      G4Tubs* aVolOCU1G = new G4Tubs(aNStrTmpFlU1, radICOCFlU1, radOuterOCFlU1, 
				     0.5*lengthOCFlU1, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolOCU1GL = new G4LogicalVolume(aVolOCU1G, myAlumOC, aNStrTmpFlU1);
	  
      G4ThreeVector posTmpU1(0.0, 0.0, zZeroLocalCoord + 0.5*lengthOCFlU1 + (105.0 - 0.030)*CLHEP::mm);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmpU1, aVolOCU1GL, aNStrTmpFlU1 + std::string("_P"),
			fTopLV, false, 1, true);

      // The downstream section, conical + flange, make it a polygon.       
      std::vector<double> rOCTmps(13, -1.0);
      std::vector<double> zOCTmps(13, zZeroLocalCoord + lengthOCBody + 151*CLHEP::mm + 0.050*CLHEP::mm);
      const double zOrigDwOCFl = 1727.34; // Absolute coord. in F10071767., start of this polygon. 
      zOCTmps[1] += 1750.19*CLHEP::mm - zOrigDwOCFl;
      zOCTmps[2] += 1849.84*CLHEP::mm - zOrigDwOCFl;
      zOCTmps[3] += 1876.74*CLHEP::mm - zOrigDwOCFl;
      zOCTmps[4] += 1893.24*CLHEP::mm - zOrigDwOCFl;
      zOCTmps[5] += 1922.308*CLHEP::mm - zOrigDwOCFl - 0.6*CLHEP::mm; // subtract 700 microns, 
      // clash with IC ..To be confirmed..if need be.. 
      zOCTmps[6] = zOCTmps[5]; zOCTmps[7] = zOCTmps[4] + 1.0*CLHEP::mm; zOCTmps[8] = zOCTmps[4];
      zOCTmps[9] = zOCTmps[3]; zOCTmps[10] = zOCTmps[2]; zOCTmps[11] =  zOCTmps[1];
      zOCTmps[12] = zOCTmps[0];
      const double thickOCNom = radOuterOC - radInnerOC; 
      rOCTmps[0] = radInnerOC; rOCTmps[1] = 632.02; rOCTmps[2] = 621.52; 
      rOCTmps[3] = 634.9*CLHEP::mm - thickOCNom;  rOCTmps[4] = rOCTmps[3] -2.0*CLHEP::mm;
      rOCTmps[5] = rOCTmps[4] - 4.0*CLHEP::mm; rOCTmps[6] = 668.1*CLHEP::mm;
      rOCTmps[7] = rOCTmps[6];
      rOCTmps[8] = 0.5*(rOCTmps[7] + rOCTmps[4]); rOCTmps[9] = rOCTmps[3] + thickOCNom;
      rOCTmps[10] = rOCTmps[2] + thickOCNom; rOCTmps[11] = rOCTmps[1] + thickOCNom;
      rOCTmps[12] = rOCTmps[0] + thickOCNom;
      std::string aNStrOCDwnEndFl(fInstanceName+"OCDwnEndFl");	// Add fHorn3IC? 20220210 -Pierce Weatherly
      /*
	std::ofstream fOutTmp("./RZOCDwnFl.txt");					
	std::cerr << " Dump of Polycon for OC Flange " << std::endl; 
	fOutTmp  << " i Z R " << std::endl;					
	for(size_t i=0; i != 13; i++) {
	fOutTmp << " " << i << " " << zOCTmps[i] << " " << rOCTmps[i] << std::endl;
	}
	std::cerr << " And Quit ... " << std::endl; exit(2);
	fOutTmp.close();
      */
      G4GenericPolycone *aVolGPDwnOCEnd = new G4GenericPolycone(aNStrOCDwnEndFl, 0.0, 360.0*CLHEP::degree,
								13, &rOCTmps[0], &zOCTmps[0]);
      G4LogicalVolume *aVolGDwnOCEnd = new G4LogicalVolume(aVolGPDwnOCEnd, myAlumIC, aNStrOCDwnEndFl);
      new G4PVPlacement((G4RotationMatrix *) 0, zeroC, aVolGDwnOCEnd, aNStrOCDwnEndFl + std::string("_P"),
			fTopLV, false, 1, true);

    } // OC downstream polygon original design
  }
  if (!sC) {

    //
    // The Insulator ring (part F10071768 ) 
    //
    {
      const double radOuterIns = 694.0*CLHEP::mm; 
      const double radInnerIns = radInnerOC;
      const double thickIns = 67.0 - 0.060*CLHEP::mm; // cheat a tiny bit.. clearance.  
     
      std::string aNStrTmp(fInstanceName+"InsulR");
      G4Tubs* aVolInsG = new G4Tubs(aNStrTmp,radInnerIns , radOuterIns,  
				    0.5*thickIns, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVolInsGL = new G4LogicalVolume(aVolInsG, myAlumina, aNStrTmp);
      
      G4ThreeVector posTmp(0.0, 0.0, zZeroLocalCoord + 0.5*thickIns + (36.0 + 0.025)*CLHEP::mm);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp, aVolInsGL, aNStrTmp + std::string("_P"),
			fTopLV, false, 1, true);
   
    }
    //
    // Connecting IC to OC flange...  Included in the aVolGPDwnOCEnd polygon.. 
    //
    // The Current Equalizer sections.  At least, the downstream section that fits into
    // the mother volume contain all of the above (in this method) 
    // Implemented as 4 tubes. Starting from the most upstream, going downstream 
    //
    {
      const double radOuterICEQ1 = 760.0*CLHEP::mm; 
      const double radInnerICEQ1 = 715.025*CLHEP::mm;
      const double thickICEQ1 = (25.0 - 0.0125)*CLHEP::mm; // cheat a tiny bit.. clearance.  
      // up to the upstream face of the HornC mother volume.  
      std::string aNStrTmp1(fInstanceName+"ICEQFl1");
      G4Tubs* aVol1G = new G4Tubs(aNStrTmp1,radInnerICEQ1, radOuterICEQ1,  
				  0.5*thickICEQ1, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVol1GL = new G4LogicalVolume(aVol1G, myAlumIC, aNStrTmp1);
      
      const double zZeroLocalICEQ = -0.5*topVolLength + 0.010*CLHEP::mm; // to be adjusted...
      // std::cerr << " Inner Conduct. Current Equal. Section, zZeroLocalICEQ " << zZeroLocalICEQ << std::endl;
      G4ThreeVector posTmp1(0.0, 0.0, zZeroLocalICEQ + 0.5*thickICEQ1 + 0.025*CLHEP::mm); 
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp1, aVol1GL, aNStrTmp1 + std::string("_P"),
			fTopLV, false, 1, true);
 
      const double radOuterICEQ2 = 715.0;
      const double radInnerICEQ2 = 707.0*CLHEP::mm;
      //fRadOuterICCurrEqHornC = radOuterICEQ2;
      //fRadInnerICCurrEqHornC = radInnerICEQ2;
      std::string  aNStrTmp2(fInstanceName+"ICEQbodyUp");
      const double lengthICEQ2 = (907.0 - 0.050)*CLHEP::mm;
      G4Tubs* aVol2G = new G4Tubs(aNStrTmp2,radInnerICEQ2, radOuterICEQ2,  
				  0.5*lengthICEQ2, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVol2GL = new G4LogicalVolume(aVol2G, myAlumIC, aNStrTmp2);
      
      G4ThreeVector posTmp2(0.0, 0.0, zZeroLocalICEQ + 0.5*lengthICEQ2 + 0.0125);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp2, aVol2GL, aNStrTmp2 + std::string("_P"),
			fTopLV, false, 1, true);
      //fHorn3ICQLengthIntoHornMother = lengthICEQ2;
      //
      // The connecting flange.  Install as three tubes. 
      //
      const double radOuterICEQ3 = 715.0*CLHEP::mm; 
      const double radInnerICEQ3 = (570.0 - 0.10)*CLHEP::mm;
      const double thickICEQ3 = (13.0 - 0.0125)*CLHEP::mm; // cheat a tiny bit.. clearance.  
      std::string aNStrTmp3(fInstanceName+"ICEQFl3");
      G4Tubs* aVol3G = new G4Tubs(aNStrTmp3,radInnerICEQ3, radOuterICEQ3,  
				  0.5*thickICEQ3, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVol3GL = new G4LogicalVolume(aVol3G, myAlumIC, aNStrTmp3);
      
      G4ThreeVector posTmp3(0.0, 0.0, zZeroLocalICEQ + lengthICEQ2 + 0.5*thickICEQ3 + 0.0125*CLHEP::mm);
      // std::cerr << " Current Equl, vol  " << aNStrTmp3 << " At Z = " << posTmp3[2] << std::endl;
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp3, aVol3GL, aNStrTmp3 + std::string("_P"),
			fTopLV, false, 1, true);
      
      const double radOuterICEQ4 = 697.0*CLHEP::mm; 
      const double radInnerICEQ4 = (570.0 - 0.10)*CLHEP::mm;
      const double thickICEQ4 = (30.0 - 13.0 - 0.025)*CLHEP::mm; 
      std::string aNStrTmp4(fInstanceName+"ICEQFl4");
      G4Tubs* aVol4G = new G4Tubs(aNStrTmp4,radInnerICEQ4, radOuterICEQ4,  
				  0.5*thickICEQ4, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVol4GL = new G4LogicalVolume(aVol4G, myAlumIC, aNStrTmp4);
      
      G4ThreeVector posTmp4(0.0, 0.0, zZeroLocalICEQ + lengthICEQ2 + thickICEQ3 + 0.5*thickICEQ4 + 0.0125*CLHEP::mm); 
      // std::cerr << " Current Equl, vol  " << aNStrTmp4 << " At Z = " << posTmp4[2] << std::endl;
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp4, aVol4GL, aNStrTmp4 + std::string("_P"),
			fTopLV, false, 1, true);
      const double radOuterICEQ5 = 697.0*CLHEP::mm; 
      const double radInnerICEQ5 = (628.5 - 0.250)*CLHEP::mm;
      const double thickICEQ5 = (55.0 - (thickICEQ4 + thickICEQ3) - 0.050 )*CLHEP::mm; 
      std::string aNStrTmp5(fInstanceName+"ICEQFl5");
      G4Tubs* aVol5G = new G4Tubs(aNStrTmp5,radInnerICEQ5, radOuterICEQ5,  
				  0.5*thickICEQ5, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVol5GL = new G4LogicalVolume(aVol5G, myAlumIC, aNStrTmp5);
      
      G4ThreeVector posTmp5(0.0, 0.0, zZeroLocalICEQ + lengthICEQ2 + thickICEQ3 + thickICEQ4 +
			    0.5*thickICEQ5 + 0.075*CLHEP::mm); 
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp5, aVol5GL, aNStrTmp5 + std::string("_P"),
			fTopLV, false, 1, true);
      //
      // Same for the Outer Current Equalizer section. Part F10071771
      //
      const double radOuterOCEQ1 = 811.5*CLHEP::mm; 
      const double radInnerOCEQ1 = (766.5 + 0.025)*CLHEP::mm;
      const double thickOCEQ1 = (25.0 - 0.0125)*CLHEP::mm; // cheat a tiny bit.. clearance.  
      // up to the upstream face of the HornC mother volume.  
      std::string aNStrTmp6(fInstanceName+"OCEQFlUp");
      G4Tubs* aVol6G = new G4Tubs(aNStrTmp6,radInnerOCEQ1, radOuterOCEQ1,  
				  0.5*thickOCEQ1, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVol6GL = new G4LogicalVolume(aVol6G, myAlumOC, aNStrTmp6);
      
      const double zZeroLocalOCEQ = -0.5*topVolLength + (45.0 - 0.10)*CLHEP::mm; // to be adjusted...
      G4ThreeVector posTmp6(0.0, 0.0, zZeroLocalOCEQ + 0.5*thickOCEQ1);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp6, aVol6GL, aNStrTmp6 + std::string("_P"),
			fTopLV, false, 1, true);
 
      const double radInnerOCEQ2 = 758.5*CLHEP::mm;
      const double radOuterOCEQ2 = radInnerOCEQ1 - 0.050*CLHEP::mm;
      const double lengthOCEQ2 = (998.0 - 0.050)*CLHEP::mm;
      //fRadInnerOCCurrEqHornC = radInnerOCEQ2;
      std::string aNStrTmp7(fInstanceName+"OCEQbody");
      G4Tubs* aVol7G = new G4Tubs(aNStrTmp7,radInnerOCEQ2, radOuterOCEQ2,  
				  0.5*lengthOCEQ2, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVol7GL = new G4LogicalVolume(aVol7G, myAlumOC, aNStrTmp7);
      
      G4ThreeVector posTmp7(0.0, 0.0, zZeroLocalOCEQ + 0.5*lengthOCEQ2 + 0.020*CLHEP::mm);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp7, aVol7GL, aNStrTmp7 + std::string("_P"),
			fTopLV, false, 1, true);
      //fHorn3OCQLengthIntoHornMother = lengthOCEQ2;
      // 
      // One more ...
      //
      const double radOuterOCEQ3 = radInnerOCEQ2 - 0.050*CLHEP::mm; 
      const double radInnerOCEQ3 = 714.0*CLHEP::mm;
      const double thickOCEQ3 = (25.0 - 0.0125)*CLHEP::mm; // cheat a tiny bit.. clearance.  
      // up to the upstream face of the HornC mother volume.  
      std::string aNStrTmp8(fInstanceName+"OCEQF3Dw");
      G4Tubs* aVol8G = new G4Tubs(aNStrTmp8,radInnerOCEQ3, radOuterOCEQ3,  
				  0.5*thickOCEQ3, 0.0, 360.0*CLHEP::degree); 
      G4LogicalVolume *aVol8GL = new G4LogicalVolume(aVol8G, myAlumOC, aNStrTmp8);
      
      G4ThreeVector posTmp8(0.0, 0.0, zZeroLocalOCEQ + 973.0*CLHEP::mm + 0.5*thickOCEQ3);
      new G4PVPlacement((G4RotationMatrix *) 0, posTmp8, aVol8GL, aNStrTmp8 + std::string("_P"),
			fTopLV, false, 1, true);
       
      // Alumina insulators. skip for now.. They are at a radius of ~ 850 mm, 
      // Not that much materials .
      //
      
    }
  } else {
       
    // Standardized outer conductor upstream connections to stripline
    // OC bend around ceramic ring: use 3 cylinders; same as HornB.
    // Radii relative to outer conductor outer radius, usually 570 + 25.4 = 595.4 mm
    const double radiusOCB1 = radOuterOC + 97.22*CLHEP::mm; // 692.62*CLHEP::mm;
    const double radiusOCB2 = radOuterOC + 71.82*CLHEP::mm; // 667.22*CLHEP::mm;
    const double radiusOCB3 = radOuterOC + 189.3*CLHEP::mm; // 784.70*CLHEP::mm;
    const double thickOCB1 = 41.27*CLHEP::mm;
    // Scale this to avoid upstream overlaps if varying the OC length
    const double thickOCB2 = 138.11*ratioOC*CLHEP::mm;
    const double thickOCB3 = 25.4*CLHEP::mm;

    // Position of upstream end of the main outer conductor cylinder
    const double zLocalOCB = zEndOfIC - thickDwnICFlangeTr - lengthOCBody - 0.10*CLHEP::mm;
    {
      // Extend radially
      std::string aNStr1(fInstanceName+"OCUSBend1"); //include this one in OC so it doesn't have discontinuity 
      G4Tubs* aVol1 = new G4Tubs(aNStr1, radInnerOC, radiusOCB1, 0.5*thickOCB1,
				 0.0, 360.0*CLHEP::degree);
	   
      G4LogicalVolume* aVol1L = new G4LogicalVolume(aVol1, myAlumOC, aNStr1);
      G4ThreeVector pos1(0.0, 0.0, zLocalOCB - thickOCB1*0.5);
      new G4PVPlacement((G4RotationMatrix*) 0, pos1, aVol1L, aNStr1 + std::string("_P"),
			fTopLV, false, 1, true);
	   
      // Extend longitudinally
      std::string aNStr2(fInstanceName+"USBend2");
      G4Tubs* aVol2 = new G4Tubs(aNStr2, radiusOCB2, radiusOCB1, 0.5*thickOCB2,
				 0.0, 360.0*CLHEP::degree);
	   
      G4LogicalVolume* aVol2L = new G4LogicalVolume(aVol2, myAlumOC, aNStr2);
      G4ThreeVector pos2(0.0, 0.0, zLocalOCB - thickOCB1 - thickOCB2*0.5);
      new G4PVPlacement((G4RotationMatrix*) 0, pos2, aVol2L, aNStr2 + std::string("_P"),
			fTopLV, false, 1, true);
	   
      // Extend radially again
      std::string aNStr3(fInstanceName+"USBend3");
      G4Tubs* aVol3 = new G4Tubs(aNStr3, radiusOCB2, radiusOCB3, 0.5*thickOCB3,
				 0.0, 360.0*CLHEP::degree);
	   
      G4LogicalVolume* aVol3L = new G4LogicalVolume(aVol3, myAlumOC, aNStr3);
      G4ThreeVector pos3(0.0, 0.0, zLocalOCB - thickOCB1 - thickOCB2 - thickOCB3*0.5);
      new G4PVPlacement((G4RotationMatrix*) 0, pos3, aVol3L, aNStr3 + std::string("_P"),
			fTopLV, false, 1, true);
    }

    // Short downstream inner conductor radial equalization section
    const double endICEqLength = 28.58*CLHEP::mm;
    {
      // Extend radially
      std::string aNStr(fInstanceName+"ICEq");
      G4Tubs* aVol = new G4Tubs(aNStr, radICSShapedCyl, radInnerOC, 0.5*endICEqLength,
				0.0, 360.0*CLHEP::degree);
	   
      G4LogicalVolume* aVolL = new G4LogicalVolume(aVol, myAlumIC, aNStr);
      G4ThreeVector pos(0.0, 0.0, zEndUpstrIO - lengthICCurrEq - 0.5*endICEqLength);
      new G4PVPlacement((G4RotationMatrix*) 0, pos, aVolL, aNStr + std::string("_P"),
			fTopLV, false, 1, true);
    }

    // Ceramic ring, assume alumina i.e. aluminium oxide (Al2O3). Use same info from Horn B
    const double radiusCeramic = radInnerOC + 51.19*CLHEP::mm;
    // Length thickness given by z difference between the US bend and the short IC eq radial section
    const double thickCeramic = fabs((zEndUpstrIO - lengthICCurrEq) - (zLocalOCB - thickOCB1));
    G4Material* alumina = G4Material::GetMaterial("Alumina");
    {
      std::string aNStr(fInstanceName+"OCCeramic");
      G4Tubs* aVol = new G4Tubs(aNStr, radInnerOC, radiusCeramic, 0.5*thickCeramic,
				0.0, 360.0*CLHEP::degree);

      G4LogicalVolume* aVolL = new G4LogicalVolume(aVol, alumina, aNStr);
      G4ThreeVector pos(0.0, 0.0, zLocalOCB - thickOCB1 - 0.5*thickCeramic);
      new G4PVPlacement((G4RotationMatrix*) 0, pos, aVolL, aNStr + std::string("_P"),
			fTopLV, false, 1, true);
    }

    // Flange sections after ceramic ring for stripline connection; use outer conductor aluminium
    const double radiusConn3 = radiusCeramic + 20.83*CLHEP::mm;
    //const double lengthConn3End = 25.4*CLHEP::mm;
    const double lengthConn3 = 115.89*CLHEP::mm;
    const double zConn1 = zLocalOCB - thickOCB1 - thickCeramic - 0.5*endICEqLength;
    const double zConn3 = zConn1 - endICEqLength;
    const double lengthConn4 = 25.4*CLHEP::mm;
    // Assume same radial extent as outer conductor end piece, starting from ceramic outer radius
    const double radiusConn4 = radiusCeramic + (radiusOCB3 - radiusOCB2);
    {
      std::string aNStr1(fInstanceName+"Conn1");
      G4Tubs* aVol1 = new G4Tubs(aNStr1, radInnerOC, radiusCeramic, 0.5*endICEqLength,
				 0.0, 360.0*CLHEP::degree);

      G4LogicalVolume* aVol1L = new G4LogicalVolume(aVol1, myAlumOC, aNStr1);
      G4ThreeVector pos1(0.0, 0.0, zConn1);
      new G4PVPlacement((G4RotationMatrix*) 0, pos1, aVol1L, aNStr1 + std::string("_P"),
			fTopLV, false, 1, true);

      std::string aNStr2(fInstanceName+"Conn2");
      G4Tubs* aVol2 = new G4Tubs(aNStr2, radICSShapedCyl, radiusCeramic, 0.5*endICEqLength,
				 0.0, 360.0*CLHEP::degree);

      G4LogicalVolume* aVol2L = new G4LogicalVolume(aVol2, myAlumOC, aNStr2);
      G4ThreeVector pos2(0.0, 0.0, zConn1 - endICEqLength);
      new G4PVPlacement((G4RotationMatrix*) 0, pos2, aVol2L, aNStr2 + std::string("_P"),
			fTopLV, false, 1, true);

      std::string aNStr3(fInstanceName+"Conn3");
      G4Tubs* aVol3 = new G4Tubs(aNStr3, radiusCeramic, radiusConn3, 0.5*lengthConn3,
				 0.0, 360.0*CLHEP::degree);

      G4LogicalVolume* aVol3L = new G4LogicalVolume(aVol3, myAlumOC, aNStr3);
      G4ThreeVector pos3(0.0, 0.0, zConn3);
      new G4PVPlacement((G4RotationMatrix*) 0, pos3, aVol3L, aNStr3 + std::string("_P"),
			fTopLV, false, 1, true);

      std::string aNStr4(fInstanceName+"Conn4");
      G4Tubs* aVol4 = new G4Tubs(aNStr4, radiusCeramic, radiusConn4, 0.5*lengthConn4,
				 0.0, 360.0*CLHEP::degree);

      G4LogicalVolume* aVol4L = new G4LogicalVolume(aVol4, myAlumOC, aNStr4);
      G4ThreeVector pos4(0.0, 0.0, zConn3 - 0.5*lengthConn3 - 0.5*lengthConn4);
      new G4PVPlacement((G4RotationMatrix*) 0, pos4, aVol4L, aNStr4 + std::string("_P"),
			fTopLV, false, 1, true);

      // Track starting z location and radii for the striplines
      PR.Register<G4double>(fInstanceName,"ZStartEngStripL","",pos4[2] - 0.5*lengthConn4); //this is wrong
      PR.Register<G4double>(fInstanceName,"RInStartEngStripL","",radICSShapedCyl);
      PR.Register<G4double>(fInstanceName,"ROutStartEngStripL","",radiusConn4);
      //fZStartEngHornCStripL = pos4[2] - 0.5*lengthConn4;
      //fRInStartEngHornCStripL = radICSShapedCyl;
      //fROutStartEngHornCStripL = radiusConn4;
	    
    }
	
  } // End standardized sections connecting to upstream striplines

  // Install cross hairs
  G4Material *matXHair = G4Material::GetMaterial(fHorn3AllCondMat.c_str());
  G4Box* aVerUp=new G4Box(fInstanceName+"XHairUpstreamV",0.5*CLHEP::mm,500*CLHEP::mm,9*CLHEP::mm);
  G4Box* aHorUp=new G4Box(fInstanceName+"XHairUpstreamH",4/2.0*CLHEP::mm,0.5*CLHEP::mm,9*CLHEP::mm);
  G4LogicalVolume *aVerUpL = new G4LogicalVolume(aVerUp, matXHair, fInstanceName+"XHairUpstreamV_L");
  G4LogicalVolume *aHorUpL = new G4LogicalVolume(aHorUp, matXHair, fInstanceName+"XHairUpstreamH_L");
  
  //overlap with LBNFHorn3StriplineContainer when placed at -topVolLength/2.+10*CLHEP::mm+570*CLHEP::mm
  //move 3cm downstream
  new G4PVPlacement((G4RotationMatrix *) 0, G4ThreeVector(-9*CLHEP::mm,0,-topVolLength/2.+10*CLHEP::mm+600*CLHEP::mm),
		    aVerUpL,fInstanceName+"XHairUpstreamV_P",fTopLV,
		    false, 1, true);
  new G4PVPlacement((G4RotationMatrix *) 0, G4ThreeVector((-9+4.0/2.+0.5)*CLHEP::mm,9*CLHEP::mm,-topVolLength/2.+10*CLHEP::mm+600*CLHEP::mm),
		    aHorUpL,fInstanceName+"XHairUpstreamH_P",fTopLV,
		    false, 1, true);
     
  //downstream
  G4Box* aVerDown=new G4Box(fInstanceName+"XHairDownstreamV",0.5*CLHEP::mm,500*CLHEP::mm,9*CLHEP::mm);
  G4Box* aHorDown=new G4Box(fInstanceName+"XHairDownstreamH",4.0/2.0*CLHEP::mm,0.5*CLHEP::mm,9*CLHEP::mm);
  G4LogicalVolume *aVerDownL = new G4LogicalVolume(aVerDown, matXHair, fInstanceName+"XHairDownstreamV_L");
  G4LogicalVolume *aHorDownL = new G4LogicalVolume(aHorDown, matXHair, fInstanceName+"XHairDownstreamH_L");
  
  new G4PVPlacement((G4RotationMatrix *) 0, G4ThreeVector(9*CLHEP::mm,0,topVolLength/2.-10*CLHEP::mm-650*CLHEP::mm),
		    aVerDownL,fInstanceName+"XHairDownstreamV_P",fTopLV,
		    false, 1, true);
  new G4PVPlacement((G4RotationMatrix *) 0, G4ThreeVector((9-4/2.-0.5)*CLHEP::mm,-9*CLHEP::mm,topVolLength/2.-10*CLHEP::mm-650*CLHEP::mm),
		    aHorDownL,fInstanceName+"XHairDownstreamH_P",fTopLV,
		    false, 1, true);
  
  
  for (size_t k=0; k != fZCoordCDRevisedHornC.size(); k++) {
    fZCoordCDRevisedHornC[k] += distUpstrCurrEQToBeginIC+ 0.050*CLHEP::mm; // From the beginning of the mother volume.
    if (sC) {fZCoordCDRevisedHornC[k] += zMotherShift;} // Extra correction for standardized horn from extending mother volume for striplines
  }
  //
  // Check the exact R/Z coordinates...
  //
  //std::cerr << " Dump of the R/Z map, accurate, for the magnetic field " << std::endl; 
  //for (size_t k=0; k != fZCoordCDRevisedHornC.size(); k++) {
  //  std::cerr << "  " << k << " " << fRInCoordCDRevisedHornC[k] << " " << fZCoordCDRevisedHornC[k] << std::endl;
  //}

  
  //Parameter needed in LBNEAnalysis.cc for ppfx
  PR.Register(fInstanceName,"ICList","",fHorn3IC);
  auto pRM=dynamic_cast<LBNERunManager*> (G4RunManager::GetRunManager());
  pRM->InsertVolsDEDX(fHorn3IC);
}

void LBNFGeoStandardEngHornC::ConstructSDandField() {
  fField = std::make_unique<LBNFMagFieldHorn>(fInstanceName);
  fFieldManager = std::make_unique<G4FieldManager>();
  fFieldManager->SetDetectorField(fField.get());
  fFieldManager->CreateChordFinder(fField.get());
 
  fTopLV->SetFieldManager(fFieldManager.get(), true);
}
 
// Makes this builder selectable from a macro as /LBNF/geo/addComponent StandardEngHornC HornC TargetHall
REGISTER_GEOMETRY_COMPONENT(LBNFGeoStandardEngHornC, "StandardEngHornC")
