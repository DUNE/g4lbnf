#include "LBNEPrimaryGeneratorAction.hh"
#include "LBNERunManager.hh"
#include "LBNFParameterRegistry.hh"
#include "LBNFLogger.hh"

#include "G4ParticleTable.hh"
#include "G4ParticleDefinition.hh"
#include "G4ParticleGun.hh"

#include "TROOT.h"
#include "TRandom3.h"
#include "TF1.h"
#include "TH1F.h"

LBNEPrimaryGeneratorAction::LBNEPrimaryGeneratorAction() {
  LOG_DEBUG<<"Constructor called";
  auto& PR=LBNFParameterRegistry::Instance();
  fBeamInput = PR.Register<G4String>("Config","BeamInput","","Standard");
  
  G4int n_particle = 1;
  fParticleGun = new G4ParticleGun(n_particle);
}

LBNEPrimaryGeneratorAction::~LBNEPrimaryGeneratorAction() {
  LOG_DEBUG<<"Destructor called";
  if (fBeamInput == "Fluka") {
    LOG_INFO<<"Closing Fluka input file";
    fInputFile.close();
  }
  delete fParticleGun;
}

void LBNEPrimaryGeneratorAction::Configure()
{
  auto& PR=LBNFParameterRegistry::Instance();
  fBeamInput=PR.GetValue<G4String>("Config","BeamInput");

  std::vector<G4String> allowedConfigs({"Standard","Fluka","CourantSnyder","Annular"});
  
  if (std::find(allowedConfigs.begin(),allowedConfigs.end(),fBeamInput)==allowedConfigs.end()) {
    LOG_ERROR << fBeamInput<<" is not recognized option for BeamInput parameter.";
    std::ostringstream msg;
    for (auto t : allowedConfigs)
      msg<<t<<", ";
    LOG_ERROR << "Allowed options: "<<msg.str();
    G4Exception("LBNFPrimaryGeneratroAction", "Beam001", FatalException, "Incorrect beam configuration setting.");
  }
  
  fCurrentPrimaryNo=0;
  if (fBeamInput == "Standard" || fBeamInput == "CourantSnyder" || fBeamInput == "Annular") {
    // common setup for these
    LBNERunManager* pRunManager=dynamic_cast<LBNERunManager*>(G4RunManager::GetRunManager());
    fNumberOfEventsToProcess=pRunManager->GetPOT(); //this could end up being different if reading from file
    fBeamMomentum=PR.Register("Config","BeamMomentum","GeV",120*CLHEP::GeV);
    fBeamParticle=PR.Register<G4String>("Config","BeamParticle","","proton");
    fBeamSigmaX=PR.Register("Config","BeamSigmaX","mm",2.7*CLHEP::mm);
    fBeamSigmaY=PR.Register("Config","BeamSigmaY","mm",2.7*CLHEP::mm);
    fBeamX=PR.Register("Config","BeamX","mm",0*CLHEP::mm);
    fBeamY=PR.Register("Config","BeamY","mm",0*CLHEP::mm);
    fBeamZ=PR.Register("Config","BeamZ","m",-3.6*CLHEP::m);
    fBeamMaxX=PR.Register("Config","BeamMaxX","m",1*CLHEP::m);
    fBeamMaxY=PR.Register("Config","BeamMaxY","m",1*CLHEP::m);
    fBeamAngleTheta=PR.Register("Config","BeamAngleTheta","mrad",0*CLHEP::mrad);
    fBeamAnglePhi=PR.Register("Config","BeamAnglePhi","mrad",0*CLHEP::mrad);
    fBeamCorrectForAngle=PR.Register("Config","BeamCorrectForAngle","",false);
    fBeamDirection = G4ThreeVector(0,0,1);
    fBeamDirection.setTheta(fBeamAngleTheta);
    fBeamDirection.setPhi(fBeamAnglePhi);

    fBeamPrimaryDefinition =  G4ParticleTable::GetParticleTable()->FindParticle(fBeamParticle);
    G4double mass = fBeamPrimaryDefinition->GetPDGMass();
    G4double eBeam = std::sqrt(fBeamMomentum*fBeamMomentum + mass*mass);
    fBeamKinEnergy = eBeam - 0.938272*CLHEP::GeV;
  
    if(fBeamCorrectForAngle) {
      fBeamX = fBeamX + fBeamDirection.x()/fBeamDirection.z()*fBeamZ;
      fBeamY = fBeamY + fBeamDirection.y()/fBeamDirection.z()*fBeamZ;
    }
    LOG_INFO << "============ Primary Beam Definition ===========";
    if (fBeamInput == "Standard") {
      LOG_INFO << "Beam configured using Standard Parameters";
      LOG_INFO << "================================================";
      ConfigureStandard();
    } else if (fBeamInput == "CourantSnyder") {
      LOG_INFO << "Beam configured using Courant Snyder Parameters";
      LOG_INFO << "================================================";
      ConfigureCourantSnyder();
    } else if (fBeamInput == "Annular") {
      LOG_INFO << "Beam configured using Annular Radius Parameters";
      LOG_INFO << "Profile defined as ";
      LOG_INFO << " f(r; R, sigma) = d^2N/drdTheta =  ";
      LOG_INFO << " 1/(2*pi*sigma^2) * exp[(-r^2-R^2)/(2*sigma^2)] * I0(rR/sigma^2)";
      LOG_INFO << "================================================";
      ConfigureAnnular();
    }
    LOG_INFO << std::setw(20)<<std::left<<" BeamX:" << fBeamX/CLHEP::mm << " mm ";
    LOG_INFO << std::setw(20)<<std::left<<" BeamY:" << fBeamY/CLHEP::mm << " mm ";
    LOG_INFO << std::setw(20)<<std::left<<" BeamZ:" << fBeamZ/CLHEP::m << " m ";
    LOG_INFO << std::setw(20)<<std::left<<" BeamDirX:" << fBeamDirection.x();
    LOG_INFO << std::setw(20)<<std::left<<" BeamDirY:" << fBeamDirection.y();
    LOG_INFO << std::setw(20)<<std::left<<" BeamDirZ:" << fBeamDirection.z();
    LOG_INFO << std::setw(20)<<std::left<<" Particle type:" << fBeamPrimaryDefinition->GetParticleName();
    LOG_INFO << std::setw(20)<<std::left<<" Kinetic energy:" << fBeamKinEnergy/CLHEP::GeV << " GeV";
    LOG_INFO << "================================================";

  } else if (fBeamInput == "Fluka") {
    ConfigureFileInput();
  }
}

