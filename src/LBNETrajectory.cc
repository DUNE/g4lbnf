//
// LBNETrajectory.cc
//

#include "LBNETrajectory.hh"

#include "G4ParticleTable.hh"
#include "G4ParticleTypes.hh"
#include "G4ParticleDefinition.hh"
#include "G4Polyline.hh"
#include "G4Circle.hh"
#include "G4Colour.hh"
#include "G4VisAttributes.hh"
#include "G4AttDefStore.hh"
#include "G4AttDef.hh"
#include "G4AttValue.hh"
#include "G4UIcommand.hh"
#include "G4VisAttributes.hh"
#include "G4VVisManager.hh"
#include "G4UnitsTable.hh"
#include "G4VProcess.hh"
#include "G4ProcessType.hh"
#include "G4HadronicProcess.hh"
// for "EM" nuclear interactions, as "muonNuclear" Process occurs.
#include "G4MuonNuclearProcess.hh" 
#include "G4ElectronNuclearProcess.hh"
#include "G4PositronNuclearProcess.hh"


#include "LBNETrackInformation.hh"

G4Allocator<LBNETrajectory> myTrajectoryAllocator;

//-------------------------------------------------------------------------
LBNETrajectory::LBNETrajectory()
{
   fParticleDefinition = 0;
   fParticleName       = "";
   fPDGCharge          = 0;
   fPDGEncoding        = 0;
   fTrackID            = 0;
   fParentID           = 0;
   fPositionRecord     = 0;
   fMomentum           = G4ThreeVector(0.,0.,0.);
   fMomentumRecord     = 0;
   fVertexPosition     = G4ThreeVector(0.,0.,0.);
   fParticleMass       = 0.;
   fDecayCode          = 0;
   fTgen               = 0;
   fNImpWt             = 1.;
   fPreStepVolume      = 0;
   fStepLength         = 0;
   fMaterialNumber1rst = 0;
   fVolName1rst        = std::string("");
   fMaterialNumberLast = 0;
   fTimeStart = 0.;
   fPolarization       = G4ThreeVector(0.,0.,0.);
   fParentMomentumAtThisProduction = G4ThreeVector(0.,0.,0.); //for ppfx....A. Bashyal
   fPDGNucleus         = 0;
   fProcessName        = std::string("");
   fMaterialName1rst   = std::string("");

}
//-------------------------------------------------------------------------
LBNETrajectory::LBNETrajectory(const G4Track* aTrack)
{
   fParticleDefinition = aTrack->GetDefinition();
   fParticleName       = fParticleDefinition->GetParticleName();
   fPDGCharge          = fParticleDefinition->GetPDGCharge();
   fPDGEncoding        = fParticleDefinition->GetPDGEncoding();
   fTrackID            = aTrack->GetTrackID();
   fParentID           = aTrack->GetParentID();
   fPositionRecord     = new LBNETrajectoryPointContainer();
   fPositionRecord -> push_back(new G4TrajectoryPoint(aTrack->GetPosition()));
   fMomentumRecord     = new LBNETrajectoryMomentumContainer();
   fMomentumRecord -> push_back(aTrack->GetMomentum());
   fPreStepVolume      = new LBNETrajectoryVolumeName();  
   fPreStepVolume  -> push_back(aTrack->GetVolume()->GetName());
   fMaterialName       = new LBNETrajectoryMaterialName();
   fMaterialName   -> push_back(aTrack->GetVolume()->GetLogicalVolume()->GetMaterial()->GetName());
   fStepLength         = new DVec();  
   fStepLength     -> push_back(aTrack->GetStepLength());
   fMomentum           = aTrack->GetMomentum();
   fVertexPosition     = aTrack->GetPosition();
   fParticleMass       = aTrack->GetDefinition()->GetPDGMass();
   if (!aTrack->GetLogicalVolumeAtVertex()) {
//     std::cerr << " LBNETrajectory::LBNETrajectory No logical volume at vertex... ???    " << std::endl;
     fMaterialNumber1rst = 0; 
     fMaterialName1rst = std::string("Unknown"); 
     fVolName1rst = std::string("Unknown"); 
   } else {
     fMaterialNumber1rst = aTrack->GetLogicalVolumeAtVertex()->GetMaterial()->GetIndex(); 
     fMaterialName1rst = aTrack->GetLogicalVolumeAtVertex()->GetMaterial()->GetName(); 
     fVolName1rst = aTrack->GetLogicalVolumeAtVertex()->GetName(); 
   }
   fTimeStart = aTrack->GetGlobalTime();
   fPolarization = aTrack->GetPolarization();
   
   LBNETrackInformation* info = (LBNETrackInformation*)(aTrack->GetUserInformation());
   if (info!=0) 
   {
     fDecayCode = info->GetDecayCode();
     fTgen      = info->GetTgen();
     fNImpWt    = info->GetNImpWt();
     fParentMomentumAtThisProduction = info->GetParentMomentumAtThisProduction();     
//     std::cerr << " Transfering ImpWeight = " <<  fNImpWt << " from trInfo, track id  " <<  aTrack->GetTrackID() << std::endl;
   }
   else 
   { 
   fDecayCode = 0;
     fTgen      = 0; 
     fNImpWt    = 1.;
     fParentMomentumAtThisProduction = G4ThreeVector(0.,0.,0.);     
   }
   // Now the tricky bit: Dk2Nu package wants the process name and the nucleus 
  // if (aTrack->GetCreatorProcess() != 0)     fProcessName = aTrack->GetCreatorProcess()->GetProcessName(); // Original 2014 code
   if (aTrack->GetCreatorProcess() != 0){ // attempt to get based on: https://geant4-forum.web.cern.ch/t/access-information-about-interaction-nucleus-of-material-in-step/5743
      char isoPDG[11]; 	// PDG Nuclear codes are given as 10-digit numbers +- 10LZZZAAAI , where L = # Lambda's in nucleon, I is isomer (excited state) level. ZP 2026/05/13: has to include null terminator, so size should be 10+1
      fProcessName = aTrack->GetCreatorProcess()->GetProcessName();
      // added 20220118 -Pierce Weatherly
      if(fProcessName != "Decay"){
	// 	Does g4lbnf use the CHIPS model at all? Not sure.
	//	Physics List of Processes is dumped in log file.  Do:	grep "HADRONIC PROCESSES SUMMARY" blah.log
	//  /cvmfs/larsoft.opensciencegrid.org/products/geant4/v4_10_6_p01c/source/geant4.10.06.p01/examples/extended/hadronic/NeutronSource/include/PhysicsList.hh
	//	fHadronElastic		G4VPhysicsConstructor*		
	//	fHadronInelastic	both elastic & inelastic are hadronic processes
	//	fIonElastic		Ion-(in)elastic still hadronic process type?	duteron is dInelastic/dElastic. 
	//	fIonInelastic		^^^
	//	fGammaNuclear		Gamma Nuclear "gamma" 
	//	fElectromagnetic
	//	fDecay			Decay doesn't have nucleaon interaction
	//	fRadioactiveDecay	Decay doesn't have nucleaon interaction
	//
	//   EM Lepton-Nuclear Interactions 	Search muonNuclear https://geant4.web.cern.ch/node/146 
	//    High energy processes with low cross sections are needed for FCC design studies. These processes may be now enabled/disabled on top of any reference Physics List using UI commands:
	//	/physics_lists/em/SyncRadiation true/false	
	//	/physics_lists/em/SyncRadiationAll true/false
	//	/physics_lists/em/GammaNuclear true/false	GammaNuclearPhysics(const G4String& name="gamma"); in GammaNuclearPhysics.hh, 	G4PhotoNuclearProcess(const G4String& processName = "photonNuclear")   in G4PhotoNuclearProcess.hh
	//								G4PhotoNuclearProcess.hh includes; G4HadronInelasticProcess.hh (G4HadronicProcess)  &  G4PhotoNuclearCrossSection.hh   ("PhotoNuclearXS" & gamma?)
	//	/physics_lists/em/MuonNuclear true/false	G4MuonNuclearProcess(const G4String& processName ="muonNuclear");	in G4MuonNuclearProcess.hh, "muNuc" in MuNuclearBuilder.hh
	//	/physics_lists/em/GammaToMuons true/false
	//	/physics_lists/em/PositronToMuons true/false
	//	/physics_lists/em/PositronToHadrons true/false
        if(fProcessName.find("lastic") != std::string::npos || fProcessName == "photonNuclear" || fProcessName == "hFritiofCaptureAtRest" || fProcessName == "muMinusCaptureAtRest" || fProcessName == "hBertiniCaptureAtRest"){ 
		//  may be incidentElastic or incidentInelastic 
		//  G4PhotoNuclearProcess.hh: G4PhotoNuclearProcess(const G4String& processName = "photonNuclear")   -> G4HadronInelasticProcess.hh  (G4HadronicProcess)
		//  G4HadronicAbsorptionFritiof.cc:  G4HadronStoppingProcess("hFritiofCaptureAtRest");  -> G4HadronStoppingProcess.hh -> G4HadronicProcess class. Incidents: anti_He3, anti_alpha, anti_deuteron, anti_proton, anti_triton
		//  G4MuonMinusCapture.cc:  : G4HadronStoppingProcess ("muMinusCaptureAtRest")  -> G4MuonMinusCapture.hh -> G4HadronStoppingProcess class (which inherits from G4HadronicProcess)
		//  G4HadronicAbsorptionBertini.cc: 	"hBertiniCaptureAtRest"	-> G4HadronicAbsorptionBertini is G4HadronStoppingProcess class, etc.  Incidents: kaon- pi- (and Sigma-)
  	    auto hadronicProcess = dynamic_cast<const G4HadronicProcess*>( aTrack->GetCreatorProcess() );
	    const G4Nucleus* nucleus = hadronicProcess->GetTargetNucleus();
	    //int isoZ = nucleus.GetZ_asInt();	// 	nucleus.GetIsotope()->GetZ();	// Maybe just use ->GetZ_asint(), ->GetA_asint() from https://apc.u-paris.fr/~franco/g4doxy/html/classG4Nucleus.html
	    //int isoA = nucleus.GetA_asInt();	//	isoZ + nucleus.GetIsotope()->GetN();	// N = A - Z
	  	//  L, I are probably zero for both of these. See pg 5 of https://pdg.lbl.gov/2019/reviews/rpp2019-rev-monte-carlo-numbering.pdf
	    sprintf(isoPDG,"100%03d%03d0", nucleus->GetZ_asInt(), nucleus->GetA_asInt());	//nucleus.GetIsotope()->GetZ(), nucleus.GetIsotope()->GetZ() + nucleus.GetIsotope()->GetN() );	// isoZ, isoA);
	    fPDGNucleus = atoi(isoPDG);	// fPDGNucleus is a G4int; This works, and the print statement below looks right. Add braces for the BeamParticle part.
	    	//  I could change the sign for "photonNuclear" to track it, but maybe not worthwhile.
            if(fProcessName == "photonNuclear") fPDGNucleus = -fPDGNucleus;  // I'm storing them as a negative value to flag the end user that it's an EM process, not a hadronic-ish process
        }
        else if(fProcessName == "muonNuclear" ){  // "muonNuclear" breaks, bc it's not a G4HadronicProcess
			//	both mu+ & mu- are muonNuclear.  G4MuonNuclearProcess.hh	https://apc.u-paris.fr/~franco/g4doxy4.10/html/_g4_muon_nuclear_process_8hh_source.html	
			//		https://indico.cern.ch/event/11643/contributions/68652/attachments/53474/76897/Muon-nuclear.pdf
          auto muonNuclearProcess = dynamic_cast<const G4MuonNuclearProcess*>( aTrack->GetCreatorProcess() ); // G4MuonNuclearProcess.hh includes G4HadronicProcess.hh, which has the G4Nucleus.hh include.
          const G4Nucleus* nucleus = muonNuclearProcess->GetTargetNucleus();
          sprintf(isoPDG,"100%03d%03d0", nucleus->GetZ_asInt(), nucleus->GetA_asInt());
          fPDGNucleus = -atoi(isoPDG); // I'm storing them as a negative value to flag the end user that it's an EM process, not a hadronic process
        }
        else if(fProcessName == "electronNuclear"){  // G4ElectronNuclearProcess.hh
          auto electronNuclearProcess = dynamic_cast<const G4ElectronNuclearProcess*>( aTrack->GetCreatorProcess() ); // G4ElectronNuclearProcess.hh -> G4HadronInelasticProcess.hh -> G4HadronicProcess.hh -> G4Nucleus.hh
          const G4Nucleus* nucleus = electronNuclearProcess->GetTargetNucleus();
          sprintf(isoPDG,"100%03d%03d0", nucleus->GetZ_asInt(), nucleus->GetA_asInt());
          fPDGNucleus = -atoi(isoPDG); // I'm storing them as a negative value to flag the end user that it's an EM process, not a hadronic process
        }
        else if(fProcessName == "positronNuclear"){  // G4PositronNuclearProcess.hh
          auto positronNuclearProcess = dynamic_cast<const G4PositronNuclearProcess*>( aTrack->GetCreatorProcess() ); // G4PositronNuclearProcess.hh -> G4HadronInelasticProcess.hh -> G4HadronicProcess.hh -> G4Nucleus.hh
          const G4Nucleus* nucleus = positronNuclearProcess->GetTargetNucleus();
          sprintf(isoPDG,"100%03d%03d0", nucleus->GetZ_asInt(), nucleus->GetA_asInt());
          fPDGNucleus = -atoi(isoPDG); // I'm storing them as a negative value to flag the end user that it's an EM process, not a hadronic process
        }
	// catch-alls
        else if(fProcessName == "gamma" || fProcessName == "PhotoNuclearXS"){ //	|| fProcessName == "photonNuclear" removed since it can be taken care of above
		// would this even produce downstream neutrinos?  Doesn't seem to happen 
		fPDGNucleus=-1000220220; // gamma pdg value is 22, so this will show up on the Element vs Isotopa plot if I use: fabs(ancestor[ii].nucleon)
		// If anyone else wishes to figure out how to pull a G4Nucleus out of a G4VCrossSectionDataSet class, feel free.
		// /cvmfs/larsoft.opensciencegrid.org/products/geant4/v4_10_6_p01c/source/geant4.10.06.p01/source/processes/hadronic/cross_sections/src/G4PhotoNuclearCrossSection.cc
		// /cvmfs/larsoft.opensciencegrid.org/products/geant4/v4_10_6_p01c/source/geant4.10.06.p01/source/processes/hadronic/cross_sections/include/G4PhotoNuclearCrossSection.hh
        }
        else if(fProcessName == "nCapture" || fProcessName == "nKiller"){ //	n capture (or kill) won't make neutrino, but use as a catch against segfaults.
		fPDGNucleus=1000210120; // a pdg value is 2112, so this will show up on the Element vs Isotopa plot as unphysical 21, 12
		if(fProcessName == "nKiller") fPDGNucleus = -fPDGNucleus; // not technically hadronic?
	}	
        // otherwise, if we don't know, just store as some dummy value and figure out later
        else 	  fPDGNucleus= -1000000010; // if not hadronic, leptonic, & not decay
        
	//std::cerr<<"  Traj Interaction: "<< fProcessName <<" on isotope Z = "<<nucleus.GetZ_asInt() <<" A = "<< nucleus.GetA_asInt() <<" =?= "<<isoPDG <<" ->(atol)-> " << fPDGNucleus << std::endl;
	//std::cerr<<"                     The GetIsotope values (Z = "<< nucleus.GetIsotope()->GetZ() <<", A = "<< nucleus.GetIsotope()->GetZ() + nucleus.GetIsotope()->GetN()  <<
	//					"), seem to be non-sensical because we define elements by hand in src/LBNEDetectorConstruction.cc"<<std::endl;
      }// done trying again to grab isotopic data. This works to grab the correct nucleus from the interactions in compound materials, but there isn't any isotopic data used in src/LBNEDetectorConstruction.cc.
      else fPDGNucleus = 1000000000; // decay
   }
   else{ 
	fProcessName = std::string ("BeamParticle");
   // Well, that one was indeed easy. The PDG of the target nucleus now..
   	fPDGNucleus = 0;
   } // added bracket, otherwise always zero.



//   if ((aTrack->GetCreatorProcess() != 0) && (aTrack->GetCreatorProcess()->GetProcessType() ==  fHadronic)) {
//      std::cerr << " Hadronic interaction, what do I do to get the nucleus that got hit?!!!" << std::endl;
//     exit(2);
// The goal is dig through the creator process ... but the info is lost.. 
// 
//       const G4HadronicProcess *hProc = static_cast<const G4HadronicProcess* >(aTrack->GetCreatorProcess());
//       std::cerr << " Current interaction length " << hProc->GetCurrentInteractionLength() 
//                 << " name " << hProc->GetProcessName() << " Process sub type " << hProc->GetProcessSubType() << std::endl;
//       G4IsoParticleChange *ic =  G4HadronicProcess::GetIsotopeProductionInfo();
//       if (ic !=0) {
//         std::cerr << " .... No Isotope production info.. " << std::endl;
//       } else { 
//           std::cerr << " .... Isotope is " << ic->GetIsotope() << std::endl; 
// This access actually causes a crash.. So, the trail is cold regarding getting info about the isotope in questions..
//  Paul Lebrun, April 2014. 
//       }
//   }
   
}

