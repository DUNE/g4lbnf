//----------------------------------------------------------------------
// LBNEAnalysis.cc
//
// $Id: LBNEAnalysis.cc,v 1.3.2.6 2013/12/03 21:29:05 lebrun Exp $
//----------------------------------------------------------------------
#include <cmath>
#include <climits>

#include <vector>
#include <fstream>
#include <iomanip>
#include <stdlib.h>
#include <map>

//Root 
#include <TSystem.h>        // ROOT head file for a generic interface to the OS
#include <TStopwatch.h>     // ROOT head file for stopwatch for real and cpu time
#include <TFile.h>          
#include <TTree.h>

//GEANT4 
#include "globals.hh"
#include "G4ios.hh"
#include "G4Track.hh"
#include "G4SteppingManager.hh"
#include "G4ThreeVector.hh"
#include "G4TrajectoryContainer.hh"
#include "G4EventManager.hh"
#include "G4ParticleDefinition.hh"
#include "G4ParticleTypes.hh"
#include "G4Navigator.hh"
#include "G4TransportationManager.hh"
#include "G4Run.hh"
#include "G4Version.hh"
#include "G4VProcess.hh"
#include "VersionAndContext.hh"

//g4numi -> g4lbne..
#include "LBNERunManager.hh"
#include "LBNEDataNtp_t.hh"
#include "LBNEParticleCode.hh"
#include "LBNEAnalysis.hh"
#include "LBNETrackInformation.hh"
#include "LBNEPrimaryGeneratorAction.hh"
#include "LBNENuWeight.hh"
#include "LBNFDetectorConstruction.hh"
#include "LBNEQuickPiToNu.hh"
#include "dk2nu/tree/readWeightLocations.h"
#include "dk2nu/tree/calcLocationWeights.h"
#include "LBNFParameterRegistry.hh"

using namespace std;

// Required for HORN3 data to be taken -IDK
#define HORN3C_INCLUDED_FOR_PPFX // to include horn3/C into ppfx

LBNEAnalysis* LBNEAnalysis::instance = 0;

//------------------------------------------------------------------------------------
LBNEAnalysis::LBNEAnalysis() :
    fDk2NuDetectorFileRead(false),
    fPreTargetTrackingTree(0),
    fHorn1TrackingTree(0),
    fHorn2TrackingTree(0),
    fHorn3TrackingTree(0),
    fDPTrackingTree(0),
    fHaDeSTrackingTree(0),
    fTargetOutputTree(0),
    fOutFile(0),
    fOutTree(0),
    nuNtuple(0),
    fOutFileDk2Nu(0),
    fOutTreeDk2Nu(0),
    fOutTreeDk2NuMeta(0),
    fTrackingTree(0),
    fDk2Nu(0),
    fDkMeta(0),
    fLBNEOutNtpData(0),
    fTrackingPlaneData(0)
{
  LBNERunManager *pRunManager=
    dynamic_cast<LBNERunManager*>(G4RunManager::GetRunManager());

 if (pRunManager->GetVerboseLevel() > 0) 
  {
     std::cout << "LBNEAnalysis Constructor Called." << std::endl;
  }

#ifdef G4ANALYSIS_USE
#endif

  
  //g4data = new data_t();
  fLBNEOutNtpData = new LBNEDataNtp_t();
  fTrackingPlaneData = new LBNEDataNtp_t();  // Not sure what this does?


  fcount = 0;
  fentry = 0;
  
  //
  //need code map defined but initialized
  //or get a seg fault don't know why
  //
  /*code[-13]   = 10;
  code[13]    = 11;
  code[111]   = 23;
  code[211]   = 13;
  code[-211]  = 14;
  code[130]   = 12;
  code[321]   = 15;
  code[-321]  = 16;
  code[2112]  = 8;
  code[2212]  = 1;
  code[-2212] = 2;
  code[310]   = 19;
  code[3122]  = 17;
  code[3222]  = 21;
  code[3212]  = 22;
  code[3112]  = 20;*/
  
  setDetectorPositions();
  
}
//------------------------------------------------------------------------------------
LBNEAnalysis::~LBNEAnalysis()
{ 
  LBNERunManager *pRunManager=
    dynamic_cast<LBNERunManager*>(G4RunManager::GetRunManager());

 if (pRunManager->GetVerboseLevel() > 0) {
      std::cout << "LBNEAnalysis Destructor Called." << std::endl;
   }

#ifdef G4ANALYSIS_USE
  // delete things
#endif
}
//------------------------------------------------------------------------------------
LBNEAnalysis* LBNEAnalysis::getInstance()
{
  if (instance == 0) instance = new LBNEAnalysis;
  return instance;
}
//------------------------------------------------------------------------------------
G4bool LBNEAnalysis::CreateOutput()
{

  LBNERunManager *pRunManager=
    dynamic_cast<LBNERunManager*>(G4RunManager::GetRunManager());

   if (pRunManager->GetCreateOutput()) 
   {
      G4String spaces = "      ";
      std::cout << "    LBNEAnalysis::CreateOutput() - Creating output ntuple..." << std::endl; 

      
      {
	 //std::cout << spaces << "Creating G4LBNEData Ntuple..." << std::endl;
	 //return LBNEAnalysis::CreateG4LBNEDataNtp();

	 snprintf(nuNtupleFileName, 1023, "%s_%03d.root",
	   (pRunManager->GetOutputNtpFileName()).c_str(),pRunManager->GetCurrentRun()->GetRunID());   //April 29, 2015->Fixed the dk2nu extension (line 176)
	 fOutFile = new TFile(nuNtupleFileName,"RECREATE","root ntuple");                             //which was giving the error due to conflict in name.  
	 std::cerr << "Creating neutrino ntuple: " << nuNtupleFileName << std::endl;
	 //fOutTree = new TTree("nudata","g4numi Neutrino ntuple");
	 //fOutTree->Branch("data","data_t",&g4data,32000,1);
         fOutTree = new TTree("nudata","g4lbne Neutrino ntuple");
	 fOutTree->Branch("data","LBNEDataNtp_t",&fLBNEOutNtpData,32000,1);

	 if (pRunManager->GetCreateTrkPlaneOutput()) {
	   // create tree for tracking planes
	   std::cout << spaces << "Creating Tracking Plane Ntuple..." << std::endl;
	   fTrackingTree = new TTree("trackingdata", "Particles in Tracking Plane");
	   fTrackingTree->Branch("num", &fNParticles, "fNParticles/I");
	   fTrackingTree->Branch("trackID", &fTrackID, "fTrackID[fNParticles]/I]");
	   fTrackingTree->Branch("pdgCode", &fParticlePDG, "fParticlePDG[fNParticles]/I");
	   fTrackingTree->Branch("ImpWeight", &fNImpWt, "fNImpWt[fNParticles]/D");
	   fTrackingTree->Branch("positionX", &fParticleX, "fParticleX[fNParticles]/D");
	   fTrackingTree->Branch("positionY", &fParticleY, "fParticleY[fNParticles]/D");
	   fTrackingTree->Branch("positionZ", &fParticleZ, "fParticleZ[fNParticles]/D");
	   fTrackingTree->Branch("momentumX", &fParticleDX, "fParticleDX[fNParticles]/D");
	   fTrackingTree->Branch("momentumY", &fParticleDY, "fParticleDY[fNParticles]/D");
	   fTrackingTree->Branch("momentumZ", &fParticleDZ, "fParticleDZ[fNParticles]/D");
	   fTrackingTree->Branch("mass", &fParticleMass, "fParticleMass[fNParticles]/D");
	   fTrackingTree->Branch("energy", &fParticleEnergy, "fParticleEnergy[fNParticles]/D");
	 }
         if (pRunManager->GetCreateTrkPlaneH1Output()) {
	   // create tree for Horn 1 tracking planes Amit Bashyal   
	   std::cout << spaces << "Creating Horn1 Tracking Plane Ntuple..." << std::endl;
	   fHorn1TrackingTree = new TTree("H1trackingdata", "Particles in Horn 1/A Downstream Tracking Plane");
	   fHorn1TrackingTree->Branch("nH1P", &fH1NParticles, "fH1NParticles/I");
	   fHorn1TrackingTree->Branch("trackID", &fH1TrackID, "fH1TrackID/I]");
	   fHorn1TrackingTree->Branch("pdgCode", &fH1ParticlePDG, "fH1ParticlePDG/I");
	   fHorn1TrackingTree->Branch("H1ImpWeight", &fH1NImpWt, "fH1NImpWt/D");
	   fHorn1TrackingTree->Branch("H1positionX", &fH1ParticleX, "fH1ParticleX/D");
	   fHorn1TrackingTree->Branch("H1positionY", &fH1ParticleY, "fH1ParticleY/D");
	   fHorn1TrackingTree->Branch("H1positionZ", &fH1ParticleZ, "fH1ParticleZ/D");
	   fHorn1TrackingTree->Branch("H1momentumdirX", &fH1ParticleDX, "fH1ParticleDX/D");
	   fHorn1TrackingTree->Branch("H1momentumdirY", &fH1ParticleDY, "fH1ParticleDY/D");
	   fHorn1TrackingTree->Branch("H1momentumdirZ", &fH1ParticleDZ, "fH1ParticleDZ/D");
	   fHorn1TrackingTree->Branch("mass", &fH1ParticleMass, "fH1ParticleMass/D");
	   fHorn1TrackingTree->Branch("energy", &fH1ParticleEnergy, "fH1ParticleEnergy/D");
	   fHorn1TrackingTree->Branch("H1momentumX",&fH1ParticlePX,"fH1ParticlePX/D");
	   fHorn1TrackingTree->Branch("H1momentumY",&fH1ParticlePY,"fH1ParticlePY/D");
	   fHorn1TrackingTree->Branch("H1momentumZ",&fH1ParticlePZ,"fH1ParticlePZ/D");
	   fHorn1TrackingTree->Branch("H1PXPZ",&fH1ParticlePXPZ,"fH1ParticlePXPZ/D");
	   fHorn1TrackingTree->Branch("H1PYPZ",&fH1ParticlePYPZ,"fH1ParticlePYPZ/D");
           fHorn1TrackingTree->Branch("H1PProductionX",&fH1PProductionX,"fH1PProductionX/D");
           fHorn1TrackingTree->Branch("H1PProductionY",&fH1PProductionY,"fH1PProductionY/D");
           fHorn1TrackingTree->Branch("H1PProductionZ",&fH1PProductionZ,"fH1PProductionZ/D");   
	   fHorn1TrackingTree->Branch("H1PmomentumdirX",&fH1PProductionDX,"fH1PProductionDX/D");
           fHorn1TrackingTree->Branch("H1PmomentmdirY",&fH1PProductionDY,"fH1PProductionDY/D");
           fHorn1TrackingTree->Branch("H1PmomentumdirZ",&fH1PProductionDZ,"fH1PProductionDZ/D");
	   }
	   	
		
          if (pRunManager->GetCreateTrkPlaneDPOutput()) {
	  // Create Planes for Decay Pipe End Tracking Plane Amit Bashyal
	   fDPTrackingTree = new TTree("DecayPipetrackingdata", "Particles Making to the Decay Pipe");
            std::cerr << spaces << "Creating DecaypipeOutput Ntuples"<<std::endl;
	   fDPTrackingTree->Branch("DPImpWeight", &fDPNImpWt, "fDPNImpWt/D");
	   fDPTrackingTree->Branch("DPPProductionX",&fDPPProductionX,"fDPPProductionX/D");
           fDPTrackingTree->Branch("DPPProductionY",&fDPPProductionY,"fDPPProductionY/D");
           fDPTrackingTree->Branch("DPPProductionZ",&fDPPProductionZ,"fDPPProductionZ/D");
	   fDPTrackingTree->Branch("DPPtrackID", &fDPTrackID, "fDPTrackID/I]");
	   fDPTrackingTree->Branch("DPParentID", &fDPParentID, "fDPParentID/I]");
	   fDPTrackingTree->Branch("DPenergy", &fDPParticleEnergy, "fDPParticleEnergy/D");
           fDPTrackingTree->Branch("DPpositionX", &fDPParticleX, "fDPParticleX/D");
	   fDPTrackingTree->Branch("DPpositionY", &fDPParticleY, "fDPParticleY/D");
	   fDPTrackingTree->Branch("DPpositionZ", &fDPParticleZ, "fDPParticleZ/D");
	   fDPTrackingTree->Branch("DPmomentumX",&fDPParticlePX,"fDPParticlePX/D");
	   fDPTrackingTree->Branch("DPmomentumY",&fDPParticlePY,"fDPParticlePY/D");
	   fDPTrackingTree->Branch("DPmomentumZ",&fDPParticlePZ,"fDPParticlePZ/D");
	   fDPTrackingTree->Branch("DPpdgCode", &fDPParticlePDG, "fDPParticlePDG/I");
	   }
	    if (pRunManager->GetCreateTargetOutput()) {
	    std::cout<<spaces<<"Creating TargetOutPut Ntuples"<<std::endl;
	   fTargetOutputTree = new TTree("TargetOutputData", "Particles Produced in the Target");
	   fTargetOutputTree->Branch("TtrackID", &fTTrackID, "fTTrackID/I]");
	   fTargetOutputTree->Branch("TpdgCode", &fTParticlePDG, "fTParticlePDG/I");
           fTargetOutputTree->Branch("TpositionX", &fTParticleX, "fTParticleX/D");
	   fTargetOutputTree->Branch("TpositionY", &fTParticleY, "fTParticleY/D");
	   fTargetOutputTree->Branch("TpositionZ", &fTParticleZ, "fTParticleZ/D");
	   fTargetOutputTree->Branch("Tenergy", &fTParticleEnergy, "fTParticleEnergy/D");
	   fTargetOutputTree->Branch("TmomentumX",&fTParticlePX,"fTParticlePX/D");
	   fTargetOutputTree->Branch("TmomentumY",&fTParticlePY,"fTParticlePY/D");
	   fTargetOutputTree->Branch("TmomentumZ",&fTParticlePZ,"fTParticlePZ/D");   

	 }
	 
     //    fOutTree->Branch("horn2data","LBNEDataNtp_t",&fLBNEOutNtpData,32000,1);
	 if  (pRunManager->GetCreateTrkPlaneH2Output()) {
	   // create tree for Horn 2 tracking planes
	   std::cout << spaces << "Creating Horn2 Tracking Plane Ntuple..." << std::endl;
	   fHorn2TrackingTree = new TTree("H2trackingdata", "Particles in Horn 2/B Downstream Tracking Plane");
	   fHorn2TrackingTree->Branch("nH2P", &fH2NParticles, "fH2NParticles/I");
	   fHorn2TrackingTree->Branch("trackID", &fH2TrackID, "fH2TrackID/I]");
	   fHorn2TrackingTree->Branch("pdgCode", &fH2ParticlePDG, "fH2ParticlePDG/I");
	   fHorn2TrackingTree->Branch("H2ImpWeight", &fH2NImpWt, "fH2NImpWt/D");
	   fHorn2TrackingTree->Branch("H2positionX", &fH2ParticleX, "fH2ParticleX/D");
	   fHorn2TrackingTree->Branch("H2positionY", &fH2ParticleY, "fH2ParticleY/D");
	   fHorn2TrackingTree->Branch("H2positionZ", &fH2ParticleZ, "fH2ParticleZ/D");
	   fHorn2TrackingTree->Branch("H2momentumdirX", &fH2ParticleDX, "fH2ParticleDX/D");
	   fHorn2TrackingTree->Branch("H2momentumdirY", &fH2ParticleDY, "fH2ParticleDY/D");
	   fHorn2TrackingTree->Branch("H2momentumdirZ", &fH2ParticleDZ, "fH2ParticleDZ/D");
	   fHorn2TrackingTree->Branch("mass", &fH2ParticleMass, "fH2ParticleMass/D");
	   fHorn2TrackingTree->Branch("energy", &fH2ParticleEnergy, "fH2ParticleEnergy/D");
	   fHorn2TrackingTree->Branch("H2momentumX",&fH2ParticlePX,"fH2ParticlePX/D");
	   fHorn2TrackingTree->Branch("H2momentumY",&fH2ParticlePY,"fH2ParticlePY/D");
	   fHorn2TrackingTree->Branch("H2momentumZ",&fH2ParticlePZ,"fH2ParticlePZ/D");
           fHorn2TrackingTree->Branch("H2PXPZ",&fH2ParticlePXPZ,"fH2ParticlePXPZ/D");
	   fHorn2TrackingTree->Branch("H2PYPZ",&fH2ParticlePYPZ,"fH2ParticlePYPZ/D");
	   fHorn2TrackingTree->Branch("H2PProductionX",&fH2PProductionX,"fH2PProductionX/D");
           fHorn2TrackingTree->Branch("H2PProductionY",&fH2PProductionY,"fH2PProductionY/D");
           fHorn2TrackingTree->Branch("H2PProductionZ",&fH2PProductionZ,"fH2PProductionZ/D");
	   fHorn2TrackingTree->Branch("H2PmomentumdirX",&fH2PProductionDX,"fH2PProductionDX/D");
           fHorn2TrackingTree->Branch("H2PmomentumdirY",&fH2PProductionDY,"fH2PProductionDY/D");
           fHorn2TrackingTree->Branch("H2PmomentumdirZ",&fH2PProductionDZ,"fH2PProductionDZ/D");
           fHorn2TrackingTree->Branch("H2CNProcess",&fH2CNProcess,"fH2CNProcess/I");

	 }

       

	 return true;
	 
      }
      
      return false;
      
   }
   
   return false;
   
   
}
// Clone from the above, but for Dk2Nu type of output 