void LBNEPrimaryGeneratorAction::GeneratePrimaries(G4Event* anEvent)
{
  if (fNumberOfEventsToProcess>20) {
    if (fCurrentPrimaryNo%(fNumberOfEventsToProcess/20)==0)
      LOG_INFO<<"Processing particles #: "
	      <<fCurrentPrimaryNo<<" to "<< fCurrentPrimaryNo+(fNumberOfEventsToProcess/20);
  }
  ++fCurrentPrimaryNo;

  PrimaryParticle p;
  if (fBeamInput == "Standard") {
    p=GenerateStdPrimary();
  } else if (fBeamInput == "CourantSnyder") {
    p=GenerateCourantSnyderPrimary();
  } else if (fBeamInput == "Annular") {
    p=GenerateAnnularPrimary();
  } else if (fBeamInput == "Fluka") {
    p=GenerateFlukaPrimary();
  } 

  fCurrentWeight             = p.weight;
  fCurrentTgen               = p.tgen;
  fCurrentPosition           = p.pos;
  fCurrentDirection          = p.dir;
  fCurrentKinEnergy          = p.ekin;
  fCurrentParticleDefinition = p.pdef;
     
  fParticleGun->SetParticleDefinition(p.pdef);
  fParticleGun->SetParticleEnergy(p.ekin);
  fParticleGun->SetParticlePosition(p.pos);
  fParticleGun->SetParticleMomentumDirection(p.dir);
   
  fParticleGun->GeneratePrimaryVertex(anEvent);
}

