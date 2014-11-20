//----------------------------------------------------------------------
// LBNEAnalysis.cc
//
// $Id: LBNEAnalysis.cc,v 1.3.2.6 2013/12/03 21:29:05 lebrun Exp $
//----------------------------------------------------------------------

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
#include "LBNERunManager.hh"
#include "G4ParticleDefinition.hh"
#include "G4ParticleTypes.hh"
#include "G4Navigator.hh"
#include "G4TransportationManager.hh"
#include "G4Run.hh"
#include "G4Version.hh"

//g4numi -> g4lbne.. 
#include "LBNEDataNtp_t.hh"
#include "LBNEParticleCode.hh"
#include "LBNEAnalysis.hh"
#include "LBNETrackInformation.hh"
#include "LBNEPrimaryGeneratorAction.hh"
#include "LBNENuWeight.hh"
#include "LBNEVolumePlacements.hh"
#include "LBNEDetectorConstruction.hh"
#include "LBNEQuickPiToNu.hh"
#include "dk2nu/tree/readWeightLocations.h"
#include "dk2nu/tree/calcLocationWeights.h"

using namespace std;

LBNEAnalysis* LBNEAnalysis::instance = 0;

//------------------------------------------------------------------------------------
LBNEAnalysis::LBNEAnalysis() :
    fDk2NuDetectorFileRead(false),
    fOutFile(0),
    fOutTree(0),
    fTrackingTree(0)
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

         LBNERunManager *pRunManager=
          dynamic_cast<LBNERunManager*>(G4RunManager::GetRunManager());
// Could cause overwrite ! 
//	 sprintf(nuNtupleFileName,"%s_%03d.root",
//	   (pRunManager->GetOutputNtpFileName()).c_str(),pRunManager->GetCurrentRun()->GetRunID());
// The C++ way... 
//        std::ostringstream ffStrStr; ffStrStr << pRunManager->GetOutputNtpFileName() << "_";
//        ffStrStr.fill('0'); ffStrStr.width(3);  
//        ffStrStr << pRunManager->GetCurrentRun()->GetRunID() << ".root" << std::endl;
//        nuNtupleFileName = ffStrStr.str();
//	
// Note: the old code had 50 character to store both the file name and the run number. 
// Thus, for long paths ( >> 50 chars) both the run number and/or the name of the run could be missing
// in versions prior to  March 19 2014.  
// However, this might unlikely, and, if so, the run number appearing in the above string and the 
// one appearing the Monte-Carlo seed file dould differ.  
//      (John LoSecco, Paul Lebrun, March 19 2014. ) 
//
// However, running on the gird, 50 character is not enough...
// Extend it to 1024.. 
// To respect the old behavior, which is indeed confusing, we revert to C, but avoid memory over write. ..
// Note: it is the full file name that will be truncated to 1023 characters.
//   
	 snprintf(nuNtupleFileName, 1023, "%s_%03d.root",
	   (pRunManager->GetOutputNtpFileName()).c_str(),pRunManager->GetCurrentRun()->GetRunID());
	 fOutFile = new TFile(nuNtupleFileName,"RECREATE","root ntuple");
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

         LBNERunManager *pRunManager=
          dynamic_cast<LBNERunManager*>(G4RunManager::GetRunManager());
