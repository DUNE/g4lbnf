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

  const std::vector<G4String>& GetVolsDEDX() const {return fVolsDEDX;}
  void InsertVolsDEDX(std::vector<G4String> volList) {
    fVolsDEDX.insert(fVolsDEDX.end(),volList.begin(),volList.end());
  }
  const std::vector<G4String>& GetVolsTracking() const {return fVolsTracking;}
  void InsertVolsTracking(std::vector<G4String> volList) {
    fVolsDEDX.insert(fVolsDEDX.end(),volList.begin(),volList.end());
  }

private:
  std::vector<G4String> fVolsDEDX;
  std::vector<G4String> fVolsTracking;
  
  bool fGeometryIntializedHere;
  bool fPhysicsInitializedHere;
   G4String fPhysicsListName; // such that we can write it onto the Dk2Nu Meta tree at a later point. 
   LBNEEventAction *fLBNEEventAction;
   LBNESteppingAction *fLBNESteppingAction;
   LBNEStackingAction *fLBNEStackingAction ;
   LBNETrackingAction *fLBNETrackingAction;
   LBNERunAction *fLBNERunAction;
   
   G4String fMarsOrFlukaInputFileName;

   G4String fOutputRootFileName;
   G4String fDetectorLocationFileName;
   bool fUseFluka;
   bool fUseMars;
   bool fCreateDk2NuOutput;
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
   
  inline void SetOutputRootFileName(G4String &aName) {fOutputRootFileName = aName;} 
  inline G4String  GetOutputRootFileName() const {return fOutputRootFileName;} 

   inline bool GetCreateDk2NuOutput() const { return fCreateDk2NuOutput; }
   inline void SetCreateDk2NuOutput(bool t) { fCreateDk2NuOutput = t;}
  
   inline bool GetUseRealisticNearDetectorVolume() const { return fUseRealisticNearDetectorVolume; }
   inline void SetUseRealisticNearDetectorVolume(bool t) { fUseRealisticNearDetectorVolume = t;}

   inline G4String GetPhysicsListName() const {return fPhysicsListName; }
   inline void SetPhysicsListName(G4String &t) {fPhysicsListName = t;}
   inline G4String GetDetectorLocationFileName() const { return fDetectorLocationFileName; }
   inline void SetDetectorLocationFileName(G4String &sDetLocName) { fDetectorLocationFileName = sDetLocName;}
   inline bool GetCreateTargetOutput() const {return fCreateTargetOutput;}
   inline void SetCreateTargetOutput(bool t) {fCreateTargetOutput = t;}

   inline bool GetCreateAlcoveTrackingOutput() const {return fCreateAlcoveTrackingOutput;}
   inline void SetCreateAlcoveTrackingOutput (bool t) {fCreateAlcoveTrackingOutput = t;}     
// Why keeping two event counters ? One in the Base class (numberOfEventToProcessed) and nEvent here...  
//  Note available in v4.9.3...   
   inline void SetNumberOfEventsLBNE( int n ) {nEvents = n;}
   inline int GetNumberOfEventsLBNE() { return nEvents;}
      
   inline int GetVerboseLevel() const {return fVerboseLevel; }

   inline void SetNExtraMuons(int n) {fNExtraMuons = n; } // 20250626 Chinmay Murthy  Set number of extra mu^+\-
   inline int GetNExtraMuons() {return fNExtraMuons; }
   
};

#endif
