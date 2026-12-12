#include "LBNFPhysicsList.hh"
#include "LBNEPerfectFocusProcess.hh"
#include "LBNEMultipleMuonDecayProcess.hh"
#include "LBNFTargetZBinProcess.hh"
#include "LBNFParameterRegistry.hh"
#include "LBNFLogger.hh"

#include "G4PhysListFactory.hh"
#include "G4RunManager.hh"
#include "G4StateManager.hh"

#include "G4ParticleDefinition.hh"
#include "G4ParticleTable.hh"
#include "G4ParticleTypes.hh"
#include "G4DecayTable.hh"
#include "G4KL3DecayChannel.hh"
#include "G4VDecayChannel.hh"
#include "G4StepLimiter.hh"
#include "G4UImanager.hh"

#include "G4SystemOfUnits.hh"
#include "G4PhysicalConstants.hh"

LBNFPhysicsList::LBNFPhysicsList()
  : G4VModularPhysicsList(),
    fPhysListName("QGSP_BERT"),
    fNExtraMuons(0)
{
  LOG_DEBUG<<"Constructor called";
  BuildPhysicsList();
}

LBNFPhysicsList::~LBNFPhysicsList()
{
}

void LBNFPhysicsList::BuildPhysicsList()
{
  G4PhysListFactory factory;

  if (!factory.IsReferencePhysList(fPhysListName)) {
    std::ostringstream mStrStr;
    mStrStr << "Couldn't find physics list name " << fPhysListName; 
    G4String mStr(mStrStr.str());
    G4Exception("LBNFPhysicsList", "Phys001", FatalException, mStr.c_str()); 
  }

  fPL = factory.GetReferencePhysList(fPhysListName);
}

void LBNFPhysicsList::SetPhysicsList(const G4String& name)
{
  if (fPhysListName == name)
    return;
  G4ApplicationState state = G4StateManager::GetStateManager()->GetCurrentState();
  if (state != G4State_PreInit) {
    std::ostringstream mStrStr;
    mStrStr << "LBNFPhysicsList: physics list must be selected BEFORE /run/initialize;\n"
	    << "Failed to switch physics list to "<<name;
    G4String mStr(mStrStr.str());
    G4Exception("LBNFPhysicsList", "Phys001", FatalException, mStr.c_str()); 
  }

  fPhysListName = name;
  BuildPhysicsList();
}

void LBNFPhysicsList::ConstructParticle()
{
  fPL->ConstructParticle();
}

void LBNFPhysicsList::ConstructProcess()
{ 
  fPL->ConstructProcess();
  
  AddStepLimiter();
  
  ////////////////////////////
  //
  // Adding custom processes
  //
  ///////////////////////////
  
  AddPerfectFocusProcess();

  auto& PR=LBNFParameterRegistry::Instance();
  if (PR.Register<G4bool>("Config","UseMINOSKaonDecays","",false))
    UpdateKaonDecays();

  // Target z binning for charged pions & kaons
  if (PR.Register<G4int>("Config","NTargetZBins","",0))
    AddTargetZBinProcess();

  if (fNExtraMuons) 
    AddMultipleMuonDecayProcess();
}

void LBNFPhysicsList::AddStepLimiter()
{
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
}

void LBNFPhysicsList::AddPerfectFocusProcess()
{
  // Implementation of Perfect Focusing: as a genuiune G4Process
  LOG_INFO<<"Adding perfect focusing discrete process for pi & K";
  LBNEPerfectFocusProcess *pfProc = new LBNEPerfectFocusProcess();

  G4ParticleTable* particleTable = G4ParticleTable::GetParticleTable();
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
}

void LBNFPhysicsList::AddTargetZBinProcess()
{
  LOG_INFO<<"Adding target z binning discrete process for pi & K";
  LBNFTargetZBinProcess *pZProc = new LBNFTargetZBinProcess();
  
  G4ParticleTable* particleTable = G4ParticleTable::GetParticleTable();
  G4ParticleDefinition  *piPlus = particleTable->FindParticle(211);
  G4ProcessManager *piPlusProcM = piPlus->GetProcessManager();
  piPlusProcM->AddDiscreteProcess(pZProc);
  G4ParticleDefinition  *piMinus = particleTable->FindAntiParticle(211);
  G4ProcessManager *piMinusProcM = piMinus->GetProcessManager();
  piMinusProcM->AddDiscreteProcess(pZProc);
  G4ParticleDefinition  *kPlus = particleTable->FindParticle(321);
  G4ProcessManager *kPlusProcM = kPlus->GetProcessManager();
  kPlusProcM->AddDiscreteProcess(pZProc);
  G4ParticleDefinition  *kMinus = particleTable->FindAntiParticle(321);
  G4ProcessManager *kMinusProcM = kMinus->GetProcessManager();
  kMinusProcM->AddDiscreteProcess(pZProc);
}

