//
// LBNEAnalysis.hh
//
// Modified Jul 2005 by A. MArino to make data_t and hadmmtuple_t classes

#ifndef LBNEANALYSIS_HH
#define LBNEANALYSIS_HH

#include "globals.hh"
#include "G4Trajectory.hh"
#include "G4TrajectoryPoint.hh"
#include "dk2nu/tree/dk2nu.h"
#include "dk2nu/tree/dkmeta.h"
//root
#include "TSystem.h"

//G4
#include "G4ios.hh"
#include "G4TrajectoryContainer.hh"

#include <map>

class G4ParticleDefinition;
class G4Step;
class TFile;
class TTree;
class G4Track;
class LBNEDataNtp_t;
class LBNEPrimaryGeneratorAction;

const int kMaxP = 10000;

class LBNEAnalysis
{
public:

   LBNEAnalysis();
   ~LBNEAnalysis();
   
   //void book();
   //void finish();
   G4bool CreateOutput();
   G4bool CreateDk2NuOutput();
   void CloseOutput();
   void CloseDk2NuOutput();
   void FillNeutrinoNtuple(const G4Track& track);
   void FillTrackingNtuple(const G4Track& track, LBNETrajectory* currTrajectory);
   void TrackThroughGeometry(const LBNETrajectory* TrackTrajectory);      
   void fillDkMeta(); // From runAction, with input from PrimaryGenerator Action

   void FillTrackingPlaneData(const G4Step& aStep);  //---- for tracking planes

   LBNETrajectory* GetParentTrajectory(G4int parentID);
   LBNETrajectory* GetTrajectory(G4int trackID);
   static LBNEAnalysis* getInstance();
   
  void ResetEvent();  //---needed for tracking planes
   void FillEvent();
   void SetCount(G4int count);
   G4int GetCount();
   void SetEntry(G4int entry);
   G4int GetEntry();
   
private:

   
private:
   static LBNEAnalysis* instance;
  
   bool fDk2NuDetectorFileRead; 
   
   G4double x;
   G4double y;
   G4double z;
  //----- variables to store the tracking plane info
  //  for each track it makes one entry per particle per tracking plane. There
  //  can also be multiple particles per event. 
   int fTrackID[kMaxP];
   int fParticlePDG[kMaxP];
   double fNImpWt[kMaxP];
   double fParticleX[kMaxP];
   double fParticleY[kMaxP];
   double fParticleZ[kMaxP];
   double fParticleEnergy[kMaxP];
   double fParticleMass[kMaxP];
   double fParticleDX[kMaxP];
   double fParticleDY[kMaxP];
   double fParticleDZ[kMaxP];
   int fNParticles;


   G4double noProtons;
// What it should be..    
 //  std::string nuNtupleFileName;
   char nuNtupleFileName[1024];
   char nuNtupleFileNameDK2Nu[1024]; // New file to support standard complete 
   //
   //need this or get a seg fault don't know why
   //
   std::map<int, int> code;
   //
   
   TFile* fOutFile;
   TTree* fOutTree;

   TFile* nuNtuple;

   TFile* fOutFileDk2Nu; // The new (dk2nu, r487) NTuple file 
   TTree* fOutTreeDk2Nu;
   TTree* fOutTreeDk2NuMeta;

  TTree* fTrackingTree; // tree for tracking plane data

   
   bsim::Dk2Nu*  fDk2Nu;
   bsim::DkMeta*  fDkMeta;
            
   LBNEDataNtp_t *fLBNEOutNtpData; // Not used for Dk2Nu, we rely solely on G4Trajectory and G4TrajectoryPt
  LBNEDataNtp_t *fTrackingPlaneData; // not used?

   
   
   G4int fcount;
   G4int fentry;
   
   std::vector<G4double> fXdet_near;
   std::vector<G4double> fYdet_near;
   std::vector<G4double> fZdet_near;
   std::vector<G4double> fXdet_far;
   std::vector<G4double> fYdet_far;
   std::vector<G4double> fZdet_far;
   std::vector<G4String> fDetNameNear;
   std::vector<G4String> fDetNameFar;
   
   void setDetectorPositions(); // Obsollete if read from Dk2Nu file, as per Robert (Robert, not Rob), Hatcher, Sept 2014. 

};
#endif 
