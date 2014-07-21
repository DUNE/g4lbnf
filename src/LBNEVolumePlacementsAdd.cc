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
#include "G4Polycone.hh"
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
#include "G4SubtractionSolid.hh"

#include "G4RunManager.hh"
#include "G4ExceptionSeverity.hh"

#include "G4VisExtent.hh"
#include "LBNEPlacementMessenger.hh"
#include "LBNESurveyor.hh"
#include "LBNERunManager.hh"

//---------------------------------------------------------------------------// 
// Additional code for placing the volume and supporting multiple options
// We start here with the 1.2 MW plan, as of February 2014. 
// Paul L. G. Lebrun
//---------------------------------------------------------------------------// 
void LBNEVolumePlacements::adaptTargetFor1p2MW() {
    fTargetHeContTubeInnerRadius = 35.2*mm/2.; // LBNE Docdb 8639-v1
    fTargetCTubeOuterRadius = 3.0*mm;
    fTargetCTubeInnerRadius = 5.2*mm/2.;
    fTargetFinHeight = 2.0*(13.3675 - 3.0 + 0.005)*mm; // This excludes the cooling tubes.
    fTargetFinWidth = 10*mm; // // ajustable via G4 UI data card. 
    fTargetFinWidth /= 2; // we divide by 2:We will place two of them, side by side, center offset of fTargetFinWidth/2. 
    fTargetFinWidthRequired =  fTargetFinWidth;
    fTargetFinContainerWidth = 2.0*fTargetCTubeOuterRadius + 0.010*mm;
    fTargetFinExtraWidth = -1.0*mm; // No additional piece on the side, by defaul 
    fBaffleInnerRadius = 17.0*mm/2.;
    // 
    // The longitudinal segmentation of the target will be unchanged. 
    // April 11 2014 : set the default the target length outside Horn1 to 450 mm.  
    // I put it to 500 mm originally because of the presumed need for more tolerance  
    // near the neck, but 450 mm. is good enough after revision of the Horn1 geometry.. 
    // 
//    fTargetLengthIntoHorn = fTargetSLengthGraphite - 500.*mm + 25.3; //  Integration drawing 8875.000-ME-363028
    fTargetLengthIntoHorn = fTargetSLengthGraphite - 450.*mm + 25.3; //  Integration drawing 8875.000-ME-363028
    fHorn1RadialSafetyMargin = 0.25*mm;
    fRotVertical.set(CLHEP::HepRotationX(-90.0*deg));
    fUseRoundedTargetFins = (fUse1p2MW) ? true : false; // If need be, we "back implement" for the 700 kW option. 
}

//
// Clone of v3r0p12 PlaceFinalUpstrTarget.
// Cloning is always a bad idea with respect to maintenance, but it is somewhat unlikely 
// that we will have to maintain the previous iteration. 
//
void LBNEVolumePlacements::PlaceFinalUpstrTarget1p2MW(G4PVPlacement *mother) {
			       
    // Define in LBNEDetectorConstruction..    
    //Start by defining the top level of the target container volume, which includes the canister (TargetUpstrM0) 
   // and the target section which is outside Horn1 (TargetUpstrM1)
   
   // 
   // We leave all the volume that are upstream of the first graphite target segment identical..
   // We have no mechanicl drawing for this part yet.
   // 
    Create("TargetUpstrMTop");
    G4PVPlacement *vMTop = PlaceFinal(std::string("TargetUpstrMTop"), mother);
//    std::cerr << " TargetUpstrMTop  created and placed ... " << std::endl;
    LBNEVolumePlacementData *plM0 = Create("TargetUpstrM0");
//    std::cerr << " TargetUpstrM0  created ... " << std::endl;
    LBNEVolumePlacementData *plM1 = Create("TargetUpstrM1");
//    std::cerr << " TargetUpstrM1  created ... " << std::endl;
    G4PVPlacement *vM0 = PlaceFinal(std::string("TargetUpstrM0"), vMTop);
//    std::cerr << " TargetUpstrM0  placed ... " << std::endl;
    G4PVPlacement *vM1 = PlaceFinal(std::string("TargetUpstrM1"), vMTop);
    std::string tUpUp("TargetUpstrUpstr");
    Create(tUpUp + std::string("Plate"));
    Create(tUpUp + std::string("Can"));
    Create(tUpUp + std::string("CanEndPlate"));
    Create(tUpUp + std::string("DwstrFlange"));
    Create(tUpUp + std::string("CoolingTube"));
    Create(tUpUp + std::string("CoolingTubeWater"));
    Create(tUpUp + std::string("SupportBlockTopLeft"));
    Create(tUpUp + std::string("SupportBlockBottomLeft"));
    Create(tUpUp + std::string("SupportBlockRight"));
    Create(tUpUp + std::string("SupportSleeve"));
    // None of these are surveyable, position is fixed. 
    PlaceFinal(tUpUp + std::string("Plate"), vM0);
    PlaceFinal(tUpUp + std::string("Can"), vM0);
    PlaceFinal(tUpUp + std::string("CanEndPlate"), vM0);
    PlaceFinal(tUpUp + std::string("DwstrFlange"), vM0);
    // Cooling tubes: two copies. This breaks the Placement data model. Never mind, assume here that misalignment 
    // of these cooling tube has negligible effect on the physics. 
    
    G4String nameTmp5(tUpUp + std::string("CoolingTube"));
    std::map<G4String, LBNEVolumePlacementData>::iterator itTmp = fSubVolumes.find(nameTmp5);
    LBNEVolumePlacementData &infoTmp = itTmp->second;
    G4ThreeVector posTmp;
    posTmp[0] = 0.;
    posTmp[1] = 0.5*fTargetFinHeight;
    posTmp[2] = -1.0*plM0->fParams[2]/2.0 + fTargetUpstrUpstrMargin +
	                         fTargetUpstrPlateThick + fTargetCanLength + 
				 fTargetDownstrCanFlangeThick + fTargetFlangeThick - infoTmp.fParams[2]/2 - 1.0*mm;
    G4String vpNameTmp5(nameTmp5);				 			 
//    std::cerr << " Position for " << vpNameTmp5+G4String("_PTop") << " X = " 
//                                  << posTmp[0] << " Y " << posTmp[1] << " Z " << posTmp[2] << std::endl;  
    G4PVPlacement *vCoolingTubeTop = new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, infoTmp.fCurrent, vpNameTmp5+G4String("_PTop"),
				     vM0->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC );
    posTmp[1] = -0.5*fTargetFinHeight;
    G4PVPlacement *vCoolingTubeBottom = new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, infoTmp.fCurrent, vpNameTmp5+std::string("_PBottom"),
				     vM0->GetLogicalVolume(), false, 1, fCheckVolumeOverLapWC);
    
    PlaceFinal(tUpUp + std::string("CoolingTubeWater"), vCoolingTubeTop);
    PlaceFinal(tUpUp + std::string("CoolingTubeWater"), vCoolingTubeBottom);
    PlaceFinal(tUpUp + std::string("SupportBlockTopLeft"), vM0);
    PlaceFinal(tUpUp + std::string("SupportBlockBottomLeft"), vM0);
    PlaceFinal(tUpUp + std::string("SupportBlockRight"), vM0);
    PlaceFinal(tUpUp + std::string("SupportSleeve"), vM0);
    // We need three support/alignment rods. Identical volume, but at different locations. 
    std::string nameTmp10(tUpUp + std::string("SupportRod"));
    Create(nameTmp10);
    itTmp = fSubVolumes.find(nameTmp10);
    infoTmp = itTmp->second;
    // Top Left alignment/support rod. 
    posTmp[0] = -20.5*mm; // Again, accurate to +- 1 mm or so. 
    posTmp[1] = 24.0*mm;
    posTmp[2] = -1.0*plM0->fParams[2]/2.0 + fTargetUpstrUpstrMargin +
	                         fTargetUpstrPlateThick + fTargetCanLength + 
				 fTargetDownstrCanFlangeThick - infoTmp.fParams[2]/2 - 1.0*mm;
    G4String vpNameTmp10(nameTmp10);				 			 
    new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, infoTmp.fCurrent, vpNameTmp10+std::string("_PTopLeft"), 
				            vM0->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
    posTmp[0] = -15.5*mm; // Again, accurate to +- 1 mm or so. 
    posTmp[1] = -36.0*mm;
    new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, infoTmp.fCurrent, vpNameTmp10+std::string("_PBottomLeft"),
				     vM0->GetLogicalVolume(), false, 1, fCheckVolumeOverLapWC);
    posTmp[0] = 33.0*mm; // Again, accurate to +- 1 mm or so. 
    posTmp[1] = 5.0*mm;
    new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, infoTmp.fCurrent, vpNameTmp10+std::string("_PRight"), 
				    vM0->GetLogicalVolume(), false, 2, fCheckVolumeOverLapWC);
    
