#ifndef LBNEPLACEMENTMESSENGER_H
#define LBNEPLACEMENTMESSENGER_H 1

#include <vector>

//#include "G4VUserVolumePlacement.hh"
#include "globals.hh"
#include "G4ThreeVector.hh"
#include "G4RotationMatrix.hh"
#include "G4UImessenger.hh"
#include "G4UIdirectory.hh"
#include "G4UIcmdWithADoubleAndUnit.hh"
#include "G4UIcmdWithADouble.hh"
#include "G4UIcmdWithABool.hh"
#include "G4UIcmdWithADoubleAndUnit.hh"
#include "G4PVPlacement.hh"
#include "G4UIcmdWith3VectorAndUnit.hh"
//
// Geant User Interface utility for handling the nominal paramtof the geometry. 
//
class LBNEPlacementMessenger: public G4UImessenger {

public:
  static LBNEPlacementMessenger* Instance();
  ~LBNEPlacementMessenger();
  void SetNewValue(G4UIcommand* command, G4String cmd); // Will set data in the singleton LBNEVolumePlacements
     
private:
   LBNEPlacementMessenger();
  static LBNEPlacementMessenger* fInstance;
    
//  G4UIdirectory*                fLBNEDir;
//  G4UIdirectory*                fdetDir;

  G4UIcmdWithADoubleAndUnit* fWaterLayerThickInHorn;
  G4UIcmdWithADoubleAndUnit* fHorn1Length;
  G4UIcmdWithADoubleAndUnit* fBaffleLength;
  G4UIcmdWithADoubleAndUnit* fBaffleInnerRadius;
  G4UIcmdWithADoubleAndUnit* fBaffleZPosition;
  G4UIcmdWithADoubleAndUnit* fPlugLength;
  G4UIcmdWithADoubleAndUnit* fPlugInnerRadius;
  G4UIcmdWithADoubleAndUnit* fPlugOuterRadius;
  G4UIcmdWithADoubleAndUnit* fPlugZPosition;
  G4UIcmdWithABool* fConstructPlug;
  G4UIcmdWithABool* fConstructPlugInHorn1;
//
  G4UIcmdWithADoubleAndUnit* fTargetSLengthGraphite; 
  G4UIcmdWithADoubleAndUnit* fTargetFinWidth; 
  G4UIcmdWithADoubleAndUnit* fTargetLengthIntoHorn;
  G4UIcmdWithADoubleAndUnit* fTargetLengthOutsideHorn;
  G4UIcmdWithADoubleAndUnit* fTargetBerylCapThickness;
  G4UIcmdWithAString* fTargetMaterial;
  G4UIcmdWithAString* fPlugMaterial;
  G4UIcmdWithADoubleAndUnit* fTargetDensity;
  // Oct-Nov 2016
  G4UIcmdWithAnInteger* fTargetNumFinsWithWings; 
//
// December 2013: Simple target. 
//
  G4UIcmdWithABool* fUseSimpleTargetBox;
  G4UIcmdWithABool* fUseSimpleTargetCylinder;
  // The length will be set by the cmd fTargetSLengthGraphite
  G4UIcmdWithADoubleAndUnit* fSimpleTargetRadius; // not used if box. 
  G4UIcmdWithADoubleAndUnit* fSimpleTargetHeight; // not used if cylinder 
  G4UIcmdWithADoubleAndUnit* fSimpleTargetWidth; // not used if cylinder 
  G4UIcmdWithADoubleAndUnit* fSimpleTargetLength; // used if either cylinder or box
  
//August 2014, Quynh added
  G4UIcmdWithABool* fUseMultiSphereTarget; 
  G4UIcmdWithADoubleAndUnit* fMultiSphereTargetRadius;

  
  G4UIcmdWithADouble* fHorn1RadialRescale;   
  G4UIcmdWithADouble* fHorn1LongRescale; 
  G4UIcmdWithAString* fHorn1InnerCondMat;
  G4UIcmdWithAString* fHorn1AllCondMat;
  G4UIcmdWithAString* fHornsInnerCondMat;
  G4UIcmdWithAString* fHornsAllCondMat;
  G4UIcmdWithADoubleAndUnit* fHorn1RadialSafetyMargin;
  G4UIcmdWithABool* fHorn1RadiusBigEnough;

