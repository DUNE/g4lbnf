#ifndef LBNERunActionMessenger_h
#define LBNERunActionMessenger_h 1

#include "globals.hh"
#include "G4UImessenger.hh"
#include "G4ios.hh"

class LBNERunAction;
class G4UIdirectory;
class G4UIcmdWithAnInteger;
class G4UIcmdWithADoubleAndUnit;
class G4UIcmdWithADouble;
class G4UIcmdWithAString;
class G4UIcmdWithABool;
class G4UIcmdWithoutParameter;

class LBNERunActionMessenger: public G4UImessenger
{
public:
  LBNERunActionMessenger(LBNERunAction* );
  ~LBNERunActionMessenger();
  
  void SetNewValue(G4UIcommand* ,G4String );
 
private:

   LBNERunAction*              runAction;
   //
   //NuMI/rndm
   //
   G4UIdirectory*              RndmDir;

   G4UIcmdWithAString*         readRndmCmd;  
   
   G4UIcmdWithoutParameter*    showRndmCmd;
   
   G4UIcmdWithAnInteger*       setRndmSeedCmd;
   //

   //
   //NuMI/run
   //
   G4UIdirectory*              LBNERunDir;
   
   G4UIcmdWithAString*         PhysicsListName;
   G4UIcmdWithAString*         SimulationName;
   G4UIcmdWithAString*         InputNtpTreeName;
   G4UIcmdWithAString*         InputNtpFileName;
   
   G4UIcmdWithAnInteger*       DebugLevel;
   G4UIcmdWithAnInteger*       setNEvents;   
   G4UIcmdWithAnInteger*       setRunID;
   
   G4UIcmdWithADoubleAndUnit*  FlukaNumiTgtShiftCmd; 
   G4UIcmdWithADoubleAndUnit*  KillTrackingThreshold;
   G4UIcmdWithADoubleAndUnit*  setStepLimit;

   G4UIcmdWithABool*           useNImpWeight;
   G4UIcmdWithABool*           useFlukaInput;
   G4UIcmdWithABool*           useMarsInput;
   G4UIcmdWithABool*           KillTracking;
   G4UIcmdWithABool*           GenerateOutputNTuple;
   G4UIcmdWithABool*           DoComputeEDepInGraphite;
   G4UIcmdWithABool*           DoComputeEDepInArgonGasHorns;

   G4UIcmdWithABool*           IncludeProtonBeamInPreTargetTracking;		//20210929 -Pierce Weatherly
   G4UIcmdWithABool*           TrackingPlanePreTargetOutput;		//20210927 -Pierce Weatherly
   G4UIcmdWithABool*           TrackingPlaneHorn1Output;
   G4UIcmdWithABool*           TrackingPlaneHorn2Output;
   G4UIcmdWithABool*           TrackingPlaneHorn3Output;
   G4UIcmdWithABool*           TrackingPlaneDecayPipeOutput;	
   G4UIcmdWithABool*           TrackingPlaneHaDeSOutput;		// 20210803 -Pierce Weatherly 	HaDeS hadron monitor

   G4UIcmdWithABool*           ParticlefromTargetOutput;
   G4UIcmdWithABool*           ParticlefromTargetOutputASCII;
   //
   // June 2017, P.Lebrun with input from Diane Reitzner
   //
   G4UIcmdWithABool*           DoComputeEDepInHornsMARSCmp;

   // 
   // To compare unweighted fluxes of pions off the target.. 
   // And more precision on Neutrino fluxes. 
   // 
   G4UIcmdWithABool*           SetSelectionByImportanceWeight;
   
   //


   //
   //NuMI/output/
   //
   G4UIdirectory*              LBNEOutputDir;

   G4UIcmdWithAString*         setNuNtupleFile; 
   G4UIcmdWithAString*         setDk2NuNtupleFile; 
   G4UIcmdWithAString*         setASCIIFile; 
   G4UIcmdWithAString*         setDetectorPositionsFile; 

   G4UIcmdWithABool*           CreateOutput;
   G4UIcmdWithABool*           CreateDk2NuOutput;
   G4UIcmdWithABool*	       MinimizeDk2NuOutputKeepingFlux; //20191120 -Pierce Weatherly: Keep the Dk2Nu information pertinent to the flux calculations.
   G4UIcmdWithABool*	       MinimizeDk2NuOutputKeepingNu2Mu; //20191120 -Pierce Weatherly: Keep the Dk2Nu information pertinent to the Muon Monitor Tracking via Nu2Mu.
   G4UIcmdWithABool*	       MinimizeDk2NuOutputKeepingPPFX; //20191120 -Pierce Weatherly: Keep the Dk2Nu information pertinent to the PPFX & flux calculations.
   G4UIcmdWithABool*           RemoveFromDk2NuOutputDecay;
   G4UIcmdWithABool*           RemoveFromDk2NuOutputNuRay;
   G4UIcmdWithABool*           RemoveFromDk2NuOutputAncestor;
   G4UIcmdWithABool*           RemoveFromDk2NuOutputPPVxyz;
   G4UIcmdWithABool*           RemoveFromDk2NuOutputTgtExit;
   G4UIcmdWithABool*           RemoveFromDk2NuOutputTraj;
   G4UIcmdWithABool*           RemoveFromDk2NuOutputFlagbits;
   G4UIcmdWithABool*           RemoveFromDk2NuOutputVint;
   G4UIcmdWithABool*           RemoveFromDk2NuOutputVdbl; //<< && ^^ are added options for overriding MinimizeDk2NuOutputKeepingFlux & MinimizeDk2NuOutputKeepingNu2Mu  20191122 -Pierce Weatherly
   G4UIcmdWithABool*           outputASCIIFile;
   G4UIcmdWithABool*           CreateTrkPlaneOutput;
   G4UIcmdWithABool*           CreateAlcoveTrackingOutput;
   G4UIcmdWithABool*           UseRealisticNearDetectorVolume;
   G4UIcmdWithABool*           CreateTrkPlanePreTargetOutput;		//20210927 -Pierce Weatherly	PreTarget for backscattering/BeWires
   G4UIcmdWithABool*           CreateTrkPlaneH1Output;
   G4UIcmdWithABool*           CreateTrkPlaneH2Output;
   G4UIcmdWithABool*           CreateTrkPlaneH3Output;
   G4UIcmdWithABool*           CreateTrkPlaneDPOutput;
   G4UIcmdWithABool*           CreateTrkPlaneHaDeSOutput;		// 20210803 -Pierce Weatherly	Hadron Monitor

   //

   
      
};

#endif
