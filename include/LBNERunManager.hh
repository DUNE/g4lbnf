//
// LBNERunManager.hh
//

#ifndef LBNERunManager_h
#define LBNERunManager_h 1

#include "G4RunManager.hh"
#include "LBNERunAction.hh"
#include "LBNEEventAction.hh"
#include "LBNETrackingAction.hh"
#include "LBNESteppingAction.hh"
#include "LBNEStackingAction.hh"

#include "LBNEPrimaryGeneratorAction.hh"

class LBNERunManager : public G4RunManager
{
public:
   LBNERunManager();
   virtual ~LBNERunManager();
   
   virtual void InitializeGeometry();
   virtual void InitializePhysics();
   virtual void BeamOn(G4int n_event,const char* macroFile=0,G4int n_select=-1);
   inline G4int GetNumberOfEvents(){
      return numberOfEventToBeProcessed;
   }
   
   G4int nEvents;
   
   
protected:
   bool fGeometryIntializedHere;
   bool fPhysicsInitializedHere;
   G4String fPhysicsListName; // such that we can write it onto the Dk2Nu Meta tree at a later point. 
//   G4String fPhysicsListNameDefault; //a default value, for possible later usage. P.L., Sept 2014. 
   LBNEEventAction *fLBNEEventAction;
   LBNESteppingAction *fLBNESteppingAction;
   LBNEStackingAction *fLBNEStackingAction ;
   LBNETrackingAction *fLBNETrackingAction;
   LBNERunAction *fLBNERunAction;
   
//   LBNEPrimaryGeneratorAction * primaryGeneratorAction;
  
   G4String fMarsOrFlukaInputFileName;
   G4String fAsciiOutputFileName;
   G4String fNptOutputFileName;
   G4String fDk2NuOutputFileName;
   G4String fDetectorLocationFileName;
   bool fUseFluka;
   bool fUseMars;
   bool fCreateOutput;
   bool fCreateDk2NuOutput;
   bool fMinimizeDk2NuOutputKeepingFlux; //20191120 -Pierce Weatherly: Keep the Dk2Nu information pertinent to the flux calculations.
   bool fMinimizeDk2NuOutputKeepingNu2Mu; //20191120 -Pierce Weatherly: Keep the Dk2Nu information pertinent to the Muon Monitor Tracking via Nu2Mu.
   bool fMinimizeDk2NuOutputKeepingPPFX; // 20211223 -Pierce Weatherly: Keep the Dk2Nu information pertinent to the flux and the PPFX uncertainty calculations
   bool fRemoveFromDk2NuOutputDecay;
   bool fRemoveFromDk2NuOutputNuRay;
   bool fRemoveFromDk2NuOutputAncestor;
   bool fRemoveFromDk2NuOutputPPVxyz;
   bool fRemoveFromDk2NuOutputTgtExit;
   bool fRemoveFromDk2NuOutputTraj;
   bool fRemoveFromDk2NuOutputFlagbits;
   bool fRemoveFromDk2NuOutputVint;
   bool fRemoveFromDk2NuOutputVdbl;	//<< && ^^ 20191122 -Pierce Weatherly: Override the MinimizeDk2NuOutputKeepingFlux & MinimizeDk2NuOutputKeepingNu2Mu options
   bool fRemoveFromDk2NuOutputIsSetForDecay;
   bool fRemoveFromDk2NuOutputIsSetForNuRay;
   bool fRemoveFromDk2NuOutputIsSetForAncestor;
   bool fRemoveFromDk2NuOutputIsSetForPPVxyz;
   bool fRemoveFromDk2NuOutputIsSetForTgtExit;
   bool fRemoveFromDk2NuOutputIsSetForTraj;
   bool fRemoveFromDk2NuOutputIsSetForFlagbits;
   bool fRemoveFromDk2NuOutputIsSetForVint;
   bool fRemoveFromDk2NuOutputIsSetForVdbl;     //<< && ^^ 20191122 -Pierce Weatherly: Override the MinimizeDk2NuOutputIsSetForKeepingFlux & MinimizeDk2NuOutputIsSetForKeepingNu2Mu options
   bool fCreateAsciiOutput;
   bool fCreateTrkPlaneOutput;
   bool fIncludeProtonBeamInPreTargetTracking; // PreTarget Tracking Plane info includes incident protons from beam --Pierce Weatherly 20210929
   bool fCreateTrkPlanePreTargetOutput; // PreTarget Tracking Plane for backscatter & Be Wires --Pierce Weatherly 202109274
   bool fCreateTrkPlaneH1Output; //Amit Bashyal
   bool fCreateTrkPlaneH2Output;  //Amit Bashyal
   bool fCreateTrkPlaneH3Output;  // Sudeshna Ganguly
   bool fCreateTrkPlaneDPOutput;   //Amit Bashyal
   bool fCreateTrkPlaneHaDeSOutput; // 20210803 -Pierce Weatherly
   bool fCreateTrackingOutput;
   bool fCreateTrackingTargetOutASCII;
   bool fCreateTargetOutput;  //Amit Bashyal
   bool fCreateAlcoveTrackingOutput;//Jeremy Lopez
   bool fUseRealisticNearDetectorVolume;// Laura Fields
   int fVerboseLevel;
   int fNExtraMuons;   
  
public:

