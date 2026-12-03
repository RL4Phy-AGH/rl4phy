#ifndef EVENT_ACTION_HH
#define EVENT_ACTION_HH

#include "G4UserEventAction.hh"
#include "G4ThreeVector.hh"
#include "globals.hh"

class G4Step;
class GrpcClient;

// One proton crossing the plate. Remembers the primary's kinetic energy at the
// first step inside and its momentum at the last, the deposit of every track,
// and whether the primary left or had a hadronic process. At the end of the
// event that is one SiPlateEvent on the gRPC stream.
class EventAction : public G4UserEventAction {
public:
  explicit EventAction(GrpcClient* client = nullptr);

  void BeginOfEventAction(const G4Event* event) override;
  void EndOfEventAction(const G4Event* event) override;
  void AddStep(const G4Step* step);

private:
  GrpcClient* fClient = nullptr;
  G4bool fSeen = false;
  G4bool fExited = false;
  G4bool fSawHadron = false;
  G4double fEdep = 0.;
  G4double fEin = 0.;
  G4double fEout = 0.;
  G4ThreeVector fP;
};

#endif
