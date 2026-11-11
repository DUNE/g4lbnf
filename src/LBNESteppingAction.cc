#include "LBNESteppingAction.hh"
#include "LBNERunManager.hh"
#include "LBNEAnalysis.hh"
#include "LBNETrackInformation.hh"
#include "LBNETrajectory.hh"
#include "LBNFLogger.hh"

#include "G4ParticleTypes.hh"

//----------------------------------------------------------------------
LBNESteppingAction::LBNESteppingAction()
{
  LOG_DEBUG<< "Constructor called";
  pRunManager=(LBNERunManager*)LBNERunManager::GetRunManager();
  fKillTrackingThreshold = 0.050*CLHEP::GeV;
  fNConsecutivSmallSteps=0;
  fNumTracksKilledAsStuck=0;
  fNumStepsCurrentTrack=0;
}

//----------------------------------------------------------------------
LBNESteppingAction::~LBNESteppingAction()
{
  LOG_DEBUG<<"Destructor called";
}

//----------------------------------------------------------------------
void LBNESteppingAction::UserSteppingAction(const G4Step * theStep)
{
 // Killing tracks that are stuck on a boundary crossing 
 // This should not happen if the geometry has no overlap and is strictly 
 // correct.  For the nominal case, except for the hadron absorber, 
 // no overlaps have been detected at construction stage. 
 // However, the tests are "weak", i.e., do not explore all corners. 
 // Let us protect our-self here again infinite loop 
 //
  if (theStep->GetStepLength() < 1.0e-15) {   
   fNConsecutivSmallSteps++;
   if (fNConsecutivSmallSteps > 5000) {
       G4StepPoint *prePtr = theStep->GetPreStepPoint();
       G4LogicalVolume *volPre = prePtr->GetPhysicalVolume()->GetLogicalVolume();	
        std::cerr << " LBNESteppingAction, too man consecutive small steps  " << std::endl
	  << ".. from " << volPre->GetName() 
	             << " detected at " <<  prePtr->GetPosition() <<
		      " last step length " << theStep->GetStepLength() << std::endl;
        G4Track* aTrack= theStep->GetTrack(); 		      
        std::cerr << " ...  for track  " << aTrack->GetTrackID() << " At " << aTrack->GetPosition() 
               << " P " << aTrack->GetMomentumDirection() << " E " << aTrack->GetTotalEnergy() 
	       << " name " << aTrack->GetParticleDefinition()->GetParticleName() <<  std::endl;
	aTrack->SetTrackStatus(fStopAndKill);      
        std::cerr << " Track killed .... " << std::endl;
	fNumTracksKilledAsStuck++;
   }// end if (fNConsecutivSmallSteps > 5000)   
  } else fNConsecutivSmallSteps=0;
  // Last check on memory explosion: No more than 500 mgB usage. Check than our step counter (can't trust G4 anylonger) 
  // gets too large.. 
  // G4 10 seems be a bit more demanding.  Relax these limits. 
  fNumStepsCurrentTrack++;
  if (fNumStepsCurrentTrack > 200000) {
    LOG_ERROR << "Anomalously large number of steps.. kill this event.. ";
    G4Exception("LBNESteppingAction", " ", EventMustBeAborted, " Too many steps.. ");
    return; 
  }
  
  LBNESteppingAction::KillNonNuThresholdParticles(theStep);
  LBNESteppingAction::CheckDecay(theStep);
  LBNESteppingAction::SetMomentumInfoForParticle(theStep);

   //keep track of dE, dx for selected volumes (tracking planes, horn IC)
   //using physical volume names for dedx and tracking plane volume lists
   G4String volName=theStep->GetPreStepPoint()->GetTouchableHandle()->GetVolume()->GetName();
   auto& dedxvols=pRunManager->GetVolsDEDX();
   if (dedxvols.find(volName) != dedxvols.end()) {
     G4double edep  = theStep->GetTotalEnergyDeposit();
     G4double dx    = theStep->GetStepLength();
     G4Track* track = theStep->GetTrack();
     auto* info = dynamic_cast<LBNETrackInformation*>(track->GetUserInformation());
     if (info) 
       info->AddStep(volName, edep, dx);
   }

   //Fill tracking volume/plane ntuples
   if (theStep->GetPostStepPoint()->GetStepStatus() == fGeomBoundary) {
     G4int pdg = abs(theStep->GetTrack()->GetDefinition()->GetPDGEncoding());
     if (pdg != 12 && pdg != 14 && pdg != 16) { //ignore neutrinos
       for (const auto& [trackPlane, vols] : pRunManager->GetVolsTracking()) {
	 if (vols.find(volName)!=vols.end()) {
	   LBNEAnalysis* analysis = LBNEAnalysis::getInstance();
	   analysis->FillTrackingPlaneData(trackPlane, *theStep);
	 }
       }
     }
   }

   //Sculpted absorber alcove tracking plane Tyler Reyhak
   if (pRunManager->GetCreateAlcoveTrackingOutput()) CheckInAlcoveTrackingPlane(theStep);
   
}