//-------------------------------------------------------------------------
LBNETrajectory::LBNETrajectory(LBNETrajectory & right)
  : G4VTrajectory()
{
  fParticleName       = right.fParticleName;
  fParticleDefinition = right.fParticleDefinition;
  fPDGCharge          = right.fPDGCharge;
  fPDGEncoding        = right.fPDGEncoding;
  fTrackID            = right.fTrackID;
  fParentID           = right.fParentID;
  fMomentum           = right.fMomentum;
  fVertexPosition     = right.fVertexPosition;
  fParticleMass       = right.fParticleMass;
  fDecayCode          = right.fDecayCode;
  fTgen               = right.fTgen;
  fNImpWt             = right.fNImpWt;
  fPositionRecord     = new LBNETrajectoryPointContainer();
  fMomentumRecord     = new LBNETrajectoryMomentumContainer();
  fPreStepVolume      = new LBNETrajectoryVolumeName();  
  fStepLength         = new DVec();
  fParentMomentumAtThisProduction = right.fParentMomentumAtThisProduction;
  fMaterialName       = new LBNETrajectoryMaterialName();  

  for(size_t i=0;i<right.fPositionRecord->size();i++)
  {
     G4TrajectoryPoint* rightPoint = (G4TrajectoryPoint*)((*(right.fPositionRecord))[i]);
     fPositionRecord->push_back(new G4TrajectoryPoint(*rightPoint));
  }
  for(size_t i=0;i<right.fMomentumRecord->size();i++)
  {
     G4ThreeVector rightMomentum = (G4ThreeVector)((*(right.fMomentumRecord))[i]);
     fMomentumRecord->push_back(rightMomentum);
  }
  for(size_t i=0;i<right.fPreStepVolume->size();i++)
  {
     G4String rightPreStepVolume=(G4String)((*(right.fPreStepVolume))[i]);
     fPreStepVolume->push_back(rightPreStepVolume);
  }
  for(size_t i=0;i<right.fStepLength->size();i++)
  {
     G4double rightsteplength =(G4double)((*(right.fStepLength))[i]);
     fStepLength->push_back(rightsteplength);
  }
    for(size_t i=0;i<right.fMaterialName->size();i++)
  {
    G4String rightMaterialName = (G4String)((*(right.fMaterialName))[i]);
      fMaterialName->push_back(rightMaterialName);
  }
  fMaterialNumber1rst = right.fMaterialNumber1rst;
  fVolName1rst        = right.fVolName1rst;
  fMaterialNumberLast = right.fMaterialNumberLast;
  fTimeStart = right.fTimeStart;
  fPolarization       = right.fPolarization;
  fPDGNucleus = right.fPDGNucleus;
  fProcessName = right.fProcessName;
  fMaterialName1rst = right.fMaterialName1rst;
  fMaterialName     = right.fMaterialName;
  

}