G4bool LBNEAnalysis::CreateDk2NuOutput()
{

  LBNERunManager *pRunManager=
    dynamic_cast<LBNERunManager*>(G4RunManager::GetRunManager());

   if (pRunManager->GetCreateDk2NuOutput()) 
   {
      G4String spaces = "      ";
      std::cout << "    LBNEAnalysis::CreateOutput() - Creating output ntuple..." << std::endl; 

      
      {
	 //std::cout << spaces << "Creating G4LBNEData Ntuple..." << std::endl;
	 //return LBNEAnalysis::CreateG4LBNEDataNtp();

         pRunManager = dynamic_cast<LBNERunManager*>(G4RunManager::GetRunManager());
         fDk2Nu  = new bsim::Dk2Nu;
	 fDk2Nu->jobindx = 0; // added to initialize
         fDkMeta = new bsim::DkMeta;
	 snprintf(nuNtupleFileName, 1023, "%s_%05d.dk2nu.root",
	   (pRunManager->GetOutputDk2NuFileName()).c_str(),pRunManager->GetCurrentRun()->GetRunID());
	 fOutFileDk2Nu = new TFile(nuNtupleFileName,"RECREATE","root ntuple");
	 std::cerr << "Creating neutrino ntuple, Dk2Nu : " << nuNtupleFileName << std::endl;
//	 std::cout << "Creating neutrino ntuple, Dk2Nu : " << nuNtupleFileName << std::endl;
	 
         fOutTreeDk2Nu = new TTree("dk2nuTree", "g4lbne neutrino ntuple, dk2Nu format");
         fOutTreeDk2Nu->Branch("dk2nu", "bsim::Dk2Nu", &fDk2Nu, 32000, 99);
         fOutTreeDk2NuMeta  = new TTree("dkmetaTree", "g4lbne neutrino ntuple, dk2Nu format, metadata");
         fOutTreeDk2NuMeta->Branch("dkmeta", "bsim::DkMeta", &fDkMeta, 32000,99);
	
	 std::vector<ComponentSpec> components=dynamic_cast<const LBNFDetectorConstruction*>(pRunManager->GetUserDetectorConstruction())->GetComponentSpecs();
	 for ( auto spec : components) {
	   if (spec.typeName=="TrackingVolume") {
	     if (spec.instanceName.find("HornA")!=std::string::npos) pRunManager->SetCreateTrkPlaneH1Output(true);
	     else if (spec.instanceName.find("HornB")!=std::string::npos) pRunManager->SetCreateTrkPlaneH2Output(true);
	     else if (spec.instanceName.find("HornC")!=std::string::npos) pRunManager->SetCreateTrkPlaneH3Output(true);
	     else if (spec.instanceName.find("DP")!=std::string::npos) pRunManager->SetCreateTrkPlaneDPOutput(true);
	   }
	 }

	 if  (pRunManager->GetCreateTrkPlanePreTargetOutput()) {
           // Create PreTarget back-scattered particles & for Be wires tracking plane data in separate tree 20210924 -Pierce Weatherly
	   std::cout << spaces << "Creating PreTarget Tracking Plane dk2nu Ntuple for back-scattered particles & for Be wires..." << std::endl;
           fPreTargetTrackingTree = new TTree("PreTargetTrackingData", "Particles in PreTarget Tracking Plane for back-scattered particles & for Be wires");
	   fPreTargetNParticles=0;
	   fPreTargetTrackingTree->Branch("run", &fCurrent_job, "run/I");  // Job/Run ID Number
	   fPreTargetTrackingTree->Branch("potnum", &fCurrent_potnum, "potnum/I");  // PoT ID Number
           fPreTargetTrackingTree->Branch("trackID", &fPreTargetTrackID, "PreTargetTrackID/I"); // geant4 track id of the particle passing through (the unique ID number of the simulated proton from the beam).
           fPreTargetTrackingTree->Branch("nP", &fPreTargetNParticles, "PreTargetNParticle/I");	// order in which the particle in question was added to the ntuple
           fPreTargetTrackingTree->Branch("pdgCode", &fPreTargetParticlePDG, "PreTargetParticlePDG/I"); // pdg ID of the particle in question
           fPreTargetTrackingTree->Branch("ImpWeight", &fPreTargetNImpWt, "PreTargetNImpWt/D"); // importance weight of event (all distributions must be weighted with this value)
           fPreTargetTrackingTree->Branch("positionX", &fPreTargetParticleX, "PreTargetParticlePosX/D"); // position where particle entered tracking plane [cm]. MCZero is origin and z axis runs along beamline
           fPreTargetTrackingTree->Branch("positionY", &fPreTargetParticleY, "PreTargetParticlePosY/D"); // position where particle entered tracking plane [cm]. MCZero is origin and z axis runs along beamline
           fPreTargetTrackingTree->Branch("positionZ", &fPreTargetParticleZ, "PreTargetParticlePosZ/D"); // position where particle entered tracking plane [cm]. MCZero is origin and z axis runs along beamline
           fPreTargetTrackingTree->Branch("momentumdirX", &fPreTargetParticleDX, "PreTargetParticleMomDirX/D"); // direction of particle's momentum when it entered the tracking plane
           fPreTargetTrackingTree->Branch("momentumdirY", &fPreTargetParticleDY, "PreTargetParticleDMomDirY/D"); // direction of particle's momentum when it entered the tracking plane
           fPreTargetTrackingTree->Branch("momentumdirZ", &fPreTargetParticleDZ, "PreTargetParticleMomDirZ/D"); // direction of particle's momentum when it entered the tracking plane
           fPreTargetTrackingTree->Branch("mass", &fPreTargetParticleMass, "PreTargetParticleMass/D");	// mass of particle [MeV]
           fPreTargetTrackingTree->Branch("energy", &fPreTargetParticleEnergy, "PreTargetParticleEnergy/D");	// energy of particle [GeV]
           fPreTargetTrackingTree->Branch("momentumX",&fPreTargetParticlePX,"PreTargetParticleMomX/D");	// momentum of particle [GeV]
           fPreTargetTrackingTree->Branch("momentumY",&fPreTargetParticlePY,"PreTargetParticleMomY/D"); // momentum of particle [GeV]
           fPreTargetTrackingTree->Branch("momentumZ",&fPreTargetParticlePZ,"PreTargetParticleMomZ/D"); // momentum of particle [GeV]
           fPreTargetTrackingTree->Branch("PXPZ",&fPreTargetParticlePXPZ,"PreTargetParticleMomXbyMomZ/D"); // x momentum / z momentum
           fPreTargetTrackingTree->Branch("PYPZ",&fPreTargetParticlePYPZ,"PreTargetParticleMomYbyMomZ/D"); // y momentum / z momentum
           fPreTargetTrackingTree->Branch("PProductionX",&fPreTargetPProductionX,"PreTargetParentProductionPosX/D"); // parent production location [cm]
           fPreTargetTrackingTree->Branch("PProductionY",&fPreTargetPProductionY,"PreTargetParentProductionPosY/D"); // parent production location [cm]
           fPreTargetTrackingTree->Branch("PProductionZ",&fPreTargetPProductionZ,"PreTargetParentProductionPozZ/D"); // parent production location [cm]
           fPreTargetTrackingTree->Branch("PmomentumdirX",&fPreTargetPProductionDX,"PreTargetParentProductionMomDirX/D"); // parent momentum direction at production [GeV]
           fPreTargetTrackingTree->Branch("PmomentumdirY",&fPreTargetPProductionDY,"PreTargetParentProductionMomDirY/D"); // parent momentum direction at production [GeV]
           fPreTargetTrackingTree->Branch("PmomentumdirZ",&fPreTargetPProductionDZ,"PreTargetParentProductionMomDirZ/D"); // parent momentum direction at production [GeV]
           fPreTargetTrackingTree->Branch("CProcessIDNum",&fPreTargetCNProcess,"PreTargetCreationProcessIDNum/I");  // ID number of creation process, defined in ...
	   fPreTargetTrackingTree->Branch("CProcessName",fPreTargetCProcessName,"PreTargetCreationProcessName[30]/C"); // save the name of the Creation process
           fPreTargetTrackingTree->Branch("IsIncidentBeamProton",&fIsIncidentBeamProton,"IsIncidentBeamProton/O"); // If true, will be an incident proton from the beam, otherwise, backscatter or previous CNProcess
         }

	 if (pRunManager->GetCreateTrkPlaneH1Output()) {
           // Create Horn1 Tracking plane data in separate tree - Sudeshna Ganguly July 2021
                                    
	   std::cout << spaces << "Creating Horn1 Tracking Plane dk2nu Ntuple..." << std::endl;
           fHorn1TrackingTree = new TTree("Horn1TrackingData", "Particles in Horn 1/A Downstream Tracking Plane");
	   fH1NParticles=0;
	   fHorn1TrackingTree->Branch("run", &fCurrent_job, "run/I");  // Job/Run ID Number
	   fHorn1TrackingTree->Branch("potnum", &fCurrent_potnum, "potnum/I");  // PoT ID Number
           fHorn1TrackingTree->Branch("trackID", &fH1TrackID, "H1TrackID/I"); // geant4 track id of the particle passing through (the unique ID number of the simulated proton from the beam).
           fHorn1TrackingTree->Branch("nP", &fH1NParticles, "H1NParticle/I");	// order in which the particle in question was added to the ntuple
           fHorn1TrackingTree->Branch("pdgCode", &fH1ParticlePDG, "H1ParticlePDG/I"); // pdg ID of the particle in question
           fHorn1TrackingTree->Branch("ImpWeight", &fH1NImpWt, "H1NImpWt/D"); // importance weight of event (all distributions must be weighted with this value)
           fHorn1TrackingTree->Branch("positionX", &fH1ParticleX, "H1ParticlePosX/D"); // position where particle entered tracking plane [cm]. MCZero is origin and z axis runs along beamline
           fHorn1TrackingTree->Branch("positionY", &fH1ParticleY, "H1ParticlePosY/D"); // position where particle entered tracking plane [cm]. MCZero is origin and z axis runs along beamline
           fHorn1TrackingTree->Branch("positionZ", &fH1ParticleZ, "H1ParticlePosZ/D"); // position where particle entered tracking plane [cm]. MCZero is origin and z axis runs along beamline
           fHorn1TrackingTree->Branch("momentumdirX", &fH1ParticleDX, "H1ParticleMomDirX/D"); // direction of particle's momentum when it entered the tracking plane
           fHorn1TrackingTree->Branch("momentumdirY", &fH1ParticleDY, "H1ParticleDMomDirY/D"); // direction of particle's momentum when it entered the tracking plane
           fHorn1TrackingTree->Branch("momentumdirZ", &fH1ParticleDZ, "H1ParticleMomDirZ/D"); // direction of particle's momentum when it entered the tracking plane
           fHorn1TrackingTree->Branch("mass", &fH1ParticleMass, "H1ParticleMass/D");	// mass of particle [MeV]
           fHorn1TrackingTree->Branch("energy", &fH1ParticleEnergy, "H1ParticleEnergy/D");	// energy of particle [GeV]
           fHorn1TrackingTree->Branch("momentumX",&fH1ParticlePX,"H1ParticleMomX/D");	// momentum of particle [GeV]
           fHorn1TrackingTree->Branch("momentumY",&fH1ParticlePY,"H1ParticleMomY/D"); // momentum of particle [GeV]
           fHorn1TrackingTree->Branch("momentumZ",&fH1ParticlePZ,"H1ParticleMomZ/D"); // momentum of particle [GeV]
           fHorn1TrackingTree->Branch("PXPZ",&fH1ParticlePXPZ,"H1ParticleMomXbyMomZ/D"); // x momentum / z momentum
           fHorn1TrackingTree->Branch("PYPZ",&fH1ParticlePYPZ,"H1ParticleMomYbyMomZ/D"); // y momentum / z momentum
           fHorn1TrackingTree->Branch("PProductionX",&fH1PProductionX,"H1ParentProductionPosX/D"); // parent production location [cm]
           fHorn1TrackingTree->Branch("PProductionY",&fH1PProductionY,"H1ParentProductionPosY/D"); // parent production location [cm]
           fHorn1TrackingTree->Branch("PProductionZ",&fH1PProductionZ,"H1ParentProductionPozZ/D"); // parent production location [cm]
           fHorn1TrackingTree->Branch("PmomentumdirX",&fH1PProductionDX,"H1ParentProductionMomDirX/D"); // parent momentum direction at production [GeV]
           fHorn1TrackingTree->Branch("PmomentumdirY",&fH1PProductionDY,"H1ParentProductionMomDirY/D"); // parent momentum direction at production [GeV]
           fHorn1TrackingTree->Branch("PmomentumdirZ",&fH1PProductionDZ,"H1ParentProductionMomDirZ/D"); // parent momentum direction at production [GeV]
           fHorn1TrackingTree->Branch("CProcessIDNum",&fH1CNProcess,"H1CreationProcessIDNum/I");  // ID number of creation process, defined in ...
	 }


	 if  (pRunManager->GetCreateTrkPlaneH2Output()) {
           // Create Horn2 Tracking plane data in separate tree - Sudeshna Ganguly July 2021                                                                                                                    
	   std::cout << spaces << "Creating Horn2 Tracking Plane dk2nu Ntuple..." << std::endl;
           fHorn2TrackingTree = new TTree("Horn2TrackingData", "Particles in Horn 2/B Downstream Tracking Plane");
	   fH2NParticles=0;
	   fHorn2TrackingTree->Branch("run", &fCurrent_job, "run/I");  // Job/Run ID Number
	   fHorn2TrackingTree->Branch("potnum", &fCurrent_potnum, "potnum/I");  // PoT ID Number
           fHorn2TrackingTree->Branch("trackID", &fH2TrackID, "H2TrackID/I"); // geant4 track id of the particle passing through (the unique ID number of the simulated proton from the beam).
           fHorn2TrackingTree->Branch("nP", &fH2NParticles, "H2NParticle/I");	// order in which the particle in question was added to the ntuple
           fHorn2TrackingTree->Branch("pdgCode", &fH2ParticlePDG, "H2ParticlePDG/I"); // pdg ID of the particle in question
           fHorn2TrackingTree->Branch("ImpWeight", &fH2NImpWt, "H2NImpWt/D"); // importance weight of event (all distributions must be weighted with this value)
           fHorn2TrackingTree->Branch("positionX", &fH2ParticleX, "H2ParticlePosX/D"); // position where particle entered tracking plane [cm]. MCZero is origin and z axis runs along beamline
           fHorn2TrackingTree->Branch("positionY", &fH2ParticleY, "H2ParticlePosY/D"); // position where particle entered tracking plane [cm]. MCZero is origin and z axis runs along beamline
           fHorn2TrackingTree->Branch("positionZ", &fH2ParticleZ, "H2ParticlePosZ/D"); // position where particle entered tracking plane [cm]. MCZero is origin and z axis runs along beamline
           fHorn2TrackingTree->Branch("momentumdirX", &fH2ParticleDX, "H2ParticleMomDirX/D"); // direction of particle's momentum when it entered the tracking plane
           fHorn2TrackingTree->Branch("momentumdirY", &fH2ParticleDY, "H2ParticleDMomDirY/D"); // direction of particle's momentum when it entered the tracking plane
           fHorn2TrackingTree->Branch("momentumdirZ", &fH2ParticleDZ, "H2ParticleMomDirZ/D"); // direction of particle's momentum when it entered the tracking plane
           fHorn2TrackingTree->Branch("mass", &fH2ParticleMass, "H2ParticleMass/D");	// mass of particle [MeV]
           fHorn2TrackingTree->Branch("energy", &fH2ParticleEnergy, "H2ParticleEnergy/D");	// energy of particle [GeV]
           fHorn2TrackingTree->Branch("momentumX",&fH2ParticlePX,"H2ParticleMomX/D");	// momentum of particle [GeV]
           fHorn2TrackingTree->Branch("momentumY",&fH2ParticlePY,"H2ParticleMomY/D"); // momentum of particle [GeV]
           fHorn2TrackingTree->Branch("momentumZ",&fH2ParticlePZ,"H2ParticleMomZ/D"); // momentum of particle [GeV]
           fHorn2TrackingTree->Branch("PXPZ",&fH2ParticlePXPZ,"H2ParticleMomXbyMomZ/D"); // x momentum / z momentum
           fHorn2TrackingTree->Branch("PYPZ",&fH2ParticlePYPZ,"H2ParticleMomYbyMomZ/D"); // y momentum / z momentum
           fHorn2TrackingTree->Branch("PProductionX",&fH2PProductionX,"H2ParentProductionPosX/D"); // parent production location [cm]
           fHorn2TrackingTree->Branch("PProductionY",&fH2PProductionY,"H2ParentProductionPosY/D"); // parent production location [cm]
           fHorn2TrackingTree->Branch("PProductionZ",&fH2PProductionZ,"H2ParentProductionPozZ/D"); // parent production location [cm]
           fHorn2TrackingTree->Branch("PmomentumdirX",&fH2PProductionDX,"H2ParentProductionMomDirX/D"); // parent momentum direction at production [GeV]
           fHorn2TrackingTree->Branch("PmomentumdirY",&fH2PProductionDY,"H2ParentProductionMomDirY/D"); // parent momentum direction at production [GeV]
           fHorn2TrackingTree->Branch("PmomentumdirZ",&fH2PProductionDZ,"H2ParentProductionMomDirZ/D"); // parent momentum direction at production [GeV]
           fHorn2TrackingTree->Branch("CProcessIDNum",&fH2CNProcess,"H2CreationProcessIDNum/I");  // ID number of creation process, defined in ...
         }


	 if  (pRunManager->GetCreateTrkPlaneH3Output()) {
           // Create Horn3 Tracking plane data in separate tree - Sudeshna Ganguly July 2021                                                                                                                     
	   std::cout << spaces << "Creating Horn3 Tracking Plane dk2nu Ntuple..." << std::endl;
           fHorn3TrackingTree = new TTree("Horn3TrackingData", "Particles in Horn 3/C Downstream Tracking Plane");
	   fH3NParticles=0;
	   fHorn3TrackingTree->Branch("run", &fCurrent_job, "run/I");  // Job/Run ID Number
	   fHorn3TrackingTree->Branch("potnum", &fCurrent_potnum, "potnum/I");  // PoT ID Number
           fHorn3TrackingTree->Branch("trackID", &fH3TrackID, "H3TrackID/I"); // geant4 track id of the particle passing through (the unique ID number of the simulated proton from the beam).
           fHorn3TrackingTree->Branch("nP", &fH3NParticles, "H3NParticle/I");	// order in which the particle in question was added to the ntuple
           fHorn3TrackingTree->Branch("pdgCode", &fH3ParticlePDG, "H3ParticlePDG/I"); // pdg ID of the particle in question
           fHorn3TrackingTree->Branch("ImpWeight", &fH3NImpWt, "H3NImpWt/D"); // importance weight of event (all distributions must be weighted with this value)
           fHorn3TrackingTree->Branch("positionX", &fH3ParticleX, "H3ParticlePosX/D"); // position where particle entered tracking plane [cm]. MCZero is origin and z axis runs along beamline
           fHorn3TrackingTree->Branch("positionY", &fH3ParticleY, "H3ParticlePosY/D"); // position where particle entered tracking plane [cm]. MCZero is origin and z axis runs along beamline
           fHorn3TrackingTree->Branch("positionZ", &fH3ParticleZ, "H3ParticlePosZ/D"); // position where particle entered tracking plane [cm]. MCZero is origin and z axis runs along beamline
           fHorn3TrackingTree->Branch("momentumdirX", &fH3ParticleDX, "H3ParticleMomDirX/D"); // direction of particle's momentum when it entered the tracking plane
           fHorn3TrackingTree->Branch("momentumdirY", &fH3ParticleDY, "H3ParticleDMomDirY/D"); // direction of particle's momentum when it entered the tracking plane
           fHorn3TrackingTree->Branch("momentumdirZ", &fH3ParticleDZ, "H3ParticleMomDirZ/D"); // direction of particle's momentum when it entered the tracking plane
           fHorn3TrackingTree->Branch("mass", &fH3ParticleMass, "H3ParticleMass/D");	// mass of particle [MeV]
           fHorn3TrackingTree->Branch("energy", &fH3ParticleEnergy, "H3ParticleEnergy/D");	// energy of particle [GeV]
           fHorn3TrackingTree->Branch("momentumX",&fH3ParticlePX,"H3ParticleMomX/D");	// momentum of particle [GeV]
           fHorn3TrackingTree->Branch("momentumY",&fH3ParticlePY,"H3ParticleMomY/D"); // momentum of particle [GeV]
           fHorn3TrackingTree->Branch("momentumZ",&fH3ParticlePZ,"H3ParticleMomZ/D"); // momentum of particle [GeV]
           fHorn3TrackingTree->Branch("PXPZ",&fH3ParticlePXPZ,"H3ParticleMomXbyMomZ/D"); // x momentum / z momentum
           fHorn3TrackingTree->Branch("PYPZ",&fH3ParticlePYPZ,"H3ParticleMomYbyMomZ/D"); // y momentum / z momentum
           fHorn3TrackingTree->Branch("PProductionX",&fH3PProductionX,"H3ParentProductionPosX/D"); // parent production location [cm]
           fHorn3TrackingTree->Branch("PProductionY",&fH3PProductionY,"H3ParentProductionPosY/D"); // parent production location [cm]
           fHorn3TrackingTree->Branch("PProductionZ",&fH3PProductionZ,"H3ParentProductionPozZ/D"); // parent production location [cm]
           fHorn3TrackingTree->Branch("PmomentumdirX",&fH3PProductionDX,"H3ParentProductionMomDirX/D"); // parent momentum direction at production [GeV]
           fHorn3TrackingTree->Branch("PmomentumdirY",&fH3PProductionDY,"H3ParentProductionMomDirY/D"); // parent momentum direction at production [GeV]
           fHorn3TrackingTree->Branch("PmomentumdirZ",&fH3PProductionDZ,"H3ParentProductionMomDirZ/D"); // parent momentum direction at production [GeV]
           fHorn3TrackingTree->Branch("CProcessIDNum",&fH3CNProcess,"H3CreationProcessIDNum/I");  // ID number of creation process, defined in ...

         }

	 if (pRunManager->GetCreateTrkPlaneDPOutput()) {
	   // Create Planes for Decay Pipe End Tracking Plane in separate tree - Sudeshna Ganguly July 2021                                                                                                 
	   std::cout << spaces << "Creating DecayPipe Tracking Plane dk2nu Ntuple..." << std::endl;
           fDPTrackingTree = new TTree("DecayPipeTrackingData", "Particles Making it to the Decay Pipe");
	   fDPNParticles=0;
	   fDPTrackingTree->Branch("run", &fCurrent_job, "run/I");  // Job/Run ID Number
	   fDPTrackingTree->Branch("potnum", &fCurrent_potnum, "potnum/I");  // PoT ID Number
           fDPTrackingTree->Branch("trackID", &fDPTrackID, "DPTrackID/I"); // geant4 track id of the particle passing through (the unique ID number of the simulated proton from the beam).
           fDPTrackingTree->Branch("nP", &fDPNParticles, "DPNParticle/I");	// order in which the particle in question was added to the ntuple
           fDPTrackingTree->Branch("pdgCode", &fDPParticlePDG, "DPParticlePDG/I"); // pdg ID of the particle in question
           fDPTrackingTree->Branch("ImpWeight", &fDPNImpWt, "DPNImpWt/D"); // importance weight of event (all distributions must be weighted with this value)
           fDPTrackingTree->Branch("positionX", &fDPParticleX, "DPParticlePosX/D"); // position where particle entered tracking plane [cm]. MCZero is origin and z axis runs along beamline
           fDPTrackingTree->Branch("positionY", &fDPParticleY, "DPParticlePosY/D"); // position where particle entered tracking plane [cm]. MCZero is origin and z axis runs along beamline
           fDPTrackingTree->Branch("positionZ", &fDPParticleZ, "DPParticlePosZ/D"); // position where particle entered tracking plane [cm]. MCZero is origin and z axis runs along beamline
           fDPTrackingTree->Branch("momentumdirX", &fDPParticleDX, "DPParticleMomDirX/D"); // direction of particle's momentum when it entered the tracking plane
           fDPTrackingTree->Branch("momentumdirY", &fDPParticleDY, "DPParticleDMomDirY/D"); // direction of particle's momentum when it entered the tracking plane
           fDPTrackingTree->Branch("momentumdirZ", &fDPParticleDZ, "DPParticleMomDirZ/D"); // direction of particle's momentum when it entered the tracking plane
           fDPTrackingTree->Branch("mass", &fDPParticleMass, "DPParticleMass/D");	// mass of particle [MeV]
           fDPTrackingTree->Branch("energy", &fDPParticleEnergy, "DPParticleEnergy/D");	// energy of particle [GeV]
           fDPTrackingTree->Branch("momentumX",&fDPParticlePX,"DPParticleMomX/D");	// momentum of particle [GeV]
           fDPTrackingTree->Branch("momentumY",&fDPParticlePY,"DPParticleMomY/D"); // momentum of particle [GeV]
           fDPTrackingTree->Branch("momentumZ",&fDPParticlePZ,"DPParticleMomZ/D"); // momentum of particle [GeV]
           fDPTrackingTree->Branch("PXPZ",&fDPParticlePXPZ,"DPParticleMomXbyMomZ/D"); // x momentum / z momentum
           fDPTrackingTree->Branch("PYPZ",&fDPParticlePYPZ,"DPParticleMomYbyMomZ/D"); // y momentum / z momentum
           fDPTrackingTree->Branch("PProductionX",&fDPPProductionX,"DPParentProductionPosX/D"); // parent production location [cm]
           fDPTrackingTree->Branch("PProductionY",&fDPPProductionY,"DPParentProductionPosY/D"); // parent production location [cm]
           fDPTrackingTree->Branch("PProductionZ",&fDPPProductionZ,"DPParentProductionPozZ/D"); // parent production location [cm]
           fDPTrackingTree->Branch("PmomentumdirX",&fDPPProductionDX,"DPParentProductionMomDirX/D"); // parent momentum direction at production [GeV]
           fDPTrackingTree->Branch("PmomentumdirY",&fDPPProductionDY,"DPParentProductionMomDirY/D"); // parent momentum direction at production [GeV]
           fDPTrackingTree->Branch("PmomentumdirZ",&fDPPProductionDZ,"DPParentProductionMomDirZ/D"); // parent momentum direction at production [GeV]
           fDPTrackingTree->Branch("CProcessIDNum",&fDPCNProcess,"DPCreationProcessIDNum/I");  // ID number of creation process, defined in ...
	 }


	 if  (pRunManager->GetCreateTrkPlaneHaDeSOutput()) {
           // Create HaDeS Hadron Monitor Tracking plane data in separate tree 20210703 -Pierce Weatherly
	   std::cout << spaces << "Creating HaDeS Hadron Monitor Tracking Plane Ntuple..." << std::endl;
           fHaDeSTrackingTree = new TTree("HaDeSTrackingData", "Particles in HaDeS Hadron Monitor Tracking Plane");
	   fHaDeSNParticles=0;
	   fHaDeSTrackingTree->Branch("run", &fCurrent_job, "run/I");  // Job/Run ID Number
	   fHaDeSTrackingTree->Branch("potnum", &fCurrent_potnum, "potnum/I");  // PoT ID Number
           fHaDeSTrackingTree->Branch("trackID", &fHaDeSTrackID, "HaDeSTrackID/I"); // geant4 track id of the particle passing through (the unique ID number of the simulated proton from the beam).
           fHaDeSTrackingTree->Branch("nP", &fHaDeSNParticles, "HaDeSNParticle/I");	// order in which the particle in question was added to the ntuple
           fHaDeSTrackingTree->Branch("pdgCode", &fHaDeSParticlePDG, "HaDeSParticlePDG/I"); // pdg ID of the particle in question
           fHaDeSTrackingTree->Branch("ImpWeight", &fHaDeSNImpWt, "HaDeSNImpWt/D"); // importance weight of event (all distributions must be weighted with this value)
           fHaDeSTrackingTree->Branch("positionX", &fHaDeSParticleX, "HaDeSParticlePosX/D"); // position where particle entered tracking plane [cm]. MCZero is origin and z axis runs along beamline
           fHaDeSTrackingTree->Branch("positionY", &fHaDeSParticleY, "HaDeSParticlePosY/D"); // position where particle entered tracking plane [cm]. MCZero is origin and z axis runs along beamline
           fHaDeSTrackingTree->Branch("positionZ", &fHaDeSParticleZ, "HaDeSParticlePosZ/D"); // position where particle entered tracking plane [cm]. MCZero is origin and z axis runs along beamline
           fHaDeSTrackingTree->Branch("momentumdirX", &fHaDeSParticleDX, "HaDeSParticleMomDirX/D"); // direction of particle's momentum when it entered the tracking plane
           fHaDeSTrackingTree->Branch("momentumdirY", &fHaDeSParticleDY, "HaDeSParticleDMomDirY/D"); // direction of particle's momentum when it entered the tracking plane
           fHaDeSTrackingTree->Branch("momentumdirZ", &fHaDeSParticleDZ, "HaDeSParticleMomDirZ/D"); // direction of particle's momentum when it entered the tracking plane
           fHaDeSTrackingTree->Branch("mass", &fHaDeSParticleMass, "HaDeSParticleMass/D");	// mass of particle [MeV]
           fHaDeSTrackingTree->Branch("energy", &fHaDeSParticleEnergy, "HaDeSParticleEnergy/D");	// energy of particle [GeV]
           fHaDeSTrackingTree->Branch("momentumX",&fHaDeSParticlePX,"HaDeSParticleMomX/D");	// momentum of particle [GeV]
           fHaDeSTrackingTree->Branch("momentumY",&fHaDeSParticlePY,"HaDeSParticleMomY/D"); // momentum of particle [GeV]
           fHaDeSTrackingTree->Branch("momentumZ",&fHaDeSParticlePZ,"HaDeSParticleMomZ/D"); // momentum of particle [GeV]
           fHaDeSTrackingTree->Branch("PXPZ",&fHaDeSParticlePXPZ,"HaDeSParticleMomXbyMomZ/D"); // x momentum / z momentum
           fHaDeSTrackingTree->Branch("PYPZ",&fHaDeSParticlePYPZ,"HaDeSParticleMomYbyMomZ/D"); // y momentum / z momentum
           fHaDeSTrackingTree->Branch("PProductionX",&fHaDeSPProductionX,"HaDeSParentProductionPosX/D"); // parent production location [cm]
           fHaDeSTrackingTree->Branch("PProductionY",&fHaDeSPProductionY,"HaDeSParentProductionPosY/D"); // parent production location [cm]
           fHaDeSTrackingTree->Branch("PProductionZ",&fHaDeSPProductionZ,"HaDeSParentProductionPozZ/D"); // parent production location [cm]
           fHaDeSTrackingTree->Branch("PmomentumdirX",&fHaDeSPProductionDX,"HaDeSParentProductionMomDirX/D"); // parent momentum direction at production [GeV]
           fHaDeSTrackingTree->Branch("PmomentumdirY",&fHaDeSPProductionDY,"HaDeSParentProductionMomDirY/D"); // parent momentum direction at production [GeV]
           fHaDeSTrackingTree->Branch("PmomentumdirZ",&fHaDeSPProductionDZ,"HaDeSParentProductionMomDirZ/D"); // parent momentum direction at production [GeV]
           fHaDeSTrackingTree->Branch("ParMass",&fHaDeSParentMass,"HaDeSParentMass/D"); // parent mass at production point [MeV]
           fHaDeSTrackingTree->Branch("CProcessIDNum",&fHaDeSCNProcess,"HaDeSCreationProcessIDNum/I");  // ID number of creation process, defined in ...
         }

         //output muon alcove data in separate tree - T. Rehak Dec 2019
     if (pRunManager->GetCreateAlcoveTrackingOutput()){
           std::cout << spaces << "Creating Absorber Muon Alcove Tracking Plane Ntuple..." << std::endl;
           fAlcoveTrackingTree = new TTree("AlcoveTracks","Alcove Tracking");            
           fAlcoveTrackingTree->Branch("run",&fMuRunNo,"run/I"); // Job/Run ID Number
           fAlcoveTrackingTree->Branch("event",&fMuEvtNo,"event/I"); // PoT ID Number
           fAlcoveTrackingTree->Branch("np",&fMuNParticles,"np/I"); // order in which the particle in question was added to the ntuple
           fAlcoveTrackingTree->Branch("ID",&fMuTrackID,"ID[np][3]/I"); // geant4 track id of the particle passing through (the unique ID number of the simulated proton from the beam).
           fAlcoveTrackingTree->Branch("alcoveBool",&fMuAlcoveBool,"alcoveBool[np][3]/O"); // was type b, but root uses letter O for boolean. For each particle instance, is true if it hit alcove 1, 2, 3.
           fAlcoveTrackingTree->Branch("ParID",&fMuParentID,"ParID[np][3]/I"); // parent track id of the particle passing through
           fAlcoveTrackingTree->Branch("PDG",&fMuPDG,"PDG[np][3]/I");
           fAlcoveTrackingTree->Branch("impwt",&fMuNimpWt,"impwt[np][3]/D");
           fAlcoveTrackingTree->Branch("x",&fMuX,"x[np][3]/D");
           fAlcoveTrackingTree->Branch("y",&fMuY,"y[np][3]/D");
           fAlcoveTrackingTree->Branch("z",&fMuZ,"z[np][3]/D");
           fAlcoveTrackingTree->Branch("startx",&fMuStartX,"startx[np][3]/D");
           fAlcoveTrackingTree->Branch("starty",&fMuStartY,"starty[np][3]/D");
           fAlcoveTrackingTree->Branch("startz",&fMuStartZ,"startz[np][3]/D");
           fAlcoveTrackingTree->Branch("startPxDir",&fMuStartPxDir,"startPxDir[np][3]/D"); //Added by Chinmay Murthy 10 February 2025
           fAlcoveTrackingTree->Branch("startPyDir",&fMuStartPyDir,"startPyDir[np][3]/D"); //Added by Chinmay Murthy 10 February 2025
           fAlcoveTrackingTree->Branch("startPzDir",&fMuStartPzDir,"startPzDir[np][3]/D"); //Added by Chinmay Murthy 10 February 2025
           fAlcoveTrackingTree->Branch("startE",&fMuStartE,"startE[np][3]/D");
           fAlcoveTrackingTree->Branch("px",&fMuPX,"px[np][3]/D");
           fAlcoveTrackingTree->Branch("py",&fMuPY,"py[np][3]/D");
           fAlcoveTrackingTree->Branch("pz",&fMuPZ,"pz[np][3]/D");
           fAlcoveTrackingTree->Branch("m",&fMuMass,"m[np][3]/D");
           fAlcoveTrackingTree->Branch("E",&fMuEnergy,"E[np][3]/D");
           fAlcoveTrackingTree->Branch("dEdx",&fMudEdx,"dEdx[np][3]/D");
           fAlcoveTrackingTree->Branch("dEdx_ion",&fMudEdx_ion,"dEdx_ion[np][3]/D");
           fAlcoveTrackingTree->Branch("cosTheta",&fMuTheta,"cosTheta[np][3]/D");
           fAlcoveTrackingTree->Branch("edep",&fMuDE,"edep[np][3]/D");
           fAlcoveTrackingTree->Branch("edep_ion",&fMuDEion,"edep_ion[np][3]/D");
           fAlcoveTrackingTree->Branch("nsteps",&fMuNSteps,"nsteps[np][3]/I");
           fAlcoveTrackingTree->Branch("isExtra",&fMuIsExtra,"isExtra[np][3]/I");
           fAlcoveTrackingTree->Branch("parPDG",&fMuParPDG,"parPDG[np][3]/I");
           fAlcoveTrackingTree->Branch("parE",&fMuParE,"parE[np][3]/D");
           fAlcoveTrackingTree->Branch("parX",&fMuParX,"parX[np][3]/D");
           fAlcoveTrackingTree->Branch("parY",&fMuParY,"parY[np][3]/D");
           fAlcoveTrackingTree->Branch("parZ",&fMuParZ,"parZ[np][3]/D");
           fAlcoveTrackingTree->Branch("parPX",&fMuParPX,"parPX[np][3]/D");
           fAlcoveTrackingTree->Branch("parPY",&fMuParPY,"parPY[np][3]/D");
           fAlcoveTrackingTree->Branch("parPZ",&fMuParPZ,"parPZ[np][3]/D");

           fMuNParticles = 0;//ensure that we start with no particles
       }//done with muon alcove tracking

	 std::cerr << "Done Creating neutrino ntuple, Dk2Nu : " << nuNtupleFileName << std::endl;
//	 std::cout << "Done Creating neutrino ntuple, Dk2Nu : " << nuNtupleFileName << std::endl;

	 //20191122 -Pierce Weatherly: Output Options for Dk2Nu stated in output.
	 if (pRunManager->GetMinimizeDk2NuOutputKeepingFlux() || pRunManager->GetMinimizeDk2NuOutputKeepingNu2Mu() ){  // 31414141		
		printf("\n Minimizing Dk2nu Output. Ancestor, Traj, vint, vdbl, and flagbits are all cleared/zeroed.");

		if(pRunManager->GetMinimizeDk2NuOutputKeepingFlux() && !pRunManager->GetMinimizeDk2NuOutputKeepingNu2Mu()){
		  printf("\n\t Flux-Related Information (Decay) is saved, but Nu2Mu-related Info in \n\t NuRay and TgtExit are cleared && ppvx = ppvy = ppvz = dummy_dbl");
		  if(pRunManager->GetRemoveFromDk2NuOutputDecay()) // User removes Decay Struct  
			printf("\n\t\t Dk2Nu OUTPUT USER OVERRIDE: Decay Struct Removed from Output by User. Set to dummy values... \n\t\t ^^^^User may not want to do this. May cause ID10T ERROR resulting in an empty file, and you need the Decay Struct for Flux Calcs...");
		  if(!pRunManager->GetRemoveFromDk2NuOutputNuRay()) // User Retains NuRay Struct
			printf("\n\t\t Dk2Nu OUTPUT USER OVERRIDE: NuRay Struct Retained in Output by User.");
		  if(!pRunManager->GetRemoveFromDk2NuOutputAncestor()) // User Retains Ancestor Struct
			printf("\n\t\t Dk2Nu OUTPUT USER OVERRIDE: Ancestor Struct Retained in Output by User.");
                  if(!pRunManager->GetRemoveFromDk2NuOutputPPVxyz()) // User Retains PPVxyz Vars
                        printf("\n\t\t Dk2Nu OUTPUT USER OVERRIDE: PPVxyz variables (ppvx, ppvy, ppvz) Retained in Output by User.");
                  if(!pRunManager->GetRemoveFromDk2NuOutputTgtExit()) // User Retains TgtExit Struct
                        printf("\n\t\t Dk2Nu OUTPUT USER OVERRIDE: TgtExit Struct Retained in Output by User.");
                  if(!pRunManager->GetRemoveFromDk2NuOutputTraj()) // User Retains Traj Struct
                        printf("\n\t\t Dk2Nu OUTPUT USER OVERRIDE: Traj Struct Retained in Output by User.");
                  if(!pRunManager->GetRemoveFromDk2NuOutputFlagbits()) // User Retains Bool Flagbits 
                        printf("\n\t\t Dk2Nu OUTPUT USER OVERRIDE: Bool Flagbits Retained in Output by User.");
                  if(!pRunManager->GetRemoveFromDk2NuOutputVint()) // User Retains Vint Vector
                        printf("\n\t\t Dk2Nu OUTPUT USER OVERRIDE: Vint Vector Retained in Output by User.");
                  if(!pRunManager->GetRemoveFromDk2NuOutputVdbl()) // User Retains Vdbl Vector
                        printf("\n\t\t Dk2Nu OUTPUT USER OVERRIDE: Vdbl Vector Retained in Output by User.");
		}else{ // keep both Flux && Nu2Mu info
		  printf("\n\t Flux-Related Information is saved && Nu2Mu-related Info is saved.");
		  printf("\n\t Flux-Related Info: Decay.");
		  printf("\n\t Nu2Mu-related Info: NuRay, TgtExit, ppvx,  ppvy, &&  ppvz.");
		  if(pRunManager->GetRemoveFromDk2NuOutputDecay()) // User removes Decay Struct  
			printf("\n\t\t Dk2Nu OUTPUT USER OVERRIDE: Decay Struct Removed from Output by User. Set to dummy values... \n\t\t ^^^^User may not want to do this. May cause ID10T ERROR when trying to calculate Nu2Mu as Nu2Mu requires Decay Struct...");
                  if(pRunManager->GetRemoveFromDk2NuOutputNuRay()) // User removes NuRay Struct
                        printf("\n\t\t Dk2Nu OUTPUT USER OVERRIDE: NuRay Struct Removed from Output by User. Set to dummy values... \n\t\t^^^^User may not want to do this. May cause ID10T ERROR when trying to calculate Nu2Mu as Nu2Mu requires NuRay Struct...");
                  if(pRunManager->GetRemoveFromDk2NuOutputPPVxyz()) // User removes PPVxyz Vars
                        printf("\n\t\t Dk2Nu OUTPUT USER OVERRIDE: PPVxyz Vars (ppvx, ppvy, ppvz) Removed from Output by User. Set to dummy values... \n\t\t^^^^User may not want to do this. May cause ID10T ERROR when trying to calculate Nu2Mu as Nu2Mu requires PPVxyz Values...");
                  if(pRunManager->GetRemoveFromDk2NuOutputTgtExit()) // User removes TgtExit Struct
                        printf("\n\t\t Dk2Nu OUTPUT USER OVERRIDE: TgtExit Struct Removed from Output by User. Set to dummy values... \n\t\t^^^^User may not want to do this. May cause ID10T ERROR when trying to calculate Nu2Mu as Nu2Mu requires TgtExit Struct...");
                  if(!pRunManager->GetRemoveFromDk2NuOutputAncestor()) // User Retains Ancestor Struct
                        printf("\n\t\t Dk2Nu OUTPUT USER OVERRIDE: Ancestor Struct Retained in Output by User.");
                  if(!pRunManager->GetRemoveFromDk2NuOutputTraj()) // User Retains Traj Struct
                        printf("\n\t\t Dk2Nu OUTPUT USER OVERRIDE: Traj Struct Retained in Output by User.");
                  if(!pRunManager->GetRemoveFromDk2NuOutputFlagbits()) // User Retains Bool Flagbits
                        printf("\n\t\t Dk2Nu OUTPUT USER OVERRIDE: Bool Flagbits Retained in Output by User.");
                  if(!pRunManager->GetRemoveFromDk2NuOutputVint()) // User Retains Vint Vector
                        printf("\n\t\t Dk2Nu OUTPUT USER OVERRIDE: Vint Vector Retained in Output by User.");
                  if(!pRunManager->GetRemoveFromDk2NuOutputVdbl()) // User Retains Vdbl Vector
                        printf("\n\t\t Dk2Nu OUTPUT USER OVERRIDE: Vdbl Vector Retained in Output by User.");
		}// done with else
	 }else{ // If the shortcut minimizeation options are not selected, but the user uses the Override Dk2Nu Output Options to Remove Selected Info:
                  if(pRunManager->GetRemoveFromDk2NuOutputDecay()) // User removes Decay Struct
                        printf("\n\t\t Dk2Nu OUTPUT USER OVERRIDE: Decay Struct Removed from Output by User. Set to dummy values.");
                  if(pRunManager->GetRemoveFromDk2NuOutputNuRay()) // User removes NuRay Struct
                        printf("\n\t\t Dk2Nu OUTPUT USER OVERRIDE: NuRay Struct Removed from Output by User. Set to dummy values.");
                  if(pRunManager->GetRemoveFromDk2NuOutputPPVxyz()) // User removes PPVxyz Vars
                        printf("\n\t\t Dk2Nu OUTPUT USER OVERRIDE: PPVxyz Vars (ppvx, ppvy, ppvz) Removed from Output by User. Set to dummy values.");
                  if(pRunManager->GetRemoveFromDk2NuOutputTgtExit()) // User removes TgtExit Struct
                        printf("\n\t\t Dk2Nu OUTPUT USER OVERRIDE: TgtExit Struct Removed from Output by User. Set to dummy values.");
                  if(pRunManager->GetRemoveFromDk2NuOutputAncestor()) // User Retains Ancestor Struct
                        printf("\n\t\t Dk2Nu OUTPUT USER OVERRIDE: Ancestor Struct Removed from Output by User. Set to dummy values.");
                  if(pRunManager->GetRemoveFromDk2NuOutputTraj()) // User Retains Traj Struct
                        printf("\n\t\t Dk2Nu OUTPUT USER OVERRIDE: Traj Struct Removed from Output by User. Set to dummy values.");
                  if(pRunManager->GetRemoveFromDk2NuOutputFlagbits()) // User Retains Bool Flagbits
                        printf("\n\t\t Dk2Nu OUTPUT USER OVERRIDE: Bool Flagbits Removed from Output by User. Set to dummy values.");
                  if(pRunManager->GetRemoveFromDk2NuOutputVint()) // User Retains Vint Vector
                        printf("\n\t\t Dk2Nu OUTPUT USER OVERRIDE: Vint Vector Removed from Output by User. Set to dummy values.");
                  if(pRunManager->GetRemoveFromDk2NuOutputVdbl()) // User Retains Vdbl Vector
                        printf("\n\t\t Dk2Nu OUTPUT USER OVERRIDE: Vdbl Vector Removed from Output by User. Set to dummy values.");
	   // done with user defined Dk2Nu Output Options		
	 } // Done with Dk2Nu filsesize minimization for Flux Calcs && Nu2Mu calcs
	 printf("\n");

	 return true;	 
      }      
      return false;      
   }   
   return false;      
}