//More PPFX stuff...yea!!! A. Bashyal
//----------------------------------------------------------------------------------------------------------------
void LBNESteppingAction::SetMomentumInfoForParticle(const G4Step * theStep)
{
  G4Track * aTrack = theStep->GetTrack();

   if(theStep->GetPreStepPoint()->GetProcessDefinedStep()==NULL)return;
    G4ThreeVector mom = G4ThreeVector(0.,0.,0.);
 //Basically imported ditto from NumiSteppingAction for the sake of dk2nu ntuples..A Bashyal
        G4int nSecAtRest = fpSteppingManager->GetfN2ndariesAtRestDoIt();
	G4int nSecAlong  = fpSteppingManager->GetfN2ndariesAlongStepDoIt();
	G4int nSecPost   = fpSteppingManager->GetfN2ndariesPostStepDoIt();
	G4int nSecTotal  = nSecAtRest+nSecAlong+nSecPost;
	G4TrackVector* secVec = fpSteppingManager->GetfSecondary();
	//std::cout<<(*secVec).size()<<" "<<nSecTotal<<std::endl;
	//G4bool isShower = false;
	 LBNETrackInformation* trackInformation = (LBNETrackInformation*)(aTrack->GetUserInformation());
	 if(nSecTotal==0)return;
  //if(nSecTotal>0) {
     
      for(size_t lp1=(*secVec).size()-nSecTotal; lp1<(*secVec).size(); ++lp1) {
          G4Track* secTrack = (*secVec)[lp1];
	//  std::cout<<"trackid for secondary tracks "<<(*secVec)[lp1]->GetTrackID()<<std::endl;
          G4ParticleDefinition* def = secTrack->GetDefinition();
	  //std::cout<<"LBNESteppingAction... "<<def<<std::endl;
              // Showering particles (e+/-,gamma) are not interesting for neutrino production,
              // skip them
          if (def == G4Electron::Electron() || def == G4Positron::Positron() ||
              def == G4Gamma::Gamma())continue;
	     mom = theStep->GetPreStepPoint()->GetMomentum();
	      
	  }    
	 // if(!isShower) mom = theStep->GetPostStepPoint()->GetMomentum();
         	  	  
	//  LBNETrackInformation* trackInformation = (LBNETrackInformation*)(aTrack->GetUserInformation());
	 // std::cout<<"I am here SteppingAction"<<std::endl;
          if (trackInformation != 0) {
	 // std::cout<<" Now inside the if statement LBNESteppingaction"<<std::endl;
	 //std::cout<<"LBNESteppingAction:: "<<mom<<std::endl;
             // LBNETrackInformation* trackInformation = new LBNETrackInformation;
	   //  assert(trackInformation != NULL);
              trackInformation->SetParentMomentumAtThisProduction(mom);
	    //if(mom != G4ThreeVector(0.,0.,0.))  std::cout<<"checking the function "<<mom<<std::endl;
              aTrack->SetUserInformation(trackInformation);
         } else {
	// std::cout<<"And the else statement.."<<std::endl;
              LBNETrackInformation* newtrackInformation = new LBNETrackInformation();
                  //= dynamic_cast<LBNETrackInformation*>(trackInformation->GetUserInformation());
              newtrackInformation->SetParentMomentumAtThisProduction(mom);
	      aTrack->SetUserInformation(newtrackInformation);
	      
          }
	
	//}
    // }
  
}

