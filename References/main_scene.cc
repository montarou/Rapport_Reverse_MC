#include "G4RunManagerFactory.hh"
#include "G4UImanager.hh"
#include "G4VisExecutive.hh"
#include "G4UIExecutive.hh"

#include "geometry/GeoScene.hh"
#include "geometry/RegionDNA.hh"
#include "physics/PhysEM_Penelope.hh"
#include "physics/PhysDNA_Water.hh"
#include "scoring/AdjointFluxScorer.hh"
#include "scoring/SurfaceElectronFluxScorer.hh"
#include "sampling/BoundarySampler.hh"

int main(int argc, char** argv) {
  auto* runManager = G4RunManagerFactory::CreateRunManager();
  // Étape B-1 (fluence/importance γ dans coquille) et B-2 (DNA) se pilotent par macro
  runManager->SetUserInitialization(new GeoScene());            // cube + sphère
  runManager->SetUserInitialization(new PhysEM_Penelope(true)); // photons/électrons + déex
  runManager->SetUserInitialization(new PhysDNA_Water());       // dispos pour la région

  // Scorers (activés conditionnellement via commandes)
  auto* adjScorer = new AdjointFluxScorer();
  auto* surfScorer = new SurfaceElectronFluxScorer(/*modeA=*/false);
  runManager->SetUserAction(adjScorer);
  runManager->SetUserAction(surfScorer);

  // Gestion région DNA (sphère)
  RegionDNA::ConfigureSphereDNA();

  runManager->Initialize();

  auto* UIm = G4UImanager::GetUIpointer();
  if (argc==1) {
    auto* ui  = new G4UIExecutive(argc, argv);
    auto* vis = new G4VisExecutive; vis->Initialize();
    UIm->ApplyCommand("/control/execute macros/run_scene.mac");
    ui->SessionStart();
    delete vis; delete ui;
  } else {
    G4String cmd = "/control/execute ";
    UIm->ApplyCommand(cmd + argv[1]);
  }
  delete runManager;
  return 0;
}