  // Adjust upstream Horn1 endcap tangent radius and cylinder z0 offset position
  G4UIcmdWithADoubleAndUnit* fHorn1StartRVertIOC;
  G4UIcmdWithADoubleAndUnit* fHorn1ICdz;
  G4UIcmdWithABool* fHorn1UseUpCone;

//  
  G4UIcmdWithADouble* fHorn2RadialRescale; 
// December 16 2014:  The mapping will now be Rnew = rOld* fHorn2RadialRescale + fHorn2RadialRescaleCst  
  G4UIcmdWithADoubleAndUnit* fHorn2RadialRescaleCst;
  G4UIcmdWithADouble* fHorn2LongRescale; 
  G4UIcmdWithADoubleAndUnit* fHorn2LongPosition; // from the origin MCZero to the middle of Horn 2 
  G4UIcmdWithAString* fHorn2InnerCondMat;
  G4UIcmdWithAString* fHorn2AllCondMat;
  G4UIcmdWithAString* fHorn3InnerCondMat;
  G4UIcmdWithAString* fHorn3AllCondMat;
//
  G4UIcmdWithADoubleAndUnit* fDecayPipeLength;
  G4UIcmdWithADoubleAndUnit* fDecayPipeRadius;
  G4UIcmdWithADoubleAndUnit* fDecayPipeLongPosition; // From the target 
  G4UIcmdWithADoubleAndUnit* fDecayPipeUpstreamWindowThickness;
  G4UIcmdWithAString* fDecayPipeGas; // Air or Helium supported 
  G4UIcmdWithABool* fApplyDecayPipeMagneticField;	// Added by Sudeshna Ganguly 07/2021
  G4UIcmdWithADouble* fDecayPipeMagneticFieldScale;	// Added by Sudeshna Ganguly 07/2021
  
