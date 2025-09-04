//
// LBNEAnalysis.hh
//
// Modified Jul 2005 by A. MArino to make data_t and hadmmtuple_t classes

#ifndef LBNEANALYSIS_HH
#define LBNEANALYSIS_HH
#include <fstream>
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
typedef std::vector<G4String>vstring_t; //A. Bashyal for ppfx...

const int kMaxP = 10000;
const int HkMaxP = 100000000;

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
   void FillNeutrinoNtuple(const G4Track& track,const std::vector<G4VTrajectory*>& nuHistory);
   void FillTrackingNtuple(const G4Track& track, LBNETrajectory* currTrajectory);
   void TrackThroughGeometry(const LBNETrajectory* TrackTrajectory);      
   void fillDkMeta(); // From runAction, with input from PrimaryGenerator Action


   void FillAlcoveTrackingPlaneData(const G4Step& aStep);

   void FillTrackingPlaneData(const G4Step& aStep);  //---- for tracking planes
   void FillTrackingPlanePreTargetData(const G4Step& aStep);	// added 20210924 -Pierce Weatherly
   void FillTrackingPlaneH1Data(const G4Step& aStep);
   void FillTrackingPlaneH2Data(const G4Step& aStep);
   void FillTrackingPlaneH3Data(const G4Step& aStep);
   void FillTrackingPlaneDPData(const G4Step& aStep);
   void FillTrackingPlaneHaDeSData(const G4Step& aStep);	// added 20210803 -Pierce Weatherly
   void FillTargetOutputData(const G4Step& aStep);

   LBNETrajectory* GetParentTrajectory(G4int parentID);
   LBNETrajectory* GetTrajectory(G4int trackID);
   static LBNEAnalysis* getInstance();

   void CalcLocationWeights(const bsim::DkMeta* dkmeta, bsim::Dk2Nu* dk2nu, bool useRealisticNearDetectorVolume);	
   
   void ResetEvent();  //---needed for tracking planes
   void FillEvent();
   void SetCount(G4int count);
   G4int GetCount();
   void SetEntry(G4int entry);
   G4int GetEntry();
   G4double GetDistanceInVolume(LBNETrajectory* wanted_traj,G4String wanted_vol); //For ppfx ...A. Bashyal
   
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

 //----- variables to store the tracking plane info in PreTarget Tracking Plane for backscatter & Be Wires, 	-Pierce Weatherly 20210924
  //  For each track it makes one entry per particle per tracking plane. There can also be multiple particles per event.
  //  Also, only particles that are either traveling backwards or have a parent particle will be tracked, not the incident protons in the beam.
   int fCurrent_potnum = 0;
   int fCurrent_job = 0;
   int fPreTargetTrackID = 0;
   int fPreTargetParticlePDG = 0;
   double fPreTargetNImpWt = 0;
   double fPreTargetParticleX = 0;
   double fPreTargetParticleY = 0;
   double fPreTargetParticleZ = 0;
   double fPreTargetParticleEnergy = 0;
   double fPreTargetParticleMass = 0;
   double fPreTargetParticleDX = 0;
   double fPreTargetParticleDY = 0;
   double fPreTargetParticleDZ = 0;
   double fPreTargetParticlePX = 0;
   double fPreTargetParticlePY = 0;
   double fPreTargetParticlePZ = 0;
   double fPreTargetParticlePXPZ = 0;
   double fPreTargetParticlePYPZ = 0;
   double fPreTargetPProductionX = 0;
   double fPreTargetPProductionY = 0;
   double fPreTargetPProductionZ = 0;
   double fPreTargetPProductionDX = 0;
   double fPreTargetPProductionDY = 0;
   double fPreTargetPProductionDZ = 0;
   G4String fPreTargetCProcess;
   char fPreTargetCProcessName[30];
   int fPreTargetCNProcess = 0;
   bool fIsIncidentBeamProton = false;
   int fPreTargetNParticles = 0;