void LBNEAnalysis::fillDkMeta() {

   VersionAndContext* versionContext = VersionAndContext::Instance();

   LBNERunManager* theRunManager = dynamic_cast<LBNERunManager*>(G4RunManager::GetRunManager());
   if (!theRunManager->GetCreateDk2NuOutput()) return;
   
   fDkMeta->job = theRunManager->GetCurrentRun()->GetRunID();
   fDkMeta->pots = theRunManager->GetNumberOfEventsLBNE();
   fDkMeta->beamsim = std::string("g4lbnf-");
   fDkMeta->beamsim += versionContext->GetGitDescription();
   fDkMeta->beamsim += std::string (", builddir=") + 
                        versionContext->GetG4lbnfDir();
   fDkMeta->beamsim += std::string (", on") + 
                        versionContext->GetBuildTimeStamp();   
   fDkMeta->physics = G4Version;
   fDkMeta->physcuts = theRunManager->GetPhysicsListName();
   fDkMeta->tgtcfg = "le00zdu";
   
   {
     std::ostringstream oStrStr; 
     oStrStr << " --Kine Cut " << theRunManager->GetLBNESteppingManager()->GetKillTrackingThreshold()/CLHEP::GeV <<"CLHEP::GeV";
     fDkMeta->physcuts += oStrStr.str();
   }
   
   auto& PR=LBNFParameterRegistry::Instance();
   {
     /* ZP::looks like this is unused 
     //if (plManager->GetUse1p2MW()) fDkMeta->tgtcfg += std::string("1p2MW");
     //else fDkMeta->tgtcfg += std::string("700kW");
     std::ostringstream oStrStr;
     oStrStr.precision(4);
     G4double tgtl=PR.GetValue<G4double>("Target","SLengthGraphite")/CLHEP::cm;
     oStrStr << "-length" << tgtl;
     G4double tgtpos=(PR.GetValue<G4double>("Target","SLengthGraphite") - 
		      PR.GetValue<G4double>("Target","LengthIntoHorn") + 25.3*CLHEP::mm)/CLHEP::cm;
     oStrStr << "-Pos" << tgtpos;
     oStrStr << "cm";
     */
     
     fDkMeta->tgtcfg = "le00zdu";//versionContext->GetMacroFileName();
   }
   {
     std::ostringstream oStrStr;
     oStrStr.precision(4);
     oStrStr << "Current-" << PR.GetValue<G4double>("Horn","Current")/(CLHEP::ampere*1000.); //in kAmp

     fDkMeta->horncfg = PR.GetValue<G4double>("Horn","Current")/(CLHEP::ampere*1000.);
   }
   fDkMeta->dkvolcfg = std::string("helium");
   {
     std::ostringstream oStrStr;
     oStrStr.precision(4);
     oStrStr << "length-" << PR.GetValue<G4double>("DecayPipe","Length")/CLHEP::cm << "cm";
   }
   //
   // Beam parameters 
   //
   const LBNEPrimaryGeneratorAction* NPGA=
      static_cast<const LBNEPrimaryGeneratorAction*> (theRunManager->GetUserPrimaryGeneratorAction());
   fDkMeta->beam0x = NPGA->GetBeamOffsetX();
   fDkMeta->beam0y = NPGA->GetBeamOffsetY();
   fDkMeta->beam0z = NPGA->GetBeamOffsetZ();
   fDkMeta->beamhwidth = NPGA->GetBeamSigmaX();
   fDkMeta->beamvwidth = NPGA->GetBeamSigmaY();
   fDkMeta->beamdxdz = 0.;
   fDkMeta->beamdydz = NPGA->GetBeamAngleTheta();
   
      //A. Bashyal stuff for the ppfx:
  G4String name_gen[] = {"parent","granparent","greatgranparent"};
  G4String name_vol[] = {"PHorn1IC","PHorn2IC","DPIP","DVOL"}; //First we try to verify if this will work on ppfx.
  for(G4int ii=0;ii<nGenAbs;ii++){
    GenAbsName.push_back(name_gen[ii]);
  }
  for(G4int ii=0;ii<nVolAbs;ii++){
    VolAbsName.push_back(name_vol[ii]);
  }
# ifdef HORN3C_INCLUDED_FOR_PPFX
  VolAbsName.push_back(std::string("PHorn3IC"));   //Add PHorn3IC to end of vector; also make loops below dynamic. 20220210 -Pierce Weatherly.
# endif

//  char namevar[50];
  for(int ii=0; ii< (int) VolAbsName.size(); ii++){  // Old   for(int ii=0; ii<nVolAbs; ii++){
    for(int jj=0; jj < (int) GenAbsName.size(); jj++){  // old    for(int jj=0; jj<nGenAbs; jj++){
//      sprintf(namevar,"Material_%s_%s",VolAbsName[ii].c_str(),GenAbsName[jj].c_str());
//      VolVdblName.push_back(G4String(namevar));
//       recoding this in C++, potential overwrite with fix C-style arrays. 
         std::ostringstream nameVarStrStr; nameVarStrStr << "Material_" << VolAbsName[ii] << "_" << GenAbsName[jj];
	 const std::string nameVarStr(nameVarStrStr.str());
	 VolVdblName.push_back(nameVarStr); 
    }
  }

  nVdblTot = int(VolVdblName.size());
  
  //For vint branch
  nVintTot = 2;
  VolVintName.clear(); 
  G4String name_vint[] = {"Index_Tar_In_Ancestry","playlistID"};
  for(G4int ii=0;ii<nVintTot;ii++){
    VolVintName.push_back(name_vint[ii]);
  }
  fDkMeta->vintnames.clear();
  for(int ii=0;ii<nVintTot;ii++){
    (fDkMeta->vintnames).push_back(VolVintName[ii]);
   std::cout<< " LBNEAnalysis:: nVintnames are : "<<VolVintName[ii]<<std::endl;
  }
  fDkMeta->vdblnames.clear();
  for(int ii=0;ii<nVdblTot;ii++){
    (fDkMeta->vdblnames).push_back(VolVdblName[ii]);
    std::cout<<" LBNEAnalysis: nVdblTot are : "<<VolVdblName[ii]<<std::endl;
  }
   
   // Detector positions  
   if (!fDk2NuDetectorFileRead) {
     fDkMeta->location.clear();
     fDk2NuDetectorFileRead=true;
     std::string aFileName(theRunManager->GetDetectorLocationFileName());
     if (aFileName == G4String("?")) {
       char *G4WORKDIRC = getenv("G4LBNE_DIR");
       if (G4WORKDIRC == 0) {
         G4WORKDIRC = getenv("G4LBNE_DIR");
	 if (G4WORKDIRC == 0) {
          G4Exception("LBNEAnalysis::LBNEAnalysis::fillDkMeta", "InvalidSetup", 
                    FatalErrorInArgument, 
		    "Environmental variable G4LBNE_DIR or G4LBNE not set, can't find default Det. loc. file ");
	 }
       }
       aFileName = std::string(G4WORKDIRC) + std::string("/locations/etc/LBNElocations.txt");
       std::cerr << "  ... And this file name is  ... " << aFileName << std::endl;
     }
     // Is this open? 
     std::ifstream fStr;
     fStr.open(aFileName.c_str());
     if (!fStr.is_open()) {
       std::cerr << " LBNEAnalysis::LBNEAnalysis::fillDkMeta, with DK2NU set to " << std::string(getenv("G4LBNE_DIR")) << std::endl;
       std::cerr << "  can't open detector location file ... " << aFileName << std::endl;
       G4Exception("LBNEAnalysis::LBNEAnalysis::fillDkMeta", "InvalidSetup", 
                    FatalErrorInArgument, "Invalid Detector FileName (not found or corrupted)");
     } else {
       fStr.close();
     }
     bsim::readWeightLocations(aFileName, fDkMeta);
   }
   fOutTreeDk2NuMeta->Fill();
}

//------------------------------------------------------------------------------------
void LBNEAnalysis::CloseOutput()
{  
  LBNERunManager *pRunManager=
    dynamic_cast<LBNERunManager*>(G4RunManager::GetRunManager());
  if (pRunManager->GetCreateOutput()) {
     //if(fOutFile && fOutFile->IsOpen())
     //{
	fOutFile->cd();
	fOutTree->Write();

	if (pRunManager->GetCreateTrkPlaneOutput()){
	//---tracking plane data 
   	   std::cout << "   Writing out Tracking Plane Ntuple to " << fOutFile -> GetName() << std::endl;
	   fTrackingTree->Write();
	}

	if (pRunManager->GetCreateTrkPlanePreTargetOutput()){	// Add PreTarget back-scatter/BeWire Track Plane Data	  //---tracking plane data    --Pierce Weatherly 20210924   
	  std::cout << "   Writing out PreTarget Tracking Plane Ntuple to " << fOutFile -> GetName() << std::endl;
          if (fPreTargetTrackingTree != 0) fPreTargetTrackingTree->Write();
        }	

	  
        if(pRunManager->GetCreateTrkPlaneH1Output()){
	//---tracking plane data 
   	   std::cout << "   Writing out Tracking Plane Ntuple to " << fOutFile -> GetName() << std::endl;
	   if (fHorn1TrackingTree != 0) fHorn1TrackingTree->Write();
	}

        if (pRunManager->GetCreateTrkPlaneH2Output()){
	//---tracking plane data 
   	   std::cout << "   Writing out Tracking Plane Ntuple to " << fOutFile -> GetName() << std::endl;
	  if (fHorn2TrackingTree != 0) fHorn2TrackingTree->Write();
	}

	if (pRunManager->GetCreateTrkPlaneH3Output()){
	  //---tracking plane data                                                                                                                   
	  std::cout << "   Writing out Tracking Plane Ntuple to " << fOutFile -> GetName() << std::endl;
          if (fHorn3TrackingTree != 0) fHorn3TrackingTree->Write();
        }

        if
          (pRunManager->GetCreateTrkPlaneDPOutput()){
	//---tracking plane data 
   	   std::cout << "   Writing out Tracking Plane Ntuple to " << fOutFile -> GetName() << std::endl;
	   if (fDPTrackingTree != 0) fDPTrackingTree->Write();
	}

	if (pRunManager->GetCreateTrkPlaneHaDeSOutput()){	// Add HaDeS hadron monitor Data	  //---tracking plane data                                                                                                                   
	  std::cout << "   Writing out HaDeS Tracking Plane Ntuple to " << fOutFile -> GetName() << std::endl;
          if (fHaDeSTrackingTree != 0) fHaDeSTrackingTree->Write();
        }	

        if (pRunManager->GetCreateTargetOutput()){
	//---tracking plane data 
   	   std::cout << "   Writing out Tracking Plane Ntuple to " << fOutFile -> GetName() << std::endl;
	   if (fTargetOutputTree != 0) fTargetOutputTree->Write();
	}

        
        fOutFile->Close();


/*
	if(fOutFile->IsOpen())
	{
	   std::cout << "   PROBLEM: Failed to close Output Ntuple " << fOutFile -> GetName() << std::endl;
	}
	else 
	{*/
	   std::cout << "   Sucessfully closed Output Ntuple " << fOutFile -> GetName() << std::endl;
/*	}
*/
	delete fOutFile;
	//}
  }

}

void LBNEAnalysis::CloseDk2NuOutput()
{  
  LBNERunManager *pRunManager=
    dynamic_cast<LBNERunManager*>(G4RunManager::GetRunManager());
  if (pRunManager->GetCreateDk2NuOutput()) {
	fOutFileDk2Nu->cd();
	std::cerr << "  Writting the Dk2Nu Ntuple and meta data to file: "<< fOutFileDk2Nu->GetName() <<" ..."<< std::endl; 
	std::cerr << "        "<< fOutTreeDk2Nu->GetEntries()<<" events written out from dk2nu tree to dk2nu file. "<<std::endl;
	fOutTreeDk2Nu->Write();
	fOutTreeDk2NuMeta->Write();
	if (pRunManager->GetCreateTrkPlanePreTargetOutput()) {	// Add PreTarget BackScatterBeWire --Pierce Weatherly 20210924
     	    std::cerr << "        "<< fPreTargetTrackingTree->GetEntries()<<" events written out from PreTarget tracking plane to dk2nu file."<<std::endl;
            if (fPreTargetTrackingTree != 0 )	fPreTargetTrackingTree->Write();
        }

	if (pRunManager->GetCreateTrkPlaneH1Output()){
	    std::cerr << "        "<< fHorn1TrackingTree->GetEntries() <<" events written out by Horn1/A tracking plane to dk2nu file. "<<std::endl;
	    if (fHorn1TrackingTree != 0 ) fHorn1TrackingTree->Write();
        }

	if (pRunManager->GetCreateTrkPlaneH2Output()){
	    std::cerr << "        "<< fHorn2TrackingTree->GetEntries() <<" events written out by Horn2/B tracking plane to dk2nu file. "<<std::endl;
            if (fHorn2TrackingTree != 0 ) fHorn2TrackingTree->Write();
        }

	if (pRunManager->GetCreateTrkPlaneH3Output()){
	    std::cerr << "        "<< fHorn3TrackingTree->GetEntries() <<" events written out by Horn3/C tracking plane to dk2nu file. "<<std::endl;
            if (fHorn3TrackingTree != 0 ) fHorn3TrackingTree->Write();
        }

	if (pRunManager->GetCreateTrkPlaneDPOutput()){
	    std::cerr << "        "<< fDPTrackingTree->GetEntries() <<" events written out by Decay Pipe upstream tracking plane to dk2nu file. "<<std::endl;
            if (fDPTrackingTree != 0 ) fDPTrackingTree->Write();
        }

	if (pRunManager->GetCreateTrkPlaneHaDeSOutput()){
	    std::cerr << "        "<< fHaDeSTrackingTree->GetEntries() <<" events written out by HaDeS hadron monitor tracking plane to dk2nu file. "<<std::endl;
            if (fHaDeSTrackingTree != 0 ) fHaDeSTrackingTree->Write();
        }

	if (pRunManager->GetCreateAlcoveTrackingOutput()){
	   std::cerr << "        "<< fAlcoveTrackingTree->GetEntries() <<" events written out by Muon Absorber Alcove tracking plane(s) to dk2nu file. "<<std::endl;
           if (fAlcoveTrackingTree != 0 ) fAlcoveTrackingTree->Write();
        }

	std::cerr << "  ... Dk2Nu Ntuple and meta data written to file, as well as any tracking info."<< std::endl; 
	fOutFileDk2Nu->Close();
	delete fOutFileDk2Nu;
	//}
  }

}



//------------------------------------------------------------------------------------
void LBNEAnalysis::SetCount(G4int count)
{
  fcount = count;
}
//------------------------------------------------------------------------------------
G4int LBNEAnalysis::GetCount()
{
  return fcount;
}
//------------------------------------------------------------------------------------
void LBNEAnalysis::SetEntry(G4int entry)
{
  fentry = entry;
}
//------------------------------------------------------------------------------------
G4int LBNEAnalysis::GetEntry()
{
  return fentry;
}