//----------------------------------------------------------------------
LBNETrajectory::LBNETrajectory(const LBNETrajectory* right)
  : G4VTrajectory()
{
  fParticleName       = right -> fParticleName;
  fParticleDefinition = right -> fParticleDefinition;
  fPDGCharge          = right -> fPDGCharge;
  fPDGEncoding        = right -> fPDGEncoding;
  fTrackID            = right -> fTrackID;
  fParentID           = right -> fParentID;
  fMomentum           = right -> fMomentum;
  fVertexPosition     = right -> fVertexPosition;
  fParticleMass       = right -> fParticleMass;
  fDecayCode          = right -> fDecayCode;
  fTgen               = right -> fTgen;
  fNImpWt             = right -> fNImpWt;
  fParentMomentumAtThisProduction = right->fParentMomentumAtThisProduction;
  fMaterialName       = new LBNETrajectoryMaterialName();
  

  fPositionRecord     = new LBNETrajectoryPointContainer();
  for(size_t i=0; i < (right->fPositionRecord)->size(); ++i)
  {
     G4TrajectoryPoint* rightPoint = (G4TrajectoryPoint*)((*(right->fPositionRecord))[i]);
     fPositionRecord->push_back(new G4TrajectoryPoint(*rightPoint));
  }

  fMomentumRecord = new LBNETrajectoryMomentumContainer();
  for(size_t i=0; i < (right->fMomentumRecord)->size(); ++i)
  {
     G4ThreeVector rightMomentum = (G4ThreeVector)((*(right->fMomentumRecord))[i]);
     fMomentumRecord->push_back(rightMomentum);
  }

  fPreStepVolume = new LBNETrajectoryVolumeName();  
  for(size_t i=0; i < (right->fPreStepVolume)->size(); ++i)
  {
     G4String rightPreStepVolume =(G4String)((*(right->fPreStepVolume))[i]);
     fPreStepVolume->push_back(rightPreStepVolume);
  }

  fStepLength = new DVec();  
  for(size_t i=0; i < (right->fStepLength)->size(); ++i)
  {
     G4double rightsteplength =(G4double)((*(right->fStepLength))[i]);
     fStepLength->push_back(rightsteplength);
  }
  for(size_t i=0;i<right->fMaterialName->size();i++)
  {
      G4String rightMaterialName = (G4String)((*(right->fMaterialName))[i]);
      fMaterialName->push_back(rightMaterialName);
  }
  
  fMaterialNumber1rst = right->fMaterialNumber1rst;
  fVolName1rst        = right->fVolName1rst;
  fMaterialNumberLast = right->fMaterialNumberLast;
  fTimeStart = right->fTimeStart;
  fPolarization       = right->fPolarization;
  fPDGNucleus = right->fPDGNucleus;
  fProcessName = right->fProcessName;
  fMaterialName1rst = right->fMaterialName1rst;
  fMaterialName  = right->fMaterialName;
  
  
}