// Variables to store the Horn 1 tracking plane info. Amit Bashyal
   G4ThreeVector NuMomentum;
   int fH1TrackID = 0;
   int fH1ParticlePDG = 0;
   double fH1NImpWt = 0;
   int fH1DParticlePDG = 0;
   int fH1DTrackID = 0;
   double fH1ParticleX = 0;
   double fH1ParticleY = 0;
   double fH1ParticleZ = 0;
   double fH1ParticleEnergy = 0;
   double fH1ParticleMass = 0;
   double fH1ParticleDX = 0;
   double fH1ParticleDY = 0;
   double fH1ParticleDZ = 0;
   double fH1ParticlePX = 0;
   double fH1ParticlePY = 0;
   double fH1ParticlePZ = 0;
   double fH1ParticlePXPZ = 0;
   double fH1ParticlePYPZ = 0;
   double fH1PProductionX = 0;
   double fH1PProductionY = 0;
   double fH1PProductionZ = 0;
   double fH1PProductionDX = 0;
   double fH1PProductionDY = 0;
   double fH1PProductionDZ = 0;
   G4String fH1CProcess;
   int fH1CNProcess = 0;
   int fH1NParticles = 0;
   
  //----- variables to store the tracking plane info in Horn2 Plane Amit Bashyal
  //  for each track it makes one entry per particle per tracking plane. There
  //  can also be multiple particles per event. 
   int fH2TrackID = 0;
   int fH2ParticlePDG = 0;
   double fH2NImpWt = 0;
   double fH2ParticleX = 0;
   double fH2ParticleY = 0;
   double fH2ParticleZ = 0;
   double fH2ParticleEnergy = 0;
   double fH2ParticleMass = 0;
   double fH2ParticleDX = 0;
   double fH2ParticleDY = 0;
   double fH2ParticleDZ = 0;
   double fH2ParticlePX = 0;
   double fH2ParticlePY = 0;
   double fH2ParticlePZ = 0;
   double fH2ParticlePXPZ = 0;
   double fH2ParticlePYPZ = 0;
   double fH2PProductionX = 0;
   double fH2PProductionY = 0;
   double fH2PProductionZ = 0;
   double fH2PProductionDX = 0;
   double fH2PProductionDY = 0;
   double fH2PProductionDZ = 0;
   G4String fH2CProcess;
   int fH2CNProcess = 0;
   int fH2NParticles = 0;

  //----- variables to store the tracking plane info in Horn3 Plane, Sudeshna Ganguly, Summer 2021                                        
  //  for each track it makes one entry per particle per tracking plane. There                                          
  //  can also be multiple particles per event.                                                                         
   int fH3TrackID = 0;
   int fH3ParticlePDG = 0;
   double fH3NImpWt = 0;
   double fH3ParticleX = 0;
   double fH3ParticleY = 0;
   double fH3ParticleZ = 0;
   double fH3ParticleEnergy = 0;
   double fH3ParticleMass = 0;
   double fH3ParticleDX = 0;
   double fH3ParticleDY = 0;
   double fH3ParticleDZ = 0;
   double fH3ParticlePX = 0;
   double fH3ParticlePY = 0;
   double fH3ParticlePZ = 0;
   double fH3ParticlePXPZ = 0;
   double fH3ParticlePYPZ = 0;
   double fH3PProductionX = 0;
   double fH3PProductionY = 0;
   double fH3PProductionZ = 0;
   double fH3PProductionDX = 0;
   double fH3PProductionDY = 0;
   double fH3PProductionDZ = 0;
   G4String fH3CProcess;
   int fH3CNProcess = 0;
   int fH3NParticles = 0;


