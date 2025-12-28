// Target: Geant4 11.x, C++17
// =============================================================


// -----------------------------------------------------------------------------
// File: src/geometry/GeoMicroPlane.hh
// -----------------------------------------------------------------------------
#ifndef GEO_MICRO_PLANE_HH
#define GEO_MICRO_PLANE_HH


#include <G4VUserDetectorConstruction.hh>
#include <G4SystemOfUnits.hh>
#include <G4ThreeVector.hh>


class G4LogicalVolume;
class G4VPhysicalVolume;
class G4Region;
class G4GenericMessenger;


class GeoMicroPlane : public G4VUserDetectorConstruction {
public:
GeoMicroPlane();
~GeoMicroPlane() override;
G4VPhysicalVolume* Construct() override;


// UI: set depth d (nm) and thin layer thickness (nm)
void SetDepth(G4double d_nm) { fDepth = d_nm*nanometer; }
void SetLayerThickness(G4double t_nm) { fLayerThickness = t_nm*nanometer; }


// Accessors used by biasing/scoring
G4LogicalVolume* GetThinLayerLV() const { return fThinLayerLV; }


private:
void DefineMaterials();
void SetupMessenger();


// parameters
G4double fDepth = 10.*nanometer; // position of layer center at z = -d
G4double fLayerThickness = 2.*nanometer; // very thin target to force a single interaction


// handles
G4LogicalVolume* fThinLayerLV = nullptr; // LV of thin layer (where we force interactions)
G4GenericMessenger* fMessenger = nullptr;
};


#endif