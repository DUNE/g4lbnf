#ifndef LBNEANALYSIS_HH
#define LBNEANALYSIS_HH

#include <fstream>
#include <map>

//G4
#include "globals.hh"
#include "G4ios.hh"
#include "G4TrajectoryContainer.hh"
#include "G4TrajectoryPoint.hh"

//root
#include "TSystem.h"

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
typedef std::vector<G4String>vstring_t; //A. Bashyal for ppfx...

const int kMaxP = 10000;
const int HkMaxP = 100000000;

class LBNEAnalysis
{
public:

   LBNEAnalysis();
   ~LBNEAnalysis();

  static LBNEAnalysis* getInstance();
  
   G4bool CreateDk2NuOutput();
   void CloseDk2NuOutput();
   void FillNeutrinoNtuple(const G4Track& track,const std::vector<G4VTrajectory*>& nuHistory);
   void fillDkMeta(); // From runAction, with input from PrimaryGenerator Action

   void FillAlcoveTrackingPlaneData(const G4Step& aStep);
   void FillTrackingPlaneData(G4String trackVolName, const G4Step& aStep);
  
   void FillTargetOutputData(const G4Step& aStep);

   LBNETrajectory* GetParentTrajectory(G4int parentID);
   LBNETrajectory* GetTrajectory(G4int trackID);

   void CalcLocationWeights(const bsim::DkMeta* dkmeta, bsim::Dk2Nu* dk2nu, bool useRealisticNearDetectorVolume); 
   void ResetEvent();  //---needed for tracking planes
   void FillEvent();

   G4double GetDistanceInVolume(LBNETrajectory* wanted_traj,G4String wanted_vol); //For ppfx ...A. Bashyal
   
private:
   static LBNEAnalysis* instance;
  
   bool fDk2NuDetectorFileRead; 

   TFile* fOutFileDk2Nu; // The new (dk2nu, r487) NTuple file

   TTree* fOutTreeDk2Nu;
   TTree* fOutTreeDk2NuMeta;   
   bsim::Dk2Nu*  fDk2Nu;
   bsim::DkMeta*  fDkMeta;

   std::map<G4String, TTree* > fTrackingTreeMap;
   std::map<G4String, LBNFTrackVolData*> fTrackVolData;

   TTree* fAlcoveTrackingTree; 
   LBNFMuMonData* fMuMonData;  
   G4double fMuNParticles;
  
   TTree* fTargetOutputTree; //Tree for Horn2 Tracking Plane Data
   //Variables to Study the Particles coming out of Target Amit Bashyal  
   int fTTrackID;
   int fTParentID;
   double fTParticleX;
   double fTParticleY;
   double fTParticleZ;
   int fTParticlePDG;
   double fTParticleEnergy;
   double fTParticlePX;
   double fTParticlePY;
   double fTParticlePZ;
   int fTNParticles;

  G4double noProtons;
            
   G4int nGenAbs = 3;
   G4int nVolAbs = 4;
   
   std::vector<G4double> fXdet_near;
   std::vector<G4double> fYdet_near;
   std::vector<G4double> fZdet_near;
   std::vector<G4double> fXdet_far;
   std::vector<G4double> fYdet_far;
   std::vector<G4double> fZdet_far;
   std::vector<G4String> fDetNameNear;
   std::vector<G4String> fDetNameFar;
   
     std::vector<bsim::Traj>vec_traj; //A. Bashyal
   int tar_trackID=-1;
   int dk_trackID;
   int nVintTot;
   int nVdblTot;
   G4double dist_IC1[3];
   G4double dist_IC2[3];
   G4double dist_IC3[3];
   G4double dist_DPIP[3];
   G4double dist_DVOL[3];
   vstring_t VolVdblName;
   vstring_t VolAbsName;
   vstring_t VolVintName;
   vstring_t GenAbsName;
   bool doPPFx;
   std::ofstream fOutDBGDk2nu_; // Backdoor ASCII Ntuple to understand relative rates
                                // Missing pion in the Revisited NuMI Small Tgt. 
   int numEntFillNTu_;
   int numEntFillNTuPzR_;
   int numEntFillNTuDk2nuPzR_;

};
#endif 