  // Add in out-of-round commands to make decay pipe elipticial. 20210108 -Pierce Weatherly
  G4UIcmdWithABool* fUseEllipticalDecayPipe;  // Check for seeing if user wishes to make decay pipe cross-section Elliptical, notation:  1 = x^2/a^2 + y^2/b^2
  G4UIcmdWithADoubleAndUnit* fDecayPipeEllipticalDeviationXA; // The deviation from the set radius in the X-axis (horrizontal) direction: fDecayPipeEllipseXA = fDecayPipeRadius + fDecayPipeEllipticalDeviationXA
  G4UIcmdWithADoubleAndUnit* fDecayPipeEllipticalDeviationYB; // The deviation from the set radius in the Y-axis (horrizontal) direction: fDecayPipeEllipseYB = fDecayPipeRadius + fDecayPipeEllipticalDeviationYB
  G4UIcmdWithADoubleAndUnit* fDecayPipeEllipseXA; // The deviation from the set radius in the X-axis (horrizontal) direction: fDecayPipeEllipseXA = fDecayPipeRadius + fDecayPipeEllipticalDeviationXA
  G4UIcmdWithADoubleAndUnit* fDecayPipeEllipseYB; // The deviation from the set radius in the Y-axis (horrizontal) direction: fDecayPipeEllipseYB = fDecayPipeRadius + fDecayPipeEllipticalDeviationYB
  // Add in option to segment the decay pipe to offset pieces of the pipe (the steel tube parts) individually. The concrete outer pipe will retain the same external geometry.
  // Use to make a 'bowed' pipe. Use G4UnionSolid command   https://www.ge.infn.it/geant4/training/ptb_2009/geometry_lp.pdf
  G4UIcmdWithABool* fUseSegmentedDecayPipe;
  G4UIcmdWithAnInteger* fNumberSegmentedDecayPipe; // Store number of pipe segments = 3 (how many are there actually)?
  //G4double fSegmentedDecayPipeLengths; // Length of each segment of the segmented pipe: fSegmentedDecayPipeLengths = fDecayPipeLength/fNumberSegmentedDecayPipe;
  G4UIcmdWithADoubleAndUnit* fDecayPipeSegment1_CentPosZ; // offset in z-direction for decay pipe segement 1 (Upstream piece) based on DecayPipeHall location and fDecayPipeLength/fNumberSegmentedDecayPipe.
  G4UIcmdWithADoubleAndUnit* fDecayPipeSegment2_CentPosZ; // offset in z-direction for decay pipe segement 2 (Center piece) based on DecayPipeHall location and fDecayPipeLength/fNumberSegmentedDecayPipe.
  G4UIcmdWithADoubleAndUnit* fDecayPipeSegment3_CentPosZ; // offset in z-direction for decay pipe segement 3 (Downstream piece) based on DecayPipeHall location and fDecayPipeLength/fNumberSegmentedDecayPipe.
  //    G4UIcmdWithABool* fUseDifferentRadiiForSegmentedDecayPipe; // If someone wants to get crazy for some reason, they can add in different radii/Elliptical
  G4UIcmdWithABool* fOffsetSegmentedDecayPipes;
  G4UIcmdWithADoubleAndUnit* fDecayPipeSegment1_XOffset; // offset in x-direction for decay pipe segement 1 (Upstream piece).  Maybe someone can turn this into a vector or such later
  G4UIcmdWithADoubleAndUnit* fDecayPipeSegment1_YOffset; // offset in y-direction for decay pipe segement 1 (Upstream piece).
  G4UIcmdWithADoubleAndUnit* fDecayPipeSegment2_XOffset; // offset in x-direction for decay pipe segement 2 (Center piece).
  G4UIcmdWithADoubleAndUnit* fDecayPipeSegment2_YOffset; // offset in y-direction for decay pipe segement 2 (Center piece).
  G4UIcmdWithADoubleAndUnit* fDecayPipeSegment3_XOffset; // offset in x-direction for decay pipe segement 3 (Downstream piece).
  G4UIcmdWithADoubleAndUnit* fDecayPipeSegment3_YOffset; // offset in y-direction for decay pipe segement 3 (Downstream piece).


//July 9, 2021 Set distance from the end of horns to tracking planes. Update with bools for toggling tracking plane creation on/off 20211004 -Pierce Weatherly
  G4UIcmdWithABool* fUsePreTargetTrackingPlane;
  G4UIcmdWithABool* fIncludeProtonBeamInPreTargetTracking;
  G4UIcmdWithABool* fUseHorn1TrackingPlane;
  G4UIcmdWithABool* fUseHorn2TrackingPlane;
  G4UIcmdWithABool* fUseHorn3TrackingPlane;
  G4UIcmdWithABool* fUseDecayPipeTrackingPlane;
  G4UIcmdWithABool* fUseHaDeSTrackingPlane;

  G4UIcmdWithADoubleAndUnit* fDistanceTrkPlanePreTarget;
  G4UIcmdWithADoubleAndUnit* fDistanceTrkPlane1;
  G4UIcmdWithADoubleAndUnit* fDistanceTrkPlane2;
  G4UIcmdWithADoubleAndUnit* fDistanceTrkPlane3;
  G4UIcmdWithADoubleAndUnit* fDistanceTrkPlaneDecayPipe;

//
// March 10-15 Placing a magnetic field inside the decay pipe.  
// Assuming coming from a wire. Suggested by Millind Diwan 
//
  G4UIcmdWithADoubleAndUnit* fRadiusMilindWire;
  G4UIcmdWithADoubleAndUnit* fCurrentMilindWire;
  
  G4UIcmdWithADoubleAndUnit* fLengthOfRockDownstr;

  G4UIcmdWithABool* fUseMarsTargetHorns; // if true (default is false), we use MARS target and horns rather than usual g4lbne geometry

   G4UIcmdWithAString* fMarsTargetHornsGDMLFilename;

   G4UIcmdWithAString* fAbsorberGDMLFilename;
 
  G4UIcmdWithABool* fWriteGDMLFile; 