//----------------------------------------------------------------------
void LBNESteppingAction::KillNonNuThresholdParticles(const G4Step * theStep)
{  
   if (pRunManager->GetCreateAlcoveTrackingOutput()){
     if(theStep->GetPreStepPoint()->GetPhysicalVolume() != NULL &&
        theStep->GetPostStepPoint()->GetPhysicalVolume()!=NULL) {

       std::string preStepPointName  =
         theStep->GetPreStepPoint()->GetPhysicalVolume()->GetLogicalVolume()->GetName();
       std::string postStepPointName  =
         theStep->GetPostStepPoint()->GetPhysicalVolume()->GetLogicalVolume()->GetName();
       if (preStepPointName=="HadronAbsorberSculpBackWall" || postStepPointName=="HadronAbsorberSculpBackWall" ||
           preStepPointName=="HadronAbsorberSculpAirBuffer" || postStepPointName=="HadronAbsorberSculpAirBuffer" ||
           preStepPointName=="smc0_alc_1" || postStepPointName=="smc0_alc_1" || preStepPointName=="smc1_alc_1" || postStepPointName=="smc1_alc_1" || preStepPointName=="smc2_alc_1" || postStepPointName=="smc2_alc_1")//replaced MuonTrackingVol
         return;//Don't kill tracks in back wall, muon alcove or tracking plane
     }//if step volumes exist
   }//if saving alcove output

   G4Track * theTrack = theStep->GetTrack();
   G4ParticleDefinition * particleDefinition = theTrack->GetDefinition();
   //
   //kill the track if it is below the kill tracking threshold and it is NOT a neutrino
   //
   if ( (theTrack->GetKineticEnergy() < fKillTrackingThreshold) &&
       (particleDefinition != G4NeutrinoE::NeutrinoEDefinition())&&
       (particleDefinition != G4NeutrinoMu::NeutrinoMuDefinition()) &&
       (particleDefinition != G4NeutrinoTau::NeutrinoTauDefinition()) &&
       (particleDefinition != G4AntiNeutrinoE::AntiNeutrinoEDefinition()) &&
       (particleDefinition != G4AntiNeutrinoMu::AntiNeutrinoMuDefinition()) &&
       (particleDefinition != G4AntiNeutrinoTau::AntiNeutrinoTauDefinition()))
   {
      theTrack->SetTrackStatus(fStopAndKill);
   }
}


//----------------------------------------------------------------------
void LBNESteppingAction::CheckDecay(const G4Step * theStep)
{
   G4Track * theTrack = theStep->GetTrack();
   G4ParticleDefinition * particleDefinition = theTrack->GetDefinition();
  
  // Check if the Pi+, Pi-, K+, K-, K0L, mu+ or mu- decayed and set Ndecay code:
  // 1  K0L -> nu_e pi- e+
  // 2  K0L -> anti_nu_e pi+ e-
  // 3  K0L -> nu_mu pi- mu+
  // 4  K0L -> anti_nu_mu pi+ mu-
  // 5  K+  -> nu_mu mu+
  // 6  K+  -> nu_e pi0 e+
  // 7  K+  -> nu_mu pi0 mu+
  // 8  K-  -> anti_nu_mu mu-
  // 9  K-  -> anti_nu_e pi0 e-
  // 10 K-  -> anti_nu_mu pi0 mu-
  // 11 mu+ -> anti_nu_mu nu_e e+
  // 12 mu- -> nu_mu anti_nu_e e-
  // 13 pi+ -> nu_mu mu+
  // 14 pi- -> anti_nu_mu mu-

  if (theStep->GetPostStepPoint()->GetProcessDefinedStep() != NULL)
  {
     G4int decay_code=0;
     if (theStep->GetPostStepPoint()->GetProcessDefinedStep()->GetProcessName()=="Decay")
     {
	G4int nSecAtRest = fpSteppingManager->GetfN2ndariesAtRestDoIt();
	G4int nSecAlong  = fpSteppingManager->GetfN2ndariesAlongStepDoIt();
	G4int nSecPost   = fpSteppingManager->GetfN2ndariesPostStepDoIt();
	G4int nSecTotal  = nSecAtRest+nSecAlong+nSecPost;
	G4TrackVector* secVec = fpSteppingManager->GetfSecondary();
	
	if (particleDefinition==G4PionPlus::PionPlusDefinition())
        {
           for (size_t partno=(*secVec).size()-nSecTotal;partno<(*secVec).size();partno++)
           {
	      if ((*secVec)[partno]->GetDefinition()->GetParticleName()=="nu_mu")
                 decay_code=13;
           }
	}
	if (particleDefinition==G4PionMinus::PionMinusDefinition())
        {
           for (size_t partno=(*secVec).size()-nSecTotal;partno<(*secVec).size();partno++)
           {
	      if ((*secVec)[partno]->GetDefinition()->GetParticleName()=="anti_nu_mu")
                 decay_code=14;
           }
	}
	if (particleDefinition==G4KaonPlus::KaonPlusDefinition())
        {
           for (size_t partno=(*secVec).size()-nSecTotal;partno<(*secVec).size();partno++)
           {
	      if ((*secVec)[partno]->GetDefinition()->GetParticleName()=="nu_mu")
              {if (nSecTotal==2) decay_code=5;
		if (nSecTotal==3) decay_code=7;}
	      if ((*secVec)[partno]->GetDefinition()->GetParticleName()=="nu_e")
                 decay_code=6;
           }
	}
	if (particleDefinition==G4KaonMinus::KaonMinusDefinition())
        {
           for (size_t partno=(*secVec).size()-nSecTotal;partno<(*secVec).size();partno++)
           {
              if ((*secVec)[partno]->GetDefinition()->GetParticleName()=="anti_nu_mu")
	      {if (nSecTotal==2) decay_code=8;
                 if (nSecTotal==3) decay_code=10;}
              if ((*secVec)[partno]->GetDefinition()->GetParticleName()=="anti_nu_e")
                 decay_code=9;
           }
	}
	if (particleDefinition==G4KaonZeroLong::KaonZeroLongDefinition())
        {
           for (size_t partno=(*secVec).size()-nSecTotal;partno<(*secVec).size();partno++)
	    {
               if ((*secVec)[partno]->GetDefinition()->GetParticleName()=="nu_e")
                  decay_code=1;
               if ((*secVec)[partno]->GetDefinition()->GetParticleName()=="anti_nu_e")
                  decay_code=2;
               if ((*secVec)[partno]->GetDefinition()->GetParticleName()=="nu_mu")
                  decay_code=3;
               if ((*secVec)[partno]->GetDefinition()->GetParticleName()=="anti_nu_mu")
                  decay_code=4;	    
	    }
	}
	if (particleDefinition==G4MuonPlus::MuonPlusDefinition())
        {
           for (size_t partno=(*secVec).size()-nSecTotal;partno<(*secVec).size();partno++)
           {
	      if ((*secVec)[partno]->GetDefinition()->GetParticleName()=="anti_nu_mu")
                 decay_code=11;	
           }
	}
	if (particleDefinition==G4MuonMinus::MuonMinusDefinition())
        {
           for (size_t partno=(*secVec).size()-nSecTotal;partno<(*secVec).size();partno++)
           {
	      if ((*secVec)[partno]->GetDefinition()->GetParticleName()=="nu_mu")
                 decay_code=12;	
           }
        }
	
	LBNETrackInformation* oldinfo=(LBNETrackInformation*)(theTrack->GetUserInformation()); 
	if (oldinfo!=0)
        {
           oldinfo->SetDecayCode(decay_code);                                                      
	  theTrack->SetUserInformation(oldinfo); 
	}
	else
        {
           LBNETrackInformation* newinfo=new LBNETrackInformation(); 
	  newinfo->SetDecayCode(decay_code);                                                       
	  theTrack->SetUserInformation(newinfo); 
	}
     }
  }
}