//  Horizontal fin for beam alignment. Most important thing in the canister, in terms of material budget 

    std::string nameTmp11("TargetFinHorizontal");
    Create(nameTmp11);
    PlaceFinal(nameTmp11, vM0);
    
    // Done with the target canister..Now assemble the upstream part of the target it self. (Upstream of the horn1)  
    std::string tUpDown("TargetUpstrDownstr"); 
    Create(tUpDown + std::string("HeContainer")); 
    G4PVPlacement *vHeTube = PlaceFinal(tUpDown + std::string("HeContainer"), vM1); // Surveyable 
    LBNEVolumePlacementData *plHelium = Create(tUpDown + std::string("Helium")); 
    G4PVPlacement *vHelium = PlaceFinal(tUpDown + std::string("Helium"), vHeTube); // Fixed 
    if (fUseSimpleTargetCylinder) {
      PlaceFinalUpstrTargetSimpleCylinder(plHelium, vHelium);
      return;
    }
    // First alignment ring, locate flush with the end plate (within 1 mm ) , left and right 
    // As suggested during the Feb 20 th meeting, remove the alignment rings for now.. 
    //      
//    LBNEVolumePlacementData *infoTmpRLeft = Create(G4String("TargetAlignmentRingLeft"));
//    LBNEVolumePlacementData *infoTmpRRight = Create(G4String("TargetAlignmentRingRight"));
//
//    posTmp[0] = 0.; // The alignment rings are always centered.. 
//    posTmp[1] = 0.;
//    posTmp[2] = -1.0*plHelium->fParams[2]/2.0 + infoTmpRLeft->fParams[2]/2. + 1.0*mm; // 1 mm spacing Left and right have the same thickness. 
//    int copyNumber = 0;
//    while (true) {
//      std::ostringstream cNumStrStr; cNumStrStr << "_P" << copyNumber;
//      new G4PVPlacement((G4RotationMatrix *) 0, 
//				  posTmp, infoTmpRLeft->fCurrent, G4String("TargetAlignmentRingLeft")+cNumStrStr.str(), 
//					vHelium->GetLogicalVolume(), false, copyNumber, fCheckVolumeOverLapWC);
//      new G4PVPlacement((G4RotationMatrix *) 0, 
//				posTmp, infoTmpRRight->fCurrent, G4String("TargetAlignmentRingRight")+ cNumStrStr.str(), 
//				      vHelium->GetLogicalVolume(), false, copyNumber, fCheckVolumeOverLapWC);
//      posTmp[2] += fTargetAlignRingSpacing;      
//      copyNumber++;
//      if ( posTmp[2] > (plM1->fParams[2]/2.0 - 1.0*mm)) break;
//    }				  
    //
    LBNEVolumePlacementData *plTargetCoolingTube = Create(G4String("TargetUpstrDownstrCoolingTube"));    
    LBNEVolumePlacementData  *plTargetCoolingTubeWater = Create(G4String("TargetUpstrDownstrCoolingTubeWater"));