//-------------------------------------------------------------------------
LBNETrajectory::~LBNETrajectory()
{
  size_t i;
  for(i=0;i<fPositionRecord->size();i++)
  {
    delete  (*fPositionRecord)[i];
  }
  fPositionRecord->clear();
  delete fPositionRecord;


  fMomentumRecord->clear();  
  delete fMomentumRecord;

  fPreStepVolume->clear();
  delete fPreStepVolume;

  fStepLength->clear();
  delete fStepLength;
  
  fMaterialName->clear();
  delete fMaterialName;
 
}

//-------------------------------------------------------------------------
void LBNETrajectory::ShowTrajectory() const
{
   G4cout << G4endl << "TrackID =" << fTrackID 
        << " : ParentID=" << fParentID << G4endl;
   G4cout << "Particle name : " << fParticleName 
        << "  Charge : " << fPDGCharge << G4endl;
   G4cout << "Original momentum : " <<
G4BestUnit(fMomentum,"Energy") << G4endl;
   G4cout << "Vertex : " << G4BestUnit(fVertexPosition,"Length") << G4endl;
   G4cout << "  Current trajectory has " << fPositionRecord->size() 
        << " points." << G4endl;

   for( size_t i=0 ; i < fPositionRecord->size() ; i++){
       G4TrajectoryPoint* aTrajectoryPoint = (G4TrajectoryPoint*)((*fPositionRecord)[i]);
       G4cout << "Point[" << i << "]" 
            << " Position= " << aTrajectoryPoint->GetPosition() << G4endl;
   }
}
//-------------------------------------------------------------------------
void LBNETrajectory::ShowTrajectory(std::ostream& o) const
{
    G4VTrajectory::ShowTrajectory(o);
}
//-------------------------------------------------------------------------
void LBNETrajectory::DrawTrajectory() const
{
   G4VVisManager* pVVisManager = G4VVisManager::GetConcreteInstance();
   G4ThreeVector pos;

   G4Polyline pPolyline;
   for (size_t i = 0; i < fPositionRecord->size() ; i++) {
     G4TrajectoryPoint* aTrajectoryPoint = (G4TrajectoryPoint*)((*fPositionRecord)[i]);
     pos = aTrajectoryPoint->GetPosition();
     pPolyline.push_back( pos );
   }

   G4Colour color(1.0,1.0,1.0); //white

   if(fPDGCharge ==  0.)   color = G4Colour::White();
   if(fPDGCharge ==  1.0)  color = G4Colour(1.0, 0.5, 0.0); //orange
   if(fPDGCharge == -1.0)  color = G4Colour(0.5, 0.0, 0.5); //purple


   if (fParticleDefinition==G4Proton::ProtonDefinition()) color = G4Color::Green();
   if (fParticleDefinition==G4Neutron::NeutronDefinition()) color = G4Color::Grey();
   if (fParticleDefinition==G4PionMinus::PionMinusDefinition()) color = G4Color::Cyan();
   if (fParticleDefinition==G4PionPlus::PionPlusDefinition()) color = G4Color::Blue();
   if (fParticleDefinition==G4KaonMinus::KaonMinusDefinition()) color = G4Color::Yellow();
   if (fParticleDefinition==G4KaonPlus::KaonPlusDefinition()) color = G4Color::Yellow();
   if (fParticleDefinition==G4MuonMinus::MuonMinusDefinition()) color = G4Color::Red();
   if (fParticleDefinition==G4MuonPlus::MuonPlusDefinition()) color = G4Color::Red();

   if ((fParticleDefinition == G4NeutrinoE::NeutrinoEDefinition())  ||
       (fParticleDefinition == G4NeutrinoMu::NeutrinoMuDefinition()) ||
       (fParticleDefinition == G4NeutrinoTau::NeutrinoTauDefinition()) ||
       (fParticleDefinition == G4AntiNeutrinoE::AntiNeutrinoEDefinition()) ||
       (fParticleDefinition == G4AntiNeutrinoMu::AntiNeutrinoMuDefinition()) ||
       (fParticleDefinition == G4AntiNeutrinoTau::AntiNeutrinoTauDefinition()))
      color = G4Color::Magenta();







G4VisAttributes attribs(color);
   pPolyline.SetVisAttributes(attribs);
   if(pVVisManager) pVVisManager->Draw(pPolyline);
      
/*
   G4Colour colour(0.2,0.2,0.2);
   if(fParticleDefinition==G4Gamma::GammaDefinition())
      colour = G4Colour(0.,0.,1.);
   else if(fParticleDefinition==G4Electron::ElectronDefinition()
         ||fParticleDefinition==G4Positron::PositronDefinition())
      colour = G4Colour(1.,1.,0.);
   else if(fParticleDefinition==G4MuonMinus::MuonMinusDefinition()
         ||fParticleDefinition==G4MuonPlus::MuonPlusDefinition())
      colour = G4Colour(0.,1.,0.);
   else if(fParticleDefinition->GetParticleType()=="meson")
   {
      if(fPDGCharge!=0.)
         colour = G4Colour(1.,0.,0.);
      else
         colour = G4Colour(0.5,0.,0.);
   }
   else if(fParticleDefinition->GetParticleType()=="baryon")
   {
      if(fPDGCharge!=0.)
         colour = G4Colour(0.,1.,1.);
      else
         colour = G4Colour(0.,0.5,0.5);
   }

   //

   //draw only protons,pi+ and pi-
   G4VisAttributes attribs;
   if (fParticleDefinition==G4Proton::ProtonDefinition()) {
     colour=G4Colour(0.,0.,1.);
     attribs=G4VisAttributes(colour);
     pPolyline.SetVisAttributes(attribs);
     if(pVVisManager) pVVisManager->Draw(pPolyline);
   }
   if (fParticleDefinition==G4PionMinus::PionMinusDefinition()) {
     colour=G4Colour(1.,0.,0.);
     attribs=G4VisAttributes(colour);
     pPolyline.SetVisAttributes(attribs);
     if(pVVisManager) pVVisManager->Draw(pPolyline);
   }
   if (fParticleDefinition==G4PionPlus::PionPlusDefinition()) {
     colour=G4Colour(0.,1.,0.);
     attribs=G4VisAttributes(colour);
     pPolyline.SetVisAttributes(attribs);
     if(pVVisManager) pVVisManager->Draw(pPolyline);
   }

*/

}