//----------------------------------------------------------------------
void LBNESteppingAction::CheckInAlcoveTrackingPlane(const G4Step * theStep)
{
   if(theStep->GetPreStepPoint()->GetPhysicalVolume() == NULL || theStep->GetPostStepPoint()->GetPhysicalVolume()==NULL) return;

   G4int pdg = abs(theStep->GetTrack()->GetDefinition()->GetPDGEncoding());
   if (pdg == 12 || pdg == 14 || pdg == 16) return;//Don't save neutrino info

   std::string preStepPointName  = 
     theStep->GetPreStepPoint()->GetPhysicalVolume()->GetLogicalVolume()->GetName();
   std::string postStepPointName  = 
     theStep->GetPostStepPoint()->GetPhysicalVolume()->GetLogicalVolume()->GetName();
   //   if (preStepPointName.find("alc")!=std::string::npos || postStepPointName.find("alc") != std::string::npos)
     
   if ((preStepPointName == G4String("smc0_alc")) || (postStepPointName == G4String("smc0_alc")) || (preStepPointName == G4String("smc1_alc")) || (postStepPointName == G4String("smc1_alc")) || (preStepPointName == G4String("smc2_alc")) || (postStepPointName == G4String("smc2_alc")))//replaced MuonTrackingVol      
   {
     G4VTrajectory* currTrajectory = 0;
      currTrajectory = (G4EventManager::GetEventManager()->GetTrackingManager()->GimmeTrajectory());

      if(!currTrajectory) std::cout << "Current trajectory is invalid" << std::endl;

      LBNETrajectory* currLBNETrajectory = 0;
      currLBNETrajectory = dynamic_cast<LBNETrajectory*>(currTrajectory);

      if(!currLBNETrajectory) std::cout << "Cast failed"<< std::endl;

      LBNEAnalysis* analysis = LBNEAnalysis::getInstance();
      analysis->FillAlcoveTrackingPlaneData(*theStep);  
   }  
}
