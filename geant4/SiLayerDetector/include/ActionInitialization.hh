#ifndef ACTION_INITIALIZATION_HH
#define ACTION_INITIALIZATION_HH

#include "G4VUserActionInitialization.hh"
#include "globals.hh"

class ActionInitialization : public G4VUserActionInitialization {
public:
  explicit ActionInitialization(const G4String& grpcHost = "");
  void BuildForMaster() const override;
  void Build() const override;

private:
  G4String fGrpcHost;
};

#endif
