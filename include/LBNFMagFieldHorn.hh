#ifndef LBNFMAGNETICFIELDHORN_HH
#define LBNFMAGNETICFIELDHORN_HH 1

#include "G4MagneticField.hh"
#include "G4AffineTransform.hh"
#include <memory>
#include <vector>

class G4VPhysicalVolume;
class G4VSolid;

struct RZPoint { G4double z, r;};
struct VolumeProfile
{
  G4String physName;
  G4AffineTransform localToGlobal;
  std::vector<RZPoint> innerProfile; // inner wall: r(z)
  std::vector<RZPoint> outerProfile; // outer wall: r(z)
};

class LBNFMagFieldHorn : public G4MagneticField {
public:
  explicit LBNFMagFieldHorn(G4String instancename);
  ~LBNFMagFieldHorn() override;

  void GetFieldValue(const G4double point[4], G4double* field) const override;

  // Stuff needed to extract RZ profiles of inner and outer conductors
  // This assumes volumes will contain IC and OC in their name
  void CollectBoundaries() const;

private:
  // Geometry collection (tree walk)
  void WalkVolumeTree(const G4VPhysicalVolume* pv,
		      const G4AffineTransform& parentToGlobal) const;

  // solid -> radial profile extraction 
  static void ExtractProfile(const G4VSolid* solid,
			     std::vector<RZPoint>& innerProfile,
			     std::vector<RZPoint>& outerProfile);
  static void SplitGenericPolyconeCorners(const G4VSolid* solid,
					  std::vector<RZPoint>& innerProfile,
					  std::vector<RZPoint>& outerProfile);
  
  // reduce a piece's transform (relative to horn frame) to a
  // pure z-offset along the shared axis 
  static G4bool ReduceToZOffset(const G4AffineTransform& pieceToAssembly,
				G4double& dz, G4bool& flipped);

  // merge all pieces of one group (IC or OC) into single sorted
  // inner/outer r(z) tables, expressed in the horn frame
  void MergeGroup(const std::vector<VolumeProfile>& pieces,
		  std::vector<RZPoint>& outInner,
		  std::vector<RZPoint>& outOuter) const;

  // interpolate given set of RZ points 
  static G4double InterpAt(const std::vector<RZPoint>& table, G4double z);

private:
  // Name fragments used to identify matching volumes.
  static constexpr const char* kICTag = "IC";
  static constexpr const char* kOCTag = "OC";

  // Assembly frame: shared axis of all IC/OC pieces.
  mutable G4AffineTransform fAssemblyToGlobal;
  mutable G4AffineTransform fGlobalToAssembly;

  // Merged per-group radial profiles, expressed in the assembly frame,
  // each sorted by increasing z. Inner and outer walls are independent.
  mutable std::vector<RZPoint> fICInnerProfile;
  mutable std::vector<RZPoint> fICOuterProfile;
  mutable std::vector<RZPoint> fOCInnerProfile;
  mutable std::vector<RZPoint> fOCOuterProfile;

  // Scratch storage used only during CollectBoundaries()/WalkVolumeTree()
  // to accumulate raw per-piece profiles before they are merged above.
  mutable std::vector<VolumeProfile> fCollectedIC;
  mutable std::vector<VolumeProfile> fCollectedOC;

  G4String fInstanceName;
  mutable G4bool fBoundariesCollected;
  G4double fCurrent;
  G4double fSkinDepth;
  G4double fDeltaEccentricity;
  G4double fDeltaEllipticity;
  
  mutable G4AffineTransform fToLocal; //transform to local coordinate system
  
};

#endif
