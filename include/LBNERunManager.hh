#ifndef LBNERunManager_h
#define LBNERunManager_h 1

#include <unordered_set>

#include "G4RunManager.hh"

#include "LBNESteppingAction.hh"
#include "LBNEPrimaryGeneratorAction.hh"

class LBNERunManager : public G4RunManager
{
public:
  LBNERunManager();
  virtual ~LBNERunManager();
   
  virtual void InitializeGeometry() override;
  virtual void BeamOn(G4int n_event,const char* macroFile=0,G4int n_select=-1) override;

  G4int GetVerboseLevel() const {return fVerboseLevel; }
  G4int GetPOT() {return fPOT;}
  G4String GetOutputRootFileName() const {return fOutputRootFileName;} 
  void SetOutputRootFileName(G4String &aName) {fOutputRootFileName = aName;} 
  G4bool GetCreateDk2NuOutput() const { return fCreateDk2NuOutput; }
  void SetCreateDk2NuOutput(bool t) { fCreateDk2NuOutput = t;}
  G4bool GetUseRealisticNearDetectorVolume() const { return fUseRealisticNearDetectorVolume; }
  void SetUseRealisticNearDetectorVolume(bool t) { fUseRealisticNearDetectorVolume = t;}
  G4String GetDetectorLocationFileName() const { return fDetectorLocationFileName; }
  void SetDetectorLocationFileName(G4String &sDetLocName) { fDetectorLocationFileName = sDetLocName;}
  G4bool GetCreateAlcoveTrackingOutput() const {return fCreateAlcoveTrackingOutput;}
  void SetCreateAlcoveTrackingOutput (bool t) {fCreateAlcoveTrackingOutput = t;}     
  G4int GetNExtraMuons() {return fNExtraMuons; }
  void SetNExtraMuons(int n) {fNExtraMuons = n; } // 20250626 Chinmay Murthy  Set number of extra mu^+\-
  const std::unordered_set<std::string>& GetVolsDEDX() const {return fVolsDEDX;}
  void InsertVolsDEDX(std::vector<std::string> volList) {
    fVolsDEDX.insert(volList.begin(),volList.end());
  }
  const std::map<std::string, std::unordered_set<std::string> >& GetVolsTracking() const {return fVolsTracking;}
  void InsertVolsTracking(std::string trackName, std::vector<std::string> volList) {
    fVolsTracking[trackName].insert(volList.begin(),volList.end());
  }
  
private:
  G4int fPOT;
  std::unordered_set<std::string> fVolsDEDX;
  std::map<std::string, std::unordered_set<std::string> > fVolsTracking;
     
  G4String fOutputRootFileName;
  G4String fDetectorLocationFileName;
  bool fCreateDk2NuOutput;
  bool fCreateAlcoveTrackingOutput;//Jeremy Lopez
  bool fUseRealisticNearDetectorVolume;// Laura Fields
  int fVerboseLevel;
  int fNExtraMuons;   
   
};

#endif
