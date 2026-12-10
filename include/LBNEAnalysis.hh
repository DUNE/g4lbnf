#ifndef LBNEANALYSIS_HH
#define LBNEANALYSIS_HH

#include <map>
#include <unordered_map>

//G4
#include "globals.hh"
#include "G4ios.hh"
#include "G4TrajectoryContainer.hh"
#include "G4TrajectoryPoint.hh"

#include "dk2nu/tree/dk2nu.h"
#include "dk2nu/tree/dkmeta.h"

class G4ParticleDefinition;
class G4Step;
class TFile;
class TTree;
class G4Track;
class LBNETrajectory;
class LBNEPrimaryGeneratorAction;
class LBNFTrackVolData;
class LBNFMuMonData;

const int HkMaxP = 100000000;

class LBNEAnalysis
{
public:
  LBNEAnalysis(const LBNEAnalysis&) = delete;
  LBNEAnalysis& operator=(const LBNEAnalysis&) = delete;

  static LBNEAnalysis* getInstance() {
    static LBNEAnalysis instance;
    return &instance;
  }
  
  G4bool OpenRootOutput();
  void CloseRootOutput();

  // fill neutrino dk2nu tree
  void FillDk2Nu(const G4Track& track);
  void FillDkMeta(); // From runAction, with input from PrimaryGenerator Action
  // fill tracking plane(s)
  void FillTrackingPlaneData(G4String trackVolName, const G4Step& aStep);
  void FillTrack(G4String trackVolName); 
  // fill muon monitors
  void FillAlcoveTrackingPlaneData(const G4Step& aStep);
  void FillEvent();
  
private:
  LBNEAnalysis();
  ~LBNEAnalysis();
  
  std::vector<G4String> ParseDk2NuKeep(G4String dk2nukeep);
  void CalcLocationWeights(const bsim::DkMeta* dkmeta,
			   bsim::Dk2Nu* dk2nu,
			   bool useRealisticNearDetectorVolume); 
  G4double GetDistanceInVolume(LBNETrajectory* wanted_traj,
			       G4String wanted_vol); //For ppfx ...A. Bashyal
  
   
  TFile* fOutRootFile;
  // dk2nu ntuple
  TTree* fOutTreeDk2Nu;
  TTree* fOutTreeDk2NuMeta;   
  bsim::Dk2Nu* fDk2Nu;
  bsim::DkMeta* fDkMeta;
  std::vector<G4String> fDk2NuKeep;
  // tracking volume ntuple(s)
  std::map<G4String, TTree* > fTrackingTreeMap;
  std::map<G4String, LBNFTrackVolData*> fTrackVolData;
  // muon monitor ntuple
  TTree* fAlcoveTrackingTree; 
  LBNFMuMonData* fMuMonData;  
  G4double fMuNParticles;

  // trajectory index map for current event
  mutable std::unordered_map<G4int, LBNETrajectory*> fTrajectoryIndex;
  // neutrino history for current event 
  mutable std::vector<LBNETrajectory*> fNuHistory;

  const std::unordered_map<G4int, LBNETrajectory*>& GetTrajectoryIndex() const; 
  const std::vector<LBNETrajectory*>& GetNuHistory(const G4Track& nuTrack) const; 

};
#endif 