//-------------------------------------------------------------------------
const std::map<G4String,G4AttDef>* LBNETrajectory::GetAttDefs() const
{
    G4bool isNew;
    std::map<G4String,G4AttDef>* store
       = G4AttDefStore::GetInstance("LBNETrajectory",isNew);
    if (isNew) 
    {
       
       G4String ID("TrkID");
       (*store)[ID] = G4AttDef(ID,"Track ID","Physics","","G4int");
       
       G4String PID("ParTrkID");
       (*store)[PID] = G4AttDef(PID,"Parent ID","Physics","","G4int");
 
       G4String PN("Name");
       (*store)[PN] = G4AttDef(PN,"Particle Name","Physics","","G4String");
       
       G4String Ch("Q");
       (*store)[Ch] = G4AttDef(Ch,"Charge","Physics","e+","G4double");
       
       G4String PDG("PDG");
       (*store)[PDG] = G4AttDef(PDG,"PDG Encoding","Physics","","G4int");
       
       G4String IMom("IMom");
       (*store)[IMom] = G4AttDef(IMom, "Momentum at start of trajectory",
				 "Physics","G4BestUnit","G4ThreeVector");
       
       G4String IMag("IMomMag");
       (*store)[IMag] = 
	  G4AttDef(IMag, "Magnitude of momentum at start of trajectory",
		   "Physics","G4BestUnit","G4double");
       
       G4String NTP("NPts");
       (*store)[NTP] = G4AttDef(NTP,"No. of points","Physics","","G4int");
       
    }
    return store;
}
//-------------------------------------------------------------------------
std::vector<G4AttValue>* LBNETrajectory::CreateAttValues() const
{
   std::vector<G4AttValue>* values = new std::vector<G4AttValue>;
   
   values->push_back
      (G4AttValue("TrkID",G4UIcommand::ConvertToString(fTrackID),""));
   
   values->push_back
      (G4AttValue("ParTrkID",G4UIcommand::ConvertToString(fParentID),""));
   
   values->push_back(G4AttValue("Name",fParticleName,""));
   
   values->push_back
      (G4AttValue("Q",G4UIcommand::ConvertToString(fPDGCharge),""));
   
   values->push_back
      (G4AttValue("PDG",G4UIcommand::ConvertToString(fPDGEncoding),""));
   
   values->push_back
      (G4AttValue("IMom",G4BestUnit(GetInitialMomentum(),"Energy"),""));
   
   values->push_back
      (G4AttValue("IMomMag",G4BestUnit((GetInitialMomentum()).mag(),"Energy"),""));
   
   values->push_back
      (G4AttValue("NPts",G4UIcommand::ConvertToString(GetPointEntries()),""));
   
   return values;
}


