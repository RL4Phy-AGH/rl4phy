#include "ActionInitialization.hh"
#include "EventAction.hh"
#include "PrimaryGeneratorAction.hh"
#include "RunAction.hh"
#include "SteppingAction.hh"

#ifdef RL4PHY_ENABLE_GRPC
#include "GrpcClient.hh"
#include <grpcpp/grpcpp.h>
#endif

namespace {

GrpcClient* MakeClient(const G4String& host) {
#ifdef RL4PHY_ENABLE_GRPC
  if (host.empty()) return nullptr;
  return new GrpcClient(grpc::CreateChannel(host, grpc::InsecureChannelCredentials()));
#else
  (void)host;
  return nullptr;
#endif
}

}  // namespace

ActionInitialization::ActionInitialization(const G4String& grpcHost)
    : fGrpcHost(grpcHost) {}

void ActionInitialization::BuildForMaster() const {
  SetUserAction(new RunAction(MakeClient(fGrpcHost)));
}

void ActionInitialization::Build() const {
  SetUserAction(new PrimaryGeneratorAction);
  // One client per thread. RunAction owns it
  auto* client = MakeClient(fGrpcHost);
  SetUserAction(new RunAction(client));
  auto* eventAction = new EventAction(client);
  SetUserAction(eventAction);
  SetUserAction(new SteppingAction(eventAction));
}