   inline void SetNptInputFileName(G4String &aName) { fMarsOrFlukaInputFileName = aName; }
   
   inline LBNEPrimaryGeneratorAction* GetLBNEPrimaryGeneratorAction()
      { return dynamic_cast<LBNEPrimaryGeneratorAction*>(userPrimaryGeneratorAction); }
   
   inline LBNESteppingAction* GetLBNESteppingManager() 
      { return dynamic_cast<LBNESteppingAction*> (userSteppingAction); }
      
   inline void SetUseFlukaInput(bool t) {  fUseFluka = t; }
   inline void SetUseMarsInput(bool t) {  fUseMars = t; }
   
   inline bool GetUseFlukaInput() const {return  fUseFluka;} 
   inline bool GetUseMarsInput() const {return  fUseMars;} 
   inline G4String GetNptInputFileName() const {return fMarsOrFlukaInputFileName;}
   
   inline void SetOutputNtpFileName(G4String &aName) {fNptOutputFileName = aName;} 
   inline G4String  GetOutputNtpFileName() const {return fNptOutputFileName;} 
   inline void SetOutputDk2NuFileName(G4String &aName) {fDk2NuOutputFileName = aName;} 
   inline G4String  GetOutputDk2NuFileName() const {return fDk2NuOutputFileName;} 
   inline void SetOutputASCIIFileName(G4String &aName) {fAsciiOutputFileName = aName;} 
   inline G4String  GetOutputASCIIFileName() const {return fAsciiOutputFileName;} 
   
   inline bool GetCreateOutput() const { return fCreateOutput; }
   inline void SetCreateOutput(bool t) { fCreateOutput = t;}
   inline bool GetCreateDk2NuOutput() const { return fCreateDk2NuOutput; }
   inline void SetCreateDk2NuOutput(bool t) { fCreateDk2NuOutput = t;}
   inline bool GetMinimizeDk2NuOutputKeepingFlux() const { return fMinimizeDk2NuOutputKeepingFlux; } 	//20191120 -Pierce Weatherly: Keep the Dk2Nu information pertinent to the flux calculations.
   inline void SetMinimizeDk2NuOutputKeepingFlux(bool t) { fMinimizeDk2NuOutputKeepingFlux = t;}	//20191120 -Pierce Weatherly: Keep the Dk2Nu information pertinent to the flux calculations.
   inline bool GetMinimizeDk2NuOutputKeepingNu2Mu() const { return fMinimizeDk2NuOutputKeepingNu2Mu; } 	//20191120 -Pierce Weatherly: Keep the Dk2Nu information pertinent to the Muon Monitor Tracking via Nu2Mu.
   inline void SetMinimizeDk2NuOutputKeepingNu2Mu(bool t) { fMinimizeDk2NuOutputKeepingNu2Mu = t;}	//20191120 -Pierce Weatherly: Keep the Dk2Nu information pertinent to the Muon Monitor Tracking via Nu2Mu.