  G4UIcmdWithABool* fInstallShield; // if true (default), we place roated chunk of steel surround Horns
//
// February 2014: 1.2 MW option. 
// 
  G4UIcmdWithABool* fUse1p2MW; 
  G4UIcmdWithABool* fUse1p2MWSmallTgt; 
  G4UIcmdWithABool* fUseRALTGTv1;
  G4UIcmdWithABool* fDoubleRALTgt;
  G4UIcmdWithABool* fUseCantileverTarget;
  G4UIcmdWithABool* fUseCantileverFins;
  G4UIcmdWithAnInteger* fNumCantileverFins;
  G4UIcmdWithADouble* fCantileverFinHoleFrac;
  G4UIcmdWithADouble* fTargetContainerUSThick;
  G4UIcmdWithADouble* fTargetContainerMidThick;
  G4UIcmdWithADouble* fTargetContainerDSThick;
  G4UIcmdWithADouble* fTargetLengthGap;
    
// March 2014: implementing round corners.  Only for the 1.2 MW target.  
//
   G4UIcmdWithABool* fUseRoundedTargetFins; 
//
// August, September 2014: Adding the Polycone Horn1 volume, with a maximum of 20 inner points on the Z-plane.
//
  G4UIcmdWithABool* fUseHorn1Polycone; 
  G4UIcmdWithAnInteger* fUseHorn1PolyNumInnerPts; 
  std::vector<G4UIcmdWith3VectorAndUnit*> fHorn1PolyListRinThickZVects;
  G4UIcmdWithADoubleAndUnit* fHorn1PolyOuterRadius;
//
// October 2014: Remove the decay pipe snout to leave more space to extend Horns.. 
//  
  G4UIcmdWithABool* fRemoveDecayPipeSnout; 
//
// October 2015: Remove the target (and break the Hadron dump, but that part will be be implemented.. ) 
//  
  G4UIcmdWithABool* fRemoveTargetAlltogether; 
//
// August 2015:  add more Polycones Horn1. We limit ourself to 5 
//
  G4UIcmdWithAnInteger* fUseNumberOfHornsPoly; // from 1 to 5 
                                               // if one 1, revert to the version Sept 2014, we keep Horn2. 
  
  G4UIcmdWithAnInteger* fUseHorn2PolyNumInnerPts; 
  std::vector<G4UIcmdWith3VectorAndUnit*> fHorn2PolyListRinThickZVects;
  G4UIcmdWithADoubleAndUnit* fHorn2PolyOuterRadius;
  G4UIcmdWithADoubleAndUnit* fHorn2PolyZStartPos;
 
  G4UIcmdWithAnInteger* fUseHorn3PolyNumInnerPts; 
  std::vector<G4UIcmdWith3VectorAndUnit*> fHorn3PolyListRinThickZVects;
  G4UIcmdWithADoubleAndUnit* fHorn3PolyOuterRadius;
  G4UIcmdWithADoubleAndUnit* fHorn3PolyZStartPos;
  
  G4UIcmdWithAnInteger* fUseHorn4PolyNumInnerPts; 
  std::vector<G4UIcmdWith3VectorAndUnit*> fHorn4PolyListRinThickZVects;
  G4UIcmdWithADoubleAndUnit* fHorn4PolyOuterRadius;
  G4UIcmdWithADoubleAndUnit* fHorn4PolyZStartPos;
  
  G4UIcmdWithAnInteger* fUseHorn5PolyNumInnerPts; 
  std::vector<G4UIcmdWith3VectorAndUnit*> fHorn5PolyListRinThickZVects;
  G4UIcmdWithADoubleAndUnit* fHorn5PolyOuterRadius;
  G4UIcmdWithADoubleAndUnit* fHorn5PolyZStartPos;
  
  G4UIcmdWithAnInteger* fSetPolyconeHornParabolic; // from 1 to 5.  Set the corresponding horn to parabolic shape, ala LoSecco.  
  
  void SetMyUnitsAndConditions(G4UIcmdWithADoubleAndUnit *cmd, double value);

