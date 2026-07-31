#ifndef LBNFGEOCOMPONENT_HH
#define LBNFGEOCOMPONENT_HH 1

#include "G4LogicalVolume.hh"
#include "G4RotationMatrix.hh"
#include "G4ThreeVector.hh"
#include "G4Transform3D.hh"
#include "G4ExceptionSeverity.hh"

#include "globals.hh"
#include "LBNFParameterRegistry.hh"
#include "LBNFLogger.hh"

// Every geometry component should derive from this class.
// The component should register itself to the LBNFGeoComponentFactory by adding
// REGISTER_GEOMETRY_COMPONENT(LBNFGeoCOMPONENTNAME, "COMPONENTNAME")
// to the bottom of .cc file.
// No other change to any code is necessary, the component can be used
// then with /LBNF/geo/addComponent macro command.

class LBNFGeoComponent {
public:
  explicit LBNFGeoComponent(const G4String instanceName)
    : fInstanceName(std::move(instanceName)), fTopLV(nullptr) {
    auto& PR=LBNFParameterRegistry::Instance();
    fOffsetX=PR.Register<G4double>(instanceName, "OffsetX", "m", 0);
    fOffsetY=PR.Register<G4double>(instanceName, "OffsetY", "m", 0);
    fOffsetZ=PR.Register<G4double>(instanceName, "OffsetZ", "m", 0);
    fRotX=PR.Register<G4double>(instanceName, "RotX", "mrad", 0);
    fRotY=PR.Register<G4double>(instanceName, "RotY", "mrad", 0);
    fRotZ=PR.Register<G4double>(instanceName, "RotZ", "mrad", 0);
    fAlignReady = false;
    LOG_DEBUG<<"Constructing "<<fInstanceName;
  }
  virtual ~LBNFGeoComponent() = default;

  // Build this subsystem's volumes inside the given mother volume.
  virtual void Construct(G4LogicalVolume* motherLV) = 0;
  
  // Optional if attaching magnetic field
  virtual void ConstructSDandField() {}

  G4LogicalVolume* GetLogicalVolume() const { return fTopLV; }
  const G4String& GetInstanceName() const { return fInstanceName; }

  void SetupMisalignmentTransform(G4ThreeVector pivot) {
    G4RotationMatrix* mRot=nullptr;
    if (fRotX != 0 || fRotY != 0 || fRotZ != 0) {
      mRot=new G4RotationMatrix();
      mRot->rotateX(fRotX);
      mRot->rotateY(fRotY);
      mRot->rotateZ(fRotZ);
    }
    G4ThreeVector mTrans(fOffsetX, fOffsetY, fOffsetZ);
    
    const G4RotationMatrix& addRotRef=mRot ? *mRot : G4RotationMatrix();
    G4Transform3D toPivot  (G4RotationMatrix(), -pivot);
    G4Transform3D rotate   (addRotRef, G4ThreeVector());
    G4Transform3D fromPivot(G4RotationMatrix(),  pivot);
    G4Transform3D addTranslation(G4RotationMatrix(), mTrans);
    
    // rightmost applied first: shift to pivot, rotate, shift back, then translate
    fMisalignTransform=addTranslation * fromPivot * rotate * toPivot;
    auto& PR=LBNFParameterRegistry::Instance();
    // store transform if needed for magnetic field calculations
    PR.Register<G4Transform3D>(fInstanceName,"MisalignTransform","",fMisalignTransform);
    fAlignReady=true;
  }
  
  G4Transform3D ApplyMisalignment(const G4Transform3D& origTransform) {
    if (!fAlignReady) 
      G4Exception(G4String("LBNFGeoComponent::ApplyMisalignment in "+fInstanceName).c_str(), " ", FatalException, 
		  "SetupMisalignTransform() has to be invoked before using ApplyMisalignment function.");

    return fMisalignTransform * origTransform;
  }
  G4Transform3D ApplyMisalignment(G4RotationMatrix* origRot,
				  const G4ThreeVector&    origTrans) {
    const G4RotationMatrix& origRotRef = origRot ? *origRot : G4RotationMatrix();
    return ApplyMisalignment(G4Transform3D(origRotRef, origTrans));
  }
  
protected:
  G4String fInstanceName;
  G4bool fEnabled;
  // Offset and Rot variables to be used for any misalignments
  G4double fOffsetX;
  G4double fOffsetY;
  G4double fOffsetZ;
  G4double fRotX;
  G4double fRotY;
  G4double fRotZ;

  G4bool fAlignReady;
  G4Transform3D fMisalignTransform;
  
  G4LogicalVolume* fTopLV;
  
};

#endif
