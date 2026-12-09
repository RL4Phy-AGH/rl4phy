#include "EventAction.hh"

#include "G4Step.hh"
#include "G4StepPoint.hh"
#include "G4Track.hh"
#include "G4VProcess.hh"

void EventAction::BeginOfEventAction(const G4Event*) {
  fSeen = false;
  fExited = false;
  fSawHadron = false;
  fEdep = 0.;
  fEin = 0.;
  fEout = 0.;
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
