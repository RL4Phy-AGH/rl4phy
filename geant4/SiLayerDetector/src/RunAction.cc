#include "RunAction.hh"

#ifdef RL4PHY_ENABLE_GRPC
#include "GeometryStream.hh"
#include "GrpcClient.hh"
#endif

#include "G4ios.hh"

RunAction::RunAction(GrpcClient* client) : fClient(client) {}

RunAction::~RunAction() {
#ifdef RL4PHY_ENABLE_GRPC
  delete fClient;
#endif
}

void RunAction::BeginOfRunAction(const G4Run*) {
#if defined(RL4PHY_ENABLE_GDML) && defined(RL4PHY_ENABLE_GRPC)
  if (!fClient) return;
  if (auto sent = GeometryStream::SendForRun(*fClient)) {
    G4cout << "GDML SENT OVER GRPC: " << sent << " bytes" << G4endl;
  }
#endif
}