void LBNFPhysicsList::AddMultipleMuonDecayProcess()
{
  //Implementation of multiple muon creation as a G4Process for both mu+ and mu-.
  LOG_INFO<<"Adding multiple muon decay process";
  LBNEMultipleMuonDecayProcess *mmDecay = new LBNEMultipleMuonDecayProcess();
  mmDecay->SetNParticles(fNExtraMuons);

  G4ParticleTable* particleTable = G4ParticleTable::GetParticleTable();
  G4ParticleDefinition *mu = particleTable->FindParticle(13);
  G4ProcessManager *muProcM = mu->GetProcessManager();
  muProcM->AddDiscreteProcess(mmDecay);
  G4ParticleDefinition *antiMu = particleTable->FindAntiParticle(13);
  G4ProcessManager *antiMuProcM = antiMu->GetProcessManager();
  antiMuProcM->AddDiscreteProcess(mmDecay);
}

void LBNFPhysicsList::UpdateKaonDecays()
{
  // ---> April 2006. D.Jaffe modifications to set K0L,K+,K- branching fractions

  // K0L branching fractions from Table 3 of hep-ex/0512039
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
  LOG_INFO << "Setting correct branching fractions and form factors for "
	   << "K0L, K+ and K- decays (MINOS-doc-1786)";
  // Setting using UI->ApplyCommand does not work in geant4.10 due to a bug in G4DecayTableMessenger
  // getting decay channel and setting them with c++ code instead
  std::vector<G4double> BRk0l({20.20e-2, 20.20e-2, 19.72e-2, 13.495e-2, 13.495e-2, 12.53e-2});
  G4ParticleDefinition* k0l = particleTable->FindParticle("kaon0L");
  G4DecayTable* decayTableK0L = k0l->GetDecayTable();
  for (size_t i=0; i<BRk0l.size(); i++) {
    G4VDecayChannel* ch = decayTableK0L->GetDecayChannel(i);
    ch->SetBR(BRk0l[i]);
  }
  decayTableK0L->DumpInfo();
  
  std::vector<G4double> BRkplus({63.39e-2, 21.03e-2, 5.59e-2, 5.14e-2, 3.30e-2, 1.757e-2});
  G4ParticleDefinition* kplus = particleTable->FindParticle("kaon+");
  G4DecayTable* decayTableKplus = kplus->GetDecayTable();
  for (size_t i=0; i<BRkplus.size(); i++) {
    G4VDecayChannel* ch = decayTableKplus->GetDecayChannel(i);
    ch->SetBR(BRkplus[i]);
  }
  decayTableKplus->DumpInfo();
  
  std::vector<G4double> BRkminus({63.39e-2, 21.03e-2, 5.59e-2, 5.14e-2, 3.30e-2, 1.757e-2});
  G4ParticleDefinition* kminus = particleTable->FindParticle("kaon-");
  G4DecayTable* decayTableKminus = kminus->GetDecayTable();
  for (size_t i=0; i<BRkminus.size(); i++) {
    G4VDecayChannel* ch = decayTableKminus->GetDecayChannel(i);
    ch->SetBR(BRkminus[i]);
  }
  decayTableKminus->DumpInfo();
  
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
  while ((*ptiter)()){
    G4ParticleDefinition *particle = ptiter->value();
    if (particle==G4KaonPlus::KaonPlusDefinition()||
	particle==G4KaonMinus::KaonMinusDefinition()){
      G4DecayTable *decayTable=particle->GetDecayTable();
      for (G4int ii=0; ii<decayTable->entries(); ++ii){
	if (decayTable->GetDecayChannel(ii)->GetKinematicsName()=="KL3 Decay"){
	  G4KL3DecayChannel *decayChannel=(G4KL3DecayChannel *)decayTable->GetDecayChannel(ii);

	  for (G4int jj=0; jj<decayChannel->GetNumberOfDaughters();++jj){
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
	  decayChannel->SetDalitzParameter(pLambda,pXi0);
	}//check if its KL3 Decay
      }//loop over decay channels
    }
    if (particle==G4KaonZeroLong::KaonZeroLongDefinition()){
      G4DecayTable *decayTable=particle->GetDecayTable();
      for (G4int ii=0; ii<decayTable->entries(); ++ii){
	if (decayTable->GetDecayChannel(ii)->GetKinematicsName()=="KL3 Decay"){
	  G4KL3DecayChannel *decayChannel=(G4KL3DecayChannel *)decayTable->GetDecayChannel(ii);
	  for (G4int jj=0; jj<decayChannel->GetNumberOfDaughters();++jj){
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
	  decayChannel->SetDalitzParameter(pLambda,pXi0);
	}//check if its KL3 Decay
      }
    } 
  }//loop over particles
  // done with kaon form factors
}

void LBNFPhysicsList::SetCuts()
{
  auto& PR=LBNFParameterRegistry::Instance();
  SetCutValue(PR.Register<G4double>("Config","CutForGamma",   "mm",0.7*CLHEP::mm), "gamma");
  SetCutValue(PR.Register<G4double>("Config","CutForElectron","mm",0.7*CLHEP::mm), "e-");
  SetCutValue(PR.Register<G4double>("Config","CutForPositron","mm",0.7*CLHEP::mm), "e+");
  SetCutValue(PR.Register<G4double>("Config","CutForProton",  "mm",0.7*CLHEP::mm), "proton");

  if (verboseLevel > 0) DumpCutValuesTable();
}
