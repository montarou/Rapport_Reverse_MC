#include "G4RunManagerFactory.hh"
#include "G4UImanager.hh"
#include "G4VisExecutive.hh"
#include "G4UIExecutive.hh"

#include "geometry/GeoMicroPlane.hh"
#include "physics/PhysEM_Penelope.hh"
#include "scoring/SurfaceElectronFluxScorer.hh"
#include "biasing/ForceSingleInteraction.hh"

int main(int argc, char** argv) {
  auto* runManager = G4RunManagerFactory::CreateRunManager();
  runManager->SetUserInitialization(new GeoMicroPlane());       // z=0, lame à z=-d
  runManager->SetUserInitialization(new PhysEM_Penelope(true)); // déexcitations on

  // attach stepping action scorer
  runManager->SetUserAction(new SurfaceElectronFluxScorer(/*modeA=*/true));

  // biasing (force 1 interaction γ dans la lame)
  ForceSingleInteraction::AttachToGammas();

  runManager->Initialize();

  auto* UIm = G4UImanager::GetUIpointer();
  if (argc==1) {
    auto* ui = new G4UIExecutive(argc, argv);
    auto* vis = new G4VisExecutive; vis->Initialize();
    UIm->ApplyCommand("/control/execute macros/run_microkernel.mac");
    ui->SessionStart();
    delete vis; delete ui;
  } else {
    G4String cmd = "/control/execute ";
    UIm->ApplyCommand(cmd + argv[1]);
  }
  delete runManager;
  return 0;
}