//    LBNEVolumePlacementData *plTargetFin = Create(G4String("TargetFinVert"));
    G4String nameTgtUpDownSegLeft("TargetUpstrDownstrSegmentLeft");    
    LBNEVolumePlacementData *plTargetUpstrDownstrSegmentLeft = Create(nameTgtUpDownSegLeft);
    G4String nameTgtUpDownSegRight("TargetUpstrDownstrSegmentRight");    
    std::vector< std::string > namesSegment(2,"");
    namesSegment[0] = nameTgtUpDownSegLeft;
    namesSegment[1] = nameTgtUpDownSegRight;
    LBNEVolumePlacementData *plTargetUpstrDownstrSegmentRight = Create(nameTgtUpDownSegRight);
    std::cerr << "LBNEVolumePlacements::PlaceFinalUpstrTarget1p2MW,  fTargetFinExtraWidth " 
              << fTargetFinExtraWidth << " central width " << fTargetFinWidth << std::endl;
    LBNEVolumePlacementData *plTargetFinExtra = (fTargetFinExtraWidth > 0.) ? 
                                                 Create(G4String("TargetFinVertExtra")) :  0;						 
    LBNEVolumePlacementData *plTargetFinHeSide = (fTargetFinExtraWidth < 0.) ? 
                                                 Create(G4String("TargetFinVertHeliumSide")) :  0;
    LBNEVolumePlacementData *plTargetRoundCornerUpstrLeft = (fUseRoundedTargetFins) ?
                                                           Create(G4String("TargetFinVertHeliumRoundedUpstrLeft")) :  0;	 					 
    LBNEVolumePlacementData *plTargetRoundCornerUpstrRight = (fUseRoundedTargetFins) ?
                                                           Create(G4String("TargetFinVertHeliumRoundedUpstrRight")) :  0;
    LBNEVolumePlacementData *plTargetRoundCornerDownstrLeft = (fUseRoundedTargetFins) ?
                                                           Create(G4String("TargetFinVertHeliumRoundedDownstrLeft")) :  0;	 					 
    LBNEVolumePlacementData *plTargetRoundCornerDownstrRight = (fUseRoundedTargetFins) ?
                                                           Create(G4String("TargetFinVertHeliumRoundedDownstrRight")) :  0;
    G4PVPlacement *vSeg[2];
    const double zCoordTmp = -1.0*plM1->fParams[2]/2.0 + fTargetZOffsetStart;
    int copyNumberT = 0;
    for (int iSeg=0; iSeg != fTargetNumFinsUpstr-1; iSeg++) { // Place with no misalignment,  The last segment is placed below  
      posTmp[0] = -0.5*fTargetFinContainerWidth - 0.023*mm; posTmp[1] = 0.;      
      posTmp[2] =  zCoordTmp
                  + plTargetUpstrDownstrSegmentLeft->fParams[2]/2. + iSeg*(fTargetFinLength + fTargetFinSpacingLength);
//      std::cerr << " Placing target segments...  At Z = " << posTmp[2] << std::endl;	  
      std::ostringstream cNumStrStrL; cNumStrStrL << "_PLeft" << iSeg;
      vSeg[0] = new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetUpstrDownstrSegmentLeft->fCurrent, 
				      nameTgtUpDownSegLeft+cNumStrStrL.str(), 
				          vHelium->GetLogicalVolume(), false, copyNumberT, fCheckVolumeOverLapWC);
      copyNumberT ++;
      posTmp[0] *= -1.0;
      std::ostringstream cNumStrStrR; cNumStrStrR << "_PRight" << iSeg;
      vSeg[1] = new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetUpstrDownstrSegmentRight->fCurrent, 
				      nameTgtUpDownSegRight+cNumStrStrR.str(), 
				          vHelium->GetLogicalVolume(), false, copyNumberT, fCheckVolumeOverLapWC);

       if (plTargetFinExtra != 0) {
         posTmp[0] = -1.0*fTargetFinContainerWidth  - 0.5*fTargetFinExtraWidth -0.040*mm;
	 new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetFinExtra->fCurrent, 
				      namesSegment[0] + std::string("Extra")+cNumStrStrL.str(), 
				          vHelium->GetLogicalVolume(), false, copyNumberT, fCheckVolumeOverLapWC); 
         posTmp[0] *= -1.0;
	 new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetFinExtra->fCurrent, 
				    namesSegment[1] + std::string("Extra")+cNumStrStrR.str(), 
				          vHelium->GetLogicalVolume(), false, copyNumberT, fCheckVolumeOverLapWC); 
       
       }      				  
//      std::cerr << " Placing target at Zs " << 	posTmp[2] << std::endl;			  
    }
    std::cerr << " Placing Cooling tube at height " << posTmp[1] << std::endl;
    	
    for (size_t kLeftRight=0; kLeftRight !=2; kLeftRight++) {
      posTmp[0] = 0.; posTmp[1] = fTargetFinHeight/2. + fTargetCTubeOuterRadius - 0.005*mm; posTmp[2] =	0.;
      std::cerr <<  " Height of the cooling tube Up... .. " << posTmp[1] <<std::endl;
      G4PVPlacement *vTubeUp =  new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetCoolingTube->fCurrent, 
				      namesSegment[kLeftRight]+G4String("CoolingTubeUp_PTop"), 
				          vSeg[kLeftRight]->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
					  
      posTmp[1] *= -1.0;			  
      std::cerr <<  " Height of the cooling tube Down... .. "<< posTmp[1] << std::endl;
      G4PVPlacement *vTubeDwn = new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetCoolingTube->fCurrent,
				     namesSegment[kLeftRight]+ G4String("CoolingTubeUp_PBottom"), 
				          vSeg[kLeftRight]->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
      posTmp[0] = 0.; posTmp[1] = 0.; posTmp[2] = 0.;			  
      new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetCoolingTubeWater->fCurrent,
				    namesSegment[kLeftRight]+ G4String("CoolingTubeWater_PUp"), 
				          vTubeUp->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);

      new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetCoolingTubeWater->fCurrent,
				    namesSegment[kLeftRight]+ G4String("CoolingTubeWater_PDwn"), 
				          vTubeDwn->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
      
