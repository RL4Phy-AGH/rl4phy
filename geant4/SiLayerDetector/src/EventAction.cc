#include "EventAction.hh"

#include "G4Event.hh"
#include "G4Step.hh"
#include "G4StepPoint.hh"
#include "G4SystemOfUnits.hh"
#include "G4Track.hh"
#include "G4VProcess.hh"

#ifdef RL4PHY_ENABLE_GRPC
#include "GrpcClient.hh"
#endif

EventAction::EventAction(GrpcClient* client) : fClient(client) {}

void EventAction::BeginOfEventAction(const G4Event*) {
  fSeen = fExited = fSawHadron = false;
  fEdep = fEin = fEout = 0.;
  fP = {};
}

void EventAction::AddStep(const G4Step* step) {
  fEdep += step->GetTotalEnergyDeposit();

  const auto* track = step->GetTrack();
  if (track->GetParentID() != 0) return;

  const auto* pre = step->GetPreStepPoint();
  const auto* post = step->GetPostStepPoint();
  if (!fSeen) {
    fSeen = true;
    fEin = pre->GetKineticEnergy();
  }
  fEout = post->GetKineticEnergy();
  fP = post->GetMomentum();
  if (post->GetStepStatus() == fGeomBoundary) fExited = true;

  const auto* proc = post->GetProcessDefinedStep();
  if (proc && proc->GetProcessType() == fHadronic) fSawHadron = true;
}

void EventAction::EndOfEventAction(const G4Event* event) {
#ifdef RL4PHY_ENABLE_GRPC
  if (!fClient) return;
  fClient->SendSiPlate(event->GetEventID(), fEin / MeV, fEout / MeV, fP.x() / MeV,
                       fP.y() / MeV, fP.z() / MeV, fEdep / MeV, fExited, fSawHadron);
#else
  (void)event;
#endif
}
