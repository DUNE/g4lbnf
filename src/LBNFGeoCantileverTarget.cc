#include "LBNFGeoCantileverTarget.hh"
#include "LBNFGeoComponentFactory.hh"
#include "G4Material.hh"
#include "G4Tubs.hh"
#include "G4Cons.hh"
#include "G4Sphere.hh"
#include "G4Torus.hh"
#include "G4GenericPolycone.hh"
#include "G4UnionSolid.hh"
#include "G4SubtractionSolid.hh"
#include "G4LogicalVolume.hh"
#include "G4PVPlacement.hh"
#include "G4NistManager.hh"

LBNFGeoCantileverTarget::LBNFGeoCantileverTarget(const G4String& instanceName)
  : LBNFGeoComponent(instanceName) {
  auto& PR = LBNFParameterRegistry::Instance();
  fEnabled=PR.Register<G4bool>(fInstanceName, "Enabled", "", true);
  //default location and rotation can be changed with macro commands
  //use only Register function here as that one does not overwrite the value that was possibly set within macro  
  fLength                 = PR.Register<G4double>(instanceName, "Length",                  "cm", 150.0 * CLHEP::cm);
  fRadius                 = PR.Register<G4double>(instanceName, "Radius",                  "mm", 8.0 * CLHEP::mm);
  fTargetContainerUSThick = PR.Register<G4double>(instanceName, "TargetContainerUSThick" , "mm", 3.0*CLHEP::mm);
  fTargetContainerDSThick = PR.Register<G4double>(instanceName, "TargetContainerDSThick" , "mm", 1.0*CLHEP::mm);
  fTargetContainerMidThick= PR.Register<G4double>(instanceName, "TargetContainerMidThick", "mm", 1.0*CLHEP::mm);
  fTargetLengthGap        = PR.Register<G4double>(instanceName, "TargetLengthGap",         "mm", 1.0*CLHEP::mm);
  fCantileverFinHoleFrac  = PR.Register<G4double>(instanceName, "CantileverFinHoleFrac",   "",   0.0);
  fUseCantileverFins      = PR.Register<G4bool>(instanceName  , "UseCantileverFins",       "",   false);
  fNumCantileverFins      = PR.Register<G4int>(instanceName   , "NumCantileverFins",       "",   3);

  PR.Register<G4double>(instanceName, "LengthIntoHorn", "", -10*CLHEP::cm); //filled it so it is same as in old g4lbnf, but should be removed all together
  PR.Register<G4int>("Config", "NumTargetZBins", "", 0);
}

