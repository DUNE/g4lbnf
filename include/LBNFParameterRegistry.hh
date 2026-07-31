#ifndef LBNFPARAMETERREGISTRY_HH
#define LBNFPARAMETERREGISTRY_HH 1

#include "globals.hh"
#include <map>
#include <memory>
#include <vector>

class LBNFParameterBase {
public:
  LBNFParameterBase(G4String name, G4String unit)
    : fName(std::move(name)), fUnit(std::move(unit)) {}
  virtual ~LBNFParameterBase() = default;

  const G4String& GetName() const { return fName; }
  const G4String& GetUnit() const { return fUnit; }

protected:
  G4String fName;
  G4String fUnit;
};

template <typename T>
class LBNFParameter : public LBNFParameterBase {
public:
  LBNFParameter(G4String name, G4String unit, T value)
    : LBNFParameterBase(std::move(name), std::move(unit)), fValue(std::move(value)) {}

  T& Value() { return fValue; }
  const T& Value() const { return fValue; }

private:
  T fValue;
};

// Central store for parameters, organized into "folders". For
// geometry components, the folder name is the component's instance
// name (see LBNFGeoComponent), so two instances of the same component
// type - e.g. two Horns - each get their own independent set of
// parameters even though they share the same parameter *names*
// ("Length", "X", ...).
//
// A parameter is identified by (folder, name) and can hold a value of
// any type T (it's templated per-call, not per-instance of the
// registry itself, so one registry can hold G4double, G4int, G4String,
// G4ThreeVector, ... parameters side by side).
class LBNFParameterRegistry {
public:
  static LBNFParameterRegistry& Instance();

  // Book a parameter under (folder, name):
  //  - if it doesn't exist yet: creates it with defaultValue/unit,
  //    and returns defaultValue.
  //  - if it already exists (e.g. a macro called SetValue() on it
  //    before this component was ever built, or this is a rebuild
  //    triggered by /LBNF/geo/update): returns the CURRENT stored
  //    value instead, ignoring defaultValue - so a macro override
  //    survives a geometry rebuild instead of being reset back to
  //    the builder's compiled-in default every time.
  //
  // Meant to be called directly from a component's constructor, so
  // booking and reading the initial value is one line:
  //   fRadius = LBNFParameterRegistry::Instance()
  //                 .Register<G4double>(instanceName, "rRadius", "cm", 1.0*cm);
  template <typename T>
  T Register(const G4String& folder, const G4String& name,
	     const G4String& unit, const T& defaultValue) {
    auto& slot = fFolders[folder][name];
    if (!slot) {
      slot = std::make_unique<LBNFParameter<T>>(name, unit, defaultValue);
      return defaultValue;
    }
    return AsParameter<T>(folder, name, slot.get())->Value();
  }

  // Read the current value without booking/creating anything.
  // Raises a fatal G4Exception if (folder, name) isn't registered,
  // or if T doesn't match the type it was originally registered
  // with.
  template <typename T>
  T GetValue(const G4String& folder, const G4String& name) const {
    auto* base = Find(folder, name);
    if (!base) {
      Missing(folder, name);
    }
    return AsParameter<T>(folder, name, base)->Value();
  }

  // Update an existing parameter's value, or create it (with the
  // given unit, or "" if omitted) if it doesn't exist yet. This is
  // what lets a macro set a parameter BEFORE the owning component
  // has ever been constructed - Register() will pick up this value
  // the next time the component is (re)built.
  template <typename T>
  void SetValue(const G4String& folder, const G4String& name, const T& value,
		const G4String& unit = "") {
    auto& slot = fFolders[folder][name];
    if (!slot) {
      slot = std::make_unique<LBNFParameter<T>>(name, unit, value);
      return;
    }
    AsParameter<T>(folder, name, slot.get())->Value() = value;
  }

  G4bool HasParameter(const G4String& folder, const G4String& name) const;
  G4String GetUnit(const G4String& folder, const G4String& name) const;

  std::vector<G4String> GetFolders() const;
  std::vector<G4String> GetParameterNames(const G4String& folder) const;

private:
  LBNFParameterRegistry() = default;

  LBNFParameterBase* Find(const G4String& folder, const G4String& name) const;

  [[noreturn]] void Missing(const G4String& folder, const G4String& name) const;
  [[noreturn]] void TypeMismatch(const G4String& folder, const G4String& name) const;

  template <typename T>
  LBNFParameter<T>* AsParameter(const G4String& folder, const G4String& name,
				LBNFParameterBase* base) const {
    auto* p = dynamic_cast<LBNFParameter<T>*>(base);
    if (!p) {
      TypeMismatch(folder, name);
    }

    return p;
  }
  
  // folder name -> (parameter name -> parameter)
  std::map<G4String, std::map<G4String, std::unique_ptr<LBNFParameterBase>>> fFolders;
};

#endif
