#include "LBNEAnalysis.hh"
#include "LBNERunManager.hh"
#include "LBNEParticleCode.hh"
#include "LBNETrackInformation.hh"
#include "LBNEPrimaryGeneratorAction.hh"
#include "LBNFDetectorConstruction.hh"
#include "LBNEQuickPiToNu.hh"
#include "LBNFTrackVolData.hh"
#include "LBNFParameterRegistry.hh"
#include "LBNFLogger.hh"

#include "VersionAndContext.hh"
#include "dk2nu/tree/readWeightLocations.h"
#include "dk2nu/tree/calcLocationWeights.h"

//Root 
#include <TFile.h>          
#include <TTree.h>

//GEANT4 
#include "G4Run.hh"
#include "G4Version.hh"

using namespace std;

// Required for HORN3 data to be taken -IDK
#define HORN3C_INCLUDED_FOR_PPFX // to include horn3/C into ppfx

LBNEAnalysis* LBNEAnalysis::instance = 0;

//------------------------------------------------------------------------------------
LBNEAnalysis::LBNEAnalysis() :
    fDk2NuDetectorFileRead(false),
    fTargetOutputTree(0),
    fOutFileDk2Nu(0),
    fOutTreeDk2Nu(0),
    fOutTreeDk2NuMeta(0),
    fDk2Nu(0),
    fDkMeta(0)
{
  LOG_DEBUG << "LBNEAnalysis Constructor Called.";
}

//------------------------------------------------------------------------------------
LBNEAnalysis::~LBNEAnalysis()
{ 
  LOG_DEBUG << "LBNEAnalysis Destructor Called.";
}

//------------------------------------------------------------------------------------
LBNEAnalysis* LBNEAnalysis::getInstance()
{
  if (instance == 0) instance = new LBNEAnalysis;
  return instance;
}