void LBNFGeoCantileverTarget::Construct(G4LogicalVolume* motherLV) {
  if (!fEnabled)
    return;
  auto& PR=LBNFParameterRegistry::Instance();
  // construct target material here since density is free parameter (and not yet loaded when other materials are defined)
  G4double tgtDensity = PR.Register<G4double>(fInstanceName,"Density",  "g/cm3", 1.78*CLHEP::g/CLHEP::cm3);
  G4NistManager::Instance()->BuildMaterialWithNewDensity("Target", "Graphite", tgtDensity);
  for (int iseg=0;iseg<5;iseg++) {
    // target made of 5 segments (see TARGET CORE below)
    // this allows changing density of each segment independently for target degradation studies
    if (PR.HasParameter(fInstanceName,"DensitySegment"+std::to_string(iseg))) {
      G4double segDensity = PR.GetValue<G4double>(fInstanceName,"DensitySegment"+std::to_string(iseg));
      if (segDensity <= 0) segDensity=0.001*CLHEP::g/CLHEP::cm3; // 0 would fail quietly
      LOG_INFO<<"Changing density of target segment "<<iseg<<" from "<<tgtDensity/(CLHEP::g/CLHEP::cm3)
	      <<" to "<<segDensity/(CLHEP::g/CLHEP::cm3)<<" g/cm3";
      G4NistManager::Instance()->BuildMaterialWithNewDensity("TargetSeg"+std::to_string(iseg), "Graphite", segDensity);
    }
  }
  //find MCZero
  G4Transform3D motherTrans=PR.GetValue<G4Transform3D>(motherLV->GetName(),"Global2Local");  
  const double MCZero = -motherTrans.getTranslation()[2]+0.4967*CLHEP::mm; //fine tuned to match the old g4lbnf setup
  
  SetupMisalignmentTransform(G4ThreeVector(0,0,MCZero+fLength/2.)); //pivot around center of target
  G4ThreeVector topPos(0,0,0); 
  G4RotationMatrix* topRot=new G4RotationMatrix();
  G4Transform3D nominalPos(*topRot, topPos);
  PR.Register<G4Transform3D>(fInstanceName,"Global2Local","",ApplyMisalignment(nominalPos)*motherTrans);

  //////////////////////////////////////////////////////////////////////////////
  // Code below copy pasted from old g4lbnf setup. It was consolidated
  // from various DetectorConstruction, VolumePlacement, and Surveyor parts.
  // For provenance you need to look at the code before geometry restructure.
  // The original placement of parts in mother volume was combined with
  // misalignment transform (ApplyMisalignment) which allows offseting
  // and tilting of the whole target independently from horn A.
  //////////////////////////////////////////////////////////////////////////////
  
  LOG_DEBUG<<"MCZero at "<<motherTrans.getTranslation()/CLHEP::cm<<" cm";
  // Materials
  G4Material* titanium = G4Material::GetMaterial(std::string("TitaniumG5"));
  G4Material* helium = G4Material::GetMaterial(std::string("Helium"));
  G4Material* graphite = G4Material::GetMaterial(std::string("Graphite"));
  // Use the different graphite material grade for the target "core and joins"
  G4Material* tgtGraphite = G4Material::GetMaterial(std::string("Target"));
  G4Material* aluminum = G4Material::GetMaterial(std::string("Aluminum"));
  G4Material* alumina = G4Material::GetMaterial(std::string("Alumina"));
    
  // ======== OUTER CONTAINER, MAIN SECTION ========
    
  // Outer Ti container, main conic section, ~5 mm gap with horn A inner conductor (IC)
  const double tCone2MaxR1(12.96*CLHEP::cm);
  const double tCone2MaxR2(3.8*CLHEP::cm);
  const double thickTiCont1(fTargetContainerUSThick); // thickness, default = 3 mm
  const double thickTiCont2(fTargetContainerMidThick); // thickness, default = 1 mm
  const double tCone2MinR1 = tCone2MaxR1 - thickTiCont1;
  const double tCone2MinR2 = tCone2MaxR2 - thickTiCont2;
  const double tCone2Length(46.52*CLHEP::cm);
  const double tCone2HalfL(0.5*tCone2Length);
  const double tCone2MinZ0(-6.52*CLHEP::cm); // actual location in global coordinates
  const double tCone2MinZ = tCone2MinZ0 + MCZero; // relative to mother volume
  const double tCone2MaxZ0 = tCone2MinZ0 + tCone2Length;
    
  G4Cons* tCone2 = new G4Cons("tCone2", tCone2MinR1, tCone2MaxR1, tCone2MinR2,
			      tCone2MaxR2, tCone2HalfL, 0.0, 360.0*CLHEP::degree);
  G4LogicalVolume* tCone2Log = new G4LogicalVolume(tCone2, titanium, "tCone2Log");
		     
  const G4ThreeVector tCone2Pos(0.0, 0.0, tCone2MinZ+tCone2HalfL);
  new G4PVPlacement(ApplyMisalignment((G4RotationMatrix*) 0, tCone2Pos), tCone2Log,
		    "TargetUpstrContainer_P", motherLV, false, 1, true);

  // Outer Ti container, downstream (DS) cone, up to DS beam window
  const double tOut1MaxR1(tCone2MaxR2);
  const double tOut1MaxR2(2.77*CLHEP::cm);
  const double tOut1MinR1 = tOut1MaxR1 - thickTiCont2;
  const double thickTiDS(fTargetContainerDSThick); // smaller DS thickness, default = 0.7 mm
  const double tOut1MinR2 = tOut1MaxR2 - thickTiDS;
  // Subtract 40 cm upstream Horn A cone length and slightly
  // extend it at the end for the final spacer/fin end-join
  const double tOut1Length = fLength - 40.0*CLHEP::cm + fTargetLengthGap;
  const double tOut1HalfL(0.5*tOut1Length);
  const double tOut1MinZ = tCone2MinZ + 2.0*tCone2HalfL;
  const double tOut1Tan = (tOut1MinR1 - tOut1MinR2)/tOut1Length;
    
  G4Cons* tOut1 = new G4Cons("tOut1", tOut1MinR1, tOut1MaxR1, tOut1MinR2,
			     tOut1MaxR2, tOut1HalfL, 0.0, 360.0*CLHEP::degree);
  G4LogicalVolume* tOut1Log = new G4LogicalVolume(tOut1, titanium, "tOut1Log");
		     
  const G4ThreeVector tOut1Pos(0.0, 0.0, tOut1MinZ+tOut1HalfL);
  new G4PVPlacement(ApplyMisalignment((G4RotationMatrix*) 0, tOut1Pos), tOut1Log,
		    "TargetDownstrContainer_P", motherLV, false, 1, true);

  // DS beam window: half-sphere
  const double tSph1MaxR(tOut1MaxR2);
  const double tSph1MinR = tSph1MaxR - thickTiDS;
  G4Sphere* tSph1 = new G4Sphere("tSph1", tSph1MinR, tSph1MaxR, 0.0, 360.0*CLHEP::degree,
				 0.0*CLHEP::degree, 90.0*CLHEP::degree);
  G4LogicalVolume* tSph1Log = new G4LogicalVolume(tSph1, titanium, "tSph1Log");
		     
  const G4ThreeVector tSph1Pos(0.0, 0.0, tOut1MinZ+2.0*tOut1HalfL);
  new G4PVPlacement(ApplyMisalignment((G4RotationMatrix*) 0, tSph1Pos), tSph1Log,
		    "TargetDSBeamWindow_P", motherLV, false, 1, true);

  // ======== MAIN HELIUM MOTHER VOLUME ========
    
  // Define a "mother" volume that will encompass the He gas volume from
  // the end of the bafflet (tCone5) to the DS beam window

  // Cone from end of bafflet up to start of Horn A upstream cone region
  const double tCone5MaxR1(2.9*CLHEP::cm);
  const double tCone5MaxR2(12.3*CLHEP::cm);
  const double tCone5MinR1(0.0), tCone5MinR2(0.0);
  const double tCone5Length(7.52*CLHEP::cm);
  const double tCone5HalfL(0.5*tCone5Length);
  const double tCone5MinZ = tCone2MinZ - tCone5Length;
  //const double tCone5MaxZ = tCone5MinZ + tCone5Length;
  const double tCone5MinZ0(-14.04*CLHEP::cm); // global z coord
  //const double tCone5MaxZ0 = tCone5MinZ0 + tCone5Length; // global z coord
    
  G4Cons* tCone5 = new G4Cons("tCone5", tCone5MinR1, tCone5MaxR1, tCone5MinR2,
			      tCone5MaxR2, tCone5HalfL, 0.0, 360.0*CLHEP::degree);

  // Upstream cone directly below Horn A incline, up to z = 40 cm
  G4Cons* tCone2i = new G4Cons("tCone2i", 0.0, tCone2MinR1, 0.0, tCone2MinR2,
			       tCone2HalfL, 0.0, 360.0*CLHEP::degree);

  // Displacement between the mid-points of tCone5 and tOut2i
  const double dzTgtHeA = tCone5HalfL + tCone2HalfL;
  G4UnionSolid* motherTgtHeA = new G4UnionSolid("motherTgtHeA", tCone5, tCone2i, 0,
						G4ThreeVector(0.0, 0.0, dzTgtHeA));

  // Next conic section, from end of horn A cone area to DS beam window
  G4Cons* tOut1i = new G4Cons("tOut1i", 0.0, tOut1MinR1, 0.0, tOut1MinR2,
			      tOut1HalfL, 0.0, 360.0*CLHEP::degree);

  // Combine this with the previous shape
  const double dzTgtHeB = dzTgtHeA + tCone2HalfL + tOut1HalfL;
  G4UnionSolid* motherTgtHeB = new G4UnionSolid("motherTgtHeB", motherTgtHeA, tOut1i, 0,
						G4ThreeVector(0.0, 0.0, dzTgtHeB));

  // DS beam window section of He volume
  G4Sphere* tSph1i = new G4Sphere("tSph1i", 0.0, tSph1MinR, 0.0, 360.0*CLHEP::degree,
				  0.0*CLHEP::degree, 90.0*CLHEP::degree);

  // Combine final piece to construct the total He mother volume
  const double dzTgtHeC = dzTgtHeB + tOut1HalfL;
  G4UnionSolid* motherTgtHe = new G4UnionSolid("motherTgtHe", motherTgtHeB, tSph1i, 0,
					       G4ThreeVector(0.0, 0.0, dzTgtHeC));    
  G4LogicalVolume* motherTgtHeLog = new G4LogicalVolume(motherTgtHe, helium, "motherTgtHeLog");

  // z mid point of the first piece of the combined helium mother volume (tCone5)
  const G4ThreeVector motherTgtHePos(0.0, 0.0, tCone5MinZ+tCone5HalfL);
  new G4PVPlacement(ApplyMisalignment((G4RotationMatrix*) 0, motherTgtHePos), motherTgtHeLog,
		    "TargetHeliumMotherVolume1_P", motherLV, false, 1, true);

  // Define z subtraction shift for positioning volumes w.r.t z = 0 in helium mother volume
  // i.e. z placement coord = z actual coord for mid-point - dzMotherTgtHe;
  const double dzMotherTgtHe = tCone5HalfL + tCone5MinZ0;
    
  // ======== FLOW DIVIDER MAIN SECTION ========

  // Flow dividier tube from upstream boundary of previous He mother volume all the way
  // down to the DS beam window. We still need to add another upstream section later on

  // Tapered cone parameters: 5 mm -> 0.5 mm thickness
  const double tCone3MaxR1(12.70*CLHEP::cm);
  const double tCone3MaxR2(1.75*CLHEP::cm);
  const double tCone3MinR1(12.20*CLHEP::cm);
  const double tCone3MinR2(1.70*CLHEP::cm);
  const double tCone3Length(23.5855*CLHEP::cm);
  const double tCone3MaxTan = (tCone3MaxR1 - tCone3MaxR2)/tCone3Length;
  const double tCone3MinTan = (tCone3MinR1 - tCone3MinR2)/tCone3Length;
  const double tCone3MinZ0  = -15.5*CLHEP::cm; // actual location in global coordinates
  const double tCone3MaxZ0  = tCone3MinZ0 + tCone3Length;

  // We need to use a generic polycone so that we can have the upstream
  // edge follow the profile of the boundary of cone5. We need to find
  // the two radial intersection points of cone3 with cone5
  // z = (c2 - c1)/(m1 - m2), from y1 = m1*z + c1 = y2 = m2*z + c2
  const double tCone5Tan = (tCone5MaxR2 - tCone5MaxR1)/tCone5Length;    
  // Cone5 linear parameters
  const double tCone5M1 = tCone5Tan;
  const double tCone5C1 = tCone5MaxR1 - tCone5MinZ0*tCone5Tan;
  // Cone3 linear parameters
  const double tCone3MaxM2 = -tCone3MaxTan;
  const double tCone3MaxC2 = tCone3MaxR2 + tCone3MaxZ0*tCone3MaxTan;
  const double tCone3MinM2 = -tCone3MinTan;
  const double tCone3MinC2 = tCone3MinR2 + tCone3MaxZ0*tCone3MinTan;
  // Polycone using the support structure intersection points
  // z = (c2 - c1)/(m1 - m2), from y1 = m1*z + c1 = y2 = m2*z + c2
  const double tCone3IntMaxZ0 = (tCone3MaxC2 - tCone5C1)/(tCone5M1 - tCone3MaxM2);
  const double tCone3IntMaxR = tCone5M1*tCone3IntMaxZ0 + tCone5C1;
  const double tCone3IntMinZ0 = (tCone3MinC2 - tCone5C1)/(tCone5M1 - tCone3MinM2);
  const double tCone3IntMinR = tCone5M1*tCone3IntMinZ0 + tCone5C1;

  double rFlow[4] = {tCone3MinR2, tCone3MaxR2, tCone3IntMaxR, tCone3IntMinR};
  double zFlow[4] = {tCone3MaxZ0, tCone3MaxZ0, tCone3IntMaxZ0, tCone3IntMinZ0};
  // z position relative to mid-point of cone 5, 1st part of He mother volume
  for (size_t k = 0; k < 4; k++) {
    zFlow[k] -= (tCone5MinZ0 + tCone5HalfL);
  }
    
  G4GenericPolycone* tFlow1 = new G4GenericPolycone("tFlow1", 0.0, 360.0*CLHEP::degree,
						    4, rFlow, zFlow);
  G4LogicalVolume* tFlow1Log = new G4LogicalVolume(tFlow1, titanium, "tFlow1Log");

  //not in motherLV, so no misalignment needed for this subvol
  new G4PVPlacement((G4RotationMatrix*) 0, G4ThreeVector(0.0,0.0,0.0), tFlow1Log,
		    "TargetFlowDividerCone_P", motherTgtHeLog, false, 1, true);

  // Flow divider cylinder parallel to beam axis
  const double tCyl2Z0 = fLength + 10.0*CLHEP::mm; // end point
  const double tCyl2HalfL = 0.5*(tCyl2Z0 - tCone3MaxZ0); // half-length
  G4Tubs* tCyl2 = new G4Tubs("tCyl2", tCone3MinR2, tCone3MaxR2, tCyl2HalfL, 0.0, 360.0*CLHEP::degree);
  G4LogicalVolume* tCyl2Log = new G4LogicalVolume(tCyl2, titanium, "tCyl2Log");

  // Mid-point relative to tCone5 center; zFlow[0] should be the divider cone end
  const double tCyl2MidZ = zFlow[0] + tCyl2HalfL;
  const G4ThreeVector tCyl2Pos(0.0, 0.0, tCyl2MidZ);
  //not in motherLV, so no misalignment needed for this subvol
  new G4PVPlacement((G4RotationMatrix*) 0, tCyl2Pos, tCyl2Log,
		    "TargetFlowDividerCylinder_P", motherTgtHeLog, false, 1, true);    

  // ======== TARGET CORE ========
    
  // The graphite target will be split up into roughly equal sections along its length L
  // with small dz ~ 1 mm gaps between them for engineering (thermal expansion) reasons,
  // and it will have an upstream conical connection to the support structure manifold.
  // Target cylinder core will start at z = 0 cm and the upstream connection will
  // meet the core surface between z = 0 up to 4 cm. Then we have the following:
  // Section 1: z1a = 4 cm + dz to z1b = 42.2 cm (fixed endpoint)
  // Section 2: z2a = z1b + dz to z2b = z2a + dL, where dL = (L - 42 - 3*dz)/3
  // Section 3: z3a = z2b + dz to z3b = z3a + dL
  // Section 4: z4a = z3b + dz to z4b = z4a + dL

  // Core sections 0 to 4 with gaps
  const double z1b = 42.0*CLHEP::cm;
  // Length of each of the final 3 sections
  const double dL = (fLength - z1b)/3.0 - fTargetLengthGap;
  // Length of section 0
  const double core0L = 4.0*CLHEP::cm;
  //std::cout<<"Target core section length dL = "<<dL/CLHEP::cm<<std::endl;
  for (int gk = 0; gk < 5; gk++) {

    std::ostringstream cNumStr; cNumStr << gk;
    G4String tCoreName("tCore"); tCoreName += cNumStr.str();

    double coreSecL(dL);
    if (gk == 0) {
      // Section 0, z = 0 to 4 cm
      coreSecL = core0L;
    } else if (gk == 1) {
      // Section 1 up to z1b
      coreSecL = z1b - core0L - fTargetLengthGap;
    }

    G4Tubs* tCoreSec = new G4Tubs(tCoreName, 0.0, fRadius, 0.5*coreSecL, 0.0, 360.0*CLHEP::degree);

    G4String tCoreLogName(tCoreName); tCoreLogName += "Log";
    G4Material* tgtMat=tgtGraphite;
    if (PR.HasParameter(fInstanceName,"DensitySegment"+std::to_string(gk)))
      tgtMat=G4Material::GetMaterial("TargetSeg"+std::to_string(gk));
    G4LogicalVolume* tCoreSecLog = new G4LogicalVolume(tCoreSec, tgtMat, tCoreLogName);

    double coreSecMidZ = z1b + (gk - 1)*fTargetLengthGap + (gk*1.0 - 1.5)*dL - dzMotherTgtHe;
    if (gk == 0) {
      coreSecMidZ = core0L*0.5 - dzMotherTgtHe;
    } else if (gk == 1) {
      coreSecMidZ = z1b - 0.5*coreSecL - dzMotherTgtHe;
    }

    const G4ThreeVector tCoreSecPos(0.0, 0.0, coreSecMidZ);
    G4String tCorePlaceName(tCoreName); tCorePlaceName += "_P";
    //not in motherLV, so no misalignment needed for this subvol
    new G4PVPlacement((G4RotationMatrix*) 0, tCoreSecPos, tCoreSecLog, tCorePlaceName,
		      motherTgtHeLog, false, 1, true);
  }

  // Target core upstream conic sections that join the support structure
  const double tUpEndMinR1(2.1*CLHEP::cm);
  const double tUpEndMaxR1(2.9*CLHEP::cm);
  const double tUpEndLength(8.0*CLHEP::cm);
  const double tUpEndHalfL(0.5*tUpEndLength);
  const double tUpEndQuarL(0.5*tUpEndHalfL);
  const double tUpEndMaxR2 = 0.5*(fRadius + tUpEndMaxR1);
    
  G4Cons* tUpEndA = new G4Cons("tUpEndA", tUpEndMinR1, tUpEndMaxR1, fRadius,
			       tUpEndMaxR2, tUpEndQuarL, 0.0, 360.0*CLHEP::degree);
    
  G4Cons* tUpEndB = new G4Cons("tUpEndB", fRadius, tUpEndMaxR2, fRadius,
			       fRadius, tUpEndQuarL, 0.0, 360.0*CLHEP::degree);
  // Merge these two volumes
  G4UnionSolid* tUpEnd = new G4UnionSolid("tUpEnd", tUpEndA, tUpEndB, 0,
					  G4ThreeVector(0.0, 0.0, tUpEndHalfL));
  G4LogicalVolume* tUpEndLog = new G4LogicalVolume(tUpEnd, tgtGraphite, "tUpEndLog");
    
  // z shift (w.r.t tCone5 He mother volume) for placing mid-point of tUpEndA
  G4ThreeVector tUpEndPos(0.0, 0.0, -tUpEndQuarL-dzMotherTgtHe);
  new G4PVPlacement((G4RotationMatrix*) 0, tUpEndPos, tUpEndLog,
		    "TargetCoreUpEnd_P", motherTgtHeLog, false, 1, true);

  // Each section will also be connected radially to the flow divider cylindrical
  // tube using thin 2 cm long graphite join pieces at +-45 and +-135 degrees.
  // Use cylinders subtending +-2 degrees centered between each core section gap
  const double tCoreJoinLength(2.0*CLHEP::cm);
  const double tCoreJoinHalfL(0.5*tCoreJoinLength);
  std::vector<G4Tubs*> tCoreJoins;
  std::vector<G4LogicalVolume*> tCoreJoinLogs;
  for (int k = 0; k < 4; k++) {

    const double phiJoin = (45.0 + 90.0*k)*CLHEP::degree;
    const double phiJoinArc = 4.0*CLHEP::degree; // subtended angle
    const double phiJoinMin = phiJoin - 0.5*phiJoinArc;

    std::ostringstream cNumStr; cNumStr << (k+1);
    G4String tCoreJoinName("tCoreJoin"); tCoreJoinName += cNumStr.str();
	
    G4Tubs* tCoreJoin = new G4Tubs(tCoreJoinName, fRadius, tCone3MinR2,
				   tCoreJoinHalfL, phiJoinMin, phiJoinArc);
    tCoreJoins.push_back(tCoreJoin);
	
    G4String tCoreJoinLogName(tCoreJoinName); tCoreJoinLogName += "Log";
    G4LogicalVolume* tCoreJoinLog = new G4LogicalVolume(tCoreJoin, tgtGraphite, tCoreJoinLogName);
    tCoreJoinLogs.push_back(tCoreJoinLog);

  }

  // First set of joins just after the end of the upstream flow divider cone (tCone2).
  // Use relative position z1b from section 1 of the graphite core
  const double tCoreJoinZStart = z1b - dzMotherTgtHe;
  // The 3 other joins are centered along the gaps between the core sections
  const double tCorePartLength = dL + fTargetLengthGap;
  //std::cout<<"Graphite join start z = "<<tCoreJoinZStart<<", join sections dL = "<<dL<<std::endl;

  // Loop over join z locations
  for (int jk = 0; jk < 4; jk++) {
	
    const double tCoreJoinZ = tCoreJoinZStart + jk*tCorePartLength + 0.5*fTargetLengthGap;
    //std::cout<<"Graphite core join at relative z = "<<tCoreJoinZ
    //	     <<"; global z = "<<tCoreJoinZ+dzMotherTgtHe<<std::endl;
    const G4ThreeVector tCoreJoinPos(0.0, 0.0, tCoreJoinZ);
    std::ostringstream cNumStr1; cNumStr1 << (jk+1);

    // Loop over 4 joins at given z
    for (int k = 0; k < 4; k++) {

      G4LogicalVolume* tCoreJoinLog = tCoreJoinLogs[k];

      std::ostringstream cNumStr2; cNumStr2 << (k+1);
      G4String placeName("TargetCoreJoin"); placeName += cNumStr1.str();
      placeName += "_"; placeName += cNumStr2.str(); placeName += "_P";

      //not in motherLV, so no misalignment needed for this subvol
      new G4PVPlacement((G4RotationMatrix*) 0, tCoreJoinPos, tCoreJoinLog,
			placeName, motherTgtHeLog, false, 1, true);
	    
    } // 4 target joins at given z
  } // target join z locations
    
    // ======== SPACERS OR FINS FOR CONNECTING THE FLOW DIVIDER TO THE CONTAINER ========

    // SPACERS: their location closely matches the previous core to flow divider joins.
  if (!fUseCantileverFins || fNumCantileverFins == 0) {

    LOG_INFO<<"Using support spacers for the cantilevered target"<<std::endl;
	
    // The spacers are represented by small cones whose outer surfaces follow the
    // profile of the outer container (tOut1). We ignore the holes that allow the
    // helium gas to pass through, so we slightly overestimate the material here

    // Spacer thickness along z
    const double tSpacerThick(2.0*CLHEP::mm);
    const double tSpacerHalfT(0.5*tSpacerThick);
	
    for (int jk = 0; jk < 4; jk++) {

      // Offset to avoid the last spacer potentially overlapping the DS beam window
      const double spacerOffset = jk == 3 ? tSpacerHalfT : 0.0;
      const double tCoreJoinZ = tCoreJoinZStart + jk*tCorePartLength - spacerOffset;
      const G4ThreeVector tCoreJoinPos(0.0, 0.0, tCoreJoinZ);
      std::ostringstream cNumStr1; cNumStr1 << (jk+1);

      G4String tSpacerName("TargetSpacer"); tSpacerName += cNumStr1.str();
      // Cones whose outer surfaces follow the profile of the container (tOut1).
      // Outer spacer radius = deltaZ*tanTheta, inner radius = tCone2MaxR2
      const double tSpacerZ1 = tCoreJoinZ - tSpacerHalfT;
      const double tSpacerZ2 = tCoreJoinZ + tSpacerHalfT;
      const double tSpacerDZ1 = tSpacerZ1 - tCone2MaxZ0 + dzMotherTgtHe;
      const double tSpacerDZ2 = tSpacerZ2 - tCone2MaxZ0 + dzMotherTgtHe;
      const double tSpacerR1 = tOut1MinR1 - tOut1Tan*tSpacerDZ1;
      const double tSpacerR2 = tOut1MinR1 - tOut1Tan*tSpacerDZ2;
	    
      G4Cons* tSpacer = new G4Cons(tSpacerName, tCone3MaxR2, tSpacerR1, tCone3MaxR2,
				   tSpacerR2, tSpacerHalfT, 0.0, 360.0*CLHEP::degree);

      G4String tSpacerLogName(tSpacerName); tSpacerLogName += "Log";
      G4LogicalVolume* tSpacerLog = new G4LogicalVolume(tSpacer, titanium, tSpacerLogName);

      G4String tSpacerPlaceName("TargetSpacerJoin");
      tSpacerPlaceName += cNumStr1.str(); tSpacerPlaceName += "_P";
      //not in motherLV, so no misalignment needed for this subvol
      new G4PVPlacement((G4RotationMatrix*) 0, tCoreJoinPos, tSpacerLog,
			tSpacerPlaceName, motherTgtHeLog, false, 1, true);


    } // z positions

  } else {

    // Use fins to join the flow divider to the outer container. These are
    // positioned at 45 degree angles in the xy plane, similar to the joins
    // connecting the target core to the flow divider. However, they extend
    // much longer longitudinally

    int NFins(fNumCantileverFins);
    if (NFins > 3) {
      LOG_WARN<<"Warning: number of cantilever fins set at "<<NFins
	       <<"; Resetting this to a maximum of 3!"<<std::endl;
      NFins = 3;
    }
    LOG_INFO<<"Using "<<NFins<<" support fins for the cantilevered target"<<std::endl;
		
    // Outer fin edge follows the outer container profile (tOut1), while
    // the inner edge is along the flow divider cylinder radius. 
    // We use three fins with equal length along the flow divider
    const double tFinLength(tCorePartLength);
    const double tFinHalfL(0.5*tFinLength);
    const double tFinMinR(tCone3MaxR2);
    const double tFinAngularThick(0.5*CLHEP::mm);
    const double phiFinArc = tFinAngularThick/tFinMinR;
    //std::cout<<"Fin lengths = "<<tFinLength<<" mm"<<std::endl;
    //std::cout<<"Fin inner thickness of "<<tFinAngularThick<<" mm subtends approx "
    //	     << phiFinArc/CLHEP::degree<<" degrees"<<std::endl;
    //std::cout<<"Fin outer thickness is approx "<<phiFinArc*tOut1MinR1<<" mm"<<std::endl;

    // Sizes defining holes within the fins.
    // Radial difference between the hole and the fin boundary
    const double tFinBorder = 2.0*CLHEP::mm;
    // The length of the hole inside the fin. To ensure adequate radial
    // connections, keep at least tFinBorder sized pieces on either end;
    // fCantileverFinHoleFrac = material fraction to remove (keeping minimum borders)
    const double tFinHoleLength = (tFinLength - 2.0*tFinBorder)*fCantileverFinHoleFrac;
    const double tFinHoleHalfL(0.5*tFinHoleLength);
    
    if (fCantileverFinHoleFrac > 0.0) {
      LOG_INFO<<"Fins have holes: border = "<<tFinBorder<<" mm, material fraction = "
	       <<fCantileverFinHoleFrac<<", length = "<<tFinHoleLength<<" mm"<<std::endl;
    } else {
      LOG_INFO<<"Support fins are solid and have no holes"<<std::endl;
    }

    for (int kz = 0; kz < 3; kz++) {

      bool createFin(true);
      if (NFins == 1) {
	// Only create the middle one
	if (kz == 0 || kz == 2) {
	  createFin = false;
	}
      } else if (NFins == 2) {
	// Leave out the middle one
	if (kz == 1) {createFin = false;}
      }

      // Skip fin if required
      if (!createFin) {continue;}
		
      const double tFinZ = tCoreJoinZStart + tFinHalfL + tFinLength*kz;
      // Outer radius = deltaZ*tanTheta
      const double tFinZ1 = tFinZ - tFinHalfL;
      const double tFinZ2 = tFinZ + tFinHalfL;
      const double tFinDZ1 = tFinZ1 - tCone2MaxZ0 + dzMotherTgtHe;
      const double tFinDZ2 = tFinZ2 - tCone2MaxZ0 + dzMotherTgtHe;
      const double tFinR1 = tOut1MinR1 - tOut1Tan*tFinDZ1;
      const double tFinR2 = tOut1MinR1 - tOut1Tan*tFinDZ2;
		
      std::ostringstream cNumStr1; cNumStr1 << (kz+1);
	    
      const double tHoleMinR(tFinMinR+tFinBorder);
      // min and max z co-ordinates of the hole
      const double tHoleZ1 = tFinZ - tFinHoleHalfL;
      const double tHoleZ2 = tFinZ + tFinHoleHalfL;
      const double tHoleDZ1 = tHoleZ1 - tCone2MaxZ0 + dzMotherTgtHe;
      const double tHoleDZ2 = tHoleZ2 - tCone2MaxZ0 + dzMotherTgtHe;
      const double tHoleR1 = tOut1MinR1 - tOut1Tan*tHoleDZ1 - tFinBorder;
      const double tHoleR2 = tOut1MinR1 - tOut1Tan*tHoleDZ2 - tFinBorder;
	    
      for (int kPhi = 0; kPhi < 4; kPhi++) {
	    
	const double phiFin = (45.0 + 90.0*kPhi)*CLHEP::degree;
	// Find the subtended angle that approximates the thickness we need
	const double phiFinMin = phiFin - 0.5*phiFinArc;

	G4String tFullFinName("tFullFin"); tFullFinName += cNumStr1.str();
	G4String tHoleFinName("tHoleFin"); tHoleFinName += cNumStr1.str();
	G4String tFinName("tFin"); tFinName += cNumStr1.str();

	std::ostringstream cNumStr2; cNumStr2 << (kPhi+1);
	tFullFinName += "_Phi"; tFullFinName += cNumStr2.str();
	tHoleFinName += "_Phi"; tHoleFinName += cNumStr2.str();
	tFinName += "_Phi"; tFinName += cNumStr2.str();

	G4String tFinLogName(tFinName); tFinLogName += "Log";
		
	G4Cons* tFullFin = new G4Cons(tFullFinName, tFinMinR, tFinR1, tFinMinR, tFinR2,
				      tFinHalfL, phiFinMin, phiFinArc);

	G4LogicalVolume* tFinLog = nullptr;
	if (fCantileverFinHoleFrac > 0.0) {
		
	  // Remove inner material from the fin, from the center outwards
	  G4Cons* tHoleFin = new G4Cons(tHoleFinName, tHoleMinR, tHoleR1, tHoleMinR, tHoleR2,
					tFinHoleHalfL, phiFinMin, phiFinArc);

	  // The hole is centered in the middle of the fin
	  const G4ThreeVector tHolePos(0.0, 0.0, 0.0);
	  // Subtract the hole from the fin
	  G4String tFinWithHoleName(tFinName); tFinWithHoleName += "WithHole";
	  G4SubtractionSolid* tFinWithHole = new G4SubtractionSolid(tFinWithHoleName, tFullFin,
								    tHoleFin, 0, tHolePos);

	  tFinLog = new G4LogicalVolume(tFinWithHole, titanium, tFinLogName);

	} else {
		    
	  tFinLog = new G4LogicalVolume(tFullFin, titanium, tFinLogName);
	}

	const G4ThreeVector tFinPos(0.0, 0.0, tFinZ);
	G4String tFinPlaceName("TargetSupportFin");
	tFinPlaceName += cNumStr1.str(); tFinPlaceName += "_Phi";
	tFinPlaceName += cNumStr2.str(); tFinPlaceName += "_P";
	//not in motherLV, so no misalignment needed for this subvol
	new G4PVPlacement((G4RotationMatrix*) 0, tFinPos, tFinLog,
			  tFinPlaceName, motherTgtHeLog, false, 1, true);

      } // phi loop

    } // z loop

  }
    
    
  // ======== UPSTREAM TARGET SUPPORT CONNECTING TO CORE (FROM TCONE5) ========

  const double tCone4MinR1(5.8*CLHEP::cm);
  const double tCone4MaxR1(6.6*CLHEP::cm);
  const double tCone4MinR2(tUpEndMinR1);
  const double tCone4MaxR2(tUpEndMaxR1);
  const double tCone4Length(7.75*CLHEP::cm);
  const double tCone4MaxTan = (tCone4MaxR1 - tCone4MaxR2)/tCone4Length;
  const double tCone4MinTan = (tCone4MinR1 - tCone4MinR2)/tCone4Length;
  const double tCone4MinZ0 = -11.75*CLHEP::cm;
  const double tCone4MaxZ0 = tCone4MinZ0 + tCone4Length;

  // We need to use a generic polycone so that we can have the upstream
  // edge follow the profile of the boundary of cone5. We need to find
  // the two radial intersection points of cone3 with cone5
  // z = (c2 - c1)/(m1 - m2), from y1 = m1*z + c1 = y2 = m2*z + c2
  // Cone4 linear parameters
  const double tCone4MaxM2 = -tCone4MaxTan;
  const double tCone4MaxC2 = tCone4MaxR2 + tCone4MaxZ0*tCone4MaxTan;
  const double tCone4MinM2 = -tCone4MinTan;
  const double tCone4MinC2 = tCone4MinR2 + tCone4MaxZ0*tCone4MinTan;
  // Polycone using the support structure intersection points
  // z = (c2 - c1)/(m1 - m2), from y1 = m1*z + c1 = y2 = m2*z + c2
  const double tCone4IntMaxZ0 = (tCone4MaxC2 - tCone5C1)/(tCone5M1 - tCone4MaxM2);
  const double tCone4IntMaxR = tCone5M1*tCone4IntMaxZ0 + tCone5C1;
  const double tCone4IntMinZ0 = (tCone4MinC2 - tCone5C1)/(tCone5M1 - tCone4MinM2);
  const double tCone4IntMinR = tCone5M1*tCone4IntMinZ0 + tCone5C1;

  double rTgtUpSup[4] = {tCone4MinR2, tCone4MaxR2, tCone4IntMaxR, tCone4IntMinR};
  double zTgtUpSup[4] = {tCone4MaxZ0, tCone4MaxZ0, tCone4IntMaxZ0, tCone4IntMinZ0};
  // z position relative to mid-point of cone 5, 1st part of He mother volume
  for (size_t k = 0; k < 4; k++) {
    zTgtUpSup[k] -= (tCone5MinZ0 + tCone5HalfL);
  }
    
  G4GenericPolycone* tTgtUpSup = new G4GenericPolycone("tTgtUpSup", 0.0, 360.0*CLHEP::degree,
						       4, rTgtUpSup, zTgtUpSup);
  G4LogicalVolume* tTgtUpSupLog = new G4LogicalVolume(tTgtUpSup, titanium, "tTgtUpSupLog");
  //not in motherLV, so no misalignment needed for this subvol
  new G4PVPlacement((G4RotationMatrix*) 0, G4ThreeVector(0.0,0.0,0.0), tTgtUpSupLog,
		    "TargetCoreUpstrSupport_P", motherTgtHeLog, false, 1, true);

  // ======== CONNECTION BETWEEN TARGET SUPPORT AND TOP OF BAFFLET =========

  // Use tCone5 shape from z = -14.04 cm to -10.76 cm
  const double tCone5AThick = 4.0*CLHEP::mm;
  const double tCone5AMaxZ0(-10.76*CLHEP::cm); // actual z coordinate
  const double tCone5ALength = tCone5AMaxZ0 - tCone5MinZ0;
  const double tCone5AMinR1(tCone5MaxR1);
  const double tCone5AMaxR1 = tCone5AMinR1 + tCone5AThick;
  // radius at z = -10.76 cm: r = r0 + (z - z0)*tanTheta
  const double tCone5AMinR2 = tCone5AMinR1 + tCone5ALength*tCone5Tan;
  const double tCone5AMaxR2 = tCone5AMinR2 + tCone5AThick;
  G4Cons* tCone5A = new G4Cons("tCone5A", tCone5AMinR1, tCone5AMaxR1, tCone5AMinR2,
			       tCone5AMaxR2, 0.5*tCone5ALength, 0.0, 360.0*CLHEP::degree);

  G4LogicalVolume* tCone5ALog = new G4LogicalVolume(tCone5A, titanium, "tCone5ALog");
    
  // mid-point z position in target-and-hall mother volume
  G4ThreeVector tCone5APos(0.0, 0.0, tCone5MinZ+0.5*tCone5ALength);
  new G4PVPlacement(ApplyMisalignment((G4RotationMatrix*) 0, tCone5APos), tCone5ALog,
		    "TargetSupportBaffletConnect_P", motherLV, false, 1, true);

  // ======== UPSTREAM MANIFOLD CONNECTING TARGET SUPPORT AND FLOW DIVIDER ========
    
  // Use a generic polycone instead of cylinders & conic sections with angled cut-offs.
  // Corner points: lower left, right, left, up, right, down-right, up-left, left, then down
  const double mThick(5.0*CLHEP::mm); // thickness
  const double mR1(6.9*CLHEP::cm);
  const double mZ1(-30.0*CLHEP::cm);

  // Cone5A linear parameters
  const double tCone5ATan = (tCone5AMaxR2 - tCone5AMaxR1)/tCone5ALength;
  const double tCone5AMinZ0 = tCone5AMaxZ0 - tCone5ALength;
  const double tCone5AConst = tCone5AMaxR1 - tCone5AMinZ0*tCone5ATan;
 
  // Intersection of mR1 with cone 5A edge
  const double mR2(mR1);
  const double mZ2 = (mR2 - tCone5AConst)/tCone5ATan;
  // Slightly higher intersection with same cone 5A edge
  const double mR3 = mR2 + mThick;
  const double mZ3 = (mR3 - tCone5AConst)/tCone5ATan;

  // Bottom left inner corner
  const double mR4(mR3);
  const double mZ4 = mZ1 + mThick;

  // Upper left inner corner
  const double mR5(12.2*CLHEP::cm);
  const double mZ5(mZ4);

  // Top right inner bend
  const double mR6(mR5);
  // Intersection with tCone3 inner boundary: y = tCone3MinM2*z + tCone3MinC2
  const double mZ6 = (mR6 - tCone3MinC2)/tCone3MinM2;

  // Lower right corner, intersection of tCone3 inner boundary & tCone5
  const double mZ7 = (tCone3MinC2 - tCone5C1)/(tCone5M1 - tCone3MinM2);
  const double mR7 = tCone5M1*mZ7 + tCone5C1;

  // Next nearby corner, intersection of tCone3 outer boundary & tCone5
  const double mZ8 = (tCone3MaxC2 - tCone5C1)/(tCone5M1 - tCone3MaxM2);
  const double mR8 = tCone5M1*mZ8 + tCone5C1;

  // Going left and upwards
  const double mZ9(mZ6);
  const double mR9 = mR6 + mThick;

  // Going further left
  const double mZ10(mZ1);
  const double mR10(mR9);
    
  const size_t nM = 10;
  double mRVect[nM] = {mR1, mR2, mR3, mR4, mR5, mR6, mR7, mR8, mR9, mR10};
  double mZVect[nM] = {mZ1, mZ2, mZ3, mZ4, mZ5, mZ6, mZ7, mZ8, mZ9, mZ10};

  for (size_t k = 0; k < nM; k++) {
    mZVect[k] += MCZero;
  }
    
  G4GenericPolycone* manifold = new G4GenericPolycone("manifold", 0.0, 360.0*CLHEP::degree,
						      nM, mRVect, mZVect);
  G4LogicalVolume* manifoldLog = new G4LogicalVolume(manifold, titanium, "manifoldLog");
    
  new G4PVPlacement(ApplyMisalignment((G4RotationMatrix*) 0, G4ThreeVector(0.0, 0.0, 0.0)), manifoldLog,
		    "TargetSupportManifold_P", motherLV, false, 1, true);

  // Helium gas inside the manifold: generic polycone
  // Corner point on tCone5 boundary, directly below (mZ3, mR3) point
  const double mR3B = tCone5C1 + tCone5M1*mZ3;

  // Reuse manifold points
  const size_t nMHe = 6;
  double mRHeVect[nMHe] = {mR4, mR3, mR3B, mR7, mR6, mR5};
  double mZHeVect[nMHe] = {mZ4, mZ3, mZ3,  mZ7, mZ6, mZ5};
  for (size_t k = 0; k < nMHe; k++) {
    mZHeVect[k] += MCZero;
  }
    
  G4GenericPolycone* manifoldHe = new G4GenericPolycone("manifoldHe", 0.0, 360.0*CLHEP::degree,
							nMHe, mRHeVect, mZHeVect);
  G4LogicalVolume* manifoldHeLog = new G4LogicalVolume(manifoldHe, helium, "manifoldHeLog");
    
  new G4PVPlacement(ApplyMisalignment((G4RotationMatrix*) 0, G4ThreeVector(0.0, 0.0, 0.0)), manifoldHeLog,
		    "TargetHeliumManifold_P", motherLV, false, 1, true);

  // ======== TARGET CONTAINER INTERFACE TO HORN A UPSTREAM CERAMIC PLATE ========
    
  // Horn A aluminum plate
  const double hAPlateMinR(13.73*CLHEP::cm);
  const double hAPlateMaxR(23.65*CLHEP::cm);
  const double hAPlateLength(4.5*CLHEP::cm);
  const double hAPlateHalfL(0.5*hAPlateLength);
  const double hAPlateMinZ0(-20.0*CLHEP::cm);
    
  G4Tubs* hAPlate = new G4Tubs("hAPlate", hAPlateMinR, hAPlateMaxR, hAPlateHalfL,
			       0.0, 360.0*CLHEP::degree);
  G4LogicalVolume* hAPlateLog = new G4LogicalVolume(hAPlate, aluminum, "hAPlateLog");
  const double hAPlateMidZ = hAPlateMinZ0 + MCZero + hAPlateHalfL;
  const G4ThreeVector hAPlatePos(0.0, 0.0, hAPlateMidZ);
  new G4PVPlacement(ApplyMisalignment((G4RotationMatrix*) 0, hAPlatePos), hAPlateLog,
		    "HornAUpstreamPlate_P", motherLV, false, 1, true);

  // Horn A alumina ceramic
  const double hACeramicMinR(hAPlateMinR);
  const double hACeramicMaxR(20.0*CLHEP::cm);
  const double hACeramicLength(1.41*CLHEP::cm);
  const double hACeramicHalfL(0.5*hACeramicLength);
  const double hACeramicMinZ0 = hAPlateMinZ0 + hAPlateLength;

  G4Tubs* hACeramic = new G4Tubs("hACeramic", hACeramicMinR, hACeramicMaxR, hACeramicHalfL,
				 0.0, 360.0*CLHEP::degree);
  G4LogicalVolume* hACeramicLog = new G4LogicalVolume(hACeramic, alumina, "hACeramicLog");
  const double hACeramicMidZ = hACeramicMinZ0 + MCZero + hACeramicHalfL;
  const G4ThreeVector hACeramicPos(0.0, 0.0, hACeramicMidZ);
  new G4PVPlacement(ApplyMisalignment((G4RotationMatrix*) 0, hACeramicPos), hACeramicLog,
		    "HornAUpstreamCeramic_P", motherLV, false, 1, true);

  // Start of target titanium container connected to ceramic
  const double tCont1MinR(hAPlateMinR);
  const double tCont1MaxR(hACeramicMaxR);
  const double tCont1Length(1.6*CLHEP::cm);
  const double tCont1HalfL(0.5*tCont1Length);
  const double tCont1MinZ0 = hACeramicMinZ0 + hACeramicLength;
  const double tCont1MaxZ0 = tCont1MinZ0 + tCont1Length;

  G4Tubs* tCont1 = new G4Tubs("tCont1", tCont1MinR, tCont1MaxR, tCont1HalfL,
			      0.0, 360.0*CLHEP::degree);
  G4LogicalVolume* tCont1Log = new G4LogicalVolume(tCont1, titanium, "tCont1Log");
  const double tCont1MidZ = tCont1MinZ0 + MCZero + tCont1HalfL;
  const G4ThreeVector tCont1Pos(0.0, 0.0, tCont1MidZ);
  new G4PVPlacement(ApplyMisalignment((G4RotationMatrix*) 0, tCont1Pos), tCont1Log,
		    "TargetPlateCeramicJoin_P", motherLV, false, 1, true);

  // First upstream conic connection for the container, meeting tCone2 start.
  // It has a slightly different slope than tCone2
  const double tCone1MinR1(hAPlateMinR);
  const double tCone1Thick(6.2*CLHEP::mm);
  const double tCone1MaxR1 = tCone1MinR1 + tCone1Thick;
  const double tCone1Length = tCone2MinZ0 - tCont1MaxZ0;
  const double tCone1HalfL(0.5*tCone1Length);
  const double tCone1MaxR2(tCone2MaxR1);
  const double tCone1MinR2 = tCone1MaxR2 - tCone1Thick;
    
  G4Cons* tCone1 = new G4Cons("tCone1", tCone1MinR1, tCone1MaxR1, tCone1MinR2,
			      tCone1MaxR2, tCone1HalfL, 0.0, 360.0*CLHEP::degree);
  G4LogicalVolume* tCone1Log = new G4LogicalVolume(tCone1, titanium, "tCone1Log");

  const double tCone1MidZ = tCont1MaxZ0 + MCZero + tCone1HalfL;
  const G4ThreeVector tCone1Pos(0.0, 0.0, tCone1MidZ);
  new G4PVPlacement(ApplyMisalignment((G4RotationMatrix*) 0, tCone1Pos), tCone1Log,
		    "TargetPlateContainerJoin_P", motherLV, false, 1, true);

  // ======== UPSTREAM JOIN BETWEEN TARGET CONTAINER & FLOW DIVIDER ========

  // Use a polycone for the four surface points.
  // Intersection of tCone5A and outer tCone3 surface
  // z = (c2 - c1)/(m1 - m2)
  const double joinZ1 = (tCone3MaxC2 - tCone5AConst)/(tCone5ATan - tCone3MaxM2);
  const double joinR1 = joinZ1*tCone5ATan + tCone5AConst;

  // Intersection of tCone5 and outer tCone3 surface
  const double joinZ2 = (tCone3MaxC2 - tCone5C1)/(tCone5M1 - tCone3MaxM2);
  const double joinR2 = joinZ2*tCone5M1 + tCone5C1;

  // Intersection of inner tCone1 with upstream edge of tCone2
  // Cone1 linear parameters: gradient "g" and y intercept "c"
  const double tCone1Grad = (tCone1MinR2 - tCone1MinR1)/tCone1Length;
  const double tCone1MaxZ0 = tCone2MinZ0;
  const double tCone1Const = tCone1MinR2 - tCone1Grad*tCone1MaxZ0;
  const double joinZ3 = tCone1MaxZ0;
  const double joinR3 = tCone1MaxZ0*tCone1Grad + tCone1Const;

  // Intersection of inner tCone1 with tCone5A
  // z = (c2 - c1)/(m1 - m2)
  const double joinZ4 = (tCone5AConst - tCone1Const)/(tCone1Grad - tCone5ATan);
  const double joinR4 = tCone1Grad*joinZ4 + tCone1Const;

  const size_t nJoin = 4;
  double rJoin[nJoin] = {joinR1, joinR2, joinR3, joinR4};
  double zJoin[nJoin] = {joinZ1, joinZ2, joinZ3, joinZ4};
  for (size_t k = 0; k < nJoin; k++) {
    zJoin[k] += MCZero;
  }

  G4GenericPolycone* joinFlowC = new G4GenericPolycone("joinFlowC", 0.0, 360.0*CLHEP::degree,
						       nJoin, rJoin, zJoin);
  G4LogicalVolume* joinFlowCLog = new G4LogicalVolume(joinFlowC, titanium, "joinFlowCLog");
    
  new G4PVPlacement(ApplyMisalignment((G4RotationMatrix*) 0, G4ThreeVector(0.0, 0.0, 0.0)), joinFlowCLog,
		    "TargetFlowContainerJoin_P", motherLV, false, 1, true);

  // ======== BAFFLET ========

  // Titanium container
  const double bafContMinR(tCone5AMinR1);
  const double bafContMaxR(tCone5AMaxR1);
  const double bafMinZ0(-40.0*CLHEP::cm);
  const double bafContLength = tCone5AMinZ0 - bafMinZ0;
  const double bafContHalfL(0.5*bafContLength);

  G4Tubs* bafCont = new G4Tubs("bafCont", bafContMinR, bafContMaxR, bafContHalfL,
			       0.0, 360.0*CLHEP::degree);
  G4LogicalVolume* bafContLog = new G4LogicalVolume(bafCont, titanium, "bafContLog");
  const double bafContMidZ = bafMinZ0 + MCZero + bafContHalfL;
  const G4ThreeVector bafContPos(0.0, 0.0, bafContMidZ);
  new G4PVPlacement(ApplyMisalignment((G4RotationMatrix*) 0, bafContPos), bafContLog,
		    "BaffletContainer_P", motherLV, false, 1, true);

  // Main graphite cylindrical bafflet
  const double bafMinR(fRadius);
  const double bafMaxR(bafContMinR);
  const double bafCylEndZ0(-16.54*CLHEP::cm); // actual z0 end point
  const double bafCylLength = bafCylEndZ0 - bafMinZ0;
  const double bafCylHalfL(0.5*bafCylLength);
    
  G4Tubs* bafCyl = new G4Tubs("bafCyl", bafMinR, bafMaxR, bafCylHalfL,
			      0.0, 360.0*CLHEP::degree);

  // Mid-point position of cylinder
  const double bafCylMidZ = bafMinZ0 + MCZero + bafCylHalfL;
  const G4ThreeVector bafCylPos(0.0, 0.0, bafCylMidZ);

  // Conical bafflet end piece
  const double bafConeLength = bafContLength - bafCylLength;
  const double bafConeHalfL(0.5*bafConeLength);
  G4Cons* bafCone = new G4Cons("bafCone", bafMinR, bafMaxR, bafMaxR, bafMaxR,
			       bafConeHalfL, 0.0, 360.0*CLHEP::degree);

  // Combine the two shapes to complete the bafflet object
  const G4ThreeVector bafDeltaZ(0.0, 0.0, bafCylHalfL + bafConeHalfL);
  G4UnionSolid* bafflet = new G4UnionSolid("bafflet", bafCyl, bafCone, 0, bafDeltaZ);

  G4LogicalVolume* baffletLog = new G4LogicalVolume(bafflet, graphite, "baffletLog");
  new G4PVPlacement(ApplyMisalignment((G4RotationMatrix*) 0, bafCylPos), baffletLog,
		    "Bafflet_P", motherLV, false, 1, true);

  // Helium gas inside bafflet aperture
  G4Tubs* bafHeCyl = new G4Tubs("bafHeCyl", 0.0, bafMinR, bafCylHalfL,
				0.0, 360.0*CLHEP::degree);

  G4Cons* bafHeCone = new G4Cons("bafHeCone", 0.0, bafMinR, 0.0, bafMaxR, bafConeHalfL,
				 0.0, 360.0*CLHEP::degree);

  G4UnionSolid* baffletHe = new G4UnionSolid("baffletHe", bafHeCyl, bafHeCone, 0, bafDeltaZ);
  G4LogicalVolume* baffletHeLog = new G4LogicalVolume(baffletHe, helium, "baffletHeLog");
  new G4PVPlacement(ApplyMisalignment((G4RotationMatrix*) 0, bafCylPos), baffletHeLog,
		    "BaffletHeGas_P", motherLV, false, 1, true);

  // Torus surface for directing He gas flow in/out of bafflet
  const double bafTorMaxR(bafContMaxR);
  //const double bafTorThick = 1.0*CLHEP::mm; // thickness
  //const double bafTorMinR = bafTorMaxR - bafTorThick;
  const double bafTorMinR(bafContMinR);
  const double bafTorCurveR(40.0*CLHEP::mm); // radius of bend curving away from beam axis
  G4Torus* bafTorus = new G4Torus("bafTorus", bafTorMinR, bafTorMaxR,
				  bafTorCurveR, 0.0, 90.0*CLHEP::degree);

  G4LogicalVolume* bafTorusLog = new G4LogicalVolume(bafTorus, titanium, "bafTorusLog");

  G4RotationMatrix* bafTorusRotn = new G4RotationMatrix();
  /* this was the original transformation with bafTorusRotn and bafTorusPos then passed to G4PVPlacement. for some reason this yields different result when combined into G4Transform3D which I need to apply misalignment on top
  // Torus bend is in x-y plane; 1st rotate 90 anticlockwise about z axis
  bafTorusRotn->rotateZ(-90.0*CLHEP::degree);
  // Torus local x (y) axis is now along +y (-x). Rotate 90 anticlockwise
  // around new y axis to get torus horizontal, curving from -z towards +x
  bafTorusRotn->rotateY(-90.0*CLHEP::degree);
  */
  
  bafTorusRotn->rotateX(-90.0*CLHEP::degree);
  bafTorusRotn->rotateY(90.0*CLHEP::degree);
  const G4ThreeVector bafTorusPos(bafTorCurveR, 0.0, bafMinZ0+MCZero);

  new G4PVPlacement(ApplyMisalignment(bafTorusRotn, bafTorusPos), bafTorusLog,
		    "BaffletTorus_P", motherLV, false, 1, true);

  // Helium gas inside the torus
  G4Torus* bafHeTorus = new G4Torus("bafHeTorus", 0.0, bafTorMinR,
				    bafTorCurveR, 0.0, 90.0*CLHEP::degree);

  G4LogicalVolume* bafHeTorusLog = new G4LogicalVolume(bafHeTorus, helium, "bafTorusHeLog");
    
  new G4PVPlacement(ApplyMisalignment(bafTorusRotn, bafTorusPos), bafHeTorusLog,
		    "BaffletHeliumTorus_P", motherLV, false, 1, true);
}
 
// Makes this builder selectable from a macro as /LBNF/geo/addComponent CantileverTarget Target TargetHall
REGISTER_GEOMETRY_COMPONENT(LBNFGeoCantileverTarget, "CantileverTarget")
