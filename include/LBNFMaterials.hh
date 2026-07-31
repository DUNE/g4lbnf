#ifndef LBNFMATERIALS_HH
#define LBNFMATERIALS_HH 1

#include "G4Material.hh"
#include "globals.hh"
#include <utility>
#include <vector>

// Central place to DEFINE every material this application uses - both
// NIST materials and custom ones built from elements/other materials.
// Call DefineMaterials() exactly ONCE, before any geometry is built
// (see DetectorConstruction's constructor) - constructing a G4Material
// automatically registers it into Geant4's global material table
// (G4Material::GetMaterialTable()), so defining the same name twice
// would create a duplicate/throw, not update it.
//
// After DefineMaterials() has run, this namespace isn't needed again:
// any geometry builder retrieves materials directly through Geant4's
// own API, exactly the same call whether a material came from NIST or
// was custom-built here:
//   G4Material* mat = G4Material::GetMaterial("G4_Si");
//   G4Material* mat = G4Material::GetMaterial("ShieldingAlloy");
// That's deliberate: a builder never needs to know or care where a
// material definition came from, and this file is the only place new
// materials need to be added.
namespace LBNFMaterials {
    void DefineMaterials();

    // Convenience for defining a brand new material as a mass-fraction
    // mixture of existing materials and/or elements - the "construct a
    // number of new materials easily" part. Each entry in massFractions
    // is looked up first as an already-registered G4Material (NIST or
    // previously defined via this same function), then as a NIST
    // element, so components can freely mix materials and elements,
    // e.g. {"G4_W", 0.90} alongside {"G4_Cu", 0.04}. The result is a
    // normal G4Material - constructing it registers it into the global
    // material table automatically, same as any other G4Material - and
    // it's also returned directly in case the caller wants to use it
    // immediately without a further lookup.
    G4Material* DefineMixture(const G4String& name, G4double density,
                               const std::vector<std::pair<G4String, G4double>>& massFractions);
}

#endif
