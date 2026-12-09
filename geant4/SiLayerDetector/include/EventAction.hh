#ifndef EVENT_ACTION_HH
#define EVENT_ACTION_HH

#include "G4UserEventAction.hh"
#include "G4ThreeVector.hh"
#include "globals.hh"

class G4Step;

class EventAction : public G4UserEventAction {
public:
  void BeginOfEventAction(const G4Event* event) override;
  void AddStep(const G4Step* step);

protected:
  // The result is available to an adapter in EndOfEventAction.
  G4bool fExited = false;
  G4bool fSawHadron = false;
  G4double fEdep = 0.;
  G4double fEin = 0.;
  G4double fEout = 0.;
  G4ThreeVector fP;

private:
  G4bool fSeen = false;
};

#endif