//------------------------------------------------------------------------------------
void LBNEAnalysis::FillNeutrinoNtuple(const G4Track& track,const
std::vector<G4VTrajectory*>& history)
{

  LBNERunManager *pRunManager=
    dynamic_cast<LBNERunManager*>(G4RunManager::GetRunManager());
   const LBNERunAction *runUserAction =  reinterpret_cast<const LBNERunAction *>(pRunManager->GetUserRunAction());
   
   if (runUserAction->GetDoComputeEDepInHorns()) return;
 
 if (pRunManager->GetVerboseLevel() > 3) 
   { G4cout << "LBNEAnalysis::FillNeutrinoNtuple() called." << G4endl;}
   
  if ((!pRunManager->GetCreateOutput()) && (!pRunManager->GetCreateDk2NuOutput()))  return;

   if (pRunManager->GetCreateOutput()) fLBNEOutNtpData -> Clear();
   

   LBNEPrimaryGeneratorAction *NPGA = (LBNEPrimaryGeneratorAction*)(pRunManager)->GetUserPrimaryGeneratorAction();
   G4int evtno                      = pRunManager->GetCurrentEvent()->GetEventID();
    
  
   //Neutrino vertex position and momentum
   G4ThreeVector pos = track.GetPosition()/CLHEP::mm; 
   bool validTrack = true;
   if (std::isnan(pos.x()) || std::isnan(pos.y()) || std::isnan(pos.z())) {
     std::cerr << " LBNEAnalysis::FillNeutrinoNtuple  Bogus track position for track ID " 
               << track.GetTrackID() << " parentID " <<  track.GetParentID() << std::endl;
	validTrack = false;
	return;       
   }
   x = pos.x();
   y = pos.y();
   z = pos.z();
   NuMomentum = track.GetMomentum();
   G4int parentID           = track.GetParentID();

   if (pRunManager->GetCreateOutput()) fLBNEOutNtpData->ptrkid = parentID;
   
   if (parentID == 0)
   { std::cout << "Event no: " << evtno << " LBNEAnalysis::FillNeutrinoNtuple - "
	       << "PROBLEM: Direct Nu Parent has track ID = 0." << std::endl;
      return; //I have to make some changes so that neutrinos in fluka/mars ntuples don't crash
   }
   
   // Debugging anomalous abosrption here... 
   if(LBNEQuickPiToNuVect::Instance()->doIt()) {
      LBNEQuickPiToNuVect::Instance()->blessPion(parentID, track.GetTotalEnergy(), track.GetMomentum());
   }

   LBNETrajectory* NuParentTrack     = GetParentTrajectory(parentID);
   G4int point_no                    = NuParentTrack->GetPointEntries();
   G4ThreeVector ParentMomentumFinal = NuParentTrack->GetMomentum(point_no-1);
   G4ThreeVector vertex_r            = NuParentTrack->GetPoint(point_no-1)->GetPosition(); //Should be the same as Neutrino vertex
   G4String parent_name              = NuParentTrack->GetParticleName();
   G4double Parent_mass              = NuParentTrack->GetMass();
   G4double gamma                    = sqrt(ParentMomentumFinal*ParentMomentumFinal+Parent_mass*Parent_mass)/Parent_mass; 
   G4double Parent_energy            = gamma*Parent_mass;
   G4ThreeVector beta_vec            = ParentMomentumFinal/Parent_energy;
   G4double partial                  = gamma*(beta_vec*NuMomentum);
   G4double enuzr                    = gamma*(track.GetTotalEnergy())-partial; //neutrino energy in parent rest frame
   G4double enuzrInGeV               = enuzr/CLHEP::GeV; //neutrino energy in parent rest frame, in CLHEP::GeV 
   //fill histograms, ntuples,...
   if (!validTrack) {
   
     std::cerr << " More info about bogus track... Parent name " << parent_name << "  Mom " 
               << ParentMomentumFinal.x() << " / " << ParentMomentumFinal.y() << " / " << ParentMomentumFinal.z() 
	       <<  std::endl;
     
   }
   if (pRunManager->GetCreateOutput()) {
     fLBNEOutNtpData->protonN    = NPGA->GetProtonNumber();
   
     fLBNEOutNtpData->run        = pRunManager->GetCurrentRun()->GetRunID();
     fLBNEOutNtpData->evtno      = pRunManager->GetCurrentEvent()->GetEventID();
     fLBNEOutNtpData->beamHWidth = NPGA->GetBeamSigmaX()/CLHEP::cm;
     fLBNEOutNtpData->beamVWidth = NPGA->GetBeamSigmaY()/CLHEP::cm;
     fLBNEOutNtpData->beamX      = NPGA->GetBeamOffsetX()/CLHEP::cm;
     fLBNEOutNtpData->beamY      = NPGA->GetBeamOffsetY()/CLHEP::cm;
   }
   //G4int particleID = track.GetParentID();
   G4ThreeVector protonOrigin = NPGA->GetProtonOrigin();
   if (pRunManager->GetCreateOutput()) {
     fLBNEOutNtpData->protonX            = protonOrigin[0];
     fLBNEOutNtpData->protonY            = protonOrigin[1];
     fLBNEOutNtpData->protonZ            = protonOrigin[2];
   }
   
   G4ThreeVector protonMomentum = NPGA->GetProtonMomentum();
   if (pRunManager->GetCreateOutput()) {
     fLBNEOutNtpData->protonPx             = protonMomentum[0];
     fLBNEOutNtpData->protonPy             = protonMomentum[1];
     fLBNEOutNtpData->protonPz             = protonMomentum[2];
   }
//   std::cerr << " protonOrigin " << protonOrigin << " momentum " << protonMomentum << std::endl;
   
   auto& PR=LBNFParameterRegistry::Instance();
   if (pRunManager->GetCreateOutput()) {
     fLBNEOutNtpData->nuTarZ      = PR.GetValue<G4double>("Target","LengthIntoHorn"); // A better info that the somewhat meaningless Z0 
   }
   
   //other info
   // Neutrino origin:
   // 3 From muon decay
   // 1 From particle from target
   // 2 From scraping
   //check if nu is from muon decay or from a particle from target, otherwise Norig = 2
   G4int Norig = 2;
   if ((parent_name=="mu+") || (parent_name=="mu-")) Norig = 3;
   G4String firstvolname = NuParentTrack->GetPreStepVolumeName(0);
   if (firstvolname.contains("Baffle") || firstvolname.contains("TGT")) Norig = 1;
   
   if (pRunManager->GetCreateOutput()) {
     fLBNEOutNtpData->hornCurrent = PR.GetValue<G4double>("Horn","Current")/CLHEP::ampere/1000.;
   
     // Random decay - these neutrinos rarely hit any of the detectors
     fLBNEOutNtpData->Ndxdz   = NuMomentum[0]/NuMomentum[2];
     fLBNEOutNtpData->Ndydz   = NuMomentum[1]/NuMomentum[2];
     fLBNEOutNtpData->Npz     = NuMomentum[2]/CLHEP::GeV;
     fLBNEOutNtpData->Nenergy = track.GetTotalEnergy()/CLHEP::GeV;
   
   
     fLBNEOutNtpData->Norig  = Norig;
     fLBNEOutNtpData->Ndecay = NuParentTrack->GetDecayCode();
   
     G4ParticleDefinition * particleType = track.GetDefinition();
     G4int ntype   = LBNEParticleCode::AsInt(LBNEParticleCode::StringToEnum(particleType->GetParticleName()));
     fLBNEOutNtpData->Ntype = ntype;
     fLBNEOutNtpData->Vx    = x/CLHEP::cm;
     fLBNEOutNtpData->Vy    = y/CLHEP::cm;
     fLBNEOutNtpData->Vz    = z/CLHEP::cm;
     fLBNEOutNtpData->pdPx  = ParentMomentumFinal[0]/CLHEP::GeV;
     fLBNEOutNtpData->pdPy  = ParentMomentumFinal[1]/CLHEP::GeV;
     fLBNEOutNtpData->pdPz  = ParentMomentumFinal[2]/CLHEP::GeV;
   
     G4ThreeVector ParentMomentumProduction = NuParentTrack->GetMomentum(0);
     fLBNEOutNtpData->ppdxdz = ParentMomentumProduction[0]/ParentMomentumProduction[2];
     fLBNEOutNtpData->ppdydz = ParentMomentumProduction[1]/ParentMomentumProduction[2];
     fLBNEOutNtpData->pppz   = ParentMomentumProduction[2]/CLHEP::GeV; 
   
     G4double parentp = sqrt(ParentMomentumProduction*ParentMomentumProduction);
   
     fLBNEOutNtpData->ppenergy = sqrt((parentp*parentp+Parent_mass*Parent_mass))/CLHEP::GeV;
   
     fLBNEOutNtpData->ppmedium = 0.; //this is still empty
   
     fLBNEOutNtpData->ptype = LBNEParticleCode::AsInt(LBNEParticleCode::StringToEnum(parent_name));
   
     G4ThreeVector production_vertex = NuParentTrack->GetPoint(0)->GetPosition(); 
     fLBNEOutNtpData->ppvx = production_vertex[0]/CLHEP::cm;
     fLBNEOutNtpData->ppvy = production_vertex[1]/CLHEP::cm;
     fLBNEOutNtpData->ppvz = production_vertex[2]/CLHEP::cm;
   
   //if nu parent is a muon then find muon parent info
     if ((parent_name=="mu+" || parent_name=="mu-") && NuParentTrack->GetParentID()!=0)
       {
         G4int mupar                   = NuParentTrack->GetParentID();
         LBNETrajectory* MuParentTrack = GetParentTrajectory(mupar);
         G4int nopoint_mupar           = MuParentTrack->GetPointEntries();
         G4ThreeVector muparp          = MuParentTrack->GetMomentum(nopoint_mupar-1);
         G4double muparm               = MuParentTrack->GetMass();
         fLBNEOutNtpData->muparpx               = muparp[0]/CLHEP::GeV; // vector of hadron parent of muon
         fLBNEOutNtpData->muparpy               = muparp[1]/CLHEP::GeV; // 
         fLBNEOutNtpData->muparpz               = muparp[2]/CLHEP::GeV;
         fLBNEOutNtpData->mupare                = (sqrt(muparp*muparp+muparm*muparm))/CLHEP::GeV;
      }
      else
      {
         fLBNEOutNtpData->muparpx = -999999.;  
         fLBNEOutNtpData->muparpy = -999999.;
         fLBNEOutNtpData->muparpz = -999999.;
         fLBNEOutNtpData->mupare = -999999.;
      }
      
     fLBNEOutNtpData->Necm               = enuzr/CLHEP::GeV; // Neutrino energy in parent rest frame
     LBNETrackInformation* info = (LBNETrackInformation*)(track.GetUserInformation());
     fLBNEOutNtpData->Nimpwt             = info->GetNImpWt();  // Importance weight
     fLBNEOutNtpData->tgen               = info->GetTgen()-1;
   
     fLBNEOutNtpData->xpoint = 0.;  // x, y, z of parent at user selected vol
     fLBNEOutNtpData->xpoint = 0.;
     fLBNEOutNtpData->xpoint = 0.;
   
     {
       G4ThreeVector ParticlePosition = NPGA->GetParticlePosition();
       fLBNEOutNtpData->tvx = ParticlePosition[0]/CLHEP::cm;
       fLBNEOutNtpData->tvy = ParticlePosition[1]/CLHEP::cm;
       fLBNEOutNtpData->tvz = ParticlePosition[2]/CLHEP::cm;
       G4ThreeVector ParticleMomentum = NPGA->GetParticleMomentum();
       fLBNEOutNtpData->tpx = ParticleMomentum[0]/CLHEP::GeV;
       fLBNEOutNtpData->tpy = ParticleMomentum[1]/CLHEP::GeV;
       fLBNEOutNtpData->tpz = ParticleMomentum[2]/CLHEP::GeV;
       fLBNEOutNtpData->tptype = NPGA->GetParticleType();
     }   
   //end find particle exiting target

  } // Partial sequence of info fill for fLBNEOutNtpData  
  
  //
  // Dk2Nu filling
  // 
  // 
  if (pRunManager->GetCreateDk2NuOutput()) {
     fDk2Nu->nuray.clear();
     fDk2Nu->ancestor.clear();
     fDk2Nu->vint.clear();
     LBNERunManager* theRunManager = dynamic_cast<LBNERunManager*>(G4RunManager::GetRunManager());
     fDk2Nu->job = theRunManager->GetCurrentRun()->GetRunID();
     fDk2Nu->potnum = G4EventManager::GetEventManager()->GetConstCurrentEvent()->GetEventID();
     LBNETrackInformation* info = (LBNETrackInformation*)(track.GetUserInformation());
     
//     bsim::NuRay myNu(NuMomentum[0]/CLHEP::GeV, NuMomentum[1]/CLHEP::GeV, NuMomentum[2]/CLHEP::GeV, 
//                      track.GetTotalEnergy()/CLHEP::GeV, info->GetNImpWt());
     bsim::NuRay myNu(NuMomentum[0]/CLHEP::GeV, NuMomentum[1]/CLHEP::GeV, NuMomentum[2]/CLHEP::GeV, 
                      track.GetTotalEnergy()/CLHEP::GeV, 1); // Sept 24, we do not place the importance weight here.. 
//     std::cerr << " NuMomentum, Pz  in CLHEP::GeV " << NuMomentum[2]/CLHEP::GeV << " in nuray " << 	myNu.pz << std::endl;      
     fDk2Nu->nuray.push_back(myNu);
     fDk2Nu->decay.norig=Norig; // Same convention as in G4LBNE old Ntuple, i..e, as above
     fDk2Nu->decay.ndecay=NuParentTrack->GetDecayCode(); // See details in LBNESteppingAction::CheckDecay
     fDk2Nu->decay.ntype=track.GetDefinition()->GetPDGEncoding();
  
     fDk2Nu->decay.vx = x/CLHEP::cm;
     fDk2Nu->decay.vy = y/CLHEP::cm;
     fDk2Nu->decay.vz = z/CLHEP::cm;
     fDk2Nu->decay.pdpx = ParentMomentumFinal[0]/CLHEP::GeV;
     fDk2Nu->decay.pdpy = ParentMomentumFinal[1]/CLHEP::GeV;
     fDk2Nu->decay.pdpz = ParentMomentumFinal[2]/CLHEP::GeV;
     G4ThreeVector ParentMomentumProduction = NuParentTrack->GetMomentum(0);
     fDk2Nu->decay.ppdxdz = ParentMomentumProduction[0]/ParentMomentumProduction[2];
     fDk2Nu->decay.ppdydz = ParentMomentumProduction[1]/ParentMomentumProduction[2];
     fDk2Nu->decay.pppz   = ParentMomentumProduction[2]/CLHEP::GeV; 
     if (std::isnan(fDk2Nu->decay.pdpy) || (std::abs(fDk2Nu->decay.pdpy) < 1.0e-20) ||  std::isinf(fDk2Nu->decay.pdpy) || 
        std::isnan(fDk2Nu->decay.pdpx) || (std::abs(fDk2Nu->decay.pdpx) < 1.0e-20)  ||  std::isinf(fDk2Nu->decay.pdpx)){
	  std::cerr << " Anomalous value for the transverse momentum of parent of neutrino " << 
	   " Px " <<  fDk2Nu->decay.pdpy << "Py " << fDk2Nu->decay.pdpy << " Pz " << fDk2Nu->decay.pdpz << std::endl;
     }
     G4double parentp = sqrt(ParentMomentumProduction*ParentMomentumProduction);   
     fDk2Nu->decay.ppenergy = sqrt((parentp*parentp+Parent_mass*Parent_mass))/CLHEP::GeV;
     fDk2Nu->decay.ppmedium = NuParentTrack->GetMaterialNumber1rst();
     fDk2Nu->decay.ptype = NuParentTrack->GetPDGEncoding();

     // Seems like these were never filled, but needed for Nu2Mu code. So, changed to reflect above Ntuple method of garnering info. 20191120 -Pierce Weatherly
     G4ThreeVector production_vertex = NuParentTrack->GetPoint(0)->GetPosition();
     fDk2Nu->ppvx = production_vertex[0]/CLHEP::cm;
     fDk2Nu->ppvy = production_vertex[1]/CLHEP::cm;
     fDk2Nu->ppvz = production_vertex[2]/CLHEP::cm;

     if ((parent_name=="mu+" || parent_name=="mu-") && NuParentTrack->GetParentID()!=0)
       {
         G4int mupar                   = NuParentTrack->GetParentID();
         LBNETrajectory* MuParentTrack = GetParentTrajectory(mupar);
         G4int nopoint_mupar           = MuParentTrack->GetPointEntries();
         G4ThreeVector muparp          = MuParentTrack->GetMomentum(nopoint_mupar-1);
         G4double muparm               = MuParentTrack->GetMass();
         fDk2Nu->decay.muparpx  	     = muparp[0]/CLHEP::GeV; // vector of hadron parent of muon
         fDk2Nu->decay.muparpy  	     = muparp[1]/CLHEP::GeV; // 
         fDk2Nu->decay.muparpz  	     = muparp[2]/CLHEP::GeV;
         fDk2Nu->decay.mupare		     = (sqrt(muparp*muparp+muparm*muparm))/CLHEP::GeV;
      }
      else
      {
       fDk2Nu->decay.muparpx = -9999999.; 
       fDk2Nu->decay.muparpy = -9999999.; 
       fDk2Nu->decay.muparpz = -9999999.;
       fDk2Nu->decay.mupare =  -9999999.; 
     }
     fDk2Nu->decay.necm = enuzrInGeV; // Now in CLHEP::GeV... 
     fDk2Nu->decay.nimpwt = info->GetNImpWt(); // duplicate info, to ease analysis. Per Robert Hatcher directive, April 24 2014.
     
     //For PPfx stuff..... A. Bashyal

    //So here  we write down the tgtexit ntuples for dk2nu. A. Bashyal 12/22/2015
    bsim::TgtExit tgt;
      int Tptype = 99;
      //LBNEParticleCode::AsInt(LBNEParticleCode::StringToEnum(PParentTrack->GetParticleName()));
      
      //int ptrkid = PParentTrack->GetTrackID();
      G4ThreeVector TParticleMomentum = G4ThreeVector(-999999,-999999,-999999);
      G4ThreeVector TParticlePosition = G4ThreeVector(-999999,-999999,-999999);
    
    //G4int tar_trackID = -1;
    //G4bool findtarget = false;
    //Trying to use an alternative method to find the target exit location for neutrino parents and see if it works:
     size_t ntraj = history.size();
      std::vector<G4VTrajectory*>TempHistory(history);
      std::vector<int>catchercontainer;
      std::vector<int>trackcontainer;
    for (size_t iA=0; iA != ntraj; iA++) {
    //Trying to see if I can inlcude the neutrino info in the trajectory
       LBNETrajectory *tgtraj = dynamic_cast<LBNETrajectory*>(TempHistory.at(iA)); 
       //As of june 20, 2016, it will record any particle exiting the target...this will be handled by ppfx later
       int Points = tgtraj->GetPointEntries();
       if((tgtraj->GetMaterialName(0)=="Target")&&(tgtraj->GetMaterialName(Points-1) != "Target")){
       int transit = Points-1;
       while (transit != 0){
       G4String volmat = tgtraj->GetMaterialName(transit);
       if(volmat.contains("Target")){
       catchercontainer.push_back(transit);
       trackcontainer.push_back(iA);
      // std::cout<<" looking for the loop..."<<std::endl;
       break;
       
       }
 
       else --transit;
      // std::cout<< "transit is "<<transit<<std::endl;
       }
       //Now we know the last point at which the parent of the neutrino saw the target.
       //if(transit<Points-1)std::cout<<" position and momentum "<<tgtraj->GetPoint(transit)->GetPosition()/CLHEP::cm<<std::endl;
 
       }
       }
      if(trackcontainer.size() != 0){
      int trackno = trackcontainer.at(0);
      int pointno = catchercontainer.at(0);
      LBNETrajectory *tgtraj = dynamic_cast<LBNETrajectory*>(TempHistory.at(trackno));
      TParticleMomentum = tgtraj->GetMomentum(pointno)/CLHEP::GeV;
      TParticlePosition = tgtraj->GetPoint(pointno)->GetPosition()/CLHEP::cm;
      Tptype = LBNEParticleCode::AsInt(LBNEParticleCode::StringToEnum(tgtraj->GetParticleName()));
      }
      tgt.tvx = TParticlePosition[0];
      tgt.tvy = TParticlePosition[1];
      tgt.tvz = TParticlePosition[2];
      tgt.tpx = TParticleMomentum[0];
      tgt.tpy = TParticleMomentum[1];
      tgt.tpz = TParticleMomentum[2];
      tgt.tptype = Tptype;
     // std::cout<<"The tar_pdg is "<<Tptype<<" and momentum is "<<TParticleMomentum[2]/CLHEP::GeV<<" "<<tgt.tvz<<std::endl;
     //std::cout<<"tgtexit : tvz "<<tgt.tvz<<std::endl;
      //tgt.tgen = info->GetTgen()-1;
      fDk2Nu->tgtexit = tgt;
	
    // ancestry info. 
     // start by counting the depth of the tree.
     size_t numAncestors = 0; 
     G4int trackIDTmp = track.GetParentID();
     LBNETrajectory *tmpTraj = GetTrajectory(trackIDTmp);

     std::vector<G4String> Horn1ICList = PR.GetValue<std::vector<G4String> >("HornA","ICList");
     std::vector<G4String>Horn2ICList = PR.GetValue<std::vector<G4String> >("HornB","ICList");
# ifdef HORN3C_INCLUDED_FOR_PPFX
     std::vector<G4String>Horn3ICList = PR.GetValue<std::vector<G4String> >("HornC","ICList");
# endif
     while (trackIDTmp > 0) {
       numAncestors++;
       trackIDTmp = tmpTraj->GetParentID();
       if(trackIDTmp > 0) tmpTraj = GetTrajectory(trackIDTmp);
     }
     std::vector<LBNETrajectory *> trajs(numAncestors, 0);
     // Revert order, starting with the proton...
     size_t nAnces = numAncestors;
     trackIDTmp = track.GetParentID();
     tmpTraj = GetTrajectory(trackIDTmp);
     while (trackIDTmp > 0) {
       nAnces--;
       trajs[nAnces] = tmpTraj;
       trackIDTmp = tmpTraj->GetParentID();
       if(trackIDTmp > 0) tmpTraj = GetTrajectory(trackIDTmp);
       }
     // Now fill.. 
     fDk2Nu->ancestor.clear();
     fDk2Nu->vint.clear();
     //A. Bashyal...few more additions for ppfx.
     int idx_tar_in_chain = -1;
     size_t ntrajectory = history.size();
      std::vector<G4VTrajectory*>TmpHistory(history);
      std::reverse(TmpHistory.begin(),TmpHistory.end());
    // for (size_t iA=0; iA != numAncestors; iA++) {
    //Trying to see if I can inlcude the neutrino info in the trajectory
      for (size_t iA=0;iA<ntrajectory;++iA){
       bsim::Ancestor a;
       //LBNETrajectory *t = trajs[iA];
       LBNETrajectory *t = dynamic_cast<LBNETrajectory*>(TmpHistory.at(iA));
       a.pdg = t->GetPDGEncoding();
       //if(t->GetPDGEncoding()==14)std::cout<<"Muon neutrino found "<<std::endl;
       G4ThreeVector x1rst = t->GetPoint(0)->GetPosition();
       a.startx = x1rst[0]/CLHEP::cm; 
       a.starty = x1rst[1]/CLHEP::cm; 
       a.startz = x1rst[2]/CLHEP::cm;
       a.startt = t->GetTimeStart(); // ? Units? 
       G4ThreeVector p1rst = t->GetMomentum(0);
       a.startpx = p1rst[0]/CLHEP::GeV; 
       a.startpy = p1rst[1]/CLHEP::GeV; 
       a.startpz = p1rst[2]/CLHEP::GeV;
       G4int np = t->GetPointEntries();
       G4ThreeVector pLast = t->GetMomentum(np-1);
       a.stoppx = pLast[0]/CLHEP::GeV;
       a.stoppy = pLast[1]/CLHEP::GeV;
       a.stoppz = pLast[2]/CLHEP::GeV;
       G4ThreeVector pol = t->GetPolarization();
       a.polx = pol[0];
       a.poly = pol[1];
       a.polz = pol[2];
       // We do not fill pprodpx, y,z, duplicate info 
       //a.pprodpx = 0.; a.pprodpy = 0.; a.pprodpz = 0.;
       // prodpxyz ntuples are filled as per the requirement in ppfx.....A. Bashyal
        //As per the NumiAnalysis, the prodpx saves the momentum of the 
       //particle before it produces the secondaries. I am assuming this is 
       //equilavent to the particle momentum before the particle decays into 
       //whatever it has to.
       G4ThreeVector momatProd = t->GetParentMomentumAtThisProduction();
       // fix the pprodp issue in the ancestory -Amit Bashyal 20211117
       if(momatProd[2]==0){
         if(t->GetMomentum(np-2)[2]>1e-100) momatProd = t->GetMomentum(np-2);
	 else momatProd = pLast;
       }// end fix    

       a.pprodpx = momatProd[0]/CLHEP::GeV;
       a.pprodpy = momatProd[1]/CLHEP::GeV;
       a.pprodpz = momatProd[2]/CLHEP::GeV;
       //std::cout<<"pprodpz "<<momatProd/CLHEP::GeV<<std::endl;
       //if((t->GetPDGEncoding() != 211) && (momatProd[2]/CLHEP::GeV == 0)std::cout<<" 0 momentum pion "<<t->GetProcessName()<<std::endl;
       a.nucleus = t->GetPDGNucleus();
       a.proc = t->GetProcessName();
       //a.ivol = t->GetVolName1rst();
       G4String volname = t->GetVolName1rst();
       for(size_t j = 0;j != Horn1ICList.size();j++)
       {
        if(volname==Horn1ICList.at(j))volname="Horn1IC";
       }
       for(size_t j = 0;j!=Horn2ICList.size();j++){
        if(volname==Horn2ICList.at(j))volname="Horn2IC";
       }
# ifdef HORN3C_INCLUDED_FOR_PPFX
       for(size_t j = 0;j!=Horn3ICList.size();j++){
       	if(volname==Horn3ICList.at(j))volname="Horn3IC";
       }
# endif       
       //if(volname=="TargetNoSplitSegmentLeft"||volname=="TargetNoSplitSegmentRight")volname="TargetNoSplitSegment"; 
       //below changes are made because of the naming convention in the ppfx-ral
        if(volname=="TargetUpstrDownstrSegmentRight"||volname=="TargetUpstrDownstrSegmentLeft"||volname=="RAL-Target"){
       volname="TargetNoSplitSegment";    //A. bashyal at leaset upto v3r5c, reference design      
       }
       a.ivol = volname;
      // std::cout<<"volname "<<volname<<std::endl;
       a.imat = t->GetMaterialName1rst();
       //More ppfx stuff.....A. Bashyal
       //for(int ap = 0;ap<np-1;ap++){if(t->GetMaterialName(ap).contains("Target"))idx_tar_in_chain = int(iA);}
       //Okay I think I did this part wrong. Should only look at the end point of the trajectory to determine this.
       if(t->GetMaterialName(np-1).contains("Target"))idx_tar_in_chain = int (iA);
       fDk2Nu->ancestor.push_back(a);
     }// end for loop
       fDk2Nu->vint.push_back(idx_tar_in_chain); //ppfx stuff A. Bashyal...gotta see this one more time..
       //Just for the sake of consistency with g4numi I am going to feed in a dummy variable. A. Bashyal
       fDk2Nu->vint.push_back(-1); //-1 since we are not shifting the target (see TargetAttenuationReweighter.cpp
         //Few stuff on ppfx distance travelled through out volume of interest A. Bashyal
        fDk2Nu->vdbl.clear();


        const int Nanc = 3; //parent, granparent and greatgranparent for ancestry
        const double fact_Al = (26.98/2.7);
	const double fact_steel316 = (52.73/8.0);
	//const double fact_concrete = (33.63/2.03);
	//const double fact_water = (18.01/1.0);
	//const double fact_iron = (207.19/11.35);
	const double fact_helium = (4.003/0.000145);//This from G4numi
   
        for(int ii = 0;ii<Nanc;ii++){
          dist_IC1[ii] = -1*fact_Al;
          dist_IC2[ii] = -1*fact_Al;
	  dist_IC3[ii] = -1*fact_Al;  // turn back on 20220210 -Pierce Weatherly
	  
          dist_DPIP[ii] = -1*fact_steel316;
          dist_DVOL[ii] = -1*fact_helium;
         }
	 
	if(history.size()!=0){
	
	  for(int ii = 0;ii<Nanc;ii++){
          dist_IC1[ii] = 0;
          dist_IC2[ii] = 0;
	  dist_IC3[ii] = 0;  // turn back on 20220210 -Pierce Weatherly

          dist_DPIP[ii] =0;
          dist_DVOL[ii] = 0;
         }	
	
	}

       LBNETrajectory* temp_traj;
       //we need two different kinds of initializations of these things
        //for (size_t ii = 0;ii<std::min(size_t(3),trajs.size());++ii){ //This basically gives parent at 0, greatgranparent at 1 and so on.
       for(int ii = 1; ii<4;ii++){
         if(history.size()-ii<1)continue;
         temp_traj = dynamic_cast<LBNETrajectory*>(TmpHistory.at(ii)); //parsing in the distance travelled info

         double horn1IC = 0;
         double horn2IC = 0;
        //implementation...yeah!!
         for(size_t i = 0;i != Horn1ICList.size();i++)horn1IC += GetDistanceInVolume(temp_traj,Horn1ICList.at(i));
         for(size_t i = 0;i != Horn2ICList.size();i++)horn2IC += GetDistanceInVolume(temp_traj,Horn2ICList.at(i));
        //std::cout<<"Total IC1 and IC2 distance "<<horn1IC/fact_Al<<"   "<<horn2IC/fact_Al<<std::endl;

         if(horn1IC != 0.)dist_IC1[ii]=horn1IC/fact_Al;
         if(horn2IC != 0.)dist_IC2[ii]=horn2IC/fact_Al;

         dist_DPIP[ii] = GetDistanceInVolume(temp_traj,"DecayPipeWall")/fact_steel316;
         dist_DVOL[ii] = GetDistanceInVolume(temp_traj,"DecayPipeVolume")/fact_helium;
# ifdef HORN3C_INCLUDED_FOR_PPFX
         double horn3IC = 0;
         for(size_t i = 0;i != Horn3ICList.size();i++)horn3IC += GetDistanceInVolume(temp_traj,Horn3ICList.at(i)); // turn back on 20220210 -Pierce Weatherly
         if(horn3IC != 0.)dist_IC3[ii]=horn3IC/fact_Al;  // turn back on 20220210 -Pierce Weatherly
# endif

       }// end for loop


//##########################################################################################################################################################
// ################################################ IDK's VDBL ORDERING FIX -4/13/22 #######################################################################
//##########################################################################################################################################################

// The vdbl ordering fix - 4/13/22 -IDK

//std::cout<<"\nExecuting new vdbl[ii] loops -IDK\n"<< std::endl; // Use as a check to make sure this is being executed.
for(int ii = 0;ii<3;ii++){
	fDk2Nu->vdbl.push_back(dist_IC1[ii]);
}
for(int ii = 0; ii < 3; ii++){
	fDk2Nu->vdbl.push_back(dist_IC2[ii]);
}
for(int ii = 0;ii<3;ii++){
	fDk2Nu->vdbl.push_back(dist_DPIP[ii]);
}
for(int ii = 0; ii < 3; ii++){
	fDk2Nu->vdbl.push_back(dist_DVOL[ii]);
}

// Add in HORN 3

//std::cout<<"\nHorn 3 Found, filling vdbl now... -IDK\n" <<std::endl;

// INCLUDE HORN 3 (Toggle by uncommenting)

# ifdef HORN3C_INCLUDED_FOR_PPFX
        for(int ii=0;ii<3;ii++)  fDk2Nu->vdbl.push_back(dist_IC3[ii]);
#endif


//##########################################################################################################################################################
//##########################################################################################################################################################
	


	//Now we write the traj branches....A. Bashyal December 17 2015
	        bsim::Traj tmp_traj; //Declaration outside the loop??
	double trkx[10];
	double trky[10];
	double trkz[10];
	double trkpx[10];
	double trkpy[10];
	double trkpz[10];

      for (int ii = 0;ii<10;++ii)
      {
      //bsim::Traj tmp_traj; //Declaration outside the loop??
       trkx[ii]=-99999;
       trky[ii]=-99999;
       trkz[ii]=-99999;
       trkpx[ii]=-99999;
       trkpy[ii]=-99999;
       trkpz[ii]=-99999;
       }
       G4int npoint          = NuParentTrack->GetPointEntries();
       //std::cout<<"Number of iterations are :"<<npoint<<std::endl;
       G4ThreeVector ParentMomentum;
       G4ThreeVector ParentPosition;
      // if(h2entryindex>2){std::cout<<" For Particles in horn2 "<<h2entryindex<<" "<<NuParentTrack->GetPreStepVolumeName(h2entryindex)<<
	// h2entryindex+1<<" "<<NuParentTrack->GetPreStepVolumeName(h2entryindex+1)<<
	// " "<<h2entryindex-1<<NuParentTrack->GetPreStepVolumeName(h2entryindex-1)<<std::endl;}
	 std::vector<int> h2exitindex;
	 size_t points = 0;
	 points = size_t(npoint);
	 h2exitindex.clear();
	 for(size_t ii = 0;ii != points-1;ii++){
	   int iii = int(ii);
	   G4String h2volname = NuParentTrack->GetPreStepVolumeName(iii);
	   if(h2volname.contains("Horn2")&&(NuParentTrack->GetMaterialName(iii).contains("Aluminum"))){
	     h2exitindex.push_back(iii);
	   }
	 }
	 int h2exit = -1;
	 int h2entry = -1;
	if(!h2exitindex.empty())h2exit = h2exitindex.back();
	if(!h2exitindex.empty())h2entry = h2exitindex.front();
	//if(h2exit>2&&h2exit<npoint){std::cout<<" For Particles in horn2 "<<h2exit<<" "<<NuParentTrack->GetPreStepVolumeName(h2exit)<<
	// h2exit+1<<" "<<NuParentTrack->GetPreStepVolumeName(h2exit+1)<<
	// " "<<h2exit-1<<NuParentTrack->GetPreStepVolumeName(h2exit-1)<<std::endl;}
      for(G4int ii = 0; ii<npoint-1;ii++){
         ParentMomentum = NuParentTrack->GetMomentum(ii);
         ParentPosition = NuParentTrack->GetPoint(ii)->GetPosition();
         G4String postvolname = " ";
         G4String prevolname = NuParentTrack->GetPreStepVolumeName(ii);
         if(ii<npoint-2) postvolname = NuParentTrack->GetPreStepVolumeName(ii+1);

        if((prevolname.contains("TargetNoSplitSegment")||prevolname.contains("TargetFinHorizontal"))&&ii==0){
	trkx[0] = ParentPosition[0]/CLHEP::cm;
	trky[0] = ParentPosition[1]/CLHEP::cm;
	trkz[0] = ParentPosition[2]/CLHEP::cm;
	trkpx[0] = ParentMomentum[0]/CLHEP::GeV;
	trkpy[0] = ParentMomentum[1]/CLHEP::GeV;
	trkpz[0] = ParentMomentum[2]/CLHEP::GeV;
          
    }
    if(prevolname.contains("TargetNoSplitM1")&&postvolname.contains("TargetHallAndHorn1")){
    //  if(ii==Points){ //I meant to keep it exiting the target but requires more detailed arguments
			//std::cout<<"trkx1 "<<ParentPosition[0]/CLHEP::cm<<" from "<<prevolname<<" to "<<postvolname<<std::endl;  
   		 	trkx[1] = ParentPosition[0]/CLHEP::cm;
			trky[1] = ParentPosition[1]/CLHEP::cm;
			trkz[1] = ParentPosition[2]/CLHEP::cm;
			trkpx[1] = ParentMomentum[0]/CLHEP::GeV;
			trkpy[1] = ParentMomentum[1]/CLHEP::GeV;
			trkpz[1] = ParentMomentum[2]/CLHEP::GeV;
		
		}
		//if(prevolname.contains("Target"))std::cout<<" Exiting target Prevolname is "<<prevolname<<" and postvol name is "<<
		//postvolname<<" at xyz = "<<ParentPosition[0]/CLHEP::cm<<" "<<ParentPosition[1]/CLHEP::cm<<" "<<
		//ParentPosition[2]/CLHEP::cm<<std::endl;
	if(prevolname.contains("TargetHallAndHorn1") && postvolname.contains("Horn1PolyM1"))
          //  && !(postvolname.contains("TargetHall")))
	{
      //  std::cout<<"trkx2 "<<ParentPosition[0]/CLHEP::cm<<" from "<<prevolname<<" to "<<postvolname<<std::endl;
   	trkx[2] = ParentPosition[0]/CLHEP::cm;
	trky[2] = ParentPosition[1]/CLHEP::cm;
	trkz[2] = ParentPosition[2]/CLHEP::cm;
	trkpx[2] = ParentMomentum[0]/CLHEP::GeV;
	trkpy[2] = ParentMomentum[1]/CLHEP::GeV;
	trkpz[2] = ParentMomentum[2]/CLHEP::GeV;
	}
	//if(postvolname.contains("Horn2"))std::cout<<" Postvolname contains Horn2 "<< postvolname<< " and prevol name is "<<
	//	prevolname<<" at z = "<<ParentPosition[2]/CLHEP::cm<<std::endl;
	if(prevolname.contains("Horn1PolyM1")&& postvolname.contains("TargetHallAndHorn1"))
	{     
	//std::cout<<"trkx3 "<<ParentPosition[0]/CLHEP::cm<<" from "<<prevolname<<" to "<<postvolname<<" and "<<ParentPosition[2]/CLHEP::cm<<std::endl;  
	trkx[3] = ParentPosition[0]/CLHEP::cm;
	trky[3] = ParentPosition[1]/CLHEP::cm;
	trkz[3] = ParentPosition[2]/CLHEP::cm;
	trkpx[3] = ParentMomentum[0]/CLHEP::GeV;
	trkpy[3] = ParentMomentum[1]/CLHEP::GeV;
	trkpz[3] = ParentMomentum[2]/CLHEP::GeV;
	}
  	if(ii==h2entry)
	{ //need to make sure we dont include the particle exiting horn2 condition.
	//std::cout<<"trkx4 "<<ParentPosition[0]/CLHEP::cm<<" from "<<prevolname<<" to "<<postvolname<<std::endl;  
	trkx[4] = ParentPosition[0]/CLHEP::cm;
	trky[4] = ParentPosition[1]/CLHEP::cm;
	trkz[4] = ParentPosition[2]/CLHEP::cm;
	trkpx[4] = ParentMomentum[0]/CLHEP::GeV;
	trkpy[4] = ParentMomentum[1]/CLHEP::GeV;
	trkpz[4] = ParentMomentum[2]/CLHEP::GeV;
	//std::cout<<" Entering from "<<prevolname<<" Going to "<<postvolname<<" at "<<
	//ParentPosition/CLHEP::cm<<std::endl;
	}
	if(ii==h2exit)
	{
	//std::cout<<"trkx5 "<<ParentPosition[0]/CLHEP::cm<<" from "<<prevolname<<" to "<<postvolname<<std::endl;  
	trkx[5] = ParentPosition[0]/CLHEP::cm;
	trky[5] = ParentPosition[1]/CLHEP::cm;
	trkz[5] = ParentPosition[2]/CLHEP::cm;
	trkpx[5] = ParentMomentum[0]/CLHEP::GeV;
	trkpy[5] = ParentMomentum[1]/CLHEP::GeV;
	trkpz[5] = ParentMomentum[2]/CLHEP::GeV;
	//std::cout<<"Entering from"<<prevolname<<" Going to "<<postvolname<<" at "<<ParentPosition/CLHEP::cm<<std::endl;
	}
	if(prevolname.contains("DecayPipeHall")&&postvolname.contains("DecayPipeVolume"))
	{
	//std::cout<<"trkx6 "<<ParentPosition[0]/CLHEP::cm<<" from "<<prevolname<<" to "<<postvolname<<std::endl;  
	trkx[6] = ParentPosition[0]/CLHEP::cm;
	trky[6] = ParentPosition[1]/CLHEP::cm;
	trkz[6] = ParentPosition[2]/CLHEP::cm;
	trkpx[6] = ParentMomentum[0]/CLHEP::GeV;
	trkpy[6] = ParentMomentum[1]/CLHEP::GeV;
	trkpz[6] = ParentMomentum[2]/CLHEP::GeV;
	}
	//!!!LOG_WARN<<"Commenting out these for now. Need to find out if it is still relevant";
	const double NomH1InnerRad = 0;//PR.GetValue<G4double>("HornA","NeckInnerRadius")/CLHEP::cm;
	const double NomH1NeckZloc = 0;//PR.GetValue<G4double>("HornA","NeckZPosition")/CLHEP::cm;
	double OptH1InnerRad = 0.0;
	double OptH1NeckZLoc = 0.0;
	//if(PR.GetValue<G4bool>("HornA","UsePolycone")||PR.GetValue<G4int>("Horn","NumberOfHornsPolycone") >0){
	  //OptH1InnerRad = 
	  //PR.GetValue<G4double>("HornA","PolyInnerConductorRadius")/CLHEP::cm;
	//OptH1NeckZLoc = PR.GetValue<G4double>("HornA","PolyInnerConductorZCoord")/CLHEP::cm; //This way the target interactions are not ignored
	//} //1 for the inner neck radius...see DUNECDR_Optimized.mac in macros.
	double H1NeckInnerRad = 0.0;
	double H1NeckZLoc = 0.0;
	if(NomH1InnerRad != 0){
	H1NeckInnerRad = NomH1InnerRad;
	H1NeckZLoc = NomH1NeckZloc;
	}
	else {
	H1NeckInnerRad = OptH1InnerRad;
	H1NeckZLoc = OptH1NeckZLoc;	
	}
	//std::cout<<H1NeckZLoc<< " is neck NLocation"<<std::endl;
	//const double H1NeckInnerRad = (aPlacementHandler->GetHorn1NeckInnerRadius())/CLHEP::cm;
	//!!!LOG_WARN<<"Commenting out these for now. Need to find out if it is still relevant";
	const double H2NeckInnerRad = 0.;//PR.GetValue<G4double>("HornB","NeckInnerRadius")/CLHEP::cm;
	//std::cout<<"Horn1neck and horn2 neck inner rad are" << H1NeckInnerRad <<" "<<H2NeckInnerRad<<std::endl;
//Exclude the particles through the neck of the horns.
	if((sqrt(ParentPosition[0]*ParentPosition[0]+ParentPosition[1]*ParentPosition[1])<H1NeckInnerRad)&&ParentPosition[2]>H1NeckZLoc)
	{
	trkx[2]=99999;
	trky[2]=99999;
	trkz[2]=99999;
	}
	if(sqrt(ParentPosition[0]*ParentPosition[0]+ParentPosition[1]*ParentPosition[1])<H2NeckInnerRad)
	{
	trkx[4]=99999;
	trky[4]=99999;
	trkz[4]=99999;
	}
	}
	    
  ParentMomentum = NuParentTrack->GetMomentum(npoint-1);
  ParentPosition = (NuParentTrack->GetPoint(npoint-1)->GetPosition()/CLHEP::m)*CLHEP::m;
  trkx[7] = ParentPosition[0]/CLHEP::cm;
  trky[7] = ParentPosition[1]/CLHEP::cm;
  trkz[7] = ParentPosition[2]/CLHEP::cm;
  trkpx[7] = ParentMomentum[0]/CLHEP::GeV;
  trkpy[7] = ParentMomentum[1]/CLHEP::GeV;
  trkpz[7] = ParentMomentum[2]/CLHEP::GeV;


     fDk2Nu->traj.clear();
     
    for(G4int ii = 0;ii<10;++ii){
	//bsim::Traj tmp_traj;
	tmp_traj.trkx = trkx[ii];
	tmp_traj.trky = trky[ii];
	tmp_traj.trkz = trkz[ii];
	tmp_traj.trkpx = trkpx[ii];
	tmp_traj.trkpy = trkpy[ii];
	tmp_traj.trkpz = trkpz[ii];
        //standard write out	
	fDk2Nu->traj.push_back(tmp_traj);
    }
      
     // Last step : compute the so-called "location weights" for 3 detectors. 
     //
     
     
     CalcLocationWeights(fDkMeta, fDk2Nu,pRunManager->GetUseRealisticNearDetectorVolume());  
     // 
     // Check the weights..
     //
     for (size_t kLoc = 0; kLoc != fDkMeta->location.size(); kLoc++) {
       if ((!std::isnan(fDk2Nu->nuray[kLoc].E)) && (!std::isnan(fDk2Nu->nuray[kLoc].wgt))) continue;
       std::cerr << " LBNEAnalysis::FillNeutrinoNtuple Problem with detector weight calculation for location "
                << kLoc << std::endl;
		
       std::cerr << " Decay Vertex : X = " << fDk2Nu->decay.vx << " Y = " 
                 << fDk2Nu->decay.vy << " Z = " << fDk2Nu->decay.vz << std::endl;
       std::cerr << " Original track position " << pos.x() << " / " << pos.y() << " / " << pos.z() << std::endl;	 
       std::cerr << " Decay Momentum : " << fDk2Nu->decay.pdpx 
                 << " / " <<  fDk2Nu->decay.pdpy << " / " << fDk2Nu->decay.pdpy << std::endl;
       std::cerr << " Neutrino from G4 decay momentum " << NuMomentum[0]/CLHEP::GeV
                << "/ " <<  NuMomentum[1]/CLHEP::GeV << " / " << NuMomentum[2]/CLHEP::GeV << std::endl;
       std::cerr << " decay type " << fDk2Nu->decay.ptype << " parent name " << parent_name <<std::endl;
		       
     }
//     std::cerr << " Weight and energy for E [G4]  = " << track.GetTotalEnergy()/CLHEP::GeV << " CLHEP::GeV " << std::endl;
//     for (size_t kDet = 0; kDet != 3; kDet++ ) { 
//       std::cerr << " E [CLHEP::GeV] " << fDk2Nu->nuray[kDet].E << " Weight " << fDk2Nu->nuray[kDet].wgt << std::endl; 
//     } 
  } // on filling the Dk2nu Ntuple. 
  
   unsigned int ndets = fXdet_near.size();
   for(unsigned int idet = 0; idet < ndets; ++idet)
    if (pRunManager->GetCreateOutput()) {
      fLBNEOutNtpData->NdxdzNear[idet] = (x-fXdet_near[idet])/(z-fZdet_near[idet]);
      fLBNEOutNtpData->NdydzNear[idet] = (y-fYdet_near[idet])/(z-fZdet_near[idet]);
      
      LBNENuWeight nuwgh;
      G4double nu_wght;
      G4double nu_energy;
      std::vector<double> r_det;
      r_det.push_back(fXdet_near[idet]/CLHEP::cm);
      r_det.push_back(fYdet_near[idet]/CLHEP::cm);
      r_det.push_back(fZdet_near[idet]/CLHEP::cm);
      nuwgh.GetWeight(fLBNEOutNtpData, r_det,nu_wght,nu_energy);
      fLBNEOutNtpData->NenergyN[idet] = nu_energy; //in CLHEP::GeV
      fLBNEOutNtpData->NWtNear[idet]  = nu_wght;
    }
    //end near det

   //
   //Far Detector
   
   if(fXdet_far.size() != fYdet_far.size() || 
      fXdet_far.size() != fYdet_far.size() ||
      fYdet_far.size() != fZdet_far.size())
   {
      G4cout << "LBNEAnalysis::FillNeutrinoNtuple - "
	     << "Far Detector vectors are not the same size." << G4endl; 
   }

//   const int ntypeBefWeight = fLBNEOutNtpData->Ntype;  Old statement, lost history... Paul Lebrun, Feb. 2015.     
   
   ndets = fXdet_far.size();
   if (pRunManager->GetCreateOutput()) {
     for(unsigned int idet = 0; idet < ndets; ++idet)
     {
        fLBNEOutNtpData->NdxdzFar[idet] = (x-fXdet_far[idet])/(z-fZdet_far[idet]);
        fLBNEOutNtpData->NdydzFar[idet] = (y-fYdet_far[idet])/(z-fZdet_far[idet]);
      
        LBNENuWeight nuwgh;
        G4double nu_wght;
        G4double nu_energy;
        std::vector<double> r_det;
        r_det.push_back(fXdet_far[idet]/CLHEP::cm);
        r_det.push_back(fYdet_far[idet]/CLHEP::cm);
        r_det.push_back(fZdet_far[idet]/CLHEP::cm);
        nuwgh.GetWeight(fLBNEOutNtpData, r_det,nu_wght,nu_energy);
        fLBNEOutNtpData->NenergyF[idet] = nu_energy; //in CLHEP::GeV
        fLBNEOutNtpData->NWtFar[idet]   = nu_wght;
     }
    }
    
    
    //Horn info starts here Amit Bashyal
   if(pRunManager->GetCreateOutput()){

     G4int numberOfPoints            = NuParentTrack->GetPointEntries();
    // std::cout<<NuParentTrack->GetPDGEncoding()<<std::endl;
     G4ThreeVector ParticlePosition1 = NuParentTrack->GetPoint(0)->GetPosition();
     // std::cout<<ParticlePosition1/CLHEP::cm<<std::endl;
     for (G4int ii=numberOfPoints-1; ii > -1; --ii)
     {
      
      G4String prevolname = NuParentTrack->GetPreStepVolumeName(ii);
      
      G4String postvolname = "";
      if(ii < numberOfPoints-1) postvolname = NuParentTrack->GetPreStepVolumeName(ii+1);
      //std::cout<<postvolname<<std::endl;
      G4ThreeVector ParticleMomentum = NuParentTrack->GetMomentum(ii);  
      //std::cout<<ParticleMomentum<<"   "<<"eventid"<<fLBNEOutNtpData->evtno<<"   "<<"trackid "<<NuParentTrack->GetTrackID()<<std::endl;            
      G4ThreeVector ParticlePosition = NuParentTrack->GetPoint(ii)->GetPosition();
      if (((numberOfPoints - ii) < 3) || (ii < 2))
      {
      //++count;
      //if(count > 1)
//      std::cout << "eventid: " << fLBNEOutNtpData->evtno << " trackid: " << trackID << " ii = " << ii 
//      << " particle = " << TrackTrajectory->GetParticleName()
//      << " prestepvolname = " << prevolname << " postvolname = " << postvolname 
//      << " steplength = " << steplength/mm << " mm" << std::endl;
      }
    
           //
      //particle created in the target
      // For the neutrino ancestors passing through Horn 1 end plane Amit Bashyal
      if (prevolname.contains("Horn1TrackingPlane"))
      {
	 fLBNEOutNtpData -> h1posx = ParticlePosition[0]/CLHEP::cm;
	 fLBNEOutNtpData -> h1posy = ParticlePosition[1]/CLHEP::cm;
	 fLBNEOutNtpData -> h1posz = ParticlePosition[2]/CLHEP::cm;
	 fLBNEOutNtpData -> h1momx = ParticleMomentum[0]/CLHEP::GeV;
	 fLBNEOutNtpData -> h1momy = ParticleMomentum[1]/CLHEP::GeV;
	 fLBNEOutNtpData -> h1momz = ParticleMomentum[2]/CLHEP::GeV;
	 fLBNEOutNtpData ->h1trackid = NuParentTrack->GetTrackID();
      }
      
      if(prevolname.contains("Horn2TrackingPlane"))
      { //For the Neutrino Ancestors passing through Horn 2 end plane Amit Bashyal
	 fLBNEOutNtpData -> h2posx = ParticlePosition[0]/CLHEP::cm;
	 fLBNEOutNtpData -> h2posy = ParticlePosition[1]/CLHEP::cm;
	 fLBNEOutNtpData -> h2posz = ParticlePosition[2]/CLHEP::cm;
	 fLBNEOutNtpData -> h2momx = ParticleMomentum[0]/CLHEP::GeV;
	 fLBNEOutNtpData -> h2momy = ParticleMomentum[1]/CLHEP::GeV;
	 fLBNEOutNtpData -> h2momz = ParticleMomentum[2]/CLHEP::GeV;
         fLBNEOutNtpData ->h2trackid = NuParentTrack->GetTrackID();
      } 

      if(prevolname.contains("Horn3TrackingPlane"))
	{ //For the Neutrino Ancestors passing through Horn 3 end plane Sudeshna Ganguly                                                                 
	  fLBNEOutNtpData -> h3posx = ParticlePosition[0]/CLHEP::cm;
	  fLBNEOutNtpData -> h3posy = ParticlePosition[1]/CLHEP::cm;
	  fLBNEOutNtpData -> h3posz = ParticlePosition[2]/CLHEP::cm;
	  fLBNEOutNtpData -> h3momx = ParticleMomentum[0]/CLHEP::GeV;
	  fLBNEOutNtpData -> h3momy = ParticleMomentum[1]/CLHEP::GeV;
	  fLBNEOutNtpData -> h3momz = ParticleMomentum[2]/CLHEP::GeV;
	  fLBNEOutNtpData ->h3trackid = NuParentTrack->GetTrackID();
	}
      /*if(prevolname.contains("PreTargetTrackingPlane"))
	{ //For the Neutrino Ancestors passing through PreTarget plane -Pierce Weatherly
	  fLBNEOutNtpData -> h3posx = ParticlePosition[0]/CLHEP::cm;
	  fLBNEOutNtpData -> h3posy = ParticlePosition[1]/CLHEP::cm;
	  fLBNEOutNtpData -> h3posz = ParticlePosition[2]/CLHEP::cm;
	  fLBNEOutNtpData -> h3momx = ParticleMomentum[0]/CLHEP::GeV;
	  fLBNEOutNtpData -> h3momy = ParticleMomentum[1]/CLHEP::GeV;
	  fLBNEOutNtpData -> h3momz = ParticleMomentum[2]/CLHEP::GeV;
	  fLBNEOutNtpData ->h3trackid = NuParentTrack->GetTrackID();
	}*/

     }//end for loop (G4int ii=numberOfPoints-1; ii > -1; --ii)
   }//end if (pRunManager->GetCreateOutput())
      
   G4int trackID                   = track.GetParentID();
   LBNETrajectory* TrackTrajectory = GetTrajectory(trackID);         
   

   while (trackID > 0)
   {
      LBNEAnalysis::TrackThroughGeometry(TrackTrajectory);
      
      trackID = TrackTrajectory->GetParentID();
      if(trackID > 0) TrackTrajectory = GetTrajectory(trackID);      

//       std::cerr << " Fill Ntuple, Trajectory access for track ancestry " << trackID 
//	      << " From trajectory " << TrackTrajectory->GetParticleDefinition()->GetParticleName() 
//	      << " Parent Track ID " <<   TrackTrajectory->GetParentID()
//	      << " num Points " << TrackTrajectory->GetPointEntries() << std::endl;
	        

   }//end while trackID > 0
   //end tracking through geometry

	  //##################################################################################################
	  //###########################		Done. Fill Tree.	######################################
	  //##################################################################################################
  if (pRunManager->GetCreateOutput()) fOutTree->Fill();  
  if (pRunManager->GetCreateDk2NuOutput()) {
	int dummy_int = -999999;
   	double dummy_dbl = -999999.;
	std::string dummy_str = "0";
	//20191122 -Pierce Weatherly: Retain or Remove Info Options Requested by the User  -----------------------------------------------------------------------------------------------------------------------------------
	//20191120 -Pierce Weatherly: if user only wants the Nu2Mu related info, most of it has overlap with flux-related info in the decay struct. So, Don't clear it.	// if(!pRunManager->GetMinimizeDk2NuOutputKeepingFlux() && 
	//					pRunManager->GetMinimizeDk2NuOutputKeepingNu2Mu() ){}
	//20191120 -Pierce Weatherly: if user only wants the flux-related info, it is in decay. The Nu2Mu-related info is in  tgtexit, ppvx, ppvy, ppvz, nuray
	if(pRunManager->GetMinimizeDk2NuOutputKeepingPPFX()){	// reduce_ppfx
		// Retain Decay Info: nimpwt, ntype, vz. Just keep all the decay info for the flux calcs anyway		
		// Retain NuRay information wgt and E. Don't need px, py, pz
		// Must retain vdbl and vint since A. Bashal saves ppfx stuff in those vector objects
		if(!pRunManager->GetMinimizeDk2NuOutputKeepingNu2Mu()){ 	// if keep Nu2Mu is false, remove the extra nuray info
				//  Need all Nuray?
		    for(int kk=0; kk < (int) fDk2Nu->nuray.size(); kk++){ 
			fDk2Nu->nuray[kk].px = dummy_dbl;  
			fDk2Nu->nuray[kk].py = dummy_dbl;  
			fDk2Nu->nuray[kk].pz = dummy_dbl;  
		    }
			// tgtexit info to keep: tpx/y/z, tvx/y/z, and tptype. Only tgen is reset
		    fDk2Nu->tgtexit.tgen = dummy_int;
		}
		// ancestor
		for(int kk=0; kk < (int) fDk2Nu->ancestor.size(); kk++){
		    // fDk2Nu->ancestor[kk].nucleus = dummy_int;  	// Do we actually need this one? Yes, Antoni Aduszkiewicz needs it
		    fDk2Nu->ancestor[kk].startt = -dummy_dbl;
		    fDk2Nu->ancestor[kk].polx = dummy_dbl; 
		    fDk2Nu->ancestor[kk].poly = dummy_dbl;
		    fDk2Nu->ancestor[kk].polz = dummy_dbl;
		    // fDk2Nu->ancestor[kk].imat = dummy_str;		// Do we actually need this one?
		}
	}
        if(pRunManager->GetRemoveFromDk2NuOutputDecay()){ // User removes Decay Struct Dk2Nu OUTPUT USER OVERRIDE: Decay Struct Removed from Output by User. Set to dummy values.
		// Dont clear, just set values to blah
     		fDk2Nu->decay.norig = dummy_int;
     		fDk2Nu->decay.ndecay = dummy_int;
     		fDk2Nu->decay.ntype= dummy_int;
     		fDk2Nu->decay.vx = dummy_dbl;
     		fDk2Nu->decay.vy = dummy_dbl;
     		fDk2Nu->decay.vz = dummy_dbl;
     		fDk2Nu->decay.pdpx = dummy_dbl;
     		fDk2Nu->decay.pdpy = dummy_dbl;
     		fDk2Nu->decay.pdpz = dummy_dbl;
     		fDk2Nu->decay.ppdxdz = dummy_dbl;
		fDk2Nu->decay.ppdydz = dummy_dbl;
     		fDk2Nu->decay.pppz   = dummy_dbl;
     		fDk2Nu->decay.ppenergy = dummy_dbl;
     		fDk2Nu->decay.ppmedium = dummy_int;
     		fDk2Nu->decay.ptype = dummy_int;
		fDk2Nu->decay.muparpx = dummy_dbl;
		fDk2Nu->decay.muparpy = dummy_dbl;
		fDk2Nu->decay.muparpz = dummy_dbl;
		fDk2Nu->decay.mupare = dummy_dbl;
		fDk2Nu->decay.necm = dummy_dbl;
		fDk2Nu->decay.nimpwt = dummy_dbl;
	}
        if(pRunManager->GetRemoveFromDk2NuOutputNuRay()){ // User removes NuRay Struct Dk2Nu OUTPUT USER OVERRIDE: NuRay Struct Removed from Output by User. Set to dummy values.
		fDk2Nu->nuray.clear();
		//Probably need to put some dummy info here so that it doesn't break during future read in. By just clearing, the actual structs are not written to the Dk2Nu tree.
		bsim::NuRay nuray0(dummy_dbl,dummy_dbl,dummy_dbl,dummy_dbl,dummy_dbl);		// nuray.px, py, pz, E, wgt		
		fDk2Nu->nuray.push_back(nuray0);
	}
        if(pRunManager->GetRemoveFromDk2NuOutputPPVxyz()){ // User removes PPVxyz Vars Dk2Nu OUTPUT USER OVERRIDE: PPVxyz Vars (ppvx, ppvy, ppvz) Removed from Output by User. Set to dummy values.
		fDk2Nu->ppvx = dummy_dbl;
		fDk2Nu->ppvy = dummy_dbl;
		fDk2Nu->ppvz = dummy_dbl;
	}
        if(pRunManager->GetRemoveFromDk2NuOutputTgtExit()){ // User removes TgtExit Struct Dk2Nu OUTPUT USER OVERRIDE: TgtExit Struct Removed from Output by User. Set to dummy values.
		bsim::TgtExit tgt0; 	// Doesn't work: = {dummy_dbl,dummy_dbl,dummy_dbl,dummy_dbl,dummy_dbl,dummy_dbl,dummy_int,dummy_int}; // tgtexit.tvx, vy, vz, px, py, pz, ptype(int) tgen(int)
			tgt0.tvx = tgt0.tvy = tgt0.tvz = tgt0.tpx = tgt0.tpy = tgt0.tpz = dummy_dbl;
			tgt0.tptype = tgt0.tgen = dummy_int; 
		fDk2Nu->tgtexit = tgt0;
	}
        if(pRunManager->GetRemoveFromDk2NuOutputAncestor()){ // User Retains Ancestor Struct Dk2Nu OUTPUT USER OVERRIDE: Ancestor Struct Removed from Output by User. Set to dummy values.
		fDk2Nu->ancestor.clear();
		// Probably need to put some dummy info here so that it doesn't break during future read in. By just clearing, the actual structs are not written to the Dk2Nu tree.
		bsim::Ancestor anc0;
		     	anc0.pdg = anc0.nucleus = dummy_int; // t->GetPDGNucleus();
       			anc0.startx = anc0.starty = anc0.startz = anc0.startt = dummy_dbl; // x1rst[2]/CLHEP::cm;    // t->GetTimeStart(); // ? Units?
       			anc0.startpx = anc0.startpy = anc0.startpz = dummy_dbl; 	// p1rst[0]/CLHEP::GeV;
       			anc0.stoppx = anc0.stoppy = anc0.stoppz = dummy_dbl;		// pLast[0]/CLHEP::GeV;
       			anc0.polx = anc0.poly = anc0.polz = dummy_dbl;		// pol[0];
	       		anc0.pprodpx = anc0.pprodpy = anc0.pprodpz = dummy_dbl;		// momatProd[0]/CLHEP::GeV;
	       		anc0.proc = dummy_str;			// t->GetProcessName();
	       		anc0.ivol = dummy_str;			// volname; //string
	       		anc0.imat = dummy_str;			// t->GetMaterialName1rst();
	        fDk2Nu->ancestor.push_back(anc0);
	}
        if(pRunManager->GetRemoveFromDk2NuOutputTraj()){ // User Retains Traj Struct Dk2Nu OUTPUT USER OVERRIDE: Traj Struct Removed from Output by User. Set to dummy values.
        	fDk2Nu->traj.clear();
		bsim::Traj traj0;	//Doesn't like  = {dummy_dbl,dummy_dbl,dummy_dbl,dummy_dbl,dummy_dbl,dummy_dbl}; // traj.trkx, y, z, trkpx, py, pz
			traj0.trkx = traj0.trky = traj0.trkz = traj0.trkpx = traj0.trkpy = traj0.trkpz = dummy_dbl;
		fDk2Nu->traj.push_back(traj0);
	}
        if(pRunManager->GetRemoveFromDk2NuOutputFlagbits()){ // User Retains Bool Flagbits Dk2Nu OUTPUT USER OVERRIDE: Bool Flagbits Removed from Output by User. Set to dummy values.
		fDk2Nu->flagbits = 0;
	}
        if(pRunManager->GetRemoveFromDk2NuOutputVint()){ // User Retains Vint Vector Dk2Nu OUTPUT USER OVERRIDE: Vint Vector Removed from Output by User. Set to dummy values.
		fDk2Nu->vint.clear();
		fDk2Nu->vint.push_back(dummy_int);
	}
        if(pRunManager->GetRemoveFromDk2NuOutputVdbl()){ // User Retains Vdbl Vector Dk2Nu OUTPUT USER OVERRIDE: Vdbl Vector Removed from Output by User. Set to dummy values.
		fDk2Nu->vdbl.clear();
		fDk2Nu->vdbl.push_back(dummy_dbl);
	}
	//end of what was added by -Pierce Weatherly
      fOutTreeDk2Nu->Fill(); 
  } 
  //
  // Write to ascii file
  //
  if (pRunManager->GetCreateASCIIOutput())
  {
     std::string asciiFileName = pRunManager->GetOutputASCIIFileName();
     std::ofstream asciiFile(asciiFileName.c_str(), std::ios::app);
     if(asciiFile.is_open())
     {
	asciiFile << fLBNEOutNtpData->Ntype<< " " << fLBNEOutNtpData->Nenergy << " " 
		  << fLBNEOutNtpData->NenergyN[0] << " " << fLBNEOutNtpData->NWtNear[0];
	asciiFile << " " << fLBNEOutNtpData->NenergyF[0] << " " << fLBNEOutNtpData->NWtFar[0] 
		  <<" "<<fLBNEOutNtpData->Nimpwt<< G4endl; 
	asciiFile.close();
     }
  }

}//end