   inline bool GetMinimizeDk2NuOutputKeepingPPFX() const { return fMinimizeDk2NuOutputKeepingPPFX; } 	//20211223 -Pierce Weatherly: Keep the Dk2Nu information pertinent to the flux & PPFX calculations.
   inline void SetMinimizeDk2NuOutputKeepingPPFX(bool t) { fMinimizeDk2NuOutputKeepingPPFX = t;}	//20211223 -Pierce Weatherly: Keep the Dk2Nu information pertinent to the flux & PPFX calculations.


   inline bool GetRemoveFromDk2NuOutputDecay() const { return fRemoveFromDk2NuOutputDecay; }    //20191122 -Pierce Weatherly: For Overriding Options MinimizeDk2NuOutputKeepingFlux/Nu2Mu
   inline void SetRemoveFromDk2NuOutputDecay(bool t) { fRemoveFromDk2NuOutputDecay = t;}        //20191122 -Pierce Weatherly: For Overriding Options MinimizeDk2NuOutputKeepingFlux/Nu2Mu
   inline bool GetRemoveFromDk2NuOutputNuRay() const { return fRemoveFromDk2NuOutputNuRay; }    //20191122 -Pierce Weatherly: For Overriding Options MinimizeDk2NuOutputKeepingFlux/Nu2Mu
   inline void SetRemoveFromDk2NuOutputNuRay(bool t) { fRemoveFromDk2NuOutputNuRay = t;}        //20191122 -Pierce Weatherly: For Overriding Options MinimizeDk2NuOutputKeepingFlux/Nu2Mu
   inline bool GetRemoveFromDk2NuOutputAncestor() const { return fRemoveFromDk2NuOutputAncestor; }    //20191122 -Pierce Weatherly: For Overriding Options MinimizeDk2NuOutputKeepingFlux/Nu2Mu
   inline void SetRemoveFromDk2NuOutputAncestor(bool t) { fRemoveFromDk2NuOutputAncestor = t;}        //20191122 -Pierce Weatherly: For Overriding Options MinimizeDk2NuOutputKeepingFlux/Nu2Mu
   inline bool GetRemoveFromDk2NuOutputPPVxyz() const { return fRemoveFromDk2NuOutputPPVxyz; }    //20191122 -Pierce Weatherly: For Overriding Options MinimizeDk2NuOutputKeepingFlux/Nu2Mu
   inline void SetRemoveFromDk2NuOutputPPVxyz(bool t) { fRemoveFromDk2NuOutputPPVxyz = t;}        //20191122 -Pierce Weatherly: For Overriding Options MinimizeDk2NuOutputKeepingFlux/Nu2Mu
   inline bool GetRemoveFromDk2NuOutputTgtExit() const { return fRemoveFromDk2NuOutputTgtExit; }    //20191122 -Pierce Weatherly: For Overriding Options MinimizeDk2NuOutputKeepingFlux/Nu2Mu
   inline void SetRemoveFromDk2NuOutputTgtExit(bool t) { fRemoveFromDk2NuOutputTgtExit = t;}        //20191122 -Pierce Weatherly: For Overriding Options MinimizeDk2NuOutputKeepingFlux/Nu2Mu
   inline bool GetRemoveFromDk2NuOutputTraj() const { return fRemoveFromDk2NuOutputTraj; }    //20191122 -Pierce Weatherly: For Overriding Options MinimizeDk2NuOutputKeepingFlux/Nu2Mu
   inline void SetRemoveFromDk2NuOutputTraj(bool t) { fRemoveFromDk2NuOutputTraj = t;}        //20191122 -Pierce Weatherly: For Overriding Options MinimizeDk2NuOutputKeepingFlux/Nu2Mu
   inline bool GetRemoveFromDk2NuOutputFlagbits() const { return fRemoveFromDk2NuOutputFlagbits; }    //20191122 -Pierce Weatherly: For Overriding Options MinimizeDk2NuOutputKeepingFlux/Nu2Mu
   inline void SetRemoveFromDk2NuOutputFlagbits(bool t) { fRemoveFromDk2NuOutputFlagbits = t;}        //20191122 -Pierce Weatherly: For Overriding Options MinimizeDk2NuOutputKeepingFlux/Nu2Mu
   inline bool GetRemoveFromDk2NuOutputVint() const { return fRemoveFromDk2NuOutputVint; }    //20191122 -Pierce Weatherly: For Overriding Options MinimizeDk2NuOutputKeepingFlux/Nu2Mu
   inline void SetRemoveFromDk2NuOutputVint(bool t) { fRemoveFromDk2NuOutputVint = t;}        //20191122 -Pierce Weatherly: For Overriding Options MinimizeDk2NuOutputKeepingFlux/Nu2Mu
   inline bool GetRemoveFromDk2NuOutputVdbl() const { return fRemoveFromDk2NuOutputVdbl; }    //20191122 -Pierce Weatherly: For Overriding Options MinimizeDk2NuOutputKeepingFlux/Nu2Mu
   inline void SetRemoveFromDk2NuOutputVdbl(bool t) { fRemoveFromDk2NuOutputVdbl = t;}        //20191122 -Pierce Weatherly: For Overriding Options MinimizeDk2NuOutputKeepingFlux/Nu2Mu

