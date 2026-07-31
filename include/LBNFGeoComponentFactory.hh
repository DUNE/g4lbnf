#ifndef LBNFGEOCOMPONENTFACTORY_HH
#define LBNFGEOCOMPONENTFACTORY_HH 1

#include "LBNFGeoComponent.hh"
#include "globals.hh"
#include <functional>
#include <map>
#include <memory>
#include <vector>

class LBNFGeoComponentFactory {
public:
  using CreatorFunc = std::function<std::unique_ptr<LBNFGeoComponent>(const G4String& instanceName)>;
  
  static LBNFGeoComponentFactory& Instance();
  
  void Register(const G4String& name, CreatorFunc creator);
  std::unique_ptr<LBNFGeoComponent> Create(const G4String& typeName,
					   const G4String& instanceName) const;
  std::vector<G4String> RegisteredNames() const;
  
private:
  LBNFGeoComponentFactory() = default;
  std::map<G4String, CreatorFunc> fCreators;
};

// Insert this in geo component .cc file to register the component
// under given name. That's the only change needed to make a new component
// selectable from a macro - no header edits, no switch statement,
// no touching DetectorConstruction.
//
//   REGISTER_GEOMETRY_COMPONENT(LBNFGeoSimpleTarget, "SimpleTarget")

#define REGISTER_GEOMETRY_COMPONENT(ClassName, KeyName)                 \
  namespace {								\
    struct ClassName##Registrar {					\
      ClassName##Registrar() {						\
	LBNFGeoComponentFactory::Instance().Register(			\
            KeyName, [](const G4String& instanceName) {                 \
               return std::make_unique<ClassName>(instanceName);        \
            });							        \
      }									\
    };									\
    static ClassName##Registrar global_##ClassName##Registrar;		\
  }

#endif