//
// This is no longer really needed, as we the container is graphite.. but keep it, for 
// debugging the geometry.. 
//      posTmp[0] = (kLeftRight == 0) ?  -1.0*( fTargetFinContainerWidth - fTargetFinWidth)/2. -0.010:
//                                      ( fTargetFinContainerWidth - fTargetFinWidth)/2. + 0.010;
//      std::cerr << " TargetFin Horizontal shift " <<  posTmp[0] 
//                << " Container width " << fTargetFinContainerWidth << " TargetFin Width " << fTargetFinWidth << std::endl;
//      posTmp[1] = 0.;				      
//      new G4PVPlacement((G4RotationMatrix *) 0, 
//	                            posTmp, plTargetFin->fCurrent, 
//				          namesSegment[kLeftRight]+G4String("TargetFinVert_P"), 
//				          vSeg[kLeftRight]->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
//
//   Put back some helium into the container.. 
//
      if (plTargetFinHeSide != 0) {
        const double heThick = plTargetFinHeSide->fParams[0];
	const double heThickShift =  -0.5*fTargetFinContainerWidth + 0.5*heThick + 0.0175*mm;
	std::cerr << " Helium back fill.. width " << heThick 
	          << " Container width " << fTargetFinContainerWidth << " shift " << heThickShift << std::endl;
        posTmp[0] = (kLeftRight == 0) ? heThickShift : -1.0*heThickShift;
        posTmp[1] = 0.;				      
        new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetFinHeSide->fCurrent, 
				          namesSegment[kLeftRight]+G4String("TargetFinVertHeSide_P"), 
				          vSeg[kLeftRight]->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
      }
      if (fUseRoundedTargetFins) {
	 posTmp[0] = 0.;
	 posTmp[1] = 0.;
	 if (kLeftRight == 0) {
	   posTmp[2] = plTargetUpstrDownstrSegmentLeft->fParams[2]/2. - plTargetRoundCornerDownstrLeft->fParams[1]/2. - 0.001*mm;
	   std::cerr << " Z shift for round cornres .. DownstrLeft " << posTmp[2] << " half length Target " << 
	              plTargetUpstrDownstrSegmentLeft->fParams[2]/2. << " cuboid width " << 
		      plTargetRoundCornerDownstrLeft->fParams[0]/2. << std::endl;
           new G4PVPlacement(&fRotVertical, posTmp, 
	                       plTargetRoundCornerDownstrLeft->fCurrent, 
				          namesSegment[kLeftRight]+G4String("TargetFinVertRoundCornerDL_P"), 
				          vSeg[kLeftRight]->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
	   posTmp[2] *= -1.0;		       
           new G4PVPlacement(&fRotVertical, posTmp, 
	                       plTargetRoundCornerUpstrLeft->fCurrent, 
				          namesSegment[kLeftRight]+G4String("TargetFinVertRoundCornerUL_P"), 
				          vSeg[kLeftRight]->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
	  } else {
	   posTmp[2] = plTargetUpstrDownstrSegmentRight->fParams[2]/2. - plTargetRoundCornerDownstrRight->fParams[1]/2. - 0.001*mm;
           new G4PVPlacement(&fRotVertical, posTmp, 
	                       plTargetRoundCornerDownstrRight->fCurrent, 
				          namesSegment[kLeftRight]+G4String("TargetFinVertRoundCornerDR_P"), 
				          vSeg[kLeftRight]->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
	   posTmp[2] *= -1.0;		       
           new G4PVPlacement(&fRotVertical, posTmp, 
	                       plTargetRoundCornerUpstrRight->fCurrent, 
				          namesSegment[kLeftRight]+G4String("TargetFinVertRoundCornerUR_P"), 
				          vSeg[kLeftRight]->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
	 }
					  
      }					  
//      				  
    }					  
    // Repeat the last few mantra for the last segment ... But we skip the round corner.. 
    if ((!fUsePseudoNova) && (fTargetFinLengthSplitUpstr > 0.3*mm)) {
       std::cerr << " Installing the last target segment upstream of Horn1 .. " << std::endl; 
      LBNEVolumePlacementData *plTargetCoolingTubeLast = Create(G4String("TargetUpstrDownstrCoolingTubeLast"));    
      LBNEVolumePlacementData *plTargetCoolingTubeWaterLast = Create(G4String("TargetUpstrDownstrCoolingTubeLastWater"));
//      LBNEVolumePlacementData *plTargetFinLast = Create(G4String("TargetFinVertUpstrLast"));
      G4String nameTgtUpDownSegLastLeft("TargetUpstrDownstrSegmentLastLeft");
      LBNEVolumePlacementData *plTargetUpstrDownstrSegmentLastLeft = Create(nameTgtUpDownSegLastLeft);
      G4String nameTgtUpDownSegLastRight("TargetUpstrDownstrSegmentLastRight");
      LBNEVolumePlacementData *plTargetUpstrDownstrSegmentLastRight = Create(nameTgtUpDownSegLastRight);
      LBNEVolumePlacementData *plTargetFinExtra = (fTargetFinExtraWidth > 0.) ?
                                                 Create(G4String("TargetFinVertExtraLast")) :  0;
      namesSegment[0] = nameTgtUpDownSegLastLeft;
      namesSegment[1] = nameTgtUpDownSegLastRight;
      LBNEVolumePlacementData *plTargetFinHeSide = (fTargetCTubeOuterRadius > fTargetFinWidth) ? 
                                                 Create(G4String("TargetFinVertLastHeliumSide")) :  0;
      posTmp[0] = -0.5*fTargetFinContainerWidth - 0.023*mm; posTmp[1] = 0.;
      posTmp[2] = zCoordTmp + plTargetUpstrDownstrSegmentLastLeft->fParams[2]/2. + 
		  (fTargetNumFinsUpstr-1)*(fTargetFinLength + fTargetFinSpacingLength);
      vSeg[0] = new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetUpstrDownstrSegmentLastLeft->fCurrent, 
				      G4String("TargetUpstrDowstrSegmentLastLeft"),
				          vHelium->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
      posTmp[0] *= -1.0;				  
      vSeg[1] = new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetUpstrDownstrSegmentLastRight->fCurrent, 
				      G4String("TargetUpstrDowstrSegmentLastRight"),
				          vHelium->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
       if (plTargetFinExtra != 0) {
         posTmp[0] = -1.0*fTargetFinContainerWidth  - 0.5*fTargetFinExtraWidth - 0.040*mm;
	 new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetFinExtra->fCurrent, 
				      std::string("TargetUpstrDowstrSegmentLastExtraFinLeft"), 
				          vHelium->GetLogicalVolume(), false, copyNumberT, fCheckVolumeOverLapWC); 
         posTmp[0] *= -1.0;
	 new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetFinExtra->fCurrent, 
				      std::string("TargetUpstrDowstrSegmentLastExtraFinRight"), 
				          vHelium->GetLogicalVolume(), false, copyNumberT, fCheckVolumeOverLapWC); 
       
       }      				  
      for (size_t kLeftRight=0; kLeftRight !=2; kLeftRight++) { 				  
        posTmp[0] = 0.; posTmp[1] = fTargetFinHeight/2. + fTargetCTubeOuterRadius - 0.005*mm; posTmp[2] = 0.;			  
        G4PVPlacement *vTubeUp =  new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetCoolingTubeLast->fCurrent, 
				    G4String("TargetUpstrDownstrCoolingTubeUpLast_PTop"), 
				          vSeg[kLeftRight]->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
					  
        posTmp[1] *= -1.0;			  
         G4PVPlacement *vTubeDwn =  new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetCoolingTubeLast->fCurrent, 
				    G4String("TargetUpstrDownstrCoolingTubeUpLast_PBottom"), 
				          vSeg[kLeftRight]->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
        posTmp[0] = 0.; posTmp[1] = 0.; posTmp[2] = 0.;			  
        new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetCoolingTubeWaterLast->fCurrent, 
				    namesSegment[kLeftRight]+G4String("CoolingTubeWater_P"), 
				          vTubeUp->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
        new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetCoolingTubeWaterLast->fCurrent, 
				    namesSegment[kLeftRight]+G4String("CoolingTubeWater_P"), 
				          vTubeDwn->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
					  
//         posTmp[0] = (kLeftRight == 0) ?  -1.0*( fTargetFinContainerWidth - fTargetFinWidth)/2. -0.010:
//                                      ( fTargetFinContainerWidth - fTargetFinWidth)/2. + 0.010;
//         posTmp[1] = 0.;				      
//         new G4PVPlacement((G4RotationMatrix *) 0, 
//	                            posTmp, plTargetFinLast->fCurrent, G4String("TargetFinVertLast_P"), 
//				          vSeg[kLeftRight]->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
//
//   Put back some helium into the container.. 
//
        if (plTargetFinHeSide != 0) {
           const double heThick = plTargetFinHeSide->fParams[0];
	   const double heThickShift =  -0.5*fTargetFinContainerWidth + 0.5*heThick + 0.0175*mm;
           posTmp[0] = (kLeftRight == 0) ? heThickShift : -1.0*heThickShift;
           posTmp[1] = 0.;				      
           new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetFinHeSide->fCurrent, 
				          namesSegment[kLeftRight]+G4String("TargetFinVertHeSide_P"), 
				          vSeg[kLeftRight]->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
        }					  
     } // Left right/segment of the dual fins (physically one one volume, split for reason of programming convenience. )
   }
   
   if (fUsePseudoNova) { // Include now the target downstream parts that used to be inside 
     
      // Now the end 
      LBNEVolumePlacementData *plCoolingTubeReturn = Create("Horn1TargetCoolingTubeDwnRetTit");
      posTmp[0] = 0.; posTmp[1] = 0.; 
      posTmp[2] = plHelium->fParams[2]/2 - 
	       fTargetCTubeReturnDownstrThickWater - 1.5*fTargetCTubeReturnDownstrThickTitanium/2. - 2.0*mm;
	       //  Hopefully some roo to spare.. 			  
      new G4PVPlacement(&plCoolingTubeReturn->fRotation, 
	                            posTmp, plCoolingTubeReturn->fCurrent, 
				    G4String("Horn1TargetCoolingTubeDwnRetTit_PFront"), 
				          vHelium->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
      posTmp[2] = plHelium->fParams[2]/2 -  0.5*fTargetCTubeReturnDownstrThickTitanium/2. - 1.3*mm;			  
      new G4PVPlacement(&plCoolingTubeReturn->fRotation, 
				  posTmp, plCoolingTubeReturn->fCurrent, 
				  G4String("Horn1TargetCoolingTubeDwnRetTit_PBack"), 
					vHelium->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
    
      LBNEVolumePlacementData *plWater = Create("Horn1TargetCoolingTubeDwnRetWater");
      PlaceFinal("Horn1TargetCoolingTubeDwnRetWater", vHelium); 
//      posTmp[2] = plWater->fPosition[2];
//      new G4PVPlacement((G4RotationMatrix *) 0, 
//				  posTmp, plWater->fCurrent, 
//				  G4String("Horn1TargetCoolingTubeDwnRetWaterEnd"), 
//					vHelium->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
       LBNEVolumePlacementData *plCap = Create("Horn1TargetDownstrHeContainerCap");
       PlaceFinal("Horn1TargetDownstrHeContainerCap", vHelium);					  				  
//       posTmp[2] = plCap->fPosition[2];
//       new G4PVPlacement((G4RotationMatrix *) 0, 
//				  posTmp, plCap->fCurrent, 
//				  G4String("Horn1TargetCoolingTubeDwnCap"), 
//					vHelium->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
   }					  				  
    // End for the segment of the target which is outside Horn1
    
    // We now have to include at the end of VM1 the parts of the transition Inner to Outer from Horn1. 
    // No misalignment implemented, dimensions are too crude to start with, material too far from the 
    // beam line anyway. 
    G4String nameHorn1IO("TargetHorn1TransInnerOuter");
    G4String nameHorn1IOCont(nameHorn1IO + G4String("Cont"));
    Create(nameHorn1IOCont);
    G4PVPlacement *vHorn1IOCont = PlaceFinal(nameHorn1IOCont, vM1);
    for (size_t iPartIO = 0; iPartIO != fTargetHorn1InnerRadsUpstr.size(); iPartIO++) {
      std::ostringstream nameStrStr; nameStrStr << nameHorn1IO << "Part" << iPartIO;
      G4String nameStr(nameStrStr.str());
      Create(nameStr);
      PlaceFinal(nameStr, vHorn1IOCont);
    }
}

// We need eight little corner volumes (2 x 4, asymmetric volume subtraction. )
// No, we don't !! The container volume are now made of graphite, so we have a bit of extra material 
// on top of the cooling tube.  

void LBNEVolumePlacements::declareTargetFinVertCorners(LBNEVolumePlacementData &info) {
  // In this method we need to define of the 8 little corner piece of graphite 
  // on top/bottom of the graphite fin, left and right of the cooling tube. 
  // Since the fin is split into two logical part, this is twice as many as in the 700 kW version.. 
  //
  // Too complicated, and running out of time.. 
  // Note the in the new version, the segment is made of graphite, si these little corner are included. 
  //


}

void LBNEVolumePlacements::PlaceFinalDownstrTarget1p2MW(G4PVPlacement *mother) {
  
    Create("Horn1TargetDownstrHeContainer");
    G4PVPlacement *vMTop = PlaceFinal(std::string("Horn1TargetDownstrHeContainer"), mother);
    LBNEVolumePlacementData *plDowstrHe = Create("Horn1TargetDownstrHelium");
     G4PVPlacement *vMHe = PlaceFinal(std::string("Horn1TargetDownstrHelium"), vMTop);
    // Skip the alignment ring for now.. 
    // Deal with alignment ring located in the dowstream part of the target. We assume here that 
    // they have been already defined while dealing with the Upstream target portion 
    // First alignment ring, locate flush with the end plate (within 1 mm ) , left and right      
//    std::map<G4String, LBNEVolumePlacementData>::iterator itTmpRLeft = fSubVolumes.find(G4String("TargetAlignmentRingLeft"));
//    LBNEVolumePlacementData &infoTmpRLeft = itTmpRLeft->second;
//    std::map<G4String, LBNEVolumePlacementData>::iterator itTmpRRight = fSubVolumes.find(G4String("TargetAlignmentRingRight"));
//    LBNEVolumePlacementData &infoTmpRRight = itTmpRRight->second;
    std::map<G4String, LBNEVolumePlacementData>::iterator itMother = fSubVolumes.find(G4String("Horn1TargetDownstrHelium"));
    LBNEVolumePlacementData *plMother = &itMother ->second;
    if (fUseSimpleTargetCylinder) { 
        PlaceFinalDownstrTargetSimpleCylinder(plMother, vMHe);
	return;
    }
    LBNEVolumePlacementData *plTargetFinExtra = 0;
    if (fTargetFinExtraWidth > 0.) {
        std::map<G4String, LBNEVolumePlacementData>::iterator itM5 = fSubVolumes.find(G4String("TargetFinVertExtra"));
	plTargetFinExtra = &itM5->second;
    }
                             
    G4ThreeVector posTmp(3, 0.);
//    posTmp[0] = 0.; // The alignment rings are always centered.. 
//    posTmp[1] = 0.; // We start upstream to keep the separation among rings. 
//    posTmp[2] = -1.0*plM1->fParams[2]/2.0 + infoTmpRLeft.fParams[2]/2. + 1.0*mm; // 1 mm spacing Left and right have the same thickness. 
//    while (true) {
//      if (!transitionDone) {
//         posTmp[2] += fTargetAlignRingSpacing;      
//         copyNumber++;
//	 if (posTmp[2] > plM1->fParams[2]/2.0) {
//	   transitionDone = true;
//	   const double offset = posTmp[2] - plM1->fParams[2]/2.0;
//	   posTmp[2] =  -1.0*plMother->fParams[2]/2.0 + infoTmpRLeft.fParams[2]/2. + offset ;
//	 }
//      } else {
//        std::ostringstream cNumStrStr; cNumStrStr << "_P" << copyNumber;
// 	if (copyNumber == (fMaxNumAlignRings -1)) {
//	 // retract the last one a bit by 5 mm to place the return cooling pipe. 
//	 posTmp[2] -= 10.0*mm;
//	}				  
//        new G4PVPlacement((G4RotationMatrix *) 0, 
//	                            posTmp, infoTmpRLeft.fCurrent, G4String("TargetAlignmentRingLeft")+cNumStrStr.str(), 
//				          vMHe->GetLogicalVolume(), false, copyNumberHere, fCheckVolumeOverLapWC);
//        new G4PVPlacement((G4RotationMatrix *) 0, 
//	                            posTmp, infoTmpRRight.fCurrent, G4String("TargetAlignmentRingRight")+ cNumStrStr.str(), 
//				          vMHe->GetLogicalVolume(), false, copyNumberHere, fCheckVolumeOverLapWC);
//        posTmp[2] += fTargetAlignRingSpacing;      
//        copyNumber++; copyNumberHere++; 
//        if ( copyNumber == fMaxNumAlignRings) break;
//      }
//    }
    // Deal with the first, split, target segment.  
    LBNEVolumePlacementData *infoTargSegFirstLeft = 0;
//    LBNEVolumePlacementData *infoTargSegFirstRight = 0;
    G4String nameTgtUpDownSegFirst("Horn1TargetDownstrSegmentFirst");
    if (fTargetFinLengthSplitDwnstr > 0.3*mm) { 
      LBNEVolumePlacementData *plTargetFinExtra = (fTargetFinExtraWidth > 0.) ?
                                                 Create(G4String("Horn1TargetFinVertExtraFirst")) :  0;
      infoTargSegFirstLeft = Create("Horn1TargetSegmentFirstLeft"); 
      LBNEVolumePlacementData *infoTargSegFirstRight = Create("Horn1TargetSegmentFirstRight"); 
      G4PVPlacement *vTargSegFirst[2];
      posTmp[0] = -0.5*fTargetFinContainerWidth - 0.023*mm;  posTmp[1] = 0.;
    
      posTmp[2] = infoTargSegFirstLeft->fPosition[2];
      vTargSegFirst[0] = new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, infoTargSegFirstLeft->fCurrent, 
				      G4String("TargetUpstrDowstrSegmentFirstLeft"),
				          vMHe->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
      posTmp[0] *= -1.0;				  
      vTargSegFirst[1] = new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, infoTargSegFirstRight->fCurrent, 
				      G4String("TargetUpstrDowstrSegmentFirstRight"),
				          vMHe->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
       if (plTargetFinExtra != 0) {
         posTmp[0] = -1.0*fTargetFinContainerWidth  - 0.5*fTargetFinExtraWidth - 0.040*mm;
	 posTmp[1] = 0.; posTmp[2] = infoTargSegFirstLeft->fPosition[2]; 
	 new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetFinExtra->fCurrent, 
				      nameTgtUpDownSegFirst + std::string("ExtraLeft"), 
				          vMHe->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC); 
         posTmp[0] *= -1.0;
	 new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetFinExtra->fCurrent, 
				      nameTgtUpDownSegFirst + std::string("ExtraRight"), 
				          vMHe->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC); 
       }      				  

//       LBNEVolumePlacementData *infoFinVert  = Create("Horn1TargetFinVertFirst");
       LBNEVolumePlacementData *plCoolingTubeFirst = Create("Horn1TargetCoolingTubeFirst");
       LBNEVolumePlacementData *plCoolingTubeWaterFirst = Create("Horn1TargetCoolingTubeFirstWater");
       LBNEVolumePlacementData *plTargetFinHeSide = (2.0*fTargetCTubeOuterRadius > fTargetFinWidth) ? 
                                                 Create(G4String("Horn1TargetFinVertFirstHeliumSide")) :  0;
       for (size_t kLeftRight=0; kLeftRight !=2; kLeftRight++) { 				  
     
          posTmp[0] = 0.; posTmp[1] = fTargetFinHeight/2. + fTargetCTubeOuterRadius - 0.005*mm; posTmp[2] = 0.;			  
          G4PVPlacement *vTubeUp = new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plCoolingTubeFirst->fCurrent, 
				    G4String("Horn1TargetSegmentCoolingTubeFirst_PTop"), 
				          vTargSegFirst[kLeftRight]->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
          posTmp[1] *= -1.0;			  
          G4PVPlacement *vTubeDown =  new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plCoolingTubeFirst->fCurrent, 
				    G4String("Horn1TargetSegmentCoolingTubeFirst_PBottom"), 
				          vTargSegFirst[kLeftRight]->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
          posTmp[0] = 0.; posTmp[1] = 0.; posTmp[2] = 0.;			  
          new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plCoolingTubeWaterFirst->fCurrent, 
				    nameTgtUpDownSegFirst+G4String("CoolingTubeWater_PTop"), 
				          vTubeUp->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
          new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plCoolingTubeWaterFirst->fCurrent, 
				    nameTgtUpDownSegFirst+G4String("CoolingTubeWater_PBottom"), 
				          vTubeDown->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
      
//          posTmp[0] = (kLeftRight == 0) ? ( fTargetFinContainerWidth - fTargetFinWidth) :
//                                      -1.0*( fTargetFinContainerWidth - fTargetFinWidth);
//          posTmp[1]=0.; posTmp[2]=0.;
//          new G4PVPlacement((G4RotationMatrix *) 0, 
//	                            posTmp, infoFinVert->fCurrent, 
//				    G4String("Horn1TargetFinVertFirst_PLeft"), 
//				          vTargSegFirst[kLeftRight]->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
//      					  
//
//   Put back some helium into the target segment, if target is thinner that the cooling tube diameter. 
//
        if (plTargetFinHeSide != 0) {
           const double heThick = plTargetFinHeSide->fParams[0];
	   const double heThickShift =  -0.5*fTargetFinContainerWidth + 0.5*heThick + 0.0175*mm;
           posTmp[0] = (kLeftRight == 0) ? heThickShift : -1.0*heThickShift;
           posTmp[1] = 0.;
//	   std::cerr << " Positioning helium side at X " << heThickShift << " width " << heThick << std::endl;				      
           new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetFinHeSide->fCurrent, 
				           nameTgtUpDownSegFirst+G4String("TargetFinVertHeSide_P"), 
				          vTargSegFirst[kLeftRight]->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
        }					  
       } // left/right part of the target. 
     }
     
    // Now place the previously defined standard target segment. Note: they already contain their cooling and 
    // real target. 
//    LBNEVolumePlacementData  *plHorn1TargetSegment = Create("Horn1TargetSegment");
    std::map<G4String, LBNEVolumePlacementData>::iterator itTargSegLeft = 
              fSubVolumes.find(G4String("TargetUpstrDownstrSegmentLeft"));
    std::map<G4String, LBNEVolumePlacementData>::iterator itTargSegRight = 
              fSubVolumes.find(G4String("TargetUpstrDownstrSegmentRight"));
    LBNEVolumePlacementData  *plTargetUpstrDownstrSegmentLeft= &itTargSegLeft->second;    
    LBNEVolumePlacementData  *plTargetUpstrDownstrSegmentRight= &itTargSegRight->second;    
    
    double zCoordTmp = (infoTargSegFirstLeft == 0) ? 
                       (-1.0*plDowstrHe->fParams[2]/2. + plTargetUpstrDownstrSegmentLeft->fParams[2]/2. + 0.005*mm) :
                        ( infoTargSegFirstLeft->fPosition[2] + infoTargSegFirstLeft->fParams[2]/2. + 
                       plTargetUpstrDownstrSegmentLeft->fParams[2]/2. + 0.002*mm);	       
    int copyNumberT = 100;
//    G4PVPlacement *vSeg[2];
    std::string nameTgtUpDownSegLeft("Horn1TargetDownstrSegLeft");
    std::string nameTgtUpDownSegRight("Horn1TargetDownstrSegRight");
    if (fTargetFinExtraWidth > 0.) { 
      std::map<G4String, LBNEVolumePlacementData>::iterator itExtraThin = 
              fSubVolumes.find(G4String("TargetFinVertExtra"));
      plTargetFinExtra = &itExtraThin->second;
    }
    for (int iSeg=0; iSeg != fTargetNumFinsInHorn; iSeg++) { // Place with no misalignment
      posTmp[0] = -0.5*fTargetFinContainerWidth - 0.023*mm;    
      posTmp[1] = 0.;
      posTmp[2] =  zCoordTmp;
      std::ostringstream cNumStrStr; cNumStrStr << "_PDwnstr" << iSeg;
      new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetUpstrDownstrSegmentLeft->fCurrent, 
				      nameTgtUpDownSegLeft+cNumStrStr.str(), 
				          vMHe->GetLogicalVolume(), false, copyNumberT, fCheckVolumeOverLapWC);
      copyNumberT ++;
      posTmp[0] *= -1.0;
      new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetUpstrDownstrSegmentRight->fCurrent, 
				      nameTgtUpDownSegRight+cNumStrStr.str(), 
				          vMHe->GetLogicalVolume(), false, copyNumberT, fCheckVolumeOverLapWC);

       if (plTargetFinExtra != 0) {
         posTmp[0] = -1.0*fTargetFinContainerWidth  - 0.5*fTargetFinExtraWidth - 0.040*mm; 
	 // to avoid false overlap errors. 
	 new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetFinExtra->fCurrent, 
				      nameTgtUpDownSegLeft + std::string("Extra")+cNumStrStr.str(), 
				          vMHe->GetLogicalVolume(), false, copyNumberT, fCheckVolumeOverLapWC); 
         posTmp[0] *= -1.0;
	 new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, plTargetFinExtra->fCurrent, 
				      nameTgtUpDownSegRight + std::string("Extra")+cNumStrStr.str(), 
				          vMHe->GetLogicalVolume(), false, copyNumberT, fCheckVolumeOverLapWC); 
       
       }      				  
      zCoordTmp += (fTargetFinLength + fTargetFinSpacingLength);
    }
    
    // Now the end 
    LBNEVolumePlacementData *plCoolingTubeReturn = Create("Horn1TargetCoolingTubeDwnRetTit");
    posTmp[0] = 0.; posTmp[1] = 0.; 
    posTmp[2] = plDowstrHe->fParams[2]/2 - 
	       fTargetCTubeReturnDownstrThickWater - 1.5*fTargetCTubeReturnDownstrThickTitanium/2. - 2.0*mm;
	       //  Hopefully some roo to spare.. 			  
    new G4PVPlacement(&plCoolingTubeReturn->fRotation, 
	                            posTmp, plCoolingTubeReturn->fCurrent, 
				    G4String("Horn1TargetCoolingTubeDwnRetTit_PFront"), 
				          vMHe->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
    posTmp[2] = plDowstrHe->fParams[2]/2 -  0.5*fTargetCTubeReturnDownstrThickTitanium/2. - 1.3*mm;			  
    new G4PVPlacement(&plCoolingTubeReturn->fRotation, 
				  posTmp, plCoolingTubeReturn->fCurrent, 
				  G4String("Horn1TargetCoolingTubeDwnRetTit_PBack"), 
					vMHe->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
    
    Create("Horn1TargetCoolingTubeDwnRetWater");
    PlaceFinal("Horn1TargetCoolingTubeDwnRetWater", vMHe);

    Create("Horn1TargetDownstrHeContainerCap");
    PlaceFinal("Horn1TargetDownstrHeContainerCap", vMHe);					  				  
}
void LBNEVolumePlacements::PlaceFinalUpstrTargetSimpleCylinder(LBNEVolumePlacementData *plHelium, G4PVPlacement *mother) {
//     std::cerr << " Entering LBNEVolumePlacements::PlaceFinalUpstrTargetSimpleCylinder ...radius  " 
//               << fSimpleTargetRadius <<  std::endl;
     // 
     // Straight G4 coding.  No alignment needed. Simple is Simple 
     //
     std::vector<double> fParams(3,0.);
     fParams[1] = fSimpleTargetRadius ; 
     fParams[2] = plHelium->fParams[2];
     std::string volumeName("TargetUsptreamSimpleCylinder");
     G4Tubs* aTube = new G4Tubs(volumeName, fParams[0], fParams[1], fParams[2]/2., 0., 360.*deg);
     G4LogicalVolume* fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial("Target"), volumeName); 
     G4ThreeVector posTmp; posTmp[1] = 0.;  posTmp[1] = 0.;  posTmp[2] = 0.; 
     new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, fCurrent, 
				    G4String("TargetUsptreamSimpleCylinder_P"), 
				   mother->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);
}

