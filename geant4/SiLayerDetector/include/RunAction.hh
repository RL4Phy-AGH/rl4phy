#ifndef RUN_ACTION_HH
#define RUN_ACTION_HH

#include "G4UserRunAction.hh"

class GrpcClient;

// Geometry once per run. Events go out from EventAction, which shares this
// client when it lives on the same thread.
class RunAction : public G4UserRunAction {
public:
  explicit RunAction(GrpcClient* client = nullptr);
  ~RunAction() override;

  void BeginOfRunAction(const G4Run* run) override;

private:
  GrpcClient* fClient = nullptr;
};

#endif