void LBNEPrimaryGeneratorAction::ConfigureStandard()
{
  // no additional config necessary
  LOG_INFO << std::setw(20)<<std::left<<" BeamSigmaX:" << fBeamSigmaX/CLHEP::mm <<" mm ";
  LOG_INFO << std::setw(20)<<std::left<<" BeamSigmaY:" << fBeamSigmaY/CLHEP::mm <<" mm ";
}

void LBNEPrimaryGeneratorAction::ConfigureCourantSnyder()
{
  auto& PR=LBNFParameterRegistry::Instance();

  G4double mass = G4ParticleTable::GetParticleTable()->FindParticle(fBeamParticle)->GetPDGMass();
  G4double ekin = fBeamKinEnergy;
  G4double gammaLorentz = (ekin+mass)/mass;
  G4double betaLorentz = std::sqrt(1.0 - 1.0/(gammaLorentz*gammaLorentz));
  G4double betaGammaLorentz = gammaLorentz*betaLorentz;
     
  fBeamEmittanceX=PR.Register("Config","BeamEmittanceX","",0.0204244); 
  fBeamEmittanceY=PR.Register("Config","BeamEmittanceY","",0.0204244); 
  fBeamBetaFunctionX=PR.Register("Config","BeamBetaFunctionX","m",273.709587*CLHEP::m);
  fBeamBetaFunctionY=PR.Register("Config","BeamBetaFunctionY","m",273.709587*CLHEP::m);    
  
  fBeamAlphaFunctionX = -(fBeamZ/CLHEP::m)/fBeamBetaFunctionX;
  fBeamAlphaFunctionY = -(fBeamZ/CLHEP::m)/fBeamBetaFunctionY;
  
  fBeamBetaFuncGenX = fBeamBetaFunctionX + ((fBeamZ/CLHEP::m)*(fBeamZ/CLHEP::m))/fBeamBetaFunctionX;// in meters
  fBeamBetaFuncGenY = fBeamBetaFunctionY + ((fBeamZ/CLHEP::m)*(fBeamZ/CLHEP::m))/fBeamBetaFunctionY;

  fBeamSigmaX = std::sqrt( 1.0e3 * fBeamBetaFuncGenX/CLHEP::m * fBeamEmittanceX/ (6.0*betaGammaLorentz)); // in mm 
  fBeamSigmaY = std::sqrt( 1.0e3 * fBeamBetaFuncGenY/CLHEP::m * fBeamEmittanceY/ (6.0*betaGammaLorentz));
  PR.SetValue<G4double>("Config","BeamSigmaX",fBeamSigmaX);
  PR.SetValue<G4double>("Config","BeamSigmaY",fBeamSigmaY);
  LOG_INFO << std::setw(20)<<std::left<<" BeamEmittanceX:" << fBeamEmittanceX;
  LOG_INFO << std::setw(20)<<std::left<<" BeamEmittanceY:" << fBeamEmittanceY;
  LOG_INFO << std::setw(20)<<std::left<<" BeamAlphaFunctionX:" << fBeamAlphaFunctionX;
  LOG_INFO << std::setw(20)<<std::left<<" BeamAlphaFunctionY:" << fBeamAlphaFunctionY;
  LOG_INFO << std::setw(20)<<std::left<<" BeamBetaFunctionX:" << fBeamBetaFunctionX/CLHEP::m<<" m";
  LOG_INFO << std::setw(20)<<std::left<<" BeamBetaFunctionY:" << fBeamBetaFunctionY/CLHEP::m<<" m";
  LOG_INFO << std::setw(20)<<std::left<<" BeamSigmaX:" << fBeamSigmaX/CLHEP::mm <<" mm ";
  LOG_INFO << std::setw(20)<<std::left<<" BeamSigmaY:" << fBeamSigmaY/CLHEP::mm <<" mm ";
}

