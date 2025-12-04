//----------------------------------------------------------------------
// LBNERunManager.cc
// $Id: LBNERunManager.cc,v 1.1.1.1.2.5 2013/09/05 19:27:58 lebrun Exp $
//----------------------------------------------------------------------

#include "LBNERunManager.hh"
#include "TStopwatch.h"
#include "TTime.h"
#include "LBNEPrimaryGeneratorAction.hh"
#include "G4GeometryManager.hh"
#include "G4StateManager.hh" 
#include "G4UImanager.hh"
#include "G4UIterminal.hh"
#include "G4UItcsh.hh"
#include "G4ParticleDefinition.hh"
#include "G4ParticleTypes.hh"
#include "G4DecayTable.hh"
#include "G4KL3DecayChannel.hh"
#include "G4StepLimiter.hh"
#include "G4ParticleTable.hh"

#include "G4ProcessManager.hh"
#include "G4ParticleDefinition.hh"
#include "G4VEnergyLossProcess.hh"
#include "G4VModularPhysicsList.hh"
#include "G4PhysListFactory.hh"
#include "LBNEPerfectFocusProcess.hh"
#include "LBNEMultipleMuonDecayProcess.hh"
#include "LBNFTargetZBinProcess.hh"
#include "LBNEVolumePlacements.hh"

//------------------------------------------------------------------------------------
LBNERunManager::LBNERunManager():
nEvents(50000),
fGeometryIntializedHere(false),
fPhysicsInitializedHere(false),
fPhysicsListName("QGSP_BERT"),
fLBNEEventAction(0),
fLBNESteppingAction(0),
fLBNEStackingAction(0),
fLBNETrackingAction(0),
fLBNERunAction(0),
fMarsOrFlukaInputFileName(""),
fAsciiOutputFileName(""),
fNptOutputFileName(""),
fDk2NuOutputFileName(""),
fDetectorLocationFileName("?"),
fUseFluka(false),
fUseMars(false),
fCreateOutput(true),
fCreateDk2NuOutput(false),
fMinimizeDk2NuOutputKeepingFlux(false),	//20191120 -Pierce Weatherly: Keep the Dk2Nu information pertinent to the flux calculations.
fMinimizeDk2NuOutputKeepingNu2Mu(false), //20191120 -Pierce Weatherly: Keep the Dk2Nu information pertinent to the Muon Monitor Tracking via Nu2Mu.
fMinimizeDk2NuOutputKeepingPPFX(false),  //20211223 -Pierce Weatherly: Keep the Dk2Nu information pertinent to the flux & PPFX calculations.
fRemoveFromDk2NuOutputDecay(false),
fRemoveFromDk2NuOutputNuRay(false),
fRemoveFromDk2NuOutputAncestor(false),
fRemoveFromDk2NuOutputPPVxyz(false),
fRemoveFromDk2NuOutputTgtExit(false),
fRemoveFromDk2NuOutputTraj(false),
fRemoveFromDk2NuOutputFlagbits(false),
fRemoveFromDk2NuOutputVint(false),
fRemoveFromDk2NuOutputVdbl(false),	//<< && ^^ 20191122 -Pierce Weatherly: Override Output Options MinimizeDk2NuOutputKeepingFlux && MinimizeDk2NuOutputKeepingNu2Mu
fRemoveFromDk2NuOutputIsSetForDecay(false),
fRemoveFromDk2NuOutputIsSetForNuRay(false),
fRemoveFromDk2NuOutputIsSetForAncestor(false),
fRemoveFromDk2NuOutputIsSetForPPVxyz(false),
fRemoveFromDk2NuOutputIsSetForTgtExit(false),
fRemoveFromDk2NuOutputIsSetForTraj(false),
fRemoveFromDk2NuOutputIsSetForFlagbits(false),
fRemoveFromDk2NuOutputIsSetForVint(false),
fRemoveFromDk2NuOutputIsSetForVdbl(false),      //<< && ^^ 20191122 -Pierce Weatherly: Override OutputIsSetFor Options MinimizeDk2NuOutputIsSetForKeepingFlux && MinimizeDk2NuOutputIsSetForKeepingNu2Mu
fCreateAsciiOutput(false),
fCreateTrkPlaneOutput(false),
fCreateTrkPlanePreTargetOutput(false), //Amit Bashyal To turn on and off the Horn 1 output
fCreateTrkPlaneH1Output(false), //Amit Bashyal To turn on and off the Horn 1 output
fCreateTrkPlaneH2Output(false),  //Amit Bashyal To turn on and off the Horn 2 output
fCreateTrkPlaneDPOutput(false),  //Amit Bashyal To turn on and off the Decay Pipe output
fCreateTrkPlaneHaDeSOutput(false), //Amit Bashyal To turn on and off the Horn 1 output
fCreateTrackingTargetOutASCII(false),
fCreateTargetOutput(false),  //Amit Bashyal To turn on and off the Target Output
fUseRealisticNearDetectorVolume(false),
fVerboseLevel(1),
fNExtraMuons(0) //Chinmay Murthy To add extra muons per pion/kaon decay