//---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
//
void LBNEAnalysis::FillTrackingNtuple(const G4Track& track, LBNETrajectory* currTrajectory)
{
   
   LBNERunManager* pRunManager = 
       dynamic_cast<LBNERunManager*>(G4RunManager::GetRunManager());
       
   if (!pRunManager->GetCreateOutput()) return;

   fLBNEOutNtpData -> Clear();

   LBNEPrimaryGeneratorAction *NPGA = 
      (LBNEPrimaryGeneratorAction*)(pRunManager)->GetUserPrimaryGeneratorAction();




   fLBNEOutNtpData->protonN    = NPGA->GetProtonNumber();
   
   fLBNEOutNtpData->run        = pRunManager->GetCurrentRun()->GetRunID();
   fLBNEOutNtpData->evtno      = pRunManager->GetCurrentEvent()->GetEventID();
   fLBNEOutNtpData->beamHWidth = NPGA->GetBeamSigmaX()/CLHEP::cm;
   fLBNEOutNtpData->beamVWidth = NPGA->GetBeamSigmaY()/CLHEP::cm;
   fLBNEOutNtpData->beamX      = NPGA->GetBeamOffsetX()/CLHEP::cm;
   fLBNEOutNtpData->beamY      = NPGA->GetBeamOffsetY()/CLHEP::cm;
   
   //G4int particleID = track.GetParentID();
   G4ThreeVector protonOrigin = NPGA->GetProtonOrigin();
   fLBNEOutNtpData->protonX            = protonOrigin[0];
   fLBNEOutNtpData->protonY            = protonOrigin[1];
   fLBNEOutNtpData->protonZ            = protonOrigin[2];
   
   G4ThreeVector protonMomentum = NPGA->GetProtonMomentum();
   fLBNEOutNtpData->protonPx             = protonMomentum[0];
   fLBNEOutNtpData->protonPy             = protonMomentum[1];
   fLBNEOutNtpData->protonPz             = protonMomentum[2];
   
   auto& PR=LBNFParameterRegistry::Instance();
   fLBNEOutNtpData->nuTarZ      = PR.GetValue<G4double>("Target","LengthIntoHorn"); // A better info that the somewhat meaningless Z0 
   fLBNEOutNtpData->hornCurrent = PR.GetValue<G4double>("Horn","Current")/CLHEP::ampere/1000.;

   G4int trackID                   = track.GetTrackID();
   G4String currentTrackVolName    = track.GetVolume() -> GetName();
   LBNETrajectory* TrackTrajectory = currTrajectory;

   //G4int eventID                   =  G4RunManager::GetRunManager()->GetCurrentEvent()->GetEventID();
   //std::cout << "Event: " << eventID << " TrackID: " << trackID << " curr vol = " << currentTrackVolName << std::endl;


   while (trackID > 0)
   {
      
      LBNEAnalysis::TrackThroughGeometry(TrackTrajectory);

      trackID = TrackTrajectory->GetParentID();
      if(trackID > 0) TrackTrajectory = GetTrajectory(trackID);

   }
  
   fOutTree->Fill();  
   
}