void LBNEPrimaryGeneratorAction::ConfigureAnnular()
{
  // We will be using some of the ROOT math utilities, namely generating 
  // random number from a histogram. But we need to control the seed....
  // The following statement may cause havoc in other part of the code where 
  // The root Random generator is called.. 
  auto& PR=LBNFParameterRegistry::Instance();
  fRadiusAnnularBeam=PR.Register("Config","BeamAnnularRadius","mm",2.7*CLHEP::mm);
  
  int startSeed = CLHEP::HepRandom::getTheSeed();
  startSeed += 1267; // a bit arbitrary. 
  gRandom = new TRandom3(0);
  gRandom->SetSeed(startSeed); 
  G4double sigmaForAnnularBeam = std::sqrt(fBeamSigmaX*fBeamSigmaX + fBeamSigmaY*fBeamSigmaY);
  
  // Prepare the distirbution.    
  TF1* theModBesselFunc1rstKind = new TF1("I_0", "TMath::BesselI0(x)", 0., 10.);
  fHistAnnularRadial = new TH1F("AN1", "Annular beam, radial", 1000, 0., 6.*fRadiusAnnularBeam);
  const double sigSq = sigmaForAnnularBeam*sigmaForAnnularBeam;
  const double RSq   = fRadiusAnnularBeam*fRadiusAnnularBeam;
  const double stepR = 6.*fRadiusAnnularBeam/1000.;
  for (int kR=0.; kR != 1000; kR++) {
    const double r = 0.49*stepR + kR*stepR;
    const double f = (1.0/(2.0*M_PI*sigSq)) * std::exp((-r*r -RSq)/(2.*sigSq)) * 
      theModBesselFunc1rstKind->Eval(r*fRadiusAnnularBeam/sigSq);
    fHistAnnularRadial->Fill(r, r*f);
  }
  LOG_INFO << std::setw(20)<<std::left<<"RadiusAnnular:" << fRadiusAnnularBeam/CLHEP::mm <<" mm ";
  LOG_INFO << std::setw(20)<<std::left<<"SigmaAnnular:"  << sigmaForAnnularBeam/CLHEP::mm <<" mm ";
}

void LBNEPrimaryGeneratorAction::ConfigureFileInput()
{
  auto& PR=LBNFParameterRegistry::Instance();
  fInputFileName=PR.GetValue<G4String>("Config","BeamInputFile");
  LOG_INFO << "Configured to read events from "<<fBeamInput<<" file.";
  fInputFile.open(fInputFileName);
  if (!fInputFile.is_open()) {
    G4Exception("LBNEPrimaryGeneratorAction::ConfigureFileInput", "FileNotFound",
                FatalException, ("Could not open primaries file: " + fInputFileName).c_str());
  }

  //skip header line
  std::string line;
  std::getline(fInputFile, line);
}

G4ThreeVector LBNEPrimaryGeneratorAction::RndPosition()
{
  G4double x0;
  G4double y0; 
  G4double z0 = fBeamZ;
    
  do {
    x0 = G4RandGauss::shoot(fBeamX, fBeamSigmaX);
  } while(std::abs(x0) > fBeamMaxX);
  do {
    y0 = G4RandGauss::shoot(fBeamY, fBeamSigmaY);
  } while(std::abs(y0) > fBeamMaxY);

  return G4ThreeVector(x0, y0, z0);
}

PrimaryParticle LBNEPrimaryGeneratorAction::GenerateStdPrimary()
{
  G4ThreeVector pos=RndPosition();
  
  PrimaryParticle p;
  p.weight = 1;
  p.tgen   = 1;
  p.pos    = pos;
  p.dir    = fBeamDirection;
  p.ekin   = fBeamKinEnergy;
  p.pdef   = fBeamPrimaryDefinition;
  return p;
}