//:primaryGeneratorAction(0)
{
     fCreateAlcoveTrackingOutput = false;
     
   if(fVerboseLevel > 0)
   {
      std::cout << "LBNERunManager Constructor Called." << std::endl;
   }
}
//------------------------------------------------------------------------------------
LBNERunManager::~LBNERunManager()
{
   if(fVerboseLevel > 0)
   {
      std::cout << "LBNERunManager Destructor Called." << std::endl;
   }

}
//------------------------------------------------------------------------------------

void LBNERunManager::InitializeGeometry() {
      if (fGeometryIntializedHere) return;
      std::cout << 
        "LBNERunManager InitializeGeometry: LBNE Beam line should be already constructed... " << std::endl;
//      G4GeometryManager::GetInstance()->CloseGeometry(); //
      G4RunManager::InitializeGeometry();
      std::cout << " ... Geometry has been closed. keep going...  " << std::endl;
      std::cout << " Geant4 is at stage " << G4StateManager::GetStateManager()->GetCurrentState() << std::endl;
      fGeometryIntializedHere = true;
}

void LBNERunManager::InitializePhysics() {
  std::cout<<G4State_PreInit<<"\t"<<G4State_Init<<"\t"<<G4State_Idle<<G4endl;
  std::cout << " InitPhys::Geant4 is at stage " << G4StateManager::GetStateManager()->GetCurrentState() << std::endl;
  if (fPhysicsInitializedHere) return;

  //in g4.10.3 new state was introduced (see release notes: http://geant4-data.web.cern.ch/geant4-data/ReleaseNotes/ReleaseNotes4.10.3.html
  //code crashes here with g4.10.3
  //with previous version of geant4 stage was PreInit (0) here, while now it is Init
  std::cout << " Before::Geant4 is at stage " << G4StateManager::GetStateManager()->GetCurrentState() << std::endl;
  G4StateManager* stateManager = G4StateManager::GetStateManager();
  stateManager->SetNewState(G4State_PreInit);

  G4PhysListFactory factory;
  G4VModularPhysicsList *phys = 0;
  if(factory.IsReferencePhysList(fPhysicsListName)){
    phys = factory.GetReferencePhysList(fPhysicsListName);
  } else {
    G4cout << "Couldn't find physics list name " << fPhysicsListName << G4endl;
    G4cout << "Exiting" << G4endl;
    exit(0);
  }
  this->SetUserInitialization(phys);
  this->SetUserAction(new LBNEPrimaryGeneratorAction);

  G4RunManager::InitializePhysics();

  std::cout << " After::Geant4 is at stage " << G4StateManager::GetStateManager()->GetCurrentState() << std::endl;
  G4UImanager* UI = G4UImanager::GetUIpointer();
// ---> April 2006. D.Jaffe modifications to set K0L,K+,K- branching fractions

  //  K0L branching fractions from Table 3 of hep-ex/0512039
  // "Status of the Cabibbo Angle", E. Blucher et al.,
  // Proceedings of the CKM 2005 Workshop (WG1), UC San Diego, 15-18 March 2005
  // Average takes into account KTeV, KLOE, NA48 results
  // KTeV PRL 93, 181802. PR D70 092006
  // KLOE hep-ex/0408027, PL B632 (2006) 43
  // NA48 PL B602 (2004) 41
  
  // K+ branching fractions from PDG2005 update and section 3.2.1 of  hep-ex/0512039
  // for average Ke3 from BNL E865 (PRL 91, 261802) and NA48.
  // B(Ke3) = 5.14+-0.06 %  hep-ex/0512039
  // B(Ke3) = 4.93+-0.07 % PDG2005 (takes into account BNL and some much older results)
  
  G4ParticleTable* particleTable = G4ParticleTable::GetParticleTable();
  if (!particleTable->contains("kaon0L")) {
    std::ostringstream mStrStr;
    mStrStr << " The Particle table does not know about kaon Long.. Something not initialized ";
    G4String mStr(mStrStr.str());
    G4Exception("LBNERunManager::InitializePhysics", " ", FatalException, mStr.c_str()); 
  }
  G4cout<<G4endl;
  G4cout << "Setting correct branching fractions and form factors for "
         << "K0L, K+ and K- decays (MINOS-doc-1786)"<<G4endl;
  
  UI->ApplyCommand("/particle/select kaon0L");           // ----------- K0L
  UI->ApplyCommand("/particle/property/decay/select 0"); //3pi0
  UI->ApplyCommand("/particle/property/decay/br 19.72e-2");
  UI->ApplyCommand("/particle/property/decay/select 1"); //pi-,e+,nue
  UI->ApplyCommand("/particle/property/decay/br 20.20e-2");
  UI->ApplyCommand("/particle/property/decay/select 2"); //pi+,e-,nue
  UI->ApplyCommand("/particle/property/decay/br 20.20e-2");
  UI->ApplyCommand("/particle/property/decay/select 3"); //pi-,mu+,nue
  UI->ApplyCommand("/particle/property/decay/br 13.495e-2");
  UI->ApplyCommand("/particle/property/decay/select 4"); //pi+,mu-,nue
  UI->ApplyCommand("/particle/property/decay/br 13.495e-2");
  UI->ApplyCommand("/particle/property/decay/select 5"); //pi+,pi-,pi0
  UI->ApplyCommand("/particle/property/decay/br 12.53e-2");

  UI->ApplyCommand("/particle/select kaon+");            // ------------- K+
  UI->ApplyCommand("/particle/property/decay/select 0"); //mu,nu
  UI->ApplyCommand("/particle/property/decay/br 63.39e-2");
  UI->ApplyCommand("/particle/property/decay/select 1"); //pi,pi0
  UI->ApplyCommand("/particle/property/decay/br 21.03e-2");
  UI->ApplyCommand("/particle/property/decay/select 2"); //3pi
  UI->ApplyCommand("/particle/property/decay/br 5.59e-2");
  UI->ApplyCommand("/particle/property/decay/select 3"); //pi0,e,nu
  UI->ApplyCommand("/particle/property/decay/br 5.14e-2");
  UI->ApplyCommand("/particle/property/decay/select 4"); //pi0,mu,nu
  UI->ApplyCommand("/particle/property/decay/br 3.30e-2");
  UI->ApplyCommand("/particle/property/decay/select 5"); //pi0,pi0,pi
  UI->ApplyCommand("/particle/property/decay/br 1.757e-2");

  UI->ApplyCommand("/particle/select kaon-");            // ------------- K-
  UI->ApplyCommand("/particle/property/decay/select 0"); //mu,nu
  UI->ApplyCommand("/particle/property/decay/br 63.39e-2");
  UI->ApplyCommand("/particle/property/decay/select 1"); //pi,pi0
  UI->ApplyCommand("/particle/property/decay/br 21.03e-2");
  UI->ApplyCommand("/particle/property/decay/select 2"); //3pi
  UI->ApplyCommand("/particle/property/decay/br 5.59e-2");
  UI->ApplyCommand("/particle/property/decay/select 3"); //pi0,e,nu
  UI->ApplyCommand("/particle/property/decay/br 5.14e-2");
  UI->ApplyCommand("/particle/property/decay/select 4"); //pi0,mu,nu
  UI->ApplyCommand("/particle/property/decay/br 3.30e-2");
  UI->ApplyCommand("/particle/property/decay/select 5"); //pi0,pi0,pi
  UI->ApplyCommand("/particle/property/decay/br 1.757e-2");
  // <--- end of djaffe april06 additions						   

  // ---> April 2006. Adding Davids modifications here instead of changing 
  // G4KL3DecayChannel.cc
  G4ParticleTable::G4PTblDicIterator *ptiter=particleTable->GetIterator();

  G4double lamp = 2.81e-2;
  G4double lam0 = 1.64e-2;
  G4double xi_kp= 12.377 * (lam0 - lamp);
  G4double xi_k0= 11.713 * (lam0 - lamp);
  G4double pLambda=0.;
  G4double pXi0=0.;

  ptiter->reset();
  // G4cout <<G4endl;
  //  G4cout <<" Decay mode \t \t \t \t Lambda \t \t \t Xi0 "<<G4endl;
  while ((*ptiter)()){
    G4ParticleDefinition *particle = ptiter->value();
    if (particle==G4KaonPlus::KaonPlusDefinition()||
	particle==G4KaonMinus::KaonMinusDefinition()){
      G4DecayTable *decayTable=particle->GetDecayTable();
      for (G4int ii=0; ii<decayTable->entries(); ++ii){
	if (decayTable->GetDecayChannel(ii)->GetKinematicsName()=="KL3 Decay"){
	  G4KL3DecayChannel *decayChannel=(G4KL3DecayChannel *)decayTable->GetDecayChannel(ii);

	  //G4cout<<particle->GetParticleName();
	  for (G4int jj=0; jj<decayChannel->GetNumberOfDaughters();++jj){
	    //   if (jj==0) G4cout << " -> ";
	    //   else G4cout << " + ";
	    //   G4cout<<decayChannel->GetDaughter(jj)->GetParticleName();
	    if (decayChannel->GetDaughter(jj)==G4Positron::PositronDefinition()){
	      pLambda=lamp;
	      pXi0=xi_kp;
	    }
	    if (decayChannel->GetDaughter(jj)==G4Electron::ElectronDefinition()){
	      pLambda=lamp;
	      pXi0=xi_kp;
	    }
	    if (decayChannel->GetDaughter(jj)==G4MuonPlus::MuonPlusDefinition()){
	      pLambda=lamp;
	      pXi0=xi_kp;
	    }
	    if (decayChannel->GetDaughter(jj)==G4MuonMinus::MuonMinusDefinition()){
	      pLambda=lamp;
	      pXi0=xi_kp;
	    }
	  }//loop over daughters
	  // G4cout<<"\t \t" << decayChannel->GetDalitzParameterLambda() << " -> " << pLambda<< "  "
	  //	<<"\t"<< decayChannel->GetDalitzParameterXi() << " -> " << pXi0 <<G4endl ;
	  decayChannel->SetDalitzParameter(pLambda,pXi0);
	}//check if its KL3 Decay
      }//loop over decay channels
    }
    if (particle==G4KaonZeroLong::KaonZeroLongDefinition()){
      G4DecayTable *decayTable=particle->GetDecayTable();
      for (G4int ii=0; ii<decayTable->entries(); ++ii){
	if (decayTable->GetDecayChannel(ii)->GetKinematicsName()=="KL3 Decay"){
	  G4KL3DecayChannel *decayChannel=(G4KL3DecayChannel *)decayTable->GetDecayChannel(ii);
	  //	  G4cout<<particle->GetParticleName();
	  for (G4int jj=0; jj<decayChannel->GetNumberOfDaughters();++jj){
	    // if (jj==0) G4cout << " -> ";
	    // else G4cout << " + ";
	    // G4cout<<decayChannel->GetDaughter(jj)->GetParticleName();
	    if (decayChannel->GetDaughter(jj)==G4Positron::PositronDefinition()||
		decayChannel->GetDaughter(jj)==G4Electron::ElectronDefinition()){
	      pLambda=lamp;
	      pXi0=xi_k0;
	    }
	    if (decayChannel->GetDaughter(jj)==G4MuonPlus::MuonPlusDefinition()||
		decayChannel->GetDaughter(jj)==G4MuonMinus::MuonMinusDefinition()){
	      pLambda=lamp;
	      pXi0=xi_k0;
	    }
	  }//loop over daughters
	  //	  G4cout<<"\t \t" << decayChannel->GetDalitzParameterLambda() << " -> " << pLambda<< "  "
	  //	<<"\t"<< decayChannel->GetDalitzParameterXi() << " -> " << pXi0 <<G4endl ;

	  decayChannel->SetDalitzParameter(pLambda,pXi0);

	}//check if its KL3 Decay
      }
    } 
  }//loop over particles
  // done with kaon form factors
  // Setting the maximum step size to 1 cm
  G4ParticleTable* ptbl = G4ParticleTable::GetParticleTable();
  G4ParticleTable::G4PTblDicIterator* piter = ptbl->GetIterator();
  G4StepLimiter* slim = new G4StepLimiter("StepLimiter");    
  
  piter->reset();
  while ( (*piter)() ) {
    G4ParticleDefinition* pdef = piter->value();
    G4ProcessManager* pmgr = pdef->GetProcessManager();
    
    // add user limit processes for steps and special cuts
    if ( pmgr ) {      
      pmgr->AddProcess( slim, -1, -1, 3);
    }
  }
  fPhysicsInitializedHere = true;
  G4RunManager::Initialize();
  
  std::cerr << " G4RunManager::Initialize invoked, state is now " 
            << G4StateManager::GetStateManager()->GetCurrentState() << std::endl;
  
  fLBNEEventAction = new LBNEEventAction;
  G4RunManager::SetUserAction(fLBNEEventAction); 
   
  fLBNESteppingAction = new LBNESteppingAction;
  G4RunManager::SetUserAction(fLBNESteppingAction);
  
  fLBNETrackingAction  = new LBNETrackingAction;
  G4RunManager::SetUserAction(fLBNETrackingAction);
  
  fLBNERunAction = new LBNERunAction;
  G4RunManager::SetUserAction(fLBNERunAction);
  
  fLBNEStackingAction = new LBNEStackingAction;
  G4RunManager::SetUserAction(fLBNEStackingAction);
   
  if (fVerboseLevel > 0) std::cerr << " All User Actions created and declared " << std::endl;
   
  if (!G4RunManager::ConfirmBeamOnCondition()) {
     std::ostringstream mStrStr;
     mStrStr << " Expecting to be able to turn on the beam at this stage.  Not the case ! Fatal  ";
     G4String mStr(mStrStr.str());
     G4Exception("LBNERunManager::InitializePhysics", " ", FatalException, mStr.c_str()); 
   } else {
     std::cout << " Expecting to be able to turn on the beam at this stage " << std::endl;
   } 
  // Implementation of Perfect Focusing: as a genuiune G4Process
  std::cout<<"Adding perfect focusing discrete process for pi & K"<<std::endl;
  LBNEPerfectFocusProcess *pfProc = new LBNEPerfectFocusProcess();

  G4ParticleDefinition  *piPlus = particleTable->FindParticle(211);
  G4ProcessManager *piPlusProcM = piPlus->GetProcessManager();
  piPlusProcM->AddDiscreteProcess(pfProc);
  G4ParticleDefinition  *piMinus = particleTable->FindAntiParticle(211);
  G4ProcessManager *piMinusProcM = piMinus->GetProcessManager();
  piMinusProcM->AddDiscreteProcess(pfProc);
  G4ParticleDefinition  *kPlus = particleTable->FindParticle(321);
  G4ProcessManager *kPlusProcM = kPlus->GetProcessManager();
  kPlusProcM->AddDiscreteProcess(pfProc);
  G4ParticleDefinition  *kMinus = particleTable->FindAntiParticle(321);
  G4ProcessManager *kMinusProcM = kMinus->GetProcessManager();
  kMinusProcM->AddDiscreteProcess(pfProc);

  // Target z binning for charged pions & kaons
  if (LBNEVolumePlacements::Instance()->GetNumTargetZBins() > 0) {
      std::cout<<"Adding target z binning discrete process for pi & K"<<std::endl;
      LBNFTargetZBinProcess *pZProc = new LBNFTargetZBinProcess();
      piPlusProcM->AddDiscreteProcess(pZProc);
      piMinusProcM->AddDiscreteProcess(pZProc);
      kPlusProcM->AddDiscreteProcess(pZProc);
      kMinusProcM->AddDiscreteProcess(pZProc);
  }

  //Implementation of multiple muon creation as a G4Process for both mu+ and mu-.
  //Added only if fNExtraMuons > 0.
  int extraMu = fNExtraMuons;
  if (extraMu) {
    LBNEMultipleMuonDecayProcess *mmDecay = new LBNEMultipleMuonDecayProcess();
    mmDecay->SetNParticles(extraMu);
    G4ParticleDefinition *mu = particleTable->FindParticle(13);
    G4ProcessManager *muProcM = mu->GetProcessManager();
    muProcM->AddDiscreteProcess(mmDecay);
    //std::cout << muProcM->GetProcessIndex(mmDecay) << std::endl;
    G4ParticleDefinition *antiMu = particleTable->FindAntiParticle(13);
    G4ProcessManager *antiMuProcM = antiMu->GetProcessManager();
    antiMuProcM->AddDiscreteProcess(mmDecay);
  }

}