//-----------------------------------------------------------------------------------------
void LBNEAnalysis::TrackThroughGeometry(const LBNETrajectory* TrackTrajectory)
{
   G4int trackID = TrackTrajectory-> GetTrackID();

   G4int numberOfPoints            = TrackTrajectory->GetPointEntries();
   
   for (G4int ii=numberOfPoints-1; ii > -1; --ii)
   {
      
      G4String prevolname = TrackTrajectory->GetPreStepVolumeName(ii);
      G4String postvolname = "";
      if(ii < numberOfPoints-1) postvolname = TrackTrajectory->GetPreStepVolumeName(ii+1);
      
      G4ThreeVector ParticleMomentum = TrackTrajectory->GetMomentum(ii);              
      G4ThreeVector ParticlePosition = TrackTrajectory->GetPoint(ii)->GetPosition();
      
      if (((numberOfPoints - ii) < 3) || (ii < 2))
      {
      //++count;
//      G4double steplength = TrackTrajectory->GetStepLength(ii);              
      //if(count > 1)
//      std::cout << "eventid: " << fLBNEOutNtpData->evtno << " trackid: " << trackID << " ii = " << ii 
//      << " particle = " << TrackTrajectory->GetParticleName()
//      << " prestepvolname = " << prevolname << " postvolname = " << postvolname 
//      << " steplength = " << steplength/mm << " mm" << std::endl;
      }
    
      TrackPoint_t TrkPt;
      TrkPt.type = LBNEParticleCode::AsInt(LBNEParticleCode::StringToEnum(TrackTrajectory->GetParticleName()));
      TrkPt.x     = ParticlePosition[0]/CLHEP::cm;
      TrkPt.y     = ParticlePosition[1]/CLHEP::cm;
      TrkPt.z     = ParticlePosition[2]/CLHEP::cm;
      TrkPt.px    = ParticleMomentum[0]/CLHEP::GeV;
      TrkPt.py    = ParticleMomentum[1]/CLHEP::GeV;
      TrkPt.pz    = ParticleMomentum[2]/CLHEP::GeV;
      TrkPt.trkid = trackID;
      TrkPt.impwt = TrackTrajectory->GetNImpWt();
      TrkPt.gen   = (TrackTrajectory->GetTgen())-1;
      
      //
      //particle created in the target
      //
      if (prevolname.contains("TargetFin") && ii==0)
      {
	 fLBNEOutNtpData -> AddTrkPoint(TrkPoint::StringToEnum("Target"), TrkPt);
      }
      //
      //particle as exits target
      //
      if ((prevolname.contains("Target")) && 
           postvolname.contains("Horn1") && (!postvolname.contains("Target")))
      {
	 /*if(fLBNEOutNtpData->evtno == 1450 || fLBNEOutNtpData->evtno == 1679)
	   {
	   std::cout << "EVENT ID: " << fLBNEOutNtpData->evtno << std::endl;
	   std::cout << "   LBNEAnalysis particle exiting target..." << std::endl;
	   std::cout << "      track id = " <<  TrkPt.trkid << std::endl;
	   std::cout << "      type     = " <<  TrkPt.type << std::endl;
	   std::cout << "      x pos    = " <<  TrkPt.x << std::endl;
	   std::cout << "      y pos    = " <<  TrkPt.y << std::endl;
	   std::cout << "      z pos    = " <<  TrkPt.z << std::endl;
	   std::cout << "      px mom   = " <<  TrkPt.px << std::endl;
	   std::cout << "      py mom   = " <<  TrkPt.py << std::endl;
	   std::cout << "      pz mom   = " <<  TrkPt.pz << std::endl;
	   std::cout << "   LBNEAnalysis Nu Parent found exiting target..." << std::endl;
	   std::cout << "      track id = " <<  tptrkid << std::endl;
	   std::cout << "      type     = " <<  fLBNEOutNtpData->tptype << std::endl;
	   std::cout << "      x pos    = " <<  fLBNEOutNtpData->tvx << std::endl;
	   std::cout << "      y pos    = " <<  fLBNEOutNtpData->tvy << std::endl;
	   std::cout << "      z pos    = " <<  fLBNEOutNtpData->tvz << std::endl;
	   std::cout << "      px mom   = " <<  fLBNEOutNtpData->tpx << std::endl;
	   std::cout << "      py mom   = " <<  fLBNEOutNtpData->tpy << std::endl;
	   std::cout << "      pz mom   = " <<  fLBNEOutNtpData->tpz << std::endl;
	   }*/
	 
	 fLBNEOutNtpData -> AddTrkPoint(TrkPoint::StringToEnum("TargetExit"), TrkPt);
      }
      //
      //particle at plane of end of tgt. This only makes sense 
      //if only running with the target and target hall constructed.
      //otherwise this will
      //
      if (prevolname.contains("TgtEndPlane"))
      {
	 fLBNEOutNtpData -> AddTrkPoint(TrkPoint::StringToEnum("TargetEndPlane"), TrkPt);
      }


//      if(LBNEData->GetSimulation() == "Target Tracking") continue;
      //
      // The following volume names need updating.....
     // 

      //particle enters horn 1
      if ((prevolname.contains("Horn1TopLevelDownstr")) && postvolname.contains("Horn1TopLevelDownstr"))
      {
	 fLBNEOutNtpData -> AddTrkPoint(TrkPoint::StringToEnum("Horn1Enter"), TrkPt);
      }
      //particle at neck of horn 1 the last entry will be just before it leaves the neck
      //if (prevolname.contains("PH01-02"))
      if (prevolname.contains("Horn1DownstrPart1"))
      {
	 fLBNEOutNtpData -> AddTrkPoint(TrkPoint::StringToEnum("Horn1NeckPlane"), TrkPt);
      }
      //particle exists horn 1
      if ((prevolname.contains("Horn1")) && postvolname.contains("Tunnel"))
      {
	 fLBNEOutNtpData -> AddTrkPoint(TrkPoint::StringToEnum("Horn1Exit"), TrkPt);
      }
      //particle at end plane of horn 1
      if (prevolname.contains("PH01EndPlane"))
      {
	 fLBNEOutNtpData -> AddTrkPoint(TrkPoint::StringToEnum("Horn1EndPlane"), TrkPt);
      }
      //particle enters horn 2
      if ((prevolname.contains("Tunnel")) && postvolname.contains("Horn2"))
      {
	 fLBNEOutNtpData -> AddTrkPoint(TrkPoint::StringToEnum("Horn2Enter"), TrkPt);
      }
      //particle at neck of horn 2 the last entry will be just before it leaves the neck
      if (prevolname.contains("Horn2Part2"))
      {
	 fLBNEOutNtpData -> AddTrkPoint(TrkPoint::StringToEnum("Horn2NeckPlane"), TrkPt);
      }
      //particle exits horn 2
      if ((prevolname.contains("Horn2")) && postvolname.contains("Tunnel"))
      {
	 fLBNEOutNtpData -> AddTrkPoint(TrkPoint::StringToEnum("Horn2Exit"), TrkPt);
      }
      //particle at end plane of horn 2
      if (prevolname.contains("PH02EndPlane"))
      {
	 fLBNEOutNtpData -> AddTrkPoint(TrkPoint::StringToEnum("Horn2EndPlane"), TrkPt);
      }


      //particle enters horn 3                                                                                                                     
      if ((prevolname.contains("Tunnel")) && postvolname.contains("Horn3"))
	{
	  fLBNEOutNtpData -> AddTrkPoint(TrkPoint::StringToEnum("Horn3Enter"), TrkPt);
	}
      //particle at neck of horn 3 the last entry will be just before it leaves the neck                                                           
      if (prevolname.contains("Horn3Part2"))
	{
	  fLBNEOutNtpData -> AddTrkPoint(TrkPoint::StringToEnum("Horn3NeckPlane"), TrkPt);
	}
      //particle exits horn 3
                                                                                                              
      if ((prevolname.contains("Horn3")) && postvolname.contains("Tunnel"))
	{
	  fLBNEOutNtpData -> AddTrkPoint(TrkPoint::StringToEnum("Horn3Exit"), TrkPt);
	}
      //particle at end plane of horn 3                                                                                                            
      if (prevolname.contains("PH03EndPlane"))
	{
	  fLBNEOutNtpData -> AddTrkPoint(TrkPoint::StringToEnum("Horn3EndPlane"), TrkPt);
	}


      //Particle enters DP
      if ( (prevolname.contains("DecayPipeUsptrWindow")) &&  
           (postvolname.contains("DecayPipeVolume"))) {
	   
	   fLBNEOutNtpData -> AddTrkPoint(TrkPoint::StringToEnum("DPipeEnter"), TrkPt);
      }
      //Particle exits DP
      if ( (prevolname.contains("DecayPipe"))  && (postvolname.contains("Tunnel")))
	 
      {
       fLBNEOutNtpData -> AddTrkPoint(TrkPoint::StringToEnum("DPipeExit"), TrkPt);
      }
      
   }//end loop over npts in Track
   
}


//------------------------------------------------------------------------------------
LBNETrajectory* LBNEAnalysis::GetParentTrajectory(G4int parentID)
{

  LBNERunManager *pRunManager=
    dynamic_cast<LBNERunManager*>(G4RunManager::GetRunManager());

  if (pRunManager->GetVerboseLevel() == 10) {
   G4cout << "LBNEAnalysis::GetParentTrajectory() called." << G4endl;
  }
      
  G4TrajectoryContainer* container = 
    G4RunManager::GetRunManager()->GetCurrentEvent()->GetTrajectoryContainer();
  if(container==0) return 0;

  TrajectoryVector* vect = container->GetVector();
  G4VTrajectory* tr;
  G4int ii = 0; 
  while (ii<G4int(vect->size())){  
    tr = (*vect)[ii]; 
    LBNETrajectory* tr1 = (LBNETrajectory*)(tr);  
    if(tr1->GetTrackID() == parentID) return tr1; 
    ++ii; 
  }

  return 0;
}

//----------------------------------------------------------------------------------------------------------
LBNETrajectory* LBNEAnalysis::GetTrajectory(G4int trackID)
{
   G4TrajectoryContainer* container = G4RunManager::GetRunManager()->GetCurrentEvent()->GetTrajectoryContainer();
   
   if(container==0) 
   {
      G4cout << "LBNEAnalysis::GetTrajectory - PROBLEM: No Trajectory Container for track ID = " << trackID << endl;
      return 0;
   }   

   TrajectoryVector* vect = container->GetVector();
   G4VTrajectory* tr;
   G4int ii = 0; 
   while (ii < G4int(vect->size()))
   {  
      tr = (*vect)[ii]; 
      LBNETrajectory* tr1 = (LBNETrajectory*)(tr);  
      if(tr1->GetTrackID() == trackID) return tr1; 
      ++ii; 
   }

   G4cout << "LBNEAnalysis::GetTrajectory - PROBLEM: Failed to find track with ID = " << trackID << endl;
   
   return 0;
}
void LBNEAnalysis::setDetectorPositions() {  

  // Info passed along in the Ntuple files, old or new (Dk2Nu), so we place these data statements in one place. 
  
  const int nNear=5;
  const int nFar=3;
  G4double xdetNear[]    = { 0.       ,  0.      ,    11.50,     0.         ,     25.84   };
  G4double ydetNear[]    = { 0.       ,  0.      ,    -3.08,     0.         ,     78.42   };
  G4double zdetNear[]    = {574.     ,1036.49   ,   1000.97,   1030.99     ,    745.25   };
  fDetNameNear.clear();
  fDetNameNear.push_back(std::string("LBNE"));
//  fDetNameNear.push_back(std::string("Minos"));
//  fDetNameNear.push_back(std::string("Nova"));
//  fDetNameNear.push_back(std::string("Minerva"));
//  fDetNameNear.push_back(std::string("MiniBooNE"));
  G4double xdetFar[]     = { 0.       , 0.        , 11040.   };
  G4double ydetFar[]     = { 0.       , 0.        , -4200.   };
  G4double zdetFar[]     = { 1297000. , 735340.  , 810450.   };
  fDetNameFar.clear();
  fDetNameFar.push_back(std::string("LBNE"));
//  fDetNameFar.push_back(std::string("Minos"));
//  fDetNameFar.push_back(std::string("Nova"));
  
//  get(xdetNear[0], "FluxAreaX0near");
//  get(ydetNear[0], "FluxAreaY0near");
//  get(zdetNear[0], "FluxAreaZ0near");
  
//  get(xdetFar[0], "FluxAreaX0far");
//  get(ydetFar[0], "FluxAreaY0far");
//  get(zdetFar[0], "FluxAreaZ0far");
   fXdet_near.clear();
   fYdet_near.clear();
   fZdet_near.clear();
//   
   fXdet_near.resize(nNear);
   fYdet_near.resize(nNear);
   fZdet_near.resize(nNear);

   for(G4int ii=0;ii<nNear;ii++){
     fXdet_near[ii] = xdetNear[ii]*CLHEP::m;
     fYdet_near[ii] = ydetNear[ii]*CLHEP::m;
     fZdet_near[ii] = zdetNear[ii]*CLHEP::m;
   }
   //Far Detector
   // Neutrino data at different points
   // need neutrino parent info to be filled in fLBNEOutNtpData by this point
   // 
   fXdet_far.clear();
   fYdet_far.clear();
   fZdet_far.clear();
   fXdet_far.resize(nFar);
   fYdet_far.resize(nFar);
   fZdet_far.resize(nFar);
   
  for(G4int ii=0;ii<nFar;ii++){
    fXdet_far[ii] = xdetFar[ii]*CLHEP::m;
    fYdet_far[ii] = ydetFar[ii]*CLHEP::m;
    fZdet_far[ii] = zdetFar[ii]*CLHEP::m;
  }
   

}
//---------------------------------------------------------------------------- 
//---- for tracking planes
void LBNEAnalysis::FillTrackingPlaneData(const G4Step& step){

  LBNERunManager *pRunManager=
    dynamic_cast<LBNERunManager*>(G4RunManager::GetRunManager());

 if (pRunManager->GetCreateTrkPlaneOutput()){

  if(fNParticles < kMaxP){
    G4Track *track = step.GetTrack();
    LBNETrackInformation *info =
    (LBNETrackInformation*)(track->GetUserInformation());
    if(info != 0){
      fNImpWt[fNParticles] = info->GetNImpWt();
    }
    G4StepPoint *point = step.GetPostStepPoint();
    G4ThreeVector pos = point->GetPosition();
    G4ThreeVector dir = point->GetMomentumDirection();
    G4ParticleDefinition *def = track->GetDefinition();
    fParticleX[fNParticles] = pos.x()/CLHEP::m;
    fParticleY[fNParticles] = pos.y()/CLHEP::m;
    fParticleZ[fNParticles] = pos.z()/CLHEP::m;
    fParticleDX[fNParticles] = dir.x();
    fParticleDY[fNParticles] = dir.y();
    fParticleDZ[fNParticles] = dir.z();
    fParticlePDG[fNParticles] = def->GetPDGEncoding();
    fParticleMass[fNParticles] = def->GetPDGMass();
    fParticleEnergy[fNParticles] = point->GetKineticEnergy()/CLHEP::GeV;
    fTrackID[fNParticles] = track->GetTrackID();
    fNParticles++;
  }
  // std::cout << "I stored muon data" << std::endl;

 }// end if track planes is on

}