void LBNEVolumePlacements::PlaceFinalDownstrTargetSimpleCylinder(LBNEVolumePlacementData *plHelium, G4PVPlacement *mother) {

//     std::cerr << " Entering LBNEVolumePlacements::PlaceFinalDownstrTargetSimpleCylinder ... " << std::endl;
     std::vector<double> fParams(3,0.);
     fParams[1] = fSimpleTargetRadius ; 
     fParams[2] = std::min(plHelium->fParams[2] - 0.025*mm, fTargetLengthIntoHorn);     
     std::string volumeName("Horn1TargetSimpleCylinder");
     G4Tubs* aTube = new G4Tubs(volumeName, fParams[0], fParams[1], fParams[2]/2., 0., 360.*deg);
     G4LogicalVolume* fCurrent = new G4LogicalVolume(aTube, G4Material::GetMaterial("Target"), volumeName); 
     G4ThreeVector posTmp; posTmp[1] = 0.;  posTmp[1] = 0.;
     posTmp[2] = 0.5*( -1.0*plHelium->fParams[2] + fParams[2]) + 0.005*mm;
//     std::cerr << " Placing the volume .. Z lengths, He  " << plHelium->fParams[2] << " graphite " << fParams[2] << std::endl;
     new G4PVPlacement((G4RotationMatrix *) 0, 
	                            posTmp, fCurrent, 
				    G4String("Horn1TargetSimpleCylinder_P"), 
				   mother->GetLogicalVolume(), false, 0, fCheckVolumeOverLapWC);

} 
