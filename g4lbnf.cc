#include "LBNERunManager.hh"
#include "LBNFDetectorConstruction.hh"
#include "LBNFActionInitialization.hh"
#include "LBNFPhysicsList.hh"
#include "LBNFLoggerSession.hh"
#include "VersionAndContext.hh"

#include "G4UImanager.hh"
#include "G4UIExecutive.hh"
#include "G4VModularPhysicsList.hh"
#include "G4PhysListFactory.hh"
#include "G4VisManager.hh"
#include "G4VisExecutive.hh"
#include "G4Version.hh"
#if G4VERSION_NUMBER < 1100
#include "LBNFWormPlot.hh"   // uses vis classes removed in Geant4 11 (G4Scale, G4VFigureFileMaker)
#endif

#include <boost/program_options.hpp>
namespace po=boost::program_options;

int main(int argc,char** argv)
{
  G4String macroFileName;
  G4String physListName;
  G4int numExtraMuons;
  VersionAndContext* versionContext = VersionAndContext::Instance();

  po::options_description opt("Options");
  opt.add_options()
    ("help,h", "Print help message")
    ("physicslist,p", po::value<std::string>(&physListName)->default_value("QGSP_BERT"),
     "Physics list.")
    ("extramuons,m",  po::value<int>(&numExtraMuons)->default_value(0),
     "Controls the number of additional muons produced per decay."
     "By default this is 0. For example if set to 2 it will produce 2"
     "additional muons for each decay, for a total of 3 muons per decay event");
  po::options_description optpos("Positional");
  optpos.add_options()
    ("input-macro", po::value<std::string>(&macroFileName),"Macro file name");

  po::options_description allopt;
  allopt.add(opt).add(optpos);
  
  po::positional_options_description p;
  p.add("input-macro",1);
  po::variables_map vm;
  try {
    po::store(po::command_line_parser(argc, argv).options(allopt).positional(p).run(), vm);
    po::notify(vm);
  } catch (const std::exception& e) {
    std::cout << "Usage: " << argv[0] << " [options] [macro]"<<std::endl;
    std::cout << opt << std::endl;
    return 1;
  }

  if (vm.count("help")) {
    std::cout << opt << "\n";
    return 0;
  }

  versionContext->SetMacroFileName(macroFileName);
  versionContext->SetPhysicsList(physListName);

  G4UImanager* uiManager = G4UImanager::GetUIpointer();
  
  LBNERunManager* runManager = new LBNERunManager();

  LBNFPhysicsList* phys=new LBNFPhysicsList();
  phys->SetPhysicsList(physListName);
  phys->SetNExtraMuons(numExtraMuons);
  
  runManager->SetUserInitialization(phys);
  runManager->SetUserInitialization(new LBNFDetectorConstruction());

  runManager->SetUserInitialization(new LBNFActionInitialization());

  G4VisManager* visManager = new G4VisExecutive("Quiet");
#if G4VERSION_NUMBER < 1100
  visManager->RegisterGraphicsSystem (new LBNFWormPlot);
#endif
  visManager->Initialize();

  if(macroFileName=="") {   // Define (G)UI terminal for interactive mode  
    G4UIExecutive* ui = new G4UIExecutive(argc,argv);
    ui->SessionStart();
    delete ui;
  } else  { // Batch mode
    static LBNFLoggerSession lbnfSession;
    uiManager->SetCoutDestination(&lbnfSession);
    static StdRedirector coutRedirect(std::cout, LogLevel::kInfo);
    static StdRedirector cerrRedirect(std::cerr, LogLevel::kDebug);
    G4String command = "/control/execute ";
    LOG_INFO << "Executing " << command+macroFileName;
    uiManager->ApplyCommand(command+macroFileName);
  }

  delete visManager;
  delete runManager;
  return 0;
}


