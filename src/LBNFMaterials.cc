#include "LBNFMaterials.hh"
#include "G4NistManager.hh"
#include "G4Element.hh"
#include "G4SystemOfUnits.hh"
#include "G4ExceptionSeverity.hh"
#include "LBNFLogger.hh"

void LBNFMaterials::DefineMaterials() {
  
  DefineMixture("Air"  , 1.290*CLHEP::mg/CLHEP::cm3, {
      {"N", 0.7},
      {"O", 0.3}
    });
  
  // http://www.ortechceramics.com/creamic-materials/alumina-ceramics/?gclid=CKnTttqOns0CFYM2aQod540Nhg
  DefineMixture("Alumina", 3.92*CLHEP::g/CLHEP::cm3, {
      {"Al",2},
      {"O", 3}
    });
  
  DefineMixture("Aluminum", 2.7*CLHEP::g/CLHEP::cm3, {
      {"Al", 1}
    });

  DefineMixture("Beryllium", 1.85*CLHEP::g/CLHEP::cm3, {
      {"Be", 1}
    });

  DefineMixture("BluStl", 7.25*CLHEP::g/CLHEP::cm3, {
      {"Fe", 1}
    });

  // 5% borated polyethylene (hatch covers of the target shield pile)
  DefineMixture("BoratedPoly", 0.95*CLHEP::g/CLHEP::cm3, {
      {"C", 0.8135},
      {"H", 0.1365},
      {"B", 0.05}
    });

  DefineMixture("Concrete", 2.03*CLHEP::g/CLHEP::cm3, {
      {"H",  0.01},
      {"O",  0.529},
      {"Na", 0.016},
      {"Hg", 0.002},
      {"Al", 0.034},
      {"Si", 0.337},
      {"K",  0.013},
      {"Ca", 0.044},
      {"Fe", 0.014},
      {"C",  0.001}
    });

  DefineMixture("DecayPipeGas", 0.1785*CLHEP::kg/CLHEP::m3, {
      {"He",1}
    });
  
  DefineMixture("GraphiteBaffle", 1.78*CLHEP::g/CLHEP::cm3, {
      {"C",  0.99}, 
      {"N",  0.007},  
      {"O",  0.003},
    });			      
  
  DefineMixture("Graphite", 1.78*CLHEP::g/CLHEP::cm3, {
      {"C",  0.99},
      {"N",  0.007}, 
      {"O",  0.003}
    });
  
  new G4Material("Helium", 2, 4.0026*CLHEP::g/CLHEP::mole, 2.55*0.1785*CLHEP::kg/CLHEP::m3, kStateGas,
		 300*CLHEP::kelvin, 2.55*CLHEP::atmosphere); // to fill the canister.For the decay pipe, see below.

  DefineMixture("Rock", 2.78*CLHEP::g/CLHEP::cm3, { //CaMg(CO3)2
      {"Ca", 1},
      {"Mg", 1}, 
      {"C",  2}, 
      {"O",  6}
    });
  
  // Low carbon steel of the target shield pile (solid blocks, unlike the stacked BluStl)
  DefineMixture("ShieldingSteel", 7.85*CLHEP::g/CLHEP::cm3, {
      {"Fe", 1}
    });

  DefineMixture("Steel316", 8.0*CLHEP::g/CLHEP::cm3, { 
      {"C",  0.015},
      {"Si", 0.005},
      {"Mn", 0.008}, 
      {"Mo", 0.01},
      {"Cr", 0.17},
      {"S",  0.00015},
      {"P",  0.0003},
      {"Ni", 0.12},
      {"Fe", 0.6716},
    });
  
  DefineMixture("TitaniumG5", 4.42*CLHEP::g/CLHEP::cm3, {
      {"Al", 0.06},
      {"V", 0.04},
      {"Ti", 0.9},
    });
  
  DefineMixture("Water", 1.0*CLHEP::g/CLHEP::cm3, {
      {"H", 2},
      {"O", 1}
    });
  
}

G4Material* LBNFMaterials::DefineMixture(const G4String& name, G4double density,
					 const std::vector<std::pair<G4String, G4double>>& massFractions) {
  
  auto* nist = G4NistManager::Instance();
  auto* material = new G4Material(name, density, static_cast<G4int>(massFractions.size()));

  for (const auto& component : massFractions) {
    const G4String& componentName = component.first;
    G4double fraction = component.second;

    // Try as an already-registered material first (NIST, or a
    // material defined earlier by this same function - so mixtures
    // can be built out of other mixtures, e.g. component name
    // "G4_C" or "Water"), then fall back to a bare NIST
    // element symbol (e.g. "W", "Cu", not "G4_W"). 
    if (G4Material* existing = G4Material::GetMaterial(componentName, false)) {
      material->AddMaterial(existing, fraction);
      continue;
    }
    if (G4Element* element = nist->FindOrBuildElement(componentName, false)) {
      if (fraction>=1) 
	material->AddElement(element, int(fraction));
      else
	material->AddElement(element, fraction);
      continue;
    }

    G4Exception("LBNFMaterials::DefineMixture", "Materials001", FatalException,
		("Unknown element/material for mixture component " + componentName +
		 " while building " + name).c_str());
  }

  return material;
}