// Could cause overwrite ! 
//	 sprintf(nuNtupleFileName,"%s_%03d.root",
//	   (pRunManager->GetOutputNtpFileName()).c_str(),pRunManager->GetCurrentRun()->GetRunID());
// The C++ way... 
//        std::ostringstream ffStrStr; ffStrStr << pRunManager->GetOutputNtpFileName() << "_";
//        ffStrStr.fill('0'); ffStrStr.width(3);  
//        ffStrStr << pRunManager->GetCurrentRun()->GetRunID() << ".root" << std::endl;
//        nuNtupleFileName = ffStrStr.str();
//	
// Note: the old code had 50 character to store both the file name and the run number. 
// Thus, for long paths ( >> 50 chars) both the run number and/or the name of the run could be missing
// in versions prior to  March 19 2014.  
// However, this might unlikely, and, if so, the run number appearing in the above string and the 
// one appearing the Monte-Carlo seed file dould differ.  
//      (John LoSecco, Paul Lebrun, March 19 2014. ) 
//
// However, running on the gird, 50 character is not enough...
// Extend it to 1024.. 
// To respect the old behavior, which is indeed confusing, we revert to C, but avoid memory over write. ..
// Note: it is the full file name that will be truncated to 1023 characters.
//   
         fDk2Nu  = new bsim::Dk2Nu;
         fDkMeta = new bsim::DkMeta;
	 snprintf(nuNtupleFileName, 1023, "%s_%03d.dk2nu.root",
	   (pRunManager->GetOutputDk2NuFileName()).c_str(),pRunManager->GetCurrentRun()->GetRunID());
	 fOutFileDk2Nu = new TFile(nuNtupleFileName,"RECREATE","root ntuple");
	 std::cerr << "Creating neutrino ntuple, Dk2Nu : " << nuNtupleFileName << std::endl;
	 
         fOutTreeDk2Nu = new TTree("dk2nuTree", "g4lbne neutrino ntuple, dk2Nu format");
         fOutTreeDk2Nu->Branch("dk2nu", "bsim::Dk2Nu", &fDk2Nu, 32000, 99);
         fOutTreeDk2NuMeta  = new TTree("dkmetaTree", "g4lbne neutrino ntuple, dk2Nu format, metadata");
         fOutTreeDk2NuMeta->Branch("dkmeta", "bsim::DkMeta", &fDkMeta, 32000,99);

	 return true;
	 
      }
      
      return false;
      
   }
   
   return false;
   
   
}