void LBNEAnalysis::FillTrackingPlanePreTargetData(const G4Step& step){	// PreTarget for backscatter & Be Wires --Pierce Weatherly 20210924
  LBNERunManager *pRunManager = dynamic_cast<LBNERunManager*>(G4RunManager::GetRunManager());
  if (pRunManager->GetCreateTrkPlanePreTargetOutput()){
    G4Track *track = step.GetTrack();
    LBNETrackInformation *info = (LBNETrackInformation*)(track->GetUserInformation());
    if(info != 0){
      fPreTargetNImpWt = info->GetNImpWt();
    }

    if(track->GetCreatorProcess()!=0){
      fPreTargetCProcess = track->GetCreatorProcess()->GetProcessName();
      sprintf(fPreTargetCProcessName,"%s",fPreTargetCProcess.c_str());
      if( fPreTargetCProcess.contains("alphaInelastic"))fPreTargetCNProcess = 1;
      else if(fPreTargetCProcess.contains("AntiLambdaInelastic"))fPreTargetCNProcess = 2;
      else if(fPreTargetCProcess.contains("AntiNeutronInelastic"))fPreTargetCNProcess = 3;
      else if(fPreTargetCProcess.contains("AntiProtonInelastic"))fPreTargetCNProcess = 4;
      else if(fPreTargetCProcess.contains("AntiSigmaMinusInelastic"))fPreTargetCNProcess = 5;
      else if(fPreTargetCProcess.contains("AntiSigmaPlusInelastic"))fPreTargetCNProcess = 6;
      else if(fPreTargetCProcess.contains("AntiXiMinusInelastic"))fPreTargetCNProcess = 7;
      else if(fPreTargetCProcess.contains("Decay"))fPreTargetCNProcess = 8;
      else if(fPreTargetCProcess.contains("hadElastic"))fPreTargetCNProcess = 9;
      else if(fPreTargetCProcess.contains("KaonPlusInelastic"))fPreTargetCNProcess = 10;
      else if(fPreTargetCProcess.contains("KaonMinusInelastic"))fPreTargetCNProcess = 11;
      else if(fPreTargetCProcess.contains("KaonZeroLInelastic"))fPreTargetCNProcess = 12;
      else if(fPreTargetCProcess.contains("KaonZeroSInelastic"))fPreTargetCNProcess = 13;
      else if(fPreTargetCProcess.contains("LambdaInelastic"))fPreTargetCNProcess = 14;
      else if(fPreTargetCProcess.contains("NeutronInelastic"))fPreTargetCNProcess = 15;
      else if(fPreTargetCProcess.contains("PionMinusInelastic"))fPreTargetCNProcess = 16;
      else if(fPreTargetCProcess.contains("PionPlusInelastic"))fPreTargetCNProcess = 17;
      else if(fPreTargetCProcess.contains("ProtonInelastic"))fPreTargetCNProcess = 18;
      else if(fPreTargetCProcess.contains("SigmaMinusInelastic"))fPreTargetCNProcess = 19;
      else if(fPreTargetCProcess.contains("SigmaPlusInelastic"))fPreTargetCNProcess = 20;
      else if(fPreTargetCProcess.contains("XiMinusInelastic"))fPreTargetCNProcess = 21;
      else if(fPreTargetCProcess.contains("XiZeroInelastic"))fPreTargetCNProcess = 22;
      else if(fPreTargetCProcess.contains("tInelastic"))fPreTargetCNProcess = 23;
      else fPreTargetCNProcess = 25;
    }
    else{
      fPreTargetCProcess = "NA";
      sprintf(fPreTargetCProcessName,"p-beam_incident_p");
      fPreTargetCNProcess = 0;
    }
    const G4ThreeVector pmom = track->GetVertexMomentumDirection();
    bool include_protons_from_beam = pRunManager->GetIncludeProtonBeamInPreTargetTracking();
    // I think this requires the particles to undergo some kind of interaction first, or at least be traveling upstream. I don't want any of the the incident/initial protons from the beam.
    fIsIncidentBeamProton = (fPreTargetCNProcess != 0   ||   pmom.z() < 0. ) ? false : true;	// Backscatter condition:  (fPreTargetCNProcess != 0   ||   pmom.z() < 0. ) 
    if( include_protons_from_beam || (!include_protons_from_beam && !fIsIncidentBeamProton) ){	// include everything, or only include backscatter
    	const G4ThreeVector ppoint = track->GetVertexPosition();
    	fPreTargetPProductionDX = pmom.x();
    	fPreTargetPProductionDY = pmom.y();
    	fPreTargetPProductionDZ = pmom.z();
    	G4StepPoint *point = step.GetPostStepPoint();
    	G4ThreeVector pos = point->GetPosition();
    	G4ThreeVector dir = point->GetMomentumDirection();
    	G4ParticleDefinition *def = track->GetDefinition();
    	G4ThreeVector mom = point->GetMomentum();
    	fPreTargetPProductionX = ppoint.x()/CLHEP::cm;
    	fPreTargetPProductionY = ppoint.y()/CLHEP::cm;
    	fPreTargetPProductionZ = ppoint.z()/CLHEP::cm;
    	fPreTargetParticlePX = mom.x()/CLHEP::GeV;
    	fPreTargetParticlePY = mom.y()/CLHEP::GeV;
    	fPreTargetParticlePZ = mom.z()/CLHEP::GeV;
    	fPreTargetParticlePXPZ = mom[0]/mom[2];
    	fPreTargetParticlePYPZ = mom[1]/mom[2];
    	fPreTargetParticleX = pos.x()/CLHEP::cm;
    	fPreTargetParticleY = pos.y()/CLHEP::cm;
    	fPreTargetParticleZ = pos.z()/CLHEP::cm;
    	fPreTargetParticleDX = dir.x();
    	fPreTargetParticleDY = dir.y();
    	fPreTargetParticleDZ = dir.z();
    	fPreTargetParticlePDG = def->GetPDGEncoding();
    	fPreTargetParticleMass = def->GetPDGMass();
    	fPreTargetParticleEnergy = point->GetTotalEnergy()/CLHEP::GeV;
    	fPreTargetTrackID = track->GetTrackID();
    	//      std::cout<<fH2CProcess<<"   "<<fH2ParticlePDG<<"  "<<ppoint<<"   "<<mom<<std::endl;
    	fPreTargetNParticles++;
	fCurrent_potnum = G4EventManager::GetEventManager()->GetConstCurrentEvent()->GetEventID(); // leave this way as it's how dk2nu is filled
	fCurrent_job = pRunManager->GetCurrentRun()->GetRunID();//

    	if (fPreTargetTrackingTree != 0) fPreTargetTrackingTree->Fill();
    }// end if fPreTargetCNProcess != 0

  }// end if track planes is on
} // end LBNEAnalysis::FillTrackingPlanePreTargetData


// The ntuples for the Horn 1 end plane are generated here. Amit Bashyal
void LBNEAnalysis::FillTrackingPlaneH1Data(const G4Step& step){

  LBNERunManager *pRunManager=
    dynamic_cast<LBNERunManager*>(G4RunManager::GetRunManager());

 if (pRunManager->GetCreateTrkPlaneH1Output()){

    G4Track *track = step.GetTrack();
    LBNETrackInformation *info =
    (LBNETrackInformation*)(track->GetUserInformation());
    if(info != 0){
      fH1NImpWt = info->GetNImpWt();
    }

  if(track->GetCreatorProcess()!=0){  
    fH1CProcess = track->GetCreatorProcess()->GetProcessName();
    if(fH1CProcess.contains("alphaInelastic"))fH1CNProcess = 1;
    else if(fH1CProcess.contains("AntiLambdaInelastic"))fH1CNProcess = 2;
    else if(fH1CProcess.contains("AntiNeutronInelastic"))fH1CNProcess = 3;
    else if(fH1CProcess.contains("AntiProtonInelastic"))fH1CNProcess = 4;
    else if(fH1CProcess.contains("AntiSigmaMinusInelastic"))fH1CNProcess = 5;
    else if(fH1CProcess.contains("AntiSigmaPlusInelastic"))fH1CNProcess = 6;
    else if(fH1CProcess.contains("AntiXiMinusInelastic"))fH1CNProcess = 7;
    else if(fH1CProcess.contains("Decay"))fH1CNProcess = 8;
    else if(fH1CProcess.contains("hadElastic"))fH1CNProcess = 9;
    else if(fH1CProcess.contains("KaonPlusInelastic"))fH1CNProcess = 10;
    else if(fH1CProcess.contains("KaonMinusInelastic"))fH1CNProcess = 11;
    else if(fH1CProcess.contains("KaonZeroLInelastic"))fH1CNProcess = 12;
    else if(fH1CProcess.contains("KaonZeroSInelastic"))fH1CNProcess = 13;
    else if(fH1CProcess.contains("LambdaInelastic"))fH1CNProcess = 14;
    else if(fH1CProcess.contains("NeutronInelastic"))fH1CNProcess = 15;
    else if(fH1CProcess.contains("PionMinusInelastic"))fH1CNProcess = 16;
    else if(fH1CProcess.contains("PionPlusInelastic"))fH1CNProcess = 17;
    else if(fH1CProcess.contains("ProtonInelastic"))fH1CNProcess = 18;
    else if(fH1CProcess.contains("SigmaMinusInelastic"))fH1CNProcess = 19;
    else if(fH1CProcess.contains("SigmaPlusInelastic"))fH1CNProcess = 20;
    else if(fH1CProcess.contains("XiMinusInelastic"))fH1CNProcess = 21;
    else if(fH1CProcess.contains("XiZeroInelastic"))fH1CNProcess = 22;
    else if(fH1CProcess.contains("tInelastic"))fH1CNProcess = 23;
    else fH1CNProcess = 25;
    
  }
  else{
    fH1CProcess = "NA";
    fH1CNProcess = 0;
  }

    G4ParticleDefinition *def = track->GetDefinition();
    fH1ParticlePDG = def->GetPDGEncoding();
    G4StepPoint *point = step.GetPostStepPoint();
    G4ThreeVector pos = point->GetPosition();
    G4ThreeVector mom = point->GetMomentum();

    const G4ThreeVector ppoint = track->GetVertexPosition();
    const G4ThreeVector pmom = track->GetVertexMomentumDirection();
    fH1PProductionDX = pmom.x();
    fH1PProductionDY = pmom.y();
    fH1PProductionDZ = pmom.z();
    fH1PProductionX = ppoint.x()/CLHEP::cm;
    fH1PProductionY = ppoint.y()/CLHEP::cm;
    fH1PProductionZ = ppoint.z()/CLHEP::cm;
    fH1ParticlePX = mom.x()/CLHEP::GeV;
    fH1ParticlePY = mom.y()/CLHEP::GeV;
    fH1ParticlePZ = mom.z()/CLHEP::GeV;
    fH1ParticlePXPZ = mom[0]/mom[2];
    fH1ParticlePYPZ = mom[1]/mom[2]; 
    G4ThreeVector dir = point->GetMomentumDirection();
    fH1ParticleX = pos.x()/CLHEP::cm;
    fH1ParticleY = pos.y()/CLHEP::cm;
    fH1ParticleZ = pos.z()/CLHEP::cm;
    fH1ParticleDX = dir.x();
    fH1ParticleDY = dir.y();
    fH1ParticleDZ = dir.z();
    fH1ParticleMass = def->GetPDGMass();
    fH1ParticleEnergy = point->GetTotalEnergy()/CLHEP::GeV;
    fH1TrackID = track->GetTrackID();
    fCurrent_potnum =	G4EventManager::GetEventManager()->GetConstCurrentEvent()->GetEventID();           
    fCurrent_job = pRunManager->GetCurrentRun()->GetRunID();//
    fH1NParticles++;
    if (fHorn1TrackingTree != 0) fHorn1TrackingTree->Fill();
 // }
  // std::cout << "I stored muon data" << std::endl;

 }// end if track planes is on

}
//The ntuples for Horn2 End plane are generated here. Amit Bashyal
void LBNEAnalysis::FillTrackingPlaneH2Data(const G4Step& step){

  LBNERunManager *pRunManager=
    dynamic_cast<LBNERunManager*>(G4RunManager::GetRunManager());

 if (pRunManager->GetCreateTrkPlaneH2Output()){
//  if(fH2NParticles < HkMaxP){
    G4Track *track = step.GetTrack();
    LBNETrackInformation *info =
    (LBNETrackInformation*)(track->GetUserInformation());
    if(info != 0){
      fH2NImpWt = info->GetNImpWt();
    }
    
  if(track->GetCreatorProcess()!=0){  
    fH2CProcess = track->GetCreatorProcess()->GetProcessName();
    if(fH2CProcess.contains("alphaInelastic"))fH2CNProcess = 1;
    else if(fH2CProcess.contains("AntiLambdaInelastic"))fH2CNProcess = 2;
    else if(fH2CProcess.contains("AntiNeutronInelastic"))fH2CNProcess = 3;
    else if(fH2CProcess.contains("AntiProtonInelastic"))fH2CNProcess = 4;
    else if(fH2CProcess.contains("AntiSigmaMinusInelastic"))fH2CNProcess = 5;
    else if(fH2CProcess.contains("AntiSigmaPlusInelastic"))fH2CNProcess = 6;
    else if(fH2CProcess.contains("AntiXiMinusInelastic"))fH2CNProcess = 7;
    else if(fH2CProcess.contains("Decay"))fH2CNProcess = 8;
    else if(fH2CProcess.contains("hadElastic"))fH2CNProcess = 9;
    else if(fH2CProcess.contains("KaonPlusInelastic"))fH2CNProcess = 10;
    else if(fH2CProcess.contains("KaonMinusInelastic"))fH2CNProcess = 11;
    else if(fH2CProcess.contains("KaonZeroLInelastic"))fH2CNProcess = 12;
    else if(fH2CProcess.contains("KaonZeroSInelastic"))fH2CNProcess = 13;
    else if(fH2CProcess.contains("LambdaInelastic"))fH2CNProcess = 14;
    else if(fH2CProcess.contains("NeutronInelastic"))fH2CNProcess = 15;
    else if(fH2CProcess.contains("PionMinusInelastic"))fH2CNProcess = 16;
    else if(fH2CProcess.contains("PionPlusInelastic"))fH2CNProcess = 17;
    else if(fH2CProcess.contains("ProtonInelastic"))fH2CNProcess = 18;
    else if(fH2CProcess.contains("SigmaMinusInelastic"))fH2CNProcess = 19;
    else if(fH2CProcess.contains("SigmaPlusInelastic"))fH2CNProcess = 20;
    else if(fH2CProcess.contains("XiMinusInelastic"))fH2CNProcess = 21;
    else if(fH2CProcess.contains("XiZeroInelastic"))fH2CNProcess = 22;
    else if(fH2CProcess.contains("tInelastic"))fH2CNProcess = 23;
    else fH2CNProcess = 25;
    
  }
  else{
    fH2CProcess = "NA";
    fH2CNProcess = 0;
  }
    
    
    const G4ThreeVector ppoint = track->GetVertexPosition();
    const G4ThreeVector pmom = track->GetVertexMomentumDirection();
    fH2PProductionDX = pmom.x();
    fH2PProductionDY = pmom.y();
    fH2PProductionDZ = pmom.z();
    G4StepPoint *point = step.GetPostStepPoint();
    G4ThreeVector pos = point->GetPosition();
    G4ThreeVector dir = point->GetMomentumDirection();
    G4ParticleDefinition *def = track->GetDefinition();
    G4ThreeVector mom = point->GetMomentum();
    fH2PProductionX = ppoint.x()/CLHEP::cm;
    fH2PProductionY = ppoint.y()/CLHEP::cm;
    fH2PProductionZ = ppoint.z()/CLHEP::cm;
    fH2ParticlePX = mom.x()/CLHEP::GeV;
    fH2ParticlePY = mom.y()/CLHEP::GeV;
    fH2ParticlePZ = mom.z()/CLHEP::GeV;
    fH2ParticlePXPZ = mom[0]/mom[2];
    fH2ParticlePYPZ = mom[1]/mom[2]; 
    fH2ParticleX = pos.x()/CLHEP::cm;
    fH2ParticleY = pos.y()/CLHEP::cm;
    fH2ParticleZ = pos.z()/CLHEP::cm;
    fH2ParticleDX = dir.x();
    fH2ParticleDY = dir.y();
    fH2ParticleDZ = dir.z();
    fH2ParticlePDG = def->GetPDGEncoding();
    fH2ParticleMass = def->GetPDGMass();
    fH2ParticleEnergy = point->GetTotalEnergy()/CLHEP::GeV;
    fH2TrackID = track->GetTrackID();
    fCurrent_potnum =	G4EventManager::GetEventManager()->GetConstCurrentEvent()->GetEventID();           
    fCurrent_job = pRunManager->GetCurrentRun()->GetRunID();//    
  //      std::cout<<fH2CProcess<<"   "<<fH2ParticlePDG<<"  "<<ppoint<<"   "<<mom<<std::endl;

    
    fH2NParticles++;
    if (fHorn2TrackingTree != 0) fHorn2TrackingTree->Fill();

  //}

 }// end if track planes is on

}


//The ntuples for Horn3 End plane are generated here. Sudeshna Ganguly                                                                                 
void LBNEAnalysis::FillTrackingPlaneH3Data(const G4Step& step){

  LBNERunManager *pRunManager=
    dynamic_cast<LBNERunManager*>(G4RunManager::GetRunManager());

  if (pRunManager->GetCreateTrkPlaneH3Output()){

                                                                                                                   
    G4Track *track = step.GetTrack();
    LBNETrackInformation *info =
      (LBNETrackInformation*)(track->GetUserInformation());
    if(info != 0){
      fH3NImpWt = info->GetNImpWt();
    }

    if(track->GetCreatorProcess()!=0){

      fH3CProcess = track->GetCreatorProcess()->GetProcessName();
      if( fH3CProcess.contains("alphaInelastic"))fH3CNProcess = 1;
      else if(fH3CProcess.contains("AntiLambdaInelastic"))fH3CNProcess = 2;
      else if(fH3CProcess.contains("AntiNeutronInelastic"))fH3CNProcess = 3;
      else if(fH3CProcess.contains("AntiProtonInelastic"))fH3CNProcess = 4;
      else if(fH3CProcess.contains("AntiSigmaMinusInelastic"))fH3CNProcess = 5;
      else if(fH3CProcess.contains("AntiSigmaPlusInelastic"))fH3CNProcess = 6;
      else if(fH3CProcess.contains("AntiXiMinusInelastic"))fH3CNProcess = 7;
      else if(fH3CProcess.contains("Decay"))fH3CNProcess = 8;
      else if(fH3CProcess.contains("hadElastic"))fH3CNProcess = 9;
      else if(fH3CProcess.contains("KaonPlusInelastic"))fH3CNProcess = 10;
      else if(fH3CProcess.contains("KaonMinusInelastic"))fH3CNProcess = 11;
      else if(fH3CProcess.contains("KaonZeroLInelastic"))fH3CNProcess = 12;
      else if(fH3CProcess.contains("KaonZeroSInelastic"))fH3CNProcess = 13;
      else if(fH3CProcess.contains("LambdaInelastic"))fH3CNProcess = 14;
      else if(fH3CProcess.contains("NeutronInelastic"))fH3CNProcess = 15;
      else if(fH3CProcess.contains("PionMinusInelastic"))fH3CNProcess = 16;
      else if(fH3CProcess.contains("PionPlusInelastic"))fH3CNProcess = 17;
      else if(fH3CProcess.contains("ProtonInelastic"))fH3CNProcess = 18;
      else if(fH3CProcess.contains("SigmaMinusInelastic"))fH3CNProcess = 19;
      else if(fH3CProcess.contains("SigmaPlusInelastic"))fH3CNProcess = 20;
      else if(fH3CProcess.contains("XiMinusInelastic"))fH3CNProcess = 21;
      else if(fH3CProcess.contains("XiZeroInelastic"))fH3CNProcess = 22;
      else if(fH3CProcess.contains("tInelastic"))fH3CNProcess = 23;

      else fH3CNProcess = 25;

    }
    else{
      fH3CProcess = "NA";
      fH3CNProcess = 0;
    }

    const G4ThreeVector ppoint = track->GetVertexPosition();
    const G4ThreeVector pmom = track->GetVertexMomentumDirection();
    fH3PProductionDX = pmom.x();
    fH3PProductionDY = pmom.y();
    fH3PProductionDZ = pmom.z();
    G4StepPoint *point = step.GetPostStepPoint();
    G4ThreeVector pos = point->GetPosition();
    G4ThreeVector dir = point->GetMomentumDirection();
    G4ParticleDefinition *def = track->GetDefinition();
    G4ThreeVector mom = point->GetMomentum();
    fH3PProductionX = ppoint.x()/CLHEP::cm;
    fH3PProductionY = ppoint.y()/CLHEP::cm;
    fH3PProductionZ = ppoint.z()/CLHEP::cm;
    fH3ParticlePX = mom.x()/CLHEP::GeV;
    fH3ParticlePY = mom.y()/CLHEP::GeV;
    fH3ParticlePZ = mom.z()/CLHEP::GeV;
    fH3ParticlePXPZ = mom[0]/mom[2];
    fH3ParticlePYPZ = mom[1]/mom[2];
    fH3ParticleX = pos.x()/CLHEP::cm;
    fH3ParticleY = pos.y()/CLHEP::cm;
    fH3ParticleZ = pos.z()/CLHEP::cm;
    fH3ParticleDX = dir.x();
    fH3ParticleDY = dir.y();
    fH3ParticleDZ = dir.z();
    fH3ParticlePDG = def->GetPDGEncoding();
    fH3ParticleMass = def->GetPDGMass();
    fH3ParticleEnergy = point->GetTotalEnergy()/CLHEP::GeV;
    fH3TrackID = track->GetTrackID();
    fCurrent_job = pRunManager->GetCurrentRun()->GetRunID();//
    fCurrent_potnum =	G4EventManager::GetEventManager()->GetConstCurrentEvent()->GetEventID();           
   
    //      std::cout<<fH2CProcess<<"   "<<fH2ParticlePDG<<"  "<<ppoint<<"   "<<mom<<std::endl;                                                      


    fH3NParticles++;
    if (fHorn3TrackingTree != 0) fHorn3TrackingTree->Fill();

                                                                                                                                               

  }// end if track planes is on                                                                                                                     

}


//The ntuples for Decay Pipe End plane are created here. Amit Bashyal
void LBNEAnalysis::FillTrackingPlaneDPData(const G4Step& step){

  LBNERunManager *pRunManager=
    dynamic_cast<LBNERunManager*>(G4RunManager::GetRunManager());

 if (pRunManager->GetCreateTrkPlaneDPOutput()){

    G4Track *track = step.GetTrack();
   // LBNETrajectory *ptrack = (LBNETrajectory*)(track->GetTrajectory());
    LBNETrackInformation *info =
    (LBNETrackInformation*)(track->GetUserInformation());
    if(info != 0){
      fDPNImpWt = info->GetNImpWt();
    }
    if(track->GetCreatorProcess()!=0){
      fDPCProcess = track->GetCreatorProcess()->GetProcessName();
      if( fDPCProcess.contains("alphaInelastic"))fDPCNProcess = 1;
      else if(fDPCProcess.contains("AntiLambdaInelastic"))fDPCNProcess = 2;
      else if(fDPCProcess.contains("AntiNeutronInelastic"))fDPCNProcess = 3;
      else if(fDPCProcess.contains("AntiProtonInelastic"))fDPCNProcess = 4;
      else if(fDPCProcess.contains("AntiSigmaMinusInelastic"))fDPCNProcess = 5;
      else if(fDPCProcess.contains("AntiSigmaPlusInelastic"))fDPCNProcess = 6;
      else if(fDPCProcess.contains("AntiXiMinusInelastic"))fDPCNProcess = 7;
      else if(fDPCProcess.contains("Decay"))fDPCNProcess = 8;
      else if(fDPCProcess.contains("hadElastic"))fDPCNProcess = 9;
      else if(fDPCProcess.contains("KaonPlusInelastic"))fDPCNProcess = 10;
      else if(fDPCProcess.contains("KaonMinusInelastic"))fDPCNProcess = 11;
      else if(fDPCProcess.contains("KaonZeroLInelastic"))fDPCNProcess = 12;
      else if(fDPCProcess.contains("KaonZeroSInelastic"))fDPCNProcess = 13;
      else if(fDPCProcess.contains("LambdaInelastic"))fDPCNProcess = 14;
      else if(fDPCProcess.contains("NeutronInelastic"))fDPCNProcess = 15;
      else if(fDPCProcess.contains("PionMinusInelastic"))fDPCNProcess = 16;
      else if(fDPCProcess.contains("PionPlusInelastic"))fDPCNProcess = 17;
      else if(fDPCProcess.contains("ProtonInelastic"))fDPCNProcess = 18;
      else if(fDPCProcess.contains("SigmaMinusInelastic"))fDPCNProcess = 19;
      else if(fDPCProcess.contains("SigmaPlusInelastic"))fDPCNProcess = 20;
      else if(fDPCProcess.contains("XiMinusInelastic"))fDPCNProcess = 21;
      else if(fDPCProcess.contains("XiZeroInelastic"))fDPCNProcess = 22;
      else if(fDPCProcess.contains("tInelastic"))fDPCNProcess = 23;
      else fDPCNProcess = 25;
    }
    else{
      fDPCProcess = "NA";
      fDPCNProcess = 0;
    }

    G4StepPoint *point = step.GetPostStepPoint();
    G4ThreeVector pos = point->GetPosition();
    G4ThreeVector mom = point->GetMomentum();
    const G4ThreeVector ppoint = track->GetVertexPosition();
    const G4ThreeVector pmom = track->GetVertexMomentumDirection();
    fDPPProductionDX = pmom.x();
    fDPPProductionDY = pmom.y();
    fDPPProductionDZ = pmom.z();
    fDPPProductionX = ppoint.x()/CLHEP::cm;
    fDPPProductionY = ppoint.y()/CLHEP::cm;
    fDPPProductionZ = ppoint.z()/CLHEP::cm;
    fDPParticlePX = mom.x()/CLHEP::GeV;
    fDPParticlePY = mom.y()/CLHEP::GeV;
    fDPParticlePZ = mom.z()/CLHEP::GeV;
    fDPParticlePXPZ = mom[0]/mom[2];
    fDPParticlePYPZ = mom[1]/mom[2]; 
    G4ThreeVector dir = point->GetMomentumDirection();
    G4ParticleDefinition *def = track->GetDefinition();
    fDPParticleX = pos.x()/CLHEP::cm;
    fDPParticleY = pos.y()/CLHEP::cm;
    fDPParticleZ = pos.z()/CLHEP::cm;
    fDPParticleDX = dir.x();
    fDPParticleDY = dir.y();
    fDPParticleDZ = dir.z();
    fDPParticlePDG = def->GetPDGEncoding();
    fDPParticleMass = def->GetPDGMass();
    fDPParticleEnergy = point->GetTotalEnergy()/CLHEP::GeV;
    fDPTrackID = track->GetTrackID();
    fDPParentID = track->GetParentID();
    fCurrent_job = pRunManager->GetCurrentRun()->GetRunID();//
    fCurrent_potnum =	G4EventManager::GetEventManager()->GetConstCurrentEvent()->GetEventID();           
    fDPNParticles++;
    if (fDPTrackingTree!= 0) fDPTrackingTree->Fill();

 }// end if track planes is on

}  // End LBNEAnalysis::FillTrackingPlaneDPData(const G4Step& step){

