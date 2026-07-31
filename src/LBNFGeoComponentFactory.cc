#include "LBNFGeoComponentFactory.hh"
#include "G4ExceptionSeverity.hh"

LBNFGeoComponentFactory& LBNFGeoComponentFactory::Instance() {
    static LBNFGeoComponentFactory instance;
    return instance;
}

void LBNFGeoComponentFactory::Register(const G4String& name, CreatorFunc creator) {
    fCreators[name] = std::move(creator);
}

std::unique_ptr<LBNFGeoComponent> LBNFGeoComponentFactory::Create(
    const G4String& typeName, const G4String& instanceName) const {
    auto it = fCreators.find(typeName);
    if (it == fCreators.end()) {
        G4Exception("LBNFGeoComponentFactory::Create", "GeomFactory001",
                     FatalException, ("Unknown geometry component type: " + typeName).c_str());
        return nullptr;
    }
    return it->second(instanceName);
}

std::vector<G4String> LBNFGeoComponentFactory::RegisteredNames() const {
    std::vector<G4String> names;
    names.reserve(fCreators.size());
    for (const auto& kv : fCreators) names.push_back(kv.first);
    return names;
}