   inline bool GetRemoveFromDk2NuOutputIsSetForDecay() const { return fRemoveFromDk2NuOutputIsSetForDecay; }    //20191122 -Pierce Weatherly: For Overriding Options MinimizeDk2NuOutputIsSetForKeepingFlux/Nu2Mu
   inline void SetRemoveFromDk2NuOutputIsSetForDecay(bool t) { fRemoveFromDk2NuOutputIsSetForDecay = t;}        //20191122 -Pierce Weatherly: For Overriding Options MinimizeDk2NuOutputIsSetForKeepingFlux/Nu2Mu
   inline bool GetRemoveFromDk2NuOutputIsSetForNuRay() const { return fRemoveFromDk2NuOutputIsSetForNuRay; }    //20191122 -Pierce Weatherly: For Overriding Options MinimizeDk2NuOutputIsSetForKeepingFlux/Nu2Mu
   inline void SetRemoveFromDk2NuOutputIsSetForNuRay(bool t) { fRemoveFromDk2NuOutputIsSetForNuRay = t;}        //20191122 -Pierce Weatherly: For Overriding Options MinimizeDk2NuOutputIsSetForKeepingFlux/Nu2Mu
   inline bool GetRemoveFromDk2NuOutputIsSetForAncestor() const { return fRemoveFromDk2NuOutputIsSetForAncestor; }    //20191122 -Pierce Weatherly: For Overriding Options MinimizeDk2NuOutputIsSetForKeepingFlux/Nu2Mu
   inline void SetRemoveFromDk2NuOutputIsSetForAncestor(bool t) { fRemoveFromDk2NuOutputIsSetForAncestor = t;}        //20191122 -Pierce Weatherly: For Overriding Options MinimizeDk2NuOutputIsSetForKeepingFlux/Nu2Mu
   inline bool GetRemoveFromDk2NuOutputIsSetForPPVxyz() const { return fRemoveFromDk2NuOutputIsSetForPPVxyz; }    //20191122 -Pierce Weatherly: For Overriding Options MinimizeDk2NuOutputIsSetForKeepingFlux/Nu2Mu
   inline void SetRemoveFromDk2NuOutputIsSetForPPVxyz(bool t) { fRemoveFromDk2NuOutputIsSetForPPVxyz = t;}        //20191122 -Pierce Weatherly: For Overriding Options MinimizeDk2NuOutputIsSetForKeepingFlux/Nu2Mu
   inline bool GetRemoveFromDk2NuOutputIsSetForTgtExit() const { return fRemoveFromDk2NuOutputIsSetForTgtExit; }    //20191122 -Pierce Weatherly: For Overriding Options MinimizeDk2NuOutputIsSetForKeepingFlux/Nu2Mu
   inline void SetRemoveFromDk2NuOutputIsSetForTgtExit(bool t) { fRemoveFromDk2NuOutputIsSetForTgtExit = t;}        //20191122 -Pierce Weatherly: For Overriding Options MinimizeDk2NuOutputIsSetForKeepingFlux/Nu2Mu
   inline bool GetRemoveFromDk2NuOutputIsSetForTraj() const { return fRemoveFromDk2NuOutputIsSetForTraj; }    //20191122 -Pierce Weatherly: For Overriding Options MinimizeDk2NuOutputIsSetForKeepingFlux/Nu2Mu
   inline void SetRemoveFromDk2NuOutputIsSetForTraj(bool t) { fRemoveFromDk2NuOutputIsSetForTraj = t;}        //20191122 -Pierce Weatherly: For Overriding Options MinimizeDk2NuOutputIsSetForKeepingFlux/Nu2Mu
   inline bool GetRemoveFromDk2NuOutputIsSetForFlagbits() const { return fRemoveFromDk2NuOutputIsSetForFlagbits; }    //20191122 -Pierce Weatherly: For Overriding Options MinimizeDk2NuOutputIsSetForKeepingFlux/Nu2Mu
   inline void SetRemoveFromDk2NuOutputIsSetForFlagbits(bool t) { fRemoveFromDk2NuOutputIsSetForFlagbits = t;}        //20191122 -Pierce Weatherly: For Overriding Options MinimizeDk2NuOutputIsSetForKeepingFlux/Nu2Mu
   inline bool GetRemoveFromDk2NuOutputIsSetForVint() const { return fRemoveFromDk2NuOutputIsSetForVint; }    //20191122 -Pierce Weatherly: For Overriding Options MinimizeDk2NuOutputIsSetForKeepingFlux/Nu2Mu
   inline void SetRemoveFromDk2NuOutputIsSetForVint(bool t) { fRemoveFromDk2NuOutputIsSetForVint = t;}        //20191122 -Pierce Weatherly: For Overriding Options MinimizeDk2NuOutputIsSetForKeepingFlux/Nu2Mu
   inline bool GetRemoveFromDk2NuOutputIsSetForVdbl() const { return fRemoveFromDk2NuOutputIsSetForVdbl; }    //20191122 -Pierce Weatherly: For Overriding Options MinimizeDk2NuOutputIsSetForKeepingFlux/Nu2Mu
   inline void SetRemoveFromDk2NuOutputIsSetForVdbl(bool t) { fRemoveFromDk2NuOutputIsSetForVdbl = t;}        //20191122 -Pierce Weatherly: For Overriding Options MinimizeDk2NuOutputIsSetForKeepingFlux/Nu2Mu