//The ntuples for HaDeS hadron monitor tracking plane are generated here. 20210803 -Pierce Weatherly
void LBNEAnalysis::FillTrackingPlaneHaDeSData(const G4Step& step){
  LBNERunManager *pRunManager = dynamic_cast<LBNERunManager*>(G4RunManager::GetRunManager());
  if (pRunManager->GetCreateTrkPlaneHaDeSOutput()){	// Was wrong H3->HaDeS (fixed 20210927) -Pierce Weatherly
    G4Track *track = step.GetTrack();
    LBNETrackInformation *info = (LBNETrackInformation*)(track->GetUserInformation());
    if(info != 0){
      fHaDeSNImpWt = info->GetNImpWt();
    }

    if(track->GetCreatorProcess()!=0){
      fHaDeSCProcess = track->GetCreatorProcess()->GetProcessName();
      if( fHaDeSCProcess.contains("alphaInelastic"))fHaDeSCNProcess = 1;
      else if(fHaDeSCProcess.contains("AntiLambdaInelastic"))fHaDeSCNProcess = 2;
      else if(fHaDeSCProcess.contains("AntiNeutronInelastic"))fHaDeSCNProcess = 3;
      else if(fHaDeSCProcess.contains("AntiProtonInelastic"))fHaDeSCNProcess = 4;
      else if(fHaDeSCProcess.contains("AntiSigmaMinusInelastic"))fHaDeSCNProcess = 5;
      else if(fHaDeSCProcess.contains("AntiSigmaPlusInelastic"))fHaDeSCNProcess = 6;
      else if(fHaDeSCProcess.contains("AntiXiMinusInelastic"))fHaDeSCNProcess = 7;
      else if(fHaDeSCProcess.contains("Decay"))fHaDeSCNProcess = 8;
      else if(fHaDeSCProcess.contains("hadElastic"))fHaDeSCNProcess = 9;
      else if(fHaDeSCProcess.contains("KaonPlusInelastic"))fHaDeSCNProcess = 10;
      else if(fHaDeSCProcess.contains("KaonMinusInelastic"))fHaDeSCNProcess = 11;
      else if(fHaDeSCProcess.contains("KaonZeroLInelastic"))fHaDeSCNProcess = 12;
      else if(fHaDeSCProcess.contains("KaonZeroSInelastic"))fHaDeSCNProcess = 13;
      else if(fHaDeSCProcess.contains("LambdaInelastic"))fHaDeSCNProcess = 14;
      else if(fHaDeSCProcess.contains("NeutronInelastic"))fHaDeSCNProcess = 15;
      else if(fHaDeSCProcess.contains("PionMinusInelastic"))fHaDeSCNProcess = 16;
      else if(fHaDeSCProcess.contains("PionPlusInelastic"))fHaDeSCNProcess = 17;
      else if(fHaDeSCProcess.contains("ProtonInelastic"))fHaDeSCNProcess = 18;
      else if(fHaDeSCProcess.contains("SigmaMinusInelastic"))fHaDeSCNProcess = 19;
      else if(fHaDeSCProcess.contains("SigmaPlusInelastic"))fHaDeSCNProcess = 20;
      else if(fHaDeSCProcess.contains("XiMinusInelastic"))fHaDeSCNProcess = 21;
      else if(fHaDeSCProcess.contains("XiZeroInelastic"))fHaDeSCNProcess = 22;
      else if(fHaDeSCProcess.contains("tInelastic"))fHaDeSCNProcess = 23;
      else if(fHaDeSCProcess.contains("pMultipleMuonCreation"))fHaDeSCNProcess = 30;
      else fHaDeSCNProcess = 25;
    }
    else{
      fHaDeSCProcess = "NA";
      fHaDeSCNProcess = 0;
    }

    const G4ThreeVector ppoint = track->GetVertexPosition();
    const G4ThreeVector pmom = track->GetVertexMomentumDirection();
    fHaDeSPProductionDX = pmom.x();
    fHaDeSPProductionDY = pmom.y();
    fHaDeSPProductionDZ = pmom.z();

    //std::cout << track->GetParentID() << " " << pmom.x() << std::endl;
    G4ParticleDefinition* def = track->GetDefinition();

    G4StepPoint *point = step.GetPostStepPoint();
    G4ThreeVector pos = point->GetPosition();
    G4ThreeVector dir = point->GetMomentumDirection();
    G4ThreeVector mom = point->GetMomentum();
    fHaDeSPProductionX = ppoint.x()/CLHEP::cm;
    fHaDeSPProductionY = ppoint.y()/CLHEP::cm;
    fHaDeSPProductionZ = ppoint.z()/CLHEP::cm;
    fHaDeSParticlePX = mom.x()/CLHEP::GeV;
    fHaDeSParticlePY = mom.y()/CLHEP::GeV;
    fHaDeSParticlePZ = mom.z()/CLHEP::GeV;
    fHaDeSParticlePXPZ = mom[0]/mom[2];
    fHaDeSParticlePYPZ = mom[1]/mom[2];
    fHaDeSParticleX = pos.x()/CLHEP::cm;
    fHaDeSParticleY = pos.y()/CLHEP::cm;
    fHaDeSParticleZ = pos.z()/CLHEP::cm;
    fHaDeSParticleDX = dir.x();
    fHaDeSParticleDY = dir.y();
    fHaDeSParticleDZ = dir.z();
    fHaDeSParticlePDG = def->GetPDGEncoding();
    fHaDeSParticleMass = def->GetPDGMass();
    fHaDeSParticleEnergy = point->GetTotalEnergy()/CLHEP::GeV;
    fHaDeSTrackID = track->GetTrackID();

    fCurrent_job = pRunManager->GetCurrentRun()->GetRunID();
    fCurrent_potnum =	G4EventManager::GetEventManager()->GetConstCurrentEvent()->GetEventID();           
    fHaDeSNParticles++;
    if (fHaDeSTrackingTree != 0) fHaDeSTrackingTree->Fill();
  }// end if track planes is on
} // end LBNEAnalysis::FillTrackingPlaneHaDeSData




// I tried to write the ntuples for the particles coming out of the target without implementing any target plane. However, because the LBNE target is made up of
// small segments, the info of same particle is stored multiple times as it enters from one segment of the target to the another segment.
// At this point, it is unreliable. Amit Bashyal
void LBNEAnalysis::FillTargetOutputData(const G4Step& step){
  LBNERunManager *pRunManager=
    dynamic_cast<LBNERunManager*>(G4RunManager::GetRunManager());
 if (pRunManager->GetCreateTargetOutput()){

  if(fTNParticles < HkMaxP){
    G4Track *track = step.GetTrack();
    // We are ignoring the Importance weight here... Why.. ?  Paul L. G. Lebrun. 
   // LBNETrajectory *ptrack = (LBNETrajectory*)(track->GetTrajectory());
//    LBNETrackInformation *info =
//    (LBNETrackInformation*)(track->GetUserInformation());
//    if(info != 0){
  //    fTNImpWt = info->GetNImpWt();
   // }
    G4String prematerial = step.GetPreStepPoint()->GetPhysicalVolume()->GetLogicalVolume()->GetMaterial()->GetName();
    G4String posmaterial = step.GetPostStepPoint()->GetPhysicalVolume()->GetLogicalVolume()->GetMaterial()->GetName();  
    G4StepPoint *point = step.GetPostStepPoint();
    G4ThreeVector pos = point->GetPosition();
    G4ThreeVector mom = point->GetMomentum();
    fTParticlePX = mom.x()/CLHEP::GeV;
    fTParticlePY = mom.y()/CLHEP::GeV;
    fTParticlePZ = mom.z()/CLHEP::GeV;
    fTParticleX = pos.x()/CLHEP::cm;
    fTParticleY = pos.y()/CLHEP::cm;
    fTParticleZ = pos.z()/CLHEP::cm;
    G4ParticleDefinition *def = track->GetDefinition();
    fTParticlePDG = def->GetPDGEncoding();
    fTParticleEnergy = point->GetTotalEnergy()/CLHEP::GeV;
    fTTrackID = track->GetTrackID();
    fTParentID = track->GetParentID();
    fTNParticles++;
  }
 // fTargetOutputTree->Fill();


 }// end if track planes is on

}

void LBNEAnalysis::FillAlcoveTrackingPlaneData(const G4Step& aStep)
{
  //static int MuEventNum=0;
  LBNERunManager *pRunManager=
    dynamic_cast<LBNERunManager*>(G4RunManager::GetRunManager());
  if (pRunManager->GetCreateAlcoveTrackingOutput())
  {
    G4Track *track = aStep.GetTrack();
    LBNETrackInformation *info =
            (LBNETrackInformation*)(track->GetUserInformation());
    G4StepPoint *point = aStep.GetPostStepPoint();
    std::string preStepPointName  = 
     aStep.GetPreStepPoint()->GetPhysicalVolume()->GetLogicalVolume()->GetName();
    std::string postStepPointName  = 
     aStep.GetPostStepPoint()->GetPhysicalVolume()->GetLogicalVolume()->GetName();
 
    G4ThreeVector mom = point->GetMomentum();
    G4ThreeVector pos = point->GetPosition();
    
    int theTrackID = aStep.GetTrack()->GetTrackID();
    int index = -1;

    //get which alcove this particle just interacted with
    if ((preStepPointName == G4String("smc0_alc")) || (postStepPointName == G4String("smc0_alc")))
      fMuAlcoveNo=0;
    if ((preStepPointName == G4String("smc1_alc")) || (postStepPointName == G4String("smc1_alc")))
      fMuAlcoveNo=1;
    if ((preStepPointName == G4String("smc2_alc")) || (postStepPointName == G4String("smc2_alc")))
      fMuAlcoveNo=2;

  //First look for this track
    for (int i = 0 ; i < fMuNParticles; i++)
    {
      if (fMuTrackID[i][fMuAlcoveNo]== theTrackID){
        index = i;
      }
    }

    if (index > -1){//Found track

      fMuNSteps[index][fMuAlcoveNo]++;
      fMuDE[index][fMuAlcoveNo] += aStep.GetTotalEnergyDeposit()/CLHEP::MeV;
      fMuDEion[index][fMuAlcoveNo] += (aStep.GetTotalEnergyDeposit()- aStep.GetNonIonizingEnergyDeposit())/CLHEP::MeV;
      fMudEdx[index][fMuAlcoveNo] += aStep.GetStepLength()/CLHEP::cm;
      fMudEdx_ion[index][fMuAlcoveNo] += aStep.GetStepLength()/CLHEP::cm;
    }else{//Track not already saved

      index = fMuNParticles;
      if (index >= kMaxP)
      {
        G4cout << "Alcove Tracking: Max Number of Particles Reached. Not saving ... " <<G4endl;
        return;
      }
      fMuNParticles++;

      fMuEvtNo = pRunManager->GetCurrentEvent()->GetEventID();      
      fMuRunNo = pRunManager->GetCurrentRun()->GetRunID();

      fMuAlcoveBool[index][fMuAlcoveNo]=true; // was 1

      G4ThreeVector vpos = track->GetVertexPosition();
      G4ThreeVector vmom = track->GetVertexMomentumDirection();
      if(info != 0){
        fMuNimpWt[index][fMuAlcoveNo] = info->GetNImpWt();
      } 
      
      G4ParticleDefinition* theParticle = track->GetDefinition();

      fMuTrackID[index][fMuAlcoveNo] = theTrackID;
      fMuParentID[index][fMuAlcoveNo] = track->GetParentID();
      
      fMuPDG[index][fMuAlcoveNo] = theParticle->GetPDGEncoding();
      fMuMass[index][fMuAlcoveNo] = theParticle->GetPDGMass()/CLHEP::GeV;

      fMuT[index][fMuAlcoveNo] = point->GetGlobalTime()/CLHEP::ns;
      fMuPX[index][fMuAlcoveNo] = mom.x()/CLHEP::GeV;
      fMuPY[index][fMuAlcoveNo] = mom.y()/CLHEP::GeV;
      fMuPZ[index][fMuAlcoveNo] = mom.z()/CLHEP::GeV;
      fMuX[index][fMuAlcoveNo] = pos.x()/CLHEP::cm;
      fMuY[index][fMuAlcoveNo] = pos.y()/CLHEP::cm;
      fMuZ[index][fMuAlcoveNo] = pos.z()/CLHEP::cm;
      fMuTheta[index][fMuAlcoveNo] = mom.z()/sqrt(mom.z()*mom.z()+mom.y()*mom.y()+mom.x()*mom.x());
      fMuEnergy[index][fMuAlcoveNo] = point->GetKineticEnergy()/CLHEP::GeV;
      fMuStartX[index][fMuAlcoveNo] = vpos.x()/CLHEP::cm;
      fMuStartY[index][fMuAlcoveNo] = vpos.y()/CLHEP::cm;
      fMuStartZ[index][fMuAlcoveNo] = vpos.z()/CLHEP::cm;
      fMuStartPxDir[index][fMuAlcoveNo] = vmom.x();
      fMuStartPyDir[index][fMuAlcoveNo] = vmom.y();
      fMuStartPzDir[index][fMuAlcoveNo] = vmom.z();
      fMuStartE[index][fMuAlcoveNo] = track->GetVertexKineticEnergy()/CLHEP::GeV;

      fMuDE[index][fMuAlcoveNo] = aStep.GetTotalEnergyDeposit()/CLHEP::MeV;
      fMuDEion[index][fMuAlcoveNo] = fMuDE[index][fMuAlcoveNo] - aStep.GetNonIonizingEnergyDeposit()/CLHEP::MeV;
      fMudEdx[index][fMuAlcoveNo] = fMuDE[index][fMuAlcoveNo]/(aStep.GetStepLength()/CLHEP::cm);
      fMudEdx_ion[index][fMuAlcoveNo] = fMuDEion[index][fMuAlcoveNo]/(aStep.GetStepLength()/CLHEP::cm);

      fMuNSteps[index][fMuAlcoveNo] = 1;
      int isExtra = -1;
      //std::cout << track->GetCreatorProcess()->GetProcessName() << std::endl; //debugging code for extra muons
      if (track->GetCreatorProcess()->GetProcessName().contains("pMultipleMuonCreation")) isExtra = 1;
      fMuIsExtra[index][fMuAlcoveNo] = isExtra;

      //Parent info
      LBNETrajectory* parTraj = GetParentTrajectory(fMuParentID[index][fMuAlcoveNo]);
      //Setting parent trajectory to be that of the parent pion for muons produced by multiple muon decay
      if (fMuIsExtra[index][fMuAlcoveNo]==1) {
        parTraj = GetParentTrajectory(parTraj->GetParentID());
        fMuParentID[index][fMuAlcoveNo]=parTraj->GetParentID();
      }

      if (parTraj){
        int npt = parTraj->GetPointEntries();
        fMuParPDG[index][fMuAlcoveNo] = parTraj->GetPDGEncoding();
        fMuParX[index][fMuAlcoveNo] = parTraj->GetPoint(npt-1)->GetPosition().x()/CLHEP::cm;
        fMuParY[index][fMuAlcoveNo] = parTraj->GetPoint(npt-1)->GetPosition().y()/CLHEP::cm;
        fMuParZ[index][fMuAlcoveNo] = parTraj->GetPoint(npt-1)->GetPosition().z()/CLHEP::cm;
        fMuParPX[index][fMuAlcoveNo] = parTraj->GetMomentum(npt-1).x()/CLHEP::GeV;
        fMuParPY[index][fMuAlcoveNo] = parTraj->GetMomentum(npt-1).y()/CLHEP::GeV;
        fMuParPZ[index][fMuAlcoveNo] = parTraj->GetMomentum(npt-1).z()/CLHEP::GeV;
        fMuParE[index][fMuAlcoveNo] = sqrt(fMuParPX[index][fMuAlcoveNo]*fMuParPX[index][fMuAlcoveNo]+fMuParPY[index][fMuAlcoveNo]*fMuParPY[index][fMuAlcoveNo]+fMuParZ[index][fMuAlcoveNo]*fMuParZ[index][fMuAlcoveNo]  + parTraj->GetMass()*parTraj->GetMass() / (CLHEP::GeV*CLHEP::GeV)  )-parTraj->GetMass()/ CLHEP::GeV; 
      }
      
      else{
        fMuParPDG[index][fMuAlcoveNo] = 0;
        fMuParE[index][fMuAlcoveNo] = -1;
      }
    }
  }//end if sculpted muon alcove plane is on

}
//-------------------------------------------------------------------------------------------------
//PPFx stuff again!!! A. Bashyal
G4double LBNEAnalysis::GetDistanceInVolume(LBNETrajectory* wanted_traj, G4String wanted_vol){
  double dist_vol = 0;
  if(wanted_traj==0)return -1.;
  
   //	G4double fact_Al = (26.98/2.7);
//	G4double fact_steel316 = (52.73/8.0);
//	G4double fact_concrete = (33.63/2.03);
//	G4double fact_water = (18.01/1.0);
//	G4double fact_iron = (207.19/11.35);
//	G4double fact_helium = (4.003/0.000145);//This from G4numi
  
  G4ThreeVector ParticlePos;
  G4int npoints = wanted_traj->GetPointEntries();
  
  G4ThreeVector tmp_ipos,tmp_fpos;
  G4ThreeVector tmp_disp;
  
  G4double tmp_dist = 0.0;
  G4bool enter_vol = false;
  G4bool exit_vol  = false;
  for(G4int ii=0; ii<npoints; ++ii){ 
    ParticlePos = (wanted_traj->GetPoint(ii)->GetPosition()/CLHEP::m)*CLHEP::m;
    G4String postvol = "";
    G4String prevol  = wanted_traj->GetPreStepVolumeName(ii);
    if(ii<npoints-1) postvol = wanted_traj->GetPreStepVolumeName(ii+1);

    G4bool vol_in  = (!(prevol.contains(wanted_vol)) && (postvol.contains(wanted_vol)) ) || ( ii==0 && prevol.contains(wanted_vol));
    G4bool vol_out = (prevol.contains(wanted_vol)) && (!postvol.contains(wanted_vol));
    G4bool vol_through = (prevol.contains(wanted_vol))&&(postvol.contains(wanted_vol));
    //Get rid of the vol through and instead create an array of volume of interests and create new ntuples.
   // if(prevol.contains("Water"))vol_through = false; //We dont want water to be part of Inner Conductor.
   // if(vol_in) std::cout<<"Particle entered at "<<prevol<<" and exited at "<<postvol<<std::endl;
   //   if((vol_through)&&(prevol != "DecayPipeVolume_P")) std::cout<<"Particle through the volume "<<prevol<<" and "<<postvol<<std::endl;
    if(vol_in){
      enter_vol = true;
      exit_vol  = false;
      tmp_ipos = G4ThreeVector(ParticlePos[0]/CLHEP::cm,ParticlePos[1]/CLHEP::cm,ParticlePos[2]/CLHEP::cm);
      tmp_dist = 0.0;
    }
    if(enter_vol &&vol_through&& !exit_vol){
      tmp_fpos = G4ThreeVector(ParticlePos[0]/CLHEP::cm,ParticlePos[1]/CLHEP::cm,ParticlePos[2]/CLHEP::cm);
      tmp_disp = tmp_fpos - tmp_ipos;
      tmp_dist += tmp_disp.mag();
      tmp_ipos = tmp_fpos;
    }
    if(enter_vol && vol_out){
      tmp_fpos  = G4ThreeVector(ParticlePos[0]/CLHEP::cm,ParticlePos[1]/CLHEP::cm,ParticlePos[2]/CLHEP::cm);
      tmp_disp  = tmp_fpos - tmp_ipos;
      tmp_dist += tmp_disp.mag();
      tmp_ipos  = tmp_fpos;
      exit_vol  = true;
      enter_vol = false;
      dist_vol += tmp_dist;
    }

  }
	

  return dist_vol;
  
}
//-------------------------------------------------------------------------------------------
void LBNEAnalysis::ResetEvent()
{
  fH1NParticles = 0;
  fH2NParticles = 0;
  fNParticles = 0;
  fDPNParticles = 0;
  fTNParticles = 0;
  //reset muon alcove arrays
  LBNERunManager *pRunManager=
    dynamic_cast<LBNERunManager*>(G4RunManager::GetRunManager());
  if (pRunManager->GetCreateAlcoveTrackingOutput())
  {
    fMuNParticles = 0;
    for (int i=0; i<3; i++){
      for (int j=0; j<kMaxP; j++){
        fMuAlcoveBool[j][i]=false; // was 0
        fMuTrackID[j][i]=0;
        fMuParentID[j][i]=0;
        fMuPDG[j][i]=0;
        fMuNimpWt[j][i]=0;
        fMuX[j][i]=0;
        fMuY[j][i]=0;
        fMuZ[j][i]=0;
        fMuT[j][i]=0;
        fMuStartX[j][i]=0;
        fMuStartY[j][i]=0;
        fMuStartZ[j][i]=0;
        fMuStartE[j][i]=0;
        fMuMass[j][i]=0;
        fMuEnergy[j][i]=0;
        fMuPX[j][i]=0;
        fMuPY[j][i]=0;
        fMuPZ[j][i]=0;
        fMuTheta[j][i]=0;
        fMudEdx[j][i]=0;
        fMudEdx_ion[j][i]=0;
        fMuDE[j][i]=0;
        fMuDEion[j][i]=0;
        fMuNSteps[j][i]=0;
        fMuParPDG[j][i]=0;
        fMuParX[j][i]=0;
        fMuParY[j][i]=0;
        fMuParZ[j][i]=0;
        fMuParE[j][i]=0;
        fMuParPX[j][i]=0;
        fMuParPY[j][i]=0;
        fMuParPZ[j][i]=0;
      }
    }
  }
  //  std::cout << "Resetting event" << std::endl;
}


void LBNEAnalysis::FillEvent()
{
  if(fNParticles>0){
    fTrackingTree->Fill();
  }

  if(fTNParticles>0){
    fTargetOutputTree->Fill();
  }


  // for (int i = 0 ; i < fMuNParticles; i++)
  // {
  //   fMudEdx[i] = fMuDE[i]/fMudEdx[i]; 
  //   fMudEdx_ion[i] = fMuDEion[i]/fMudEdx_ion[i]; 
  // }
  if(fMuNParticles>0){
    fAlcoveTrackingTree->Fill();
  }


}

void LBNEAnalysis::CalcLocationWeights(const bsim::DkMeta* dkmeta, bsim::Dk2Nu* dk2nu, bool useRealisticNearDetectorVolume)	
{	

  size_t nloc = dkmeta->location.size();	
  for (size_t iloc = 0; iloc < nloc; ++iloc ) {
    // skip calculation for random location ... should already be filled	
    const std::string rkey = "random decay";	
    if ( dkmeta->location[iloc].name == rkey ) {	
      if ( iloc != 0 ) {	
        std::cerr << "calcLocationWeights \"" << rkey << "\""	
                  << " isn't the 0-th entry" << std::endl;	
        assert(0);	
      }	
      if ( dk2nu->nuray.size() != 1 ) {	
        std::cerr << "calcLocationWeights \"" << rkey << "\""	
                  << " nuenergy[" << iloc << "] not filled" << std::endl;	
        assert(0);	
      }	
      continue;	
    }	
    double xdet = dkmeta->location[iloc].x;
    double ydet = dkmeta->location[iloc].y;
    double zdet = dkmeta->location[iloc].z;

    if(useRealisticNearDetectorVolume) {
      // randomize location within a volume
      // for now, assume a 2 m x 2m x 6 m near detector
      xdet += 200*(CLHEP::HepRandom::getTheEngine()->flat()-0.5);
      ydet += 200*(CLHEP::HepRandom::getTheEngine()->flat()-0.5);
      zdet += 600*(CLHEP::HepRandom::getTheEngine()->flat()-0.5);
    }

    TVector3 xyzDet(xdet,	
                    ydet,	
                    zdet);  // position to evaluate	
    double enu_xy = 0;  // give a default value	
    double wgt_xy = 0;  // give a default value	
    int status = bsim::calcEnuWgt(dk2nu,xyzDet,enu_xy,wgt_xy);	
    if ( status != 0 ) {	
      std::cerr << "bsim::calcEnuWgt returned " << status << " for " 
                << dkmeta->location[iloc].name << std::endl;
    }	
    // with the recalculated energy compute the momentum components	
    TVector3 xyzDk(dk2nu->decay.vx,dk2nu->decay.vy,dk2nu->decay.vz);  // origin of decay
    TVector3 p3 = enu_xy * (xyzDet - xyzDk).Unit();
    bsim::NuRay anuray(p3.x(), p3.y(), p3.z(), enu_xy, wgt_xy);
    dk2nu->nuray.push_back(anuray);
  }
}	
