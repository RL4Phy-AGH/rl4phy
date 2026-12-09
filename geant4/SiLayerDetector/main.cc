#include "ActionInitialization.hh"
#include "DetectorConstruction.hh"

#include "FTFP_BERT.hh"
#include "G4EmStandardPhysics_option4.hh"
#include "G4RunManagerFactory.hh"
#include "G4StepLimiterPhysics.hh"
#include "G4UIExecutive.hh"
#include "G4UImanager.hh"
#include "G4VisExecutive.hh"

#include <memory>

int main(int argc, char** argv) {
  const G4String macro = argc > 1 ? argv[1] : "";
  if (argc > 2 || macro.rfind("--", 0) == 0) {
    G4cerr << "usage: siplate [macro]" << G4endl;
    return 1;
  }

  auto* physicsList = new FTFP_BERT;
  physicsList->ReplacePhysics(new G4EmStandardPhysics_option4); // EMZ
  physicsList->RegisterPhysics(new G4StepLimiterPhysics);

  std::unique_ptr<G4UIExecutive> ui;
  if (macro.empty()) ui = std::make_unique<G4UIExecutive>(argc, argv);
  std::unique_ptr<G4RunManager> runManager(
      G4RunManagerFactory::CreateRunManager(G4RunManagerType::Default));
  runManager->SetUserInitialization(new DetectorConstruction);
  runManager->SetUserInitialization(physicsList);
  runManager->SetUserInitialization(new ActionInitialization);

  G4VisExecutive vis;
  vis.Initialize();
  runManager->Initialize();

  auto* commands = G4UImanager::GetUIpointer();
  if (!macro.empty()) return commands->ApplyCommand("/control/execute " + macro) != 0;

  commands->ApplyCommand("/vis/open OGL 600x600-0+0");
  commands->ApplyCommand("/vis/drawVolume");
  commands->ApplyCommand("/vis/viewer/set/viewpointThetaPhi 70 20");
  commands->ApplyCommand("/vis/scene/add/trajectories smooth");
  commands->ApplyCommand("/vis/scene/endOfEventAction accumulate");
  ui->SessionStart();
  return 0;
}
