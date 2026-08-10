#include "LBNFActionInitialization.hh"

#include "LBNEPrimaryGeneratorAction.hh"
#include "LBNERunAction.hh"
#include "LBNEEventAction.hh"
#include "LBNESteppingAction.hh"
#include "LBNEStackingAction.hh"
#include "LBNETrackingAction.hh"

LBNFActionInitialization::LBNFActionInitialization()
  : G4VUserActionInitialization()
{}

LBNFActionInitialization::~LBNFActionInitialization()
{}

void LBNFActionInitialization::BuildForMaster() const
{
  // Master thread (MT mode only): no event loop runs here, so only
  // RunAction is needed, typically to merge per-worker histograms/ntuples
  // at EndOfRunAction.
  SetUserAction(new LBNERunAction());
}

void LBNFActionInitialization::Build() const
{
  // Worker thread (or the single thread in sequential mode): full set
  // of actions used while generating and processing events.
  SetUserAction(new LBNEPrimaryGeneratorAction());

  auto* runAction = new LBNERunAction();
  SetUserAction(runAction);

  auto* eventAction = new LBNEEventAction();
  SetUserAction(eventAction);

  SetUserAction(new LBNESteppingAction());
  SetUserAction(new LBNEStackingAction());
  SetUserAction(new LBNETrackingAction());
}