void LBNEAnalysis::fillDkMeta() {

   LBNERunManager* theRunManager = dynamic_cast<LBNERunManager*>(G4RunManager::GetRunManager());
   if (!theRunManager->GetCreateDk2NuOutput()) return;
   
   fDkMeta->job = theRunManager->GetCurrentRun()->GetRunID();
   fDkMeta->pots = theRunManager->GetNumberOfEventsLBNE();
   fDkMeta->beamsim = std::string("g4lbne/v3");
   fDkMeta->physics = G4Version;
   fDkMeta->physcuts = theRunManager->GetPhysicsListName();
   {
     std::ostringstream oStrStr; oStrStr << theRunManager->GetLBNESteppingManager()->GetKillTrackingThreshold()/GeV <<"GeV";
     fDkMeta->physcuts += oStrStr.str();
   }
   
   fDkMeta->tgtcfg = std::string("NuMi-");
   LBNEVolumePlacements *plManager = LBNEVolumePlacements::Instance();
   {
     if (plManager->GetUse1p2MW()) fDkMeta->tgtcfg += std::string("1p2MW");
     else fDkMeta->tgtcfg += std::string("700kW");
     std::ostringstream oStrStr;
     oStrStr.precision(4);
     oStrStr << "-length" << (plManager->GetTargetSLengthGraphite())/cm;
     oStrStr << "-Pos" << (plManager->GetTargetSLengthGraphite() - plManager->GetTargetLengthIntoHorn() + 25.3*mm)/cm;
     oStrStr << "cm";
     fDkMeta->tgtcfg += oStrStr.str();
   }
   {
     std::ostringstream oStrStr;
     oStrStr.precision(4);
     const LBNEDetectorConstruction *pDet = 
            static_cast<const LBNEDetectorConstruction*> (theRunManager->GetUserDetectorConstruction());
     oStrStr << "Current-" << pDet->GetHornCurrent()/(ampere*1000.); //in kAmp
     fDkMeta->horncfg = oStrStr.str();
   }
   fDkMeta->dkvolcfg = plManager->GetDecayPipeGas();
   {
     std::ostringstream oStrStr;
     oStrStr.precision(4);
     oStrStr << "length-" << plManager->GetDecayPipeLength()/cm << "cm";
     fDkMeta->dkvolcfg += oStrStr.str();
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
   // Detector positions  
   if (!fDk2NuDetectorFileRead) {
     fDkMeta->location.clear();
     fDk2NuDetectorFileRead=true;
     std::string aFileName(theRunManager->GetDetectorLocationFileName());
     if (aFileName == G4String("?")) {
       aFileName = std::string(getenv("DK2NU")) + std::string("/etc/LBNElocations.txt");
       std::cerr << "  ... And this file name is  ... " << aFileName << std::endl;
     }
     // Is this open? 
     std::ifstream fStr;
     fStr.open(aFileName.c_str());
     if (!fStr.is_open()) {
       std::cerr << " LBNEAnalysis::LBNEAnalysis::fillDkMeta, with DK2NU set to " << std::string(getenv("DK2NU")) << std::endl;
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
	std::cerr << " Writing the Dk2Nu Ntuple ... " << std::endl; 
	fOutTreeDk2Nu->Write();
	fOutTreeDk2NuMeta->Write();
	std::cerr << " Written the Dk2Nu Ntuple and meta data.. ... " << std::endl; 
	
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
void LBNEAnalysis::FillNeutrinoNtuple(const G4Track& track)
{

  LBNERunManager *pRunManager=
    dynamic_cast<LBNERunManager*>(G4RunManager::GetRunManager());
 
// return; // Testing memory leak to see is this not ROOT.    

 if (pRunManager->GetVerboseLevel() > 3) 
   { G4cout << "LBNEAnalysis::FillNeutrinoNtuple() called." << G4endl;}
   
  if ((!pRunManager->GetCreateOutput()) && (!pRunManager->GetCreateDk2NuOutput()))  return;

   if (pRunManager->GetCreateOutput()) fLBNEOutNtpData -> Clear();
   

   LBNEPrimaryGeneratorAction *NPGA = (LBNEPrimaryGeneratorAction*)(pRunManager)->GetUserPrimaryGeneratorAction();
   G4int evtno                      = pRunManager->GetCurrentEvent()->GetEventID();
    
  
   //Neutrino vertex position and momentum
   G4ThreeVector pos = track.GetPosition()/mm; 
   x = pos.x();
   y = pos.y();
   z = pos.z();
   G4ThreeVector NuMomentum = track.GetMomentum();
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
   G4ThreeVector vertex_r            = (NuParentTrack->GetPoint(point_no-1)->GetPosition()/m)*m; //Should be the same as Neutrino vertex
   G4String parent_name              = NuParentTrack->GetParticleName();
   G4double Parent_mass              = NuParentTrack->GetMass();
   G4double gamma                    = sqrt(ParentMomentumFinal*ParentMomentumFinal+Parent_mass*Parent_mass)/Parent_mass; 
   G4double Parent_energy            = gamma*Parent_mass;
   G4ThreeVector beta_vec            = ParentMomentumFinal/Parent_energy;
   G4double partial                  = gamma*(beta_vec*NuMomentum);
   G4double enuzr                    = gamma*(track.GetTotalEnergy())-partial; //neutrino energy in parent rest frame
   G4double enuzrInGeV               = enuzr/GeV; //neutrino energy in parent rest frame, in GeV 
   //fill histograms, ntuples,...

   if (pRunManager->GetCreateOutput()) {
     fLBNEOutNtpData->protonN    = NPGA->GetProtonNumber();
   
     fLBNEOutNtpData->run        = pRunManager->GetCurrentRun()->GetRunID();
     fLBNEOutNtpData->evtno      = pRunManager->GetCurrentEvent()->GetEventID();
     fLBNEOutNtpData->beamHWidth = NPGA->GetBeamSigmaX()/cm;
     fLBNEOutNtpData->beamVWidth = NPGA->GetBeamSigmaY()/cm;
     fLBNEOutNtpData->beamX      = NPGA->GetBeamOffsetX()/cm;
     fLBNEOutNtpData->beamY      = NPGA->GetBeamOffsetY()/cm;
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
   
   LBNEVolumePlacements *volDB = LBNEVolumePlacements::Instance();
   if (pRunManager->GetCreateOutput()) {
     fLBNEOutNtpData->nuTarZ      = volDB->GetTargetLengthIntoHorn(); // A better info that the somewhat meaningless Z0 
   }
   const LBNEDetectorConstruction *detDB = 
      dynamic_cast<const LBNEDetectorConstruction*>(pRunManager->GetUserDetectorConstruction());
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
      fLBNEOutNtpData->hornCurrent = detDB->GetHornCurrent()/ampere/1000.;
   
     // Random decay - these neutrinos rarely hit any of the detectors
     fLBNEOutNtpData->Ndxdz   = NuMomentum[0]/NuMomentum[2];
     fLBNEOutNtpData->Ndydz   = NuMomentum[1]/NuMomentum[2];
     fLBNEOutNtpData->Npz     = NuMomentum[2]/GeV;
     fLBNEOutNtpData->Nenergy = track.GetTotalEnergy()/GeV;
   
   
     fLBNEOutNtpData->Norig  = Norig;
     fLBNEOutNtpData->Ndecay = NuParentTrack->GetDecayCode();
   
     G4ParticleDefinition * particleType = track.GetDefinition();
     G4int ntype   = LBNEParticleCode::AsInt(LBNEParticleCode::StringToEnum(particleType->GetParticleName()));
     fLBNEOutNtpData->Ntype = ntype;
     fLBNEOutNtpData->Vx    = x/cm;
     fLBNEOutNtpData->Vy    = y/cm;
     fLBNEOutNtpData->Vz    = z/cm;
     fLBNEOutNtpData->pdPx  = ParentMomentumFinal[0]/GeV;
     fLBNEOutNtpData->pdPy  = ParentMomentumFinal[1]/GeV;
     fLBNEOutNtpData->pdPz  = ParentMomentumFinal[2]/GeV;
   
     G4ThreeVector ParentMomentumProduction = NuParentTrack->GetMomentum(0);
     fLBNEOutNtpData->ppdxdz = ParentMomentumProduction[0]/ParentMomentumProduction[2];
     fLBNEOutNtpData->ppdydz = ParentMomentumProduction[1]/ParentMomentumProduction[2];
     fLBNEOutNtpData->pppz   = ParentMomentumProduction[2]/GeV; 
   
     G4double parentp = sqrt(ParentMomentumProduction*ParentMomentumProduction);
   
     fLBNEOutNtpData->ppenergy = sqrt((parentp*parentp+Parent_mass*Parent_mass))/GeV;
   
     fLBNEOutNtpData->ppmedium = 0.; //this is still empty
   
     fLBNEOutNtpData->ptype = LBNEParticleCode::AsInt(LBNEParticleCode::StringToEnum(parent_name));
   
     G4ThreeVector production_vertex = (NuParentTrack->GetPoint(0)->GetPosition()/m)*m; 
     fLBNEOutNtpData->ppvx = production_vertex[0]/cm;
     fLBNEOutNtpData->ppvy = production_vertex[1]/cm;
     fLBNEOutNtpData->ppvz = production_vertex[2]/cm;
   
   //if nu parent is a muon then find muon parent info
     if ((parent_name=="mu+" || parent_name=="mu-") && NuParentTrack->GetParentID()!=0)
       {
         G4int mupar                   = NuParentTrack->GetParentID();
         LBNETrajectory* MuParentTrack = GetParentTrajectory(mupar);
         G4int nopoint_mupar           = MuParentTrack->GetPointEntries();
         G4ThreeVector muparp          = MuParentTrack->GetMomentum(nopoint_mupar-1);
         G4double muparm               = MuParentTrack->GetMass();
         fLBNEOutNtpData->muparpx               = muparp[0]/GeV; // vector of hadron parent of muon
         fLBNEOutNtpData->muparpy               = muparp[1]/GeV; // 
         fLBNEOutNtpData->muparpz               = muparp[2]/GeV;
         fLBNEOutNtpData->mupare                = (sqrt(muparp*muparp+muparm*muparm))/GeV;
      }
      else
      {
         fLBNEOutNtpData->muparpx = -999999.;  
         fLBNEOutNtpData->muparpy = -999999.;
         fLBNEOutNtpData->muparpz = -999999.;
         fLBNEOutNtpData->mupare = -999999.;
      }
      
     fLBNEOutNtpData->Necm               = enuzr/GeV; // Neutrino energy in parent rest frame
     LBNETrackInformation* info = (LBNETrackInformation*)(track.GetUserInformation());
     fLBNEOutNtpData->Nimpwt             = info->GetNImpWt();  // Importance weight
     fLBNEOutNtpData->tgen               = info->GetTgen()-1;
   
     fLBNEOutNtpData->xpoint = 0.;  // x, y, z of parent at user selected vol
     fLBNEOutNtpData->xpoint = 0.;
     fLBNEOutNtpData->xpoint = 0.;
   
     {
       G4ThreeVector ParticlePosition = NPGA->GetParticlePosition();
       fLBNEOutNtpData->tvx = ParticlePosition[0]/cm;
       fLBNEOutNtpData->tvy = ParticlePosition[1]/cm;
       fLBNEOutNtpData->tvz = ParticlePosition[2]/cm;
       G4ThreeVector ParticleMomentum = NPGA->GetParticleMomentum();
       fLBNEOutNtpData->tpx = ParticleMomentum[0]/GeV;
       fLBNEOutNtpData->tpy = ParticleMomentum[1]/GeV;
       fLBNEOutNtpData->tpz = ParticleMomentum[2]/GeV;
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
     LBNERunManager* theRunManager = dynamic_cast<LBNERunManager*>(G4RunManager::GetRunManager());
     fDk2Nu->job = theRunManager->GetCurrentRun()->GetRunID();
     fDk2Nu->potnum = G4EventManager::GetEventManager()->GetConstCurrentEvent()->GetEventID();
     LBNETrackInformation* info = (LBNETrackInformation*)(track.GetUserInformation());
     
//     bsim::NuRay myNu(NuMomentum[0]/GeV, NuMomentum[1]/GeV, NuMomentum[2]/GeV, 
//                      track.GetTotalEnergy()/GeV, info->GetNImpWt());
     bsim::NuRay myNu(NuMomentum[0]/GeV, NuMomentum[1]/GeV, NuMomentum[2]/GeV, 
                      track.GetTotalEnergy()/GeV, 1); // Sept 24, we do not place the importance weight here.. 
//     std::cerr << " NuMomentum, Pz  in GeV " << NuMomentum[2]/GeV << " in nuray " << 	myNu.pz << std::endl;      
     fDk2Nu->nuray.push_back(myNu);
     fDk2Nu->decay.norig=Norig; // Same convention as in G4LBNE old Ntuple, i..e, as above
     fDk2Nu->decay.ndecay=NuParentTrack->GetDecayCode(); // See details in LBNESteppingAction::CheckDecay
     fDk2Nu->decay.ntype=track.GetDefinition()->GetPDGEncoding();
  
     fDk2Nu->decay.vx = x/cm;
     fDk2Nu->decay.vy = y/cm;
     fDk2Nu->decay.vz = z/cm;
     fDk2Nu->decay.pdpx = ParentMomentumFinal[0]/GeV;
     fDk2Nu->decay.pdpy = ParentMomentumFinal[1]/GeV;
     fDk2Nu->decay.pdpz = ParentMomentumFinal[2]/GeV;
     G4ThreeVector ParentMomentumProduction = NuParentTrack->GetMomentum(0);
     fDk2Nu->decay.ppdxdz = ParentMomentumProduction[0]/ParentMomentumProduction[2];
     fDk2Nu->decay.ppdydz = ParentMomentumProduction[1]/ParentMomentumProduction[2];
     fDk2Nu->decay.pppz   = ParentMomentumProduction[2]/GeV; 
     G4double parentp = sqrt(ParentMomentumProduction*ParentMomentumProduction);   
     fDk2Nu->decay.ppenergy = sqrt((parentp*parentp+Parent_mass*Parent_mass))/GeV;
     fDk2Nu->decay.ppmedium = NuParentTrack->GetMaterialNumber1rst();
     fDk2Nu->decay.ptype = NuParentTrack->GetPDGEncoding();
     // We now look for the grand-parent of the enutrino.
     // Use the trajectory info this time. 
     G4int parID = NuParentTrack->GetParentID();
     LBNETrajectory *trajGrandParent = GetParentTrajectory(parID);
       if (trajGrandParent != 0) {
       G4ThreeVector grandParentMomentum = trajGrandParent->GetMomentum(0);
//       G4int grandParentPDG = trajGrandParent->GetPDGEncoding(); // No place to store this.. 
       G4ParticleDefinition* grandParDef = trajGrandParent->GetParticleDefinition();
       double grandParMass = grandParDef->GetPDGMass();
       fDk2Nu->decay.muparpx = grandParentMomentum[0]/GeV; 
       fDk2Nu->decay.muparpy = grandParentMomentum[1]/GeV; 
       fDk2Nu->decay.muparpz = grandParentMomentum[2]/GeV;
       fDk2Nu->decay.mupare =  sqrt(ParentMomentumProduction*ParentMomentumProduction + grandParMass*grandParMass)/GeV; 
     } else {
       fDk2Nu->decay.muparpx = -9999999.; 
       fDk2Nu->decay.muparpy = -9999999.; 
       fDk2Nu->decay.muparpz = -9999999.;
       fDk2Nu->decay.mupare =  -9999999.; 
     }  
     fDk2Nu->decay.necm = enuzrInGeV; // Now in GeV... 
     fDk2Nu->decay.nimpwt = info->GetNImpWt(); // duplicate info, to ease analysis. Per Robert Hatcher directive, April 24 2014. 
     // ancestry info. 
     // start by counting the depth of the tree.
     size_t numAncestors = 0; 
     G4int trackIDTmp = track.GetParentID();
     LBNETrajectory *tmpTraj = GetTrajectory(trackIDTmp);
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
     for (size_t iA=0; iA != numAncestors; iA++) {
       bsim::Ancestor a;
       LBNETrajectory *t = trajs[iA];
       a.pdg = t->GetPDGEncoding();
       G4ThreeVector x1rst = t->GetPoint(0)->GetPosition();
       a.startx = x1rst[0]/cm; 
       a.starty = x1rst[1]/cm; 
       a.startz = x1rst[2]/cm;
       a.startt = t->GetTimeStart(); // ? Units? 
       G4ThreeVector p1rst = t->GetMomentum(0);
       a.startpx = p1rst[0]/GeV; 
       a.startpy = p1rst[1]/GeV; 
       a.startpz = p1rst[2]/GeV;
       G4int np = t->GetPointEntries();
       G4ThreeVector pLast = t->GetMomentum(np-1);
       a.stoppx = pLast[0]/GeV;
       a.stoppy = pLast[1]/GeV;
       a.stoppz = pLast[2]/GeV;
       G4ThreeVector pol = t->GetPolarization();
       a.polx = pol[0];
       a.poly = pol[1];
       a.polz = pol[2];
       // We do not fill pprodpx, y,z, duplicate info 
       a.pprodpx = 0.; a.pprodpy = 0.; a.pprodpz = 0.;
       a.nucleus = t->GetPDGNucleus();
       a.proc = t->GetProcessName();
       a.ivol = t->GetVolName1rst();
       a.imat = t->GetMaterialName1rst();
       fDk2Nu->ancestor.push_back(a);
     }
     // 
     // Last step : compute the so-called "location weights" for 3 detectors. 
     //
     bsim::calcLocationWeights(fDkMeta, fDk2Nu); 
//     std::cerr << "  Dk2 nu filled ! ... Quit " << std::endl; exit(2);
     // 
     // Check the weights..
     //
//     std::cerr << " Weight and energy for E [G4]  = " << track.GetTotalEnergy()/GeV << " GeV " << std::endl;
//     for (size_t kDet = 0; kDet != 3; kDet++ ) { 
//       std::cerr << " E [GeV] " << fDk2Nu->nuray[kDet].E << " Weight " << fDk2Nu->nuray[kDet].wgt << std::endl; 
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
      r_det.push_back(fXdet_near[idet]/cm);
      r_det.push_back(fYdet_near[idet]/cm);
      r_det.push_back(fYdet_near[idet]/cm);
      nuwgh.GetWeight(fLBNEOutNtpData, r_det,nu_wght,nu_energy);
      fLBNEOutNtpData->NenergyN[idet] = nu_energy; //in GeV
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

   const int ntypeBefWeight = fLBNEOutNtpData->Ntype;      
   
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
        r_det.push_back(fXdet_far[idet]/cm);
        r_det.push_back(fYdet_far[idet]/cm);
        r_det.push_back(fZdet_far[idet]/cm);
        nuwgh.GetWeight(fLBNEOutNtpData, r_det,nu_wght,nu_energy);
        fLBNEOutNtpData->NenergyF[idet] = nu_energy; //in GeV
        fLBNEOutNtpData->NWtFar[idet]   = nu_wght;
     }
    }
   //end far det


   //
   //loop over the entire list of neutirno parents
   //to see where each parent was along the beamline
   //
   /* for printing
   G4int trackID                   = track.GetParentID();

   std::vector<G4int> trackIDvec;

   while (trackID > 0)
   {
      trackIDvec.push_back(trackID);
      LBNETrajectory* TrackTrajectory = GetTrajectory(trackID);
      trackID = TrackTrajectory->GetParentID();
   }
   if(fLBNEOutNtpData->evtno == 1450 || fLBNEOutNtpData->evtno == 1679)
   {
      std::cout << "Event ID: " << fLBNEOutNtpData->evtno << " Trajectories: "; 
      for(unsigned int itrk = trackIDvec.size(); itrk > 0; --itrk)
      {
	 std::cout << trackIDvec[itrk-1] << " ";
      }
      std::cout << std::endl;
   }
*/

   G4int trackID                   = track.GetParentID();
   LBNETrajectory* TrackTrajectory = GetTrajectory(trackID);         
   
//   std::cerr << " Fill Ntuple, Trajectory access for track number " << trackID 
//              << " particle name (track ptr) " << track.GetDefinition()->GetParticleName() 
//	      << " From trajectory " << TrackTrajectory->GetParticleDefinition()->GetParticleName()  
//	      << " num Points " << TrackTrajectory->GetPointEntries() << std::endl;
	        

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

  //
  //Done. Fill Tree.
  //
  if (pRunManager->GetCreateOutput()) fOutTree->Fill();  
  if (pRunManager->GetCreateDk2NuOutput()) {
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

}

//-----------------------------------------------------------------------------------------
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
   fLBNEOutNtpData->beamHWidth = NPGA->GetBeamSigmaX()/cm;
   fLBNEOutNtpData->beamVWidth = NPGA->GetBeamSigmaY()/cm;
   fLBNEOutNtpData->beamX      = NPGA->GetBeamOffsetX()/cm;
   fLBNEOutNtpData->beamY      = NPGA->GetBeamOffsetY()/cm;
   
   //G4int particleID = track.GetParentID();
   G4ThreeVector protonOrigin = NPGA->GetProtonOrigin();
   fLBNEOutNtpData->protonX            = protonOrigin[0];
   fLBNEOutNtpData->protonY            = protonOrigin[1];
   fLBNEOutNtpData->protonZ            = protonOrigin[2];
   
   G4ThreeVector protonMomentum = NPGA->GetProtonMomentum();
   fLBNEOutNtpData->protonPx             = protonMomentum[0];
   fLBNEOutNtpData->protonPy             = protonMomentum[1];
   fLBNEOutNtpData->protonPz             = protonMomentum[2];
   
   LBNEVolumePlacements *volDB = LBNEVolumePlacements::Instance();
   
   fLBNEOutNtpData->nuTarZ      = volDB->GetTargetLengthIntoHorn(); // A better info that the somewhat meaningless Z0 
   const LBNEDetectorConstruction *detDB = 
      dynamic_cast<const LBNEDetectorConstruction*>(pRunManager->GetUserDetectorConstruction());
   fLBNEOutNtpData->hornCurrent = detDB->GetHornCurrent()/ampere/1000.;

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
      
      G4double steplength = TrackTrajectory->GetStepLength(ii);              
      if (((numberOfPoints - ii) < 3) || (ii < 2))
      {
      //++count;
      //if(count > 1)
//      std::cout << "eventid: " << fLBNEOutNtpData->evtno << " trackid: " << trackID << " ii = " << ii 
//      << " particle = " << TrackTrajectory->GetParticleName()
//      << " prestepvolname = " << prevolname << " postvolname = " << postvolname 
//      << " steplength = " << steplength/mm << " mm" << std::endl;
      }
    
      TrackPoint_t TrkPt;
      TrkPt.type = LBNEParticleCode::AsInt(LBNEParticleCode::StringToEnum(TrackTrajectory->GetParticleName()));
      TrkPt.x     = ParticlePosition[0]/cm;
      TrkPt.y     = ParticlePosition[1]/cm;
      TrkPt.z     = ParticlePosition[2]/cm;
      TrkPt.px    = ParticleMomentum[0]/GeV;
      TrkPt.py    = ParticleMomentum[1]/GeV;
      TrkPt.pz    = ParticleMomentum[2]/GeV;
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
  G4double zdetNear[]    = {1000.     ,1036.49   ,   1000.97,   1030.99     ,    745.25   };
  fDetNameNear.clear();
  fDetNameNear.push_back(std::string("LBNE"));
  fDetNameNear.push_back(std::string("Minos"));
  fDetNameNear.push_back(std::string("Nova"));
  fDetNameNear.push_back(std::string("Minerva"));
  fDetNameNear.push_back(std::string("MiniBooNE"));
  G4double xdetFar[]     = { 0.       , 0.        , 11040.   };
  G4double ydetFar[]     = { 0.       , 0.        , -4200.   };
  G4double zdetFar[]     = { 1297000. , 735340.  , 810450.   };
  fDetNameFar.clear();
  fDetNameFar.push_back(std::string("LBNE"));
  fDetNameFar.push_back(std::string("Minos"));
  fDetNameFar.push_back(std::string("Nova"));
  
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
     fXdet_near[ii] = xdetNear[ii]*m;
     fYdet_near[ii] = ydetNear[ii]*m;
     fZdet_near[ii] = zdetNear[ii]*m;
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
    fXdet_far[ii] = xdetFar[ii]*m;
    fYdet_far[ii] = ydetFar[ii]*m;
    fZdet_far[ii] = zdetFar[ii]*m;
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
    fParticleX[fNParticles] = pos.x()/m;
    fParticleY[fNParticles] = pos.y()/m;
    fParticleZ[fNParticles] = pos.z()/m;
    fParticleDX[fNParticles] = dir.x();
    fParticleDY[fNParticles] = dir.y();
    fParticleDZ[fNParticles] = dir.z();
    fParticlePDG[fNParticles] = def->GetPDGEncoding();
    fParticleMass[fNParticles] = def->GetPDGMass();
    fParticleEnergy[fNParticles] = point->GetKineticEnergy()/GeV;
    fTrackID[fNParticles] = track->GetTrackID();
    fNParticles++;
  }
  // std::cout << "I stored muon data" << std::endl;

 }// end if track planes is on

}

void LBNEAnalysis::ResetEvent()
{
  fNParticles = 0;
  //  std::cout << "Resetting event" << std::endl;
}


void LBNEAnalysis::FillEvent()
{
  if(fNParticles>0){
    fTrackingTree->Fill();
    // std::cout << "I filled muon data" << std::endl;
  }
}

