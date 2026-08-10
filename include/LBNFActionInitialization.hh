#ifndef LBNFActionInitialization_h
#define LBNFActionInitialization_h 1

#include "G4VUserActionInitialization.hh"

/// Builds and registers all user action classes.
///
/// In multithreaded mode, BuildForMaster() runs once on the master thread
/// (it only needs a RunAction, since the master thread doesn't process
/// events), and Build() runs once per worker thread to construct the full
/// set of actions used during event processing.

class LBNFActionInitialization : public G4VUserActionInitialization
{
  public:
    LBNFActionInitialization();
    ~LBNFActionInitialization() override;

    void BuildForMaster() const override;
    void Build() const override;
};

#endif