   inline bool GetCreateASCIIOutput() const { return fCreateAsciiOutput; }
   inline void SetCreateASCIIOutput(bool t) { fCreateAsciiOutput = t;}
   inline bool GetCreateTrkPlaneOutput() const { return fCreateTrkPlaneOutput; }
   inline void SetCreateTrkPlaneOutput(bool t) { fCreateTrkPlaneOutput = t;}
   inline bool GetUseRealisticNearDetectorVolume() const { return fUseRealisticNearDetectorVolume; }
   inline void SetUseRealisticNearDetectorVolume(bool t) { fUseRealisticNearDetectorVolume = t;}
   inline bool GetCreateTrackingTargetOutASCII() const { return fCreateTrackingTargetOutASCII; }
   inline void SetCreateTrackingTargetOutASCII(bool t) { 
      fCreateTrackingTargetOutASCII = t;
      if (t) {
        const LBNESteppingAction *stepAct 
	= reinterpret_cast<const LBNESteppingAction *>(G4RunManager::GetUserSteppingAction());
	stepAct->InitiateHadronFluxFromTargetASCII();
        const LBNETrackingAction *trackAct 
	= reinterpret_cast<const LBNETrackingAction *>(G4RunManager::GetUserTrackingAction());
	trackAct->OpenHadronAtVertex();
        const LBNEStackingAction *stackAct 
	= reinterpret_cast<const LBNEStackingAction *>(G4RunManager::GetUserStackingAction());
	stackAct->OpenHadronAtVertex();
      }
   }
   inline G4String GetPhysicsListName() const {return fPhysicsListName; }
   inline void SetPhysicsListName(G4String &t) {fPhysicsListName = t;}
   inline G4String GetDetectorLocationFileName() const { return fDetectorLocationFileName; }
   inline void SetDetectorLocationFileName(G4String &sDetLocName) { fDetectorLocationFileName = sDetLocName;}
   inline bool GetCreateTargetOutput() const {return fCreateTargetOutput;}
   inline void SetCreateTargetOutput(bool t) {fCreateTargetOutput = t;}
   inline bool GetIncludeProtonBeamInPreTargetTracking() const {return fIncludeProtonBeamInPreTargetTracking;}	// PreTarget Tracking Plane info includes incident protons from beam --Pierce Weatherly 20210929
   inline bool GetCreateTrkPlanePreTargetOutput() const {return fCreateTrkPlanePreTargetOutput;}	// PreTarget Tracking Plane for backscatter & Be Wires --Pierce Weatherly 20210924
   inline bool GetCreateTrkPlaneH1Output() const {return fCreateTrkPlaneH1Output;}
   inline bool GetCreateTrkPlaneH2Output() const {return fCreateTrkPlaneH2Output;}
   inline bool GetCreateTrkPlaneH3Output() const {return fCreateTrkPlaneH3Output;}
   inline bool GetCreateTrkPlaneDPOutput() const {return fCreateTrkPlaneDPOutput;}
   inline bool GetCreateTrkPlaneHaDeSOutput() const {return fCreateTrkPlaneHaDeSOutput;}	// 20210803 -Pierce Weatherly	Hadron Monitor tracking plane
   inline void SetIncludeProtonBeamInPreTargetTracking (bool t) {fIncludeProtonBeamInPreTargetTracking = t;}	// PreTarget Tracking Plane info includes incident protons from beam --Pierce Weatherly 20210929
   inline void SetCreateTrkPlanePreTargetOutput (bool t) {fCreateTrkPlanePreTargetOutput = t;}		// PreTarget Tracking Plane for backscatter & Be Wires --Pierce Weatherly 20210924
   inline void SetCreateTrkPlaneH1Output (bool t) {fCreateTrkPlaneH1Output = t;}     
   inline void SetCreateTrkPlaneH2Output (bool t) {fCreateTrkPlaneH2Output = t;}
   inline void SetCreateTrkPlaneH3Output (bool t) {fCreateTrkPlaneH3Output = t;}
   inline void SetCreateTrkPlaneDPOutput (bool t) {fCreateTrkPlaneDPOutput = t;}
   inline void SetCreateTrkPlaneHaDeSOutput (bool t) {fCreateTrkPlaneHaDeSOutput = t;}		// 20210803 -Pierce Weatherl    Hadron Monitor tracking plane
   inline bool GetCreateAlcoveTrackingOutput() const {return fCreateAlcoveTrackingOutput;}
   inline void SetCreateAlcoveTrackingOutput (bool t) {fCreateAlcoveTrackingOutput = t;}     
// Why keeping two event counters ? One in the Base class (numberOfEventToProcessed) and nEvent here...  
//  Note available in v4.9.3...   
   inline void SetNumberOfEventsLBNE( int n ) {nEvents = n;}
   inline int GetNumberOfEventsLBNE() { return nEvents;}
      
   inline int GetVerboseLevel() const {return fVerboseLevel; }

   inline void SetNExtraMuons(int n) {fNExtraMuons = n; }                                          // 20250626 Chinmay Murthy  Set number of extra mu^+\-
   inline int GetNExtraMuons() {return fNExtraMuons; }
   
};

#endif
