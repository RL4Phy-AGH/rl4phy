// Minimal Geant4 application: a world with a single silicon plate.
//
// Usage:
//   siplate                        interactive session with visualisation
//   siplate <macro>                batch, e.g. macros/sim.mac
//   siplate --gdml <file>          export the geometry to GDML and exit
//   siplate --gdml <file> <macro>  run the macro, then export the geometry
//
// What leaves the process is a SiPlateEvent per event (GrpcClient) and the GDML once per
// run (GeometryStream).

#include "G4PhysListFactory.hh"
#include "G4RunManagerFactory.hh"
#include "G4StepLimiterPhysics.hh"
#include "G4UIExecutive.hh"
#include "G4UImanager.hh"
#include "G4VModularPhysicsList.hh"
#include "G4VisExecutive.hh"

#include "ActionInitialization.hh"
#include "DetectorConstruction.hh"

#ifdef RL4PHY_ENABLE_GDML
#include "GeometryStream.hh"
#endif

#include <cstdlib>
#include <string>

namespace {

void Usage() {
  G4cerr << "usage: siplate [--export-gdml <file>] [--grpc-host HOST:PORT] [<macro>]"
         << G4endl;
}

}  // namespace

int main(int argc, char** argv) {
  G4String macro;
  G4String exportGdml;
  G4String grpcHost;
  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    if (arg == "--export-gdml" || arg == "--grpc-host") {
      if (++i == argc) {
        Usage();
        return 1;
      }
      (arg == "--export-gdml" ? exportGdml : grpcHost) = argv[i];
    } else if (macro.empty() && arg.rfind("--", 0) != 0) {
      macro = arg;
    } else {
      Usage();
      return 1;
    }
  }

#ifdef RL4PHY_ENABLE_GRPC
  if (!grpcHost.empty()) G4cout << "Geant4 gRPC target: " << grpcHost << G4endl;
#else
  if (!grpcHost.empty()) {
    G4cerr << "gRPC is not available in this build; events will not be sent." << G4endl;
  }
#endif

  auto* ui = (macro.empty() && exportGdml.empty()) ? new G4UIExecutive(argc, argv) : nullptr;

  const char* env = std::getenv("PHYSLIST");
  const G4String physName = (env && *env) ? env : "FTFP_BERT_EMZ";
  G4PhysListFactory factory;
  auto* physics = factory.GetReferencePhysList(physName);
  if (!physics) {
    G4cerr << "Unknown physics list: " << physName << G4endl;
    return 1;
  }
  physics->RegisterPhysics(new G4StepLimiterPhysics);

  auto* runManager = G4RunManagerFactory::CreateRunManager(G4RunManagerType::Default);
  runManager->SetUserInitialization(new DetectorConstruction);
  runManager->SetUserInitialization(physics);
  runManager->SetUserInitialization(new ActionInitialization(grpcHost));

  auto* visManager = new G4VisExecutive;
  visManager->Initialize();

#ifndef RL4PHY_ENABLE_GDML
  if (!exportGdml.empty()) {
    G4cerr << "GDML export: this Geant4 build has no GDML (Xerces-C) support" << G4endl;
    delete visManager;
    delete runManager;
    return 1;
  }
#endif

  runManager->Initialize();

#ifdef RL4PHY_ENABLE_GDML
  if (!exportGdml.empty()) {
    if (!GeometryStream::WriteToFile(exportGdml)) {
      delete visManager;
      delete runManager;
      return 1;
    }
    G4cout << "GDML EXPORTED: " << exportGdml << G4endl;
  }
#endif

  auto* UImanager = G4UImanager::GetUIpointer();
  if (ui) {
    UImanager->ApplyCommand("/vis/open OGL 600x600-0+0");
    UImanager->ApplyCommand("/vis/drawVolume");
    UImanager->ApplyCommand("/vis/viewer/set/viewpointThetaPhi 70 20");
    UImanager->ApplyCommand("/vis/scene/add/trajectories smooth");
    UImanager->ApplyCommand("/vis/scene/endOfEventAction accumulate");
    ui->SessionStart();
    delete ui;
  } else if (!macro.empty()) {
    UImanager->ApplyCommand("/control/execute " + macro);
  }

  delete visManager;
  delete runManager;
  return 0;
}