  // John Back, March 2016, target module (e.g. SAT) options
  G4UIcmdWithABool* fUseTargetModule;
  G4UIcmdWithAnInteger* fTargetModuleType; // The target module type
  G4UIcmdWithADoubleAndUnit* fTargetRadius; // Target object radius
  G4UIcmdWithADoubleAndUnit* fTargetLength; // Target object length
  G4UIcmdWithADouble* fTargetNLambda; // Target object length via nucl int length
  G4UIcmdWithADouble* fTargetFracOutHornL; // Target module length fraction outside Horn1
  G4UIcmdWithADoubleAndUnit* fTargetLengthOutsideExtra; // Target module z shift
  // Second target module options
  G4UIcmdWithABool* fUseTarget2Module;
  G4UIcmdWithAnInteger* fTarget2ModuleType; // The target module type
  G4UIcmdWithADoubleAndUnit* fTarget2Radius; // Target object radius
  G4UIcmdWithADoubleAndUnit* fTarget2Length; // Target object length
  G4UIcmdWithADouble* fTarget2NLambda; // Target object length via nucl int length
  G4UIcmdWithAString* fTarget2Material; // Material name

 // June 2016: Starting on the detailed representation of the 3 Horns for LBNF, optimized and conceptual engineering. 
 //
 G4UIcmdWithABool* fUseLBNFOptimConceptDesignHornA;
 G4UIcmdWithABool* fUseLBNFOptimConceptDesignHornB;
 G4UIcmdWithABool* fUseLBNFOptimConceptDesignHornC;
 //
 // The installation of a slightly long mother volume for HornA mother volume inadvertantly shifted the 
 // baffle and the horizontal fin target.
 //
 // To facilitate the comparison, we give the option to remove both. 
 //
 G4UIcmdWithABool* fInstallBaffle;
 G4UIcmdWithABool* fRemoveRALBafflet;
 G4UIcmdWithABool* fInstallUpstreamHorizontalTarget;
 G4UIcmdWithABool* fInstallRALShortTarget;
 G4UIcmdWithADoubleAndUnit* fRALSimpleTargetLength;
 G4UIcmdWithADoubleAndUnit* fRALTargetRadius;
 G4UIcmdWithAnInteger* fNumTargetZBins;  // Number of z bins for the target for LBNFTargetZBinProcess
 //
 // December 2016, install a cmd card to remove entirely the downstream target support. 
 //
 G4UIcmdWithABool* fInstallDownstTargetSupport;
 //
 // January 2017, install a convenience data cards that configures the whole thing for the Conceptual Design, 
 // Optimized version, Realistic (or engineered) version, Rev 2. 
 //
 G4UIcmdWithABool* fUseConceptDesignOptimEngineered;
 //
 // February 2017, install a convenience data cards that configure the horns as it was in the CDR2015, optimized 
 // version. Since we re-configure the code, using either NuMI, or a set of Polycones horns, more specific 
 // if statements need to be put in place.  
 //
 G4UIcmdWithABool* fUseCDR2015Optimized;

 // March 2020: updates for standardizing Horn B and C shapes, along with conic Horn A upstream
 // conductor and the 1.5 m RAL cylindrical, cantilevered graphite target
 G4UIcmdWithABool* fUseStandardEngHornDesign;
 G4UIcmdWithABool* fUseStandardEngHornB;
 G4UIcmdWithABool* fUseStandardEngHornC;
 G4UIcmdWithABool* fUseStandardHornBStriplines;
 G4UIcmdWithABool* fUseHornBStriplineField;
 G4UIcmdWithABool* fUseStandardHornCStriplines;
 G4UIcmdWithABool* fUseHornCStriplineField;
 G4UIcmdWithABool* fDumpMagFields;
 G4UIcmdWithADoubleAndUnit* fHornBOCInRad;
 G4UIcmdWithADoubleAndUnit* fHornCOCInRad;
 G4UIcmdWithADoubleAndUnit* fHornBOCLength;
 G4UIcmdWithADoubleAndUnit* fHornCOCLength;
 G4UIcmdWithADoubleAndUnit* fHornBFocalZPos;
 G4UIcmdWithADoubleAndUnit* fHornCFocalZPos;    

  //Feb 2026: Adding option to remove volumes (all daughters of a given volume) after the geometry has been constructed
  G4UIcmdWithAString* fRemoveVolume;
};
#endif