G4bool LBNEAnalysis::CreateDk2NuOutput()
{
  LBNERunManager *pRunManager=
    dynamic_cast<LBNERunManager*>(G4RunManager::GetRunManager());

  if (!pRunManager->GetCreateDk2NuOutput())
    return false;      
  
  fDk2Nu  = new bsim::Dk2Nu;
  fDk2Nu->jobindx = 0; // added to initialize
  fDkMeta = new bsim::DkMeta;
  char nuNtupleFileName[1024];
  snprintf(nuNtupleFileName, 1023, "%s_%05d.dk2nu.root",
	   (pRunManager->GetOutputDk2NuFileName()).c_str(),pRunManager->GetCurrentRun()->GetRunID());
  LOG_INFO<<"Creating neutrino ntuple, Dk2Nu : " << nuNtupleFileName;
  
  fOutFileDk2Nu = new TFile(nuNtupleFileName,"RECREATE","root ntuple");	 
  fOutTreeDk2Nu = new TTree("dk2nuTree", "g4lbne neutrino ntuple, dk2Nu format");
  fOutTreeDk2Nu->Branch("dk2nu", "bsim::Dk2Nu", &fDk2Nu, 32000, 99);
  fOutTreeDk2NuMeta  = new TTree("dkmetaTree", "g4lbne neutrino ntuple, dk2Nu format, metadata");
  fOutTreeDk2NuMeta->Branch("dkmeta", "bsim::DkMeta", &fDkMeta, 32000,99);

    std::vector<ComponentSpec> components=dynamic_cast<const LBNFDetectorConstruction*>
    (pRunManager->GetUserDetectorConstruction())->GetComponentSpecs();
  for ( auto spec : components) {
    if (spec.typeName=="TrackingVolume") {
      LOG_INFO<<"Creating tracking ntuple, LBNFTrackVolData : " << spec.instanceName;
      fTrackingTreeMap[spec.instanceName] = new TTree(spec.instanceName, "LBNFTrackVolData tracking");
      fTrackVolData[spec.instanceName] = new LBNFTrackVolData();
      fTrackingTreeMap[spec.instanceName]->Branch("LBNFTrackVolData",
						  fTrackVolData[spec.instanceName], 32000, 99);
    }
  }
  
         //output muon alcove data in separate tree - T. Rehak Dec 2019
     if (pRunManager->GetCreateAlcoveTrackingOutput()){
	   LOG_INFO<< "Creating Absorber Muon Alcove Tracking Plane Ntuple...";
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

void LBNEAnalysis::CloseDk2NuOutput()
{
  LBNERunManager *pRunManager=
    dynamic_cast<LBNERunManager*>(G4RunManager::GetRunManager());
  if (!pRunManager->GetCreateDk2NuOutput())
    return;
  fOutFileDk2Nu->cd();
  LOG_INFO << std::setw(8)<<fOutTreeDk2Nu->GetEntries()<< " events written into dk2nu tree.";
  fOutTreeDk2Nu->Write();
  fOutTreeDk2NuMeta->Write();
  
  for (const auto& [name, tree] : fTrackingTreeMap) {
    LOG_INFO << std::setw(8)<<tree->GetEntries()<<" events written into "<<name<<" tree.";
    tree->Write();
  }
  
  if (pRunManager->GetCreateAlcoveTrackingOutput()){
    LOG_INFO << std::setw(8)<<fAlcoveTrackingTree->GetEntries() <<" events written into AlcoveTracking tree.";
    if (fAlcoveTrackingTree != 0 ) fAlcoveTrackingTree->Write();
  }
  fOutFileDk2Nu->Close();
  delete fOutFileDk2Nu;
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
   
  if (!pRunManager->GetCreateDk2NuOutput())  return;
   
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
   G4double x = pos.x();
   G4double y = pos.y();
   G4double z = pos.z();
   G4ThreeVector NuMomentum = track.GetMomentum();
   G4int parentID           = track.GetParentID();
   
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

   G4int Norig = 2;
   if ((parent_name=="mu+") || (parent_name=="mu-")) Norig = 3;
   G4String firstvolname = NuParentTrack->GetPreStepVolumeName(0);
   if (firstvolname.contains("Baffle") || firstvolname.contains("TGT")) Norig = 1;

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

     auto& PR=LBNFParameterRegistry::Instance();
     std::vector<G4String> Horn1ICList = PR.GetValue<std::vector<G4String> >("HornA","ICList");
     std::vector<G4String>Horn2ICList  = PR.GetValue<std::vector<G4String> >("HornB","ICList");
# ifdef HORN3C_INCLUDED_FOR_PPFX
     std::vector<G4String>Horn3ICList  = PR.GetValue<std::vector<G4String> >("HornC","ICList");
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
  
   //
   //Far Detector
   
   if(fXdet_far.size() != fYdet_far.size() || 
      fXdet_far.size() != fYdet_far.size() ||
      fYdet_far.size() != fZdet_far.size())
   {
      G4cout << "LBNEAnalysis::FillNeutrinoNtuple - "
	     << "Far Detector vectors are not the same size." << G4endl; 
   }

	  //##################################################################################################
	  //###########################		Done. Fill Tree.	######################################
	  //##################################################################################################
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

}//end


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
     LOG_WARN<< "LBNEAnalysis::GetTrajectory - PROBLEM: No Trajectory Container for track ID = " << trackID;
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

   LOG_WARN<< "LBNEAnalysis::GetTrajectory - PROBLEM: Failed to find track with ID = " << trackID;
   
   return 0;
}

void LBNEAnalysis::FillTrackingPlaneData(G4String trackVolName, const G4Step& step)
{
  LBNERunManager *pRunManager=
    dynamic_cast<LBNERunManager*>(G4RunManager::GetRunManager());

  G4Track *track = step.GetTrack();
     
  fTrackVolData[trackVolName]->runID = pRunManager->GetCurrentRun()->GetRunID();
  fTrackVolData[trackVolName]->eventID = G4EventManager::GetEventManager()->GetConstCurrentEvent()->GetEventID();
  fTrackVolData[trackVolName]->trackID = track->GetTrackID();
  fTrackVolData[trackVolName]->pdg  = track->GetDefinition()->GetPDGEncoding();
  fTrackVolData[trackVolName]->mass = track->GetDefinition()->GetPDGMass();
  
  G4StepPoint *point = step.GetPostStepPoint();
  const G4ThreeVector pos = point->GetPosition();
  const G4ThreeVector mom = point->GetMomentum();
  const G4ThreeVector dir = point->GetMomentumDirection();
  fTrackVolData[trackVolName]->E = point->GetTotalEnergy()/CLHEP::GeV;
  fTrackVolData[trackVolName]->x  = pos.x()/CLHEP::cm;
  fTrackVolData[trackVolName]->y  = pos.y()/CLHEP::cm;;
  fTrackVolData[trackVolName]->z  = pos.z()/CLHEP::cm;;
  fTrackVolData[trackVolName]->px = mom.x()/CLHEP::GeV;
  fTrackVolData[trackVolName]->py = mom.y()/CLHEP::GeV;
  fTrackVolData[trackVolName]->pz = mom.z()/CLHEP::GeV;
  fTrackVolData[trackVolName]->dx = dir.x();
  fTrackVolData[trackVolName]->dy = dir.y();
  fTrackVolData[trackVolName]->dz = dir.z();
  fTrackVolData[trackVolName]->pxpz = mom.x()/mom.z();
  fTrackVolData[trackVolName]->pypz = mom.y()/mom.z();
  
  const G4ThreeVector prodpoint = track->GetVertexPosition();
  const G4ThreeVector proddir   = track->GetVertexMomentumDirection();
  fTrackVolData[trackVolName]->prodX = prodpoint.x()/CLHEP::cm;;
  fTrackVolData[trackVolName]->prodY = prodpoint.y()/CLHEP::cm;;
  fTrackVolData[trackVolName]->prodZ = prodpoint.z()/CLHEP::cm;;
  fTrackVolData[trackVolName]->prodDX = proddir.x();
  fTrackVolData[trackVolName]->prodDY = proddir.y();
  fTrackVolData[trackVolName]->prodDZ = proddir.z();
  LBNETrackInformation* info = dynamic_cast<LBNETrackInformation*> (track->GetUserInformation());
  if (info) {
    fTrackVolData[trackVolName]->impWeight = info->GetNImpWt();
    fTrackVolData[trackVolName]->edep = info->GetEdep(trackVolName)/CLHEP::GeV;
    fTrackVolData[trackVolName]->dL   = info->GetPathLength(trackVolName)/CLHEP::cm;;
    fTrackVolData[trackVolName]->dedx = fTrackVolData[trackVolName]->edep/fTrackVolData[trackVolName]->dL;
  }
  if(track->GetCreatorProcess()!=0){
    G4String procName=track->GetCreatorProcess()->GetProcessName();
    fTrackVolData[trackVolName]->processName = procName;
    fTrackVolData[trackVolName]->processID   = fTrackVolData[trackVolName]->GetProcessID(procName);    
  }

  fTrackingTreeMap[trackVolName]->Fill();
}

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

  if(fTNParticles>0){
    fTargetOutputTree->Fill();
  }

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