void LBNERunManager::BeamOn(G4int n_event,const char* macroFile,G4int n_select)
{
  G4bool runOn(true);
  G4bool cond = ConfirmBeamOnCondition();
  if(cond)
  {
     if(runOn)
     {
	TStopwatch *sWatch=new TStopwatch();
	sWatch->Start(true);
	// Over write the number of events with our own
	numberOfEventToBeProcessed = nEvents;
	
	//
	//RunInitializtion() calls a lot of functions one of which is 
	//LBNERunAction::BeginOfRunAction(). Put all run Initiliation code here
	//like opening the Output Ntuple and checking to make sure that
	//the simulation is setup correctly and it is OK to Run.
	//
	G4cout << G4endl;
	std::cout << "********************************************************" << std::endl;
	std::cout << "********************************************************" << std::endl;
	std::cout << "*****LBNERunManager::BeamOn - With "<<nEvents << " Events " << std::endl;	 
	std::cout << "***** (argument n_event = " << n_event <<" ignored, O.K.) " << std::endl;	 
	std::cout << "********************************************************" << std::endl;
	G4RunManager::BeamOn(nEvents, macroFile, n_select);
	std::cout << "********************************************************" << std::endl;
	std::cout << "***LBNERunManager::BeamOn - ...Done ***" << std::endl;
	std::cout << "********************************************************" << std::endl;
	std::cout << "********************************************************" << std::endl;
	G4cout << G4endl;	 
	sWatch->Stop();
	G4cout << "LBNERunManager::BeamOn - Run Summary..." << G4endl;  	 
	G4cout << "   Processed "<< nEvents << " beam particles in ";
	G4cout.precision(3);
	G4cout << sWatch->RealTime() << " s = " 
	       << sWatch->RealTime()/60. << " min " 
	       << sWatch->RealTime()/3600. << " hr " << G4endl;
	delete sWatch;
 
     }
   }
}