//Variables to be stored in the Decay Pipe Tracking Plane. All the Variables are
// not used as they are not useful for this study.  Amit Bashyal
   int fDPTrackID = 0;
   int fDPParentID = 0;
   int fDPParticlePDG = 0;
   double fDPNImpWt = 0;
   double fDPParticleX = 0;
   double fDPParticleY = 0;
   double fDPParticleZ = 0;
   double fDPParticleEnergy = 0;
   double fDPParticleMass = 0;
   double fDPParticleDX = 0;
   double fDPParticleDY = 0;
   double fDPParticleDZ = 0;
   double fDPParticlePX = 0;
   double fDPParticlePY = 0;
   double fDPParticlePZ = 0;
   double fDPParticlePXPZ = 0;
   double fDPParticlePYPZ = 0;
   double fDPPProductionX = 0;
   double fDPPProductionY = 0;
   double fDPPProductionZ = 0;
   double fDPPProductionDX = 0;
   double fDPPProductionDY = 0;
   double fDPPProductionDZ = 0;
   G4String fDPCProcess;
   int fDPCNProcess = 0;
   int fDPNParticles = 0;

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
  
 //----- variables to store the tracking plane info in HaDeS Hadron Absorber Tracking Plane, 	-Pierce Weatherly 20210728
  //  For each track it makes one entry per particle per tracking plane. 
  //  There can also be multiple particles per event.
   int fHaDeSTrackID = 0;
   int fHaDeSParticlePDG = 0;
   double fHaDeSNImpWt = 0;
   double fHaDeSParticleX = 0;
   double fHaDeSParticleY = 0;
   double fHaDeSParticleZ = 0;
   double fHaDeSParticleEnergy = 0;
   double fHaDeSParticleMass = 0;
   double fHaDeSParticleDX = 0;
   double fHaDeSParticleDY = 0;
   double fHaDeSParticleDZ = 0;
   double fHaDeSParticlePX = 0;
   double fHaDeSParticlePY = 0;
   double fHaDeSParticlePZ = 0;
   double fHaDeSParticlePXPZ = 0;
   double fHaDeSParticlePYPZ = 0;
   double fHaDeSPProductionX = 0;
   double fHaDeSPProductionY = 0;
   double fHaDeSPProductionZ = 0;
   double fHaDeSPProductionDX = 0;
   double fHaDeSPProductionDY = 0;
   double fHaDeSPProductionDZ = 0;
   double fHaDeSParentMass = 0; // Chinmay Murthy 20250715
   G4String fHaDeSCProcess;
   int fHaDeSCNProcess = 0;
   int fHaDeSNParticles = 0;


  G4double noProtons;


   //Variables to study particles in the sculpted absorber tracking plane	Muon Alcoves, Tyler Rehak, Early 2020
   int fMuRunNo = 0;
   int fMuEvtNo = 0;
   int fMuNParticles = 0;
   int fMuTrackID[kMaxP][3] = {0};
   short fMuAlcoveNo=0;
   bool fMuAlcoveBool[kMaxP][3] = {0};
   int fMuParentID[kMaxP][3] = {0};
   int fMuPDG[kMaxP][3] = {0};
   double fMuNimpWt[kMaxP][3] = {0};
   double fMuX[kMaxP][3] = {0};
   double fMuY[kMaxP][3] = {0};
   double fMuZ[kMaxP][3] = {0};
   double fMuT[kMaxP][3] = {0};
   double fMuStartX[kMaxP][3] = {0};
   double fMuStartY[kMaxP][3] = {0};
   double fMuStartZ[kMaxP][3] = {0};
   double fMuStartPxDir[kMaxP][3] = {0}; // Chinmay Murthy 20250715
   double fMuStartPyDir[kMaxP][3] = {0}; // Chinmay Murthy 20250715
   double fMuStartPzDir[kMaxP][3] = {0}; // Chinmay Murthy 20250715
   double fMuStartE[kMaxP][3] = {0};
   double fMuMass[kMaxP][3] = {0};
   double fMuEnergy[kMaxP][3] = {0};
   double fMuPX[kMaxP][3] = {0};
   double fMuPY[kMaxP][3] = {0};
   double fMuPZ[kMaxP][3] = {0};
   double fMuTheta[kMaxP][3] = {0};
   double fMudEdx[kMaxP][3] = {0};
   double fMudEdx_ion[kMaxP][3] = {0};
   double fMuDE[kMaxP][3] = {0};
   double fMuDEion[kMaxP][3] = {0};
//   double fMuDEnonion[kMaxP] = {0};
   int fMuNSteps[kMaxP][3] = {0};
   int fMuParPDG[kMaxP][3] = {0};
   double fMuParX[kMaxP][3] = {0};
   double fMuParY[kMaxP][3] = {0};
   double fMuParZ[kMaxP][3] = {0};
   double fMuParE[kMaxP][3] = {0};
   double fMuParPX[kMaxP][3] = {0};
   double fMuParPY[kMaxP][3] = {0};
   double fMuParPZ[kMaxP][3] = {0};
   int fMuIsExtra[kMaxP][3] = {0}; // Chinmay Murthy 20250715



   TTree* fPreTargetTrackingTree;	// PreTarget Tracking Plane for backscatter & Be Wires --Pierce Weatherly 20210924
   TTree* fHorn1TrackingTree; //Tree for Horn1 Tracking Plane Data
   TTree* fHorn2TrackingTree;
   TTree* fHorn3TrackingTree;//Tree for Horn3 TRacking Plane Data
   TTree* fDPTrackingTree;
   TTree* fHaDeSTrackingTree;	// HaDeS / Hadron Absorber Tracking plane TTree  20210728 -Pierce Weatherly
   TTree* fTargetOutputTree; //Tree for Horn2 Tracking Plane Data
   TTree* fAlcoveTrackingTree; 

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

   TTree* fTrackingTree; // tree for tracking plane data  (horn tracking planes?)

   
   bsim::Dk2Nu*  fDk2Nu;
   bsim::DkMeta*  fDkMeta;
            
   LBNEDataNtp_t *fLBNEOutNtpData; // Not used for Dk2Nu, we rely solely on G4Trajectory and G4TrajectoryPt
   LBNEDataNtp_t *fTrackingPlaneData; // not used?

   
   
   G4int fcount;
   G4int fentry;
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
   
   
   void setDetectorPositions(); // Obsollete if read from Dk2Nu file, as per Robert (Robert, not Rob), Hatcher, Sept 2014. 

};
#endif 