//-------------------------------------------------------------------------
void LBNETrajectory::AppendStep(const G4Step* aStep)
{
  fPositionRecord
    ->push_back(new G4TrajectoryPoint(aStep->GetPostStepPoint()
				      ->GetPosition() ));
   fMomentumRecord->push_back(aStep->GetPostStepPoint()->GetMomentum());

   G4Track* aTrack=aStep->GetTrack();
   LBNETrackInformation* info=(LBNETrackInformation*)(aTrack->GetUserInformation());
   if (info!=0) {
     fDecayCode=info->GetDecayCode();
     fParentMomentumAtThisProduction = info->GetParentMomentumAtThisProduction();     
     fTgen=info->GetTgen();
   }
   else {fDecayCode=-1;
        fParentMomentumAtThisProduction = G4ThreeVector(0.,0.,0.);}  
   G4StepPoint * steppoint=aStep->GetPreStepPoint(); 
   G4String PreVolumeName=steppoint->GetPhysicalVolume()->GetName(); 
   G4String MaterialName =
   steppoint->GetPhysicalVolume()->GetLogicalVolume()->GetMaterial()->GetName();
   fPreStepVolume->push_back(PreVolumeName); 
   fStepLength->push_back(aStep->GetStepLength());
   fMaterialName->push_back(MaterialName);
}
//-------------------------------------------------------------------------  
G4ParticleDefinition* LBNETrajectory::GetParticleDefinition()
{
   return (G4ParticleTable::GetParticleTable()->FindParticle(fParticleName));
}
//-------------------------------------------------------------------------  
void LBNETrajectory::MergeTrajectory(G4VTrajectory* secondTrajectory)
{
  if(!secondTrajectory) return;

  LBNETrajectory* seco = (LBNETrajectory*)secondTrajectory;
  G4int ent = seco->GetPointEntries();
  for(int i=1;i<ent;i++) // initial point of the second trajectory should not be merged
  {
    fPositionRecord->push_back((*(seco->fPositionRecord))[i]);
  }
  delete (*seco->fPositionRecord)[0];
  seco->fPositionRecord->clear();

}