PrimaryParticle LBNEPrimaryGeneratorAction::GenerateCourantSnyderPrimary()
{
  G4ThreeVector pos=RndPosition(); //at fBeamX, fBeamY with FBeamSigmaX and fBeamSigmaY profile
  G4ThreeVector dir=fBeamDirection;

  G4double xFromEmitt = pos.x() - fBeamX;
  G4double yFromEmitt = pos.y() - fBeamY;
  
  double phaseX = 2.0*M_PI*G4RandFlat::shoot();
  double amplX = xFromEmitt/std::cos(phaseX);
  dir.setX(dir.x() + (std::sin(phaseX)*amplX - fBeamAlphaFunctionX*xFromEmitt)/(fBeamBetaFuncGenX*CLHEP::m)); // in radian (mm/mm) 
  double phaseY = 2.0*M_PI*G4RandFlat::shoot();
  double amplY = yFromEmitt/std::cos(phaseY);
  dir.setY(dir.y() + (std::sin(phaseY)*amplY - fBeamAlphaFunctionY*yFromEmitt)/(fBeamBetaFuncGenY*CLHEP::m));
  dir.setZ(std::sqrt(1.0 - (dir.x()*dir.x() + dir.y()*dir.y())));

  PrimaryParticle p;
  p.weight = 1;
  p.tgen   = 1;
  p.pos    = pos;
  p.dir    = dir;
  p.ekin   = fBeamKinEnergy;
  p.pdef   = fBeamPrimaryDefinition;
  return p;
}

PrimaryParticle LBNEPrimaryGeneratorAction::GenerateAnnularPrimary()
{
  G4double r   = fHistAnnularRadial->GetRandom();
  G4double phi = 2.0*M_PI*G4RandFlat::shoot();
  G4double x0  = r*std::cos(phi);
  G4double y0  = r*std::sin(phi);
  G4double z0  = fBeamZ;
  
  PrimaryParticle p;
  p.weight = 1;
  p.tgen   = 1;
  p.pos    = G4ThreeVector(x0, y0, z0);
  p.dir    = fBeamDirection;
  p.ekin   = fBeamKinEnergy;
  p.pdef   = fBeamPrimaryDefinition;
  return p;
}

PrimaryParticle LBNEPrimaryGeneratorAction::GenerateFlukaPrimary()
{
  //read from file
  G4double x, y, z; //in cm
  G4double px, py, pz; // in GeV
  G4int pdg; 
  G4double weight=1;

  std::string line;
  std::getline(fInputFile, line);
  std::istringstream iss(line);
  if (!fInputFile.eof()) {
    if (!(iss>>x>>y>>z>>px>>py>>pz>>pdg)) {
      LOG_ERROR<<"Error reading line: "<<line;
      G4Exception("LBNEPrimaryGeneratorAction::GenerateFlukaPrimary", "BadFormat",
		  FatalException, "Malformed line in primaries file.");
    }
  } else {
    LOG_DEBUG<<"Reached end of file. Ending run.";
    // reached end of file, end run
    auto* pRunManager=(LBNERunManager*)LBNERunManager::GetRunManager();
    pRunManager->AbortRun(false); // should abort right away, but need fake particle so it doesn't crash
    PrimaryParticle p;
    G4ParticleTable *pTable=G4ParticleTable::GetParticleTable();
    p.pdef=pTable->FindParticle("geantino"); 
    return p;
  }

  G4ThreeVector pos(x*CLHEP::cm,y*CLHEP::cm,z*CLHEP::cm);
  G4ThreeVector mom(px*CLHEP::GeV,py*CLHEP::GeV,pz*CLHEP::GeV);
  G4ThreeVector dir=mom.unit();
  G4ParticleTable *pTable=G4ParticleTable::GetParticleTable();
  G4ParticleDefinition* pdef = pTable->FindParticle(pdg);
  G4double mass = pdef->GetPDGMass();
  G4double etot = std::sqrt(mass*mass + mom.mag()*mom.mag());
  G4double ekin = etot - mass;
 
  PrimaryParticle p;
  p.weight = weight;
  p.tgen   = 1; 
  p.pos    = pos;
  p.dir    = dir;
  p.ekin   = ekin;
  p.pdef   = pdef;
  return p;
}

