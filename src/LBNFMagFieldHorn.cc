#include "LBNFMagFieldHorn.hh"
#include "LBNFParameterRegistry.hh"
#include "LBNFLogger.hh"

#include "G4TransportationManager.hh"
#include "G4Navigator.hh"
#include "G4AffineTransform.hh"
#include "G4VPhysicalVolume.hh"
#include "G4LogicalVolume.hh"
#include "G4VSolid.hh"
#include "G4ThreeVector.hh"
#include "G4Tubs.hh"
#include "G4Cons.hh"
#include "G4Polycone.hh"
#include "G4GenericPolycone.hh"
#include "G4PolyconeHistorical.hh"

#include <algorithm>
#include <map>
#include <cmath>

LBNFMagFieldHorn::LBNFMagFieldHorn(G4String instancename)
  : fInstanceName(instancename), fBoundariesCollected(false) {
    auto& PR=LBNFParameterRegistry::Instance();
    G4Transform3D misTrans = PR.GetValue<G4Transform3D>(fInstanceName,"MisalignTransform");
    fToLocal               = G4AffineTransform(misTrans.getRotation(),misTrans.getTranslation());    
    fCurrent               = PR.GetValue<G4double>("Horn","Current");//will crash if current was not already set in macro
    fSkinDepth             = PR.Register<G4double>(fInstanceName, "SkinDepth","mm",1.0e10*CLHEP::mm); 
    fDeltaEccentricity     = PR.Register<G4double>(fInstanceName, "Eccentricity","mm", 0.);
    fDeltaEllipticity      = PR.Register<G4double>(fInstanceName, "Ellipticity", "mm", 0.);
    LOG_INFO<<"Setting field for "<<fInstanceName<<". Horn current set to "<<fCurrent/CLHEP::ampere/1000.<<" kA";
}

LBNFMagFieldHorn::~LBNFMagFieldHorn() = default;

void LBNFMagFieldHorn::GetFieldValue(const G4double point[4], G4double* bField) const
{
  if (!fBoundariesCollected) 
    CollectBoundaries();
  
  bField[0] = 0.0;
  bField[1] = 0.0;
  bField[2] = 0.0;
 
  G4ThreeVector globalPoint(point[0], point[1], point[2]);
  G4ThreeVector local = fGlobalToAssembly.TransformPoint(globalPoint);
 
  G4double r = local.perp();
  G4double z = local.z();

  G4double rInOC  = InterpAt(fOCInnerProfile,z);
  G4double rInIC  = InterpAt(fICInnerProfile,z);
  G4double rOutIC = InterpAt(fICOuterProfile,z);
  
  if ( rInIC == 0 || rOutIC == 0 || rOutIC == 0 || r > rInOC) //outside of horn
    return;
  
  G4double magBField = (fCurrent/CLHEP::ampere/1000.) / (5.*r/CLHEP::cm)/10*CLHEP::tesla; //B(kG)=i(kA)/[5*r(cm)], 1T=10kG
  G4ThreeVector localField;
  
  if (r > rOutIC) {
    ////////////////////////
    // Inside horn
    ////////////////////////
    localField[0] = -magBField*local[1]/r;
    localField[1] = magBField*local[0]/r;
    localField[2] = 0;
  } else if (r > rInIC) {
    ////////////////////////
    // Inside inner conductor
    ////////////////////////
    const double surfCyl = rOutIC*rOutIC - rInIC*rInIC;
    const double deltaRSq = (r*r - rInIC*rInIC);
    const double factRInAlum = deltaRSq/surfCyl; // Inside the alumimum	
    if (fSkinDepth > 10.*CLHEP::mm) { // default assume very large skin depth, assume constant current density
      magBField *= factRInAlum; // Assume uniform current density and apply Amps law. 
    } else { // Realistic skin depth.
      auto getNormCurrDensityInnerC=[](double deltaR, double rOut, double skinDepth) {
	if (deltaR < 0.) return 0.;
	const double xby2 = (std::sqrt(2)/skinDepth)*deltaR/2.; // x must be less < 1, otherwise Taylor expansion fails.. 
	const double xby2Out = (std::sqrt(2)/skinDepth)*rOut/2.; // x must be less < 1, otherwise Taylor expansion fails.. 
	// keep only 3 terms.. 
	const double ber = 1.0 - std::pow(xby2, 4.)/4. + std::pow(xby2, 8.)/576.;
	const double bei = std::pow(xby2, 2.) - std::pow(xby2, 6.)/36 + std::pow(xby2, 10.)/14400.;
	const double beNSq = ber*ber + bei*bei;
	const double berOut = 1.0 - std::pow(xby2Out, 4.)/4. + std::pow(xby2Out, 8.)/576.;
	const double beiOut = std::pow(xby2Out, 2.) - std::pow(xby2Out, 6.)/36 + std::pow(xby2Out, 10.)/14400.;
	const double beNSqOut = berOut*berOut + beiOut*beiOut;
	return std::sqrt(beNSq/beNSqOut);
      };
      magBField *= factRInAlum*getNormCurrDensityInnerC((r-rInIC), (rOutIC-rInIC), fSkinDepth)
	/getNormCurrDensityInnerC((rOutIC-rInIC), (rOutIC-rInIC), fSkinDepth);
    }
    localField[0] = -magBField*local[1]/r;
    localField[1] = magBField*local[0]/r;
    localField[2] = 0;
  } else {
    ////////////////////////
    // Inside bore
    ////////////////////////
    //Deal with eccentricity and elipticity and field in otherwise "field free region" (ZP 09/27/2024 rewrite of code and fixing ellitpticity calculation)
    //For eccentricity assuming shift on x-axis
    //For ellipticity assuming inner surface is elliptical
    //Following procedure outlined in NuMI 710 - summing up contribution from two currents flowing in opposite direction. 
    //Field inside the conductor, for conductor with elliptical cross section is given with:
    // Bx = -mu0*j/(a+b)*a*y
    // By =  mu0*j/(a+b)*b*x
    //where a=R+fDeltaEllipticity and b=R-fDeltaEllipticity, and j is current density
    //This reduces to Bx=-mu0*j/2*y and By=mu0*j/2*x in case of cylindrical conductor
    //1) Eccentricity:
    //    Bx = -mu0*j/2*y + mu0*j/2*y = 0
    //    By =  mu0*j/2*x - mu0*j/2*(x-fDeltaEccentricity) = mu0*j/2*fDeltaEccentricity
    //2) Ellipticity
    //    Bx = -mu0*j/2*y + mu0*j/(a+b)*a*y = -mu0*j/2*y + mu0*j/(2*rInIC)*(rInIC+fDeltaEllipticity)*y
    //       =  mu0*j/2*y*fDeltaEllipticity/rInIC
    //    By =  mu0*j/2*x - mu0*j/(a+b)*b*x = mu0*j/2*x - mu0*j/(2*rInIC)*(rInIC-fDeltaEllipticityI)*x
    //       =  mu0j/2*x*fDeltaEllipticity/rInIC

    // set the sign of current to match eccentricity calculation that was in previous versions of code (no change to eccentricity has been introduced) 
    G4double currDensity=-fCurrent/CLHEP::ampere/((pow(rOutIC/CLHEP::m,2)-pow(rInIC/CLHEP::m,2)+pow(fDeltaEllipticity/CLHEP::m,2))*CLHEP::pi); //current is in kA so convert to A to get the density in A/m2
    G4double mu0=4*CLHEP::pi*1e-7;
    localField[0]=0;
    localField[1]=0;
    if (std::abs(fDeltaEccentricity) > 1.0e-20) {
      localField[0]+=0;
      localField[1]+=(mu0*currDensity/2.0*fDeltaEccentricity/CLHEP::m)*CLHEP::tesla;
    }
    if (std::abs(fDeltaEllipticity) > 1.0e-20) {
      localField[0]+=mu0*currDensity/2.0*local[1]/CLHEP::m*fDeltaEllipticity/rInIC*CLHEP::tesla;
      localField[1]+=mu0*currDensity/2.0*local[0]/CLHEP::m*fDeltaEllipticity/rInIC*CLHEP::tesla;
    }
  }

  // Rotate field if horn was tilted
  G4ThreeVector globalField = fGlobalToAssembly.Inverse().TransformAxis(localField);
  
  bField[0]=globalField[0];
  bField[1]=globalField[1];
  bField[2]=globalField[2];
}

void LBNFMagFieldHorn::ExtractProfile(const G4VSolid* solid,
                               std::vector<RZPoint>& innerProfile,
                               std::vector<RZPoint>& outerProfile)
{
  innerProfile.clear();
  outerProfile.clear();
  double epsilon=0.001*CLHEP::mm;
  if (auto* tub = dynamic_cast<const G4Tubs*>(solid)) {
    G4double hz = tub->GetZHalfLength();
    innerProfile = {{-hz+epsilon, tub->GetInnerRadius()}, {hz-epsilon, tub->GetInnerRadius()}};
    outerProfile = {{-hz+2*epsilon, tub->GetOuterRadius()}, {hz-2*epsilon, tub->GetOuterRadius()}};
  }
  else if (auto* cone = dynamic_cast<const G4Cons*>(solid)) {
    G4double hz = cone->GetZHalfLength();
    innerProfile = {{-hz+epsilon, cone->GetInnerRadiusMinusZ()}, {hz-epsilon, cone->GetInnerRadiusPlusZ()}};
    outerProfile = {{-hz+2*epsilon, cone->GetOuterRadiusMinusZ()}, {hz-2*epsilon, cone->GetOuterRadiusPlusZ()}};
  }
  else if (auto* poly = dynamic_cast<const G4Polycone*>(solid)) {
    auto* p = poly->GetOriginalParameters();
    if (p) {
      for (G4int i = 0; i < p->Num_z_planes; ++i) {
	G4double add=0;
	if (i==0 || i==p->Num_z_planes-1) add=epsilon;
        innerProfile.push_back({p->Z_values[i]-std::copysign(add,p->Z_values[i]), p->Rmin[i]});
        outerProfile.push_back({p->Z_values[i]-2*std::copysign(add,p->Z_values[i]), p->Rmax[i]});
      }
    }
    else {
      // Generic RZ-corner construction: inner and outer walls need not
      // share the same z breakpoints, so split the closed corner loop
      // into two independent chains rather than collapsing to a shared
      // z grid.
      G4cout << "LBNFMagField: Failed to extract Rmin and Rmax from "
	     << solid->GetName() << " - add SplitGenericPolyconeCorners "
	     << "function that handles G4Polycones. "<<G4endl;
    }
  } else if (dynamic_cast<const G4GenericPolycone*>(solid)) {
    SplitGenericPolyconeCorners(solid, innerProfile, outerProfile);
  }
  else {
    G4cout << "MagField: Warning - unhandled solid type "
           << solid->GetEntityType() << " for volume "
           << solid->GetName()
           << " - add a case in MagField::ExtractProfile." << G4endl;
    return;
  }
 
  std::sort(innerProfile.begin(), innerProfile.end(),
            [](const RZPoint& a, const RZPoint& b) { return a.z < b.z; });
  std::sort(outerProfile.begin(), outerProfile.end(),
            [](const RZPoint& a, const RZPoint& b) { return a.z < b.z; });
}
 
// Splits a generic (RZ-corner) G4Polycone's closed boundary loop into an
// inner-wall chain and an outer-wall chain.
void LBNFMagFieldHorn::SplitGenericPolyconeCorners(const G4VSolid* solid,
						   std::vector<RZPoint>& innerProfile,
						   std::vector<RZPoint>& outerProfile)
{
  innerProfile.clear();
  outerProfile.clear();
  
  auto* poly = dynamic_cast<const G4GenericPolycone*>(solid);
  
  if (!poly) return;
 
  G4int n = poly->GetNumRZCorner();
  if (n < 4 || (n % 2) != 0) {
    G4cout << "LBNFMagField: Warning - " << solid->GetName()
           << " G4Genericpolycone has " << n << " corners; expected an "
           << " even number split evenly between inner and outer walls. "
           << " Skipping." << G4endl;
    return;
  }
 
  std::vector<G4PolyconeSideRZ> corners(n);
  for (G4int i = 0; i < n; ++i) corners[i] = poly->GetCorner(i);

  const G4int half = n / 2;
  G4int minOffset = 0;
  //finding which points are on the outer and which are on the inner surface 
  if (n==4) { //since the conductor is thin, one can find the pair on each surface by comparing the distance between two lines (note that they points always go clockwise around polycone). the smaller distance is the one we need.
    auto getMidPoint=[](const RZPoint& p1, const RZPoint& p2) {
      return RZPoint({ (p1.z + p2.z) / 2.0, (p1.r + p2.r) / 2.0 });
    };
    G4double minDist=-1;
    for (int offset=0; offset<half;offset++) {
      auto m1=getMidPoint({corners[offset%n].z,corners[offset%n].r},{corners[(offset+1)%n].z,corners[(offset+1)%n].r});
      auto m2=getMidPoint({corners[(offset+2)%n].z,corners[(offset+2)%n].r},{corners[(offset+3)%n].z,corners[(offset+3)%n].r});
    
      double d=std::sqrt(std::pow(m2.z - m1.z, 2) + std::pow(m2.r - m1.r, 2));
      if (minDist < 0.0 || d < minDist) {
	minDist = d;
	minOffset = offset;
      }
    }
  } else {
    G4double mindz = -1.0;
    std::vector<G4double> zA(half), zB(half);
    std::vector<G4double> rvA(half), rvB(half);
      
    // Try every rotation offset; for each, split into two contiguous
    // half-arcs, sort each half's z-values, and score how well they align
    // pairwise. Lowest total dz is correct offset.
    for (G4int offset = 0; offset < n; ++offset) {
      for (G4int k = 0; k < half; ++k) {
	zA[k] = corners[(offset + k) % n].z;
	zB[k] = corners[(offset + half + k) % n].z;
	rvA[k] = corners[(offset + k) % n].z;
	rvB[k] = corners[(offset + half + k) % n].z;
      }
      std::vector<G4double> sA = zA, sB = zB;
      std::sort(sA.begin(), sA.end());
      std::sort(sB.begin(), sB.end());
	
      G4double dz = 0.0;
      for (G4int k = 0; k < half; ++k) dz += std::abs(sA[k] - sB[k]);
      if (mindz < 0.0 || dz < mindz) {
	mindz = dz;
	minOffset = offset;
      }
    }
  }
  G4int bestOffset=minOffset;

  std::vector<RZPoint> chainA(half), chainB(half);
  for (G4int k = 0; k < half; ++k) {
    const auto& cA = corners[(bestOffset + k) % n];
    const auto& cB = corners[(bestOffset + half + k) % n];
    chainA[k] = {cA.z, cA.r};
    chainB[k] = {cB.z, cB.r};
  }
 
  std::sort(chainA.begin(), chainA.end(),
            [](const RZPoint& a, const RZPoint& b) { return a.z < b.z; });
  std::sort(chainB.begin(), chainB.end(),
            [](const RZPoint& a, const RZPoint& b) { return a.z < b.z; });
 
  // Decide which chain is inner vs outer by comparing r at a shared z
  // within their overlapping range.
  G4double zLo = std::max(chainA.front().z, chainB.front().z);
  G4double zHi = std::min(chainA.back().z, chainB.back().z);
  G4double zMid = 0.5 * (zLo + zHi);
 
  G4double rA = InterpAt(chainA, zMid);
  G4double rB = InterpAt(chainB, zMid);
 
  if (rA >= rB) {
    outerProfile = chainA;
    innerProfile = chainB;
  } else {
    outerProfile = chainB;
    innerProfile = chainA;
  }
}
 
void LBNFMagFieldHorn::WalkVolumeTree(const G4VPhysicalVolume* pv,
                               const G4AffineTransform& parentToGlobal) const
{
  G4AffineTransform placementToParent(pv->GetRotation(), pv->GetTranslation());
  G4AffineTransform thisToGlobal = placementToParent*parentToGlobal;
 
  const G4String& name = pv->GetName();
  G4LogicalVolume* lv = pv->GetLogicalVolume();
  G4bool isLeaf = (lv->GetNoDaughters() == 0);
 
  if (isLeaf) {
    G4bool isIC = (name.find(fInstanceName+kICTag) != std::string::npos);
    G4bool isOC = (name.find(fInstanceName+kOCTag) != std::string::npos);
    if (isIC || isOC) {
      G4VSolid* solid = lv->GetSolid();
      std::vector<RZPoint> innerProfile, outerProfile;
      ExtractProfile(solid, innerProfile, outerProfile);
      if (!innerProfile.empty() || !outerProfile.empty()) {
        VolumeProfile entry{name, thisToGlobal, innerProfile, outerProfile};
        (isIC ? fCollectedIC : fCollectedOC).push_back(entry);
      }
    }
  }
 
  for (G4int i = 0; i < lv->GetNoDaughters(); ++i) {
    WalkVolumeTree(lv->GetDaughter(i), thisToGlobal);
  }
}
 
G4bool LBNFMagFieldHorn::ReduceToZOffset(const G4AffineTransform& pieceToAssembly,
                                  G4double& dz, G4bool& flipped)
{
  G4ThreeVector origin = pieceToAssembly.TransformPoint(G4ThreeVector(0, 0, 0));
  G4ThreeVector zAxis  = pieceToAssembly.TransformAxis(G4ThreeVector(0, 0, 1));
  const G4double tol = 1.0e-6 * CLHEP::mm;
  if (std::abs(origin.x()) > tol || std::abs(origin.y()) > tol) {
    G4cout << "MagField: Warning - piece origin not on shared axis "
           << "(x=" << origin.x() << ", y=" << origin.y()
           << ") - axes may not be coincident." << G4endl;
    return false;
  }
  if (std::abs(std::abs(zAxis.z()) - 1.0) > 1.0e-6) {
    G4cout << "MagField: Warning - piece z-axis not parallel to the "
           << "assembly axis (zAxis=" << zAxis << ")." << G4endl;
    return false;
  }
 
  dz = origin.z();
  flipped = (zAxis.z() < 0.0);
  return true;
}
 
void LBNFMagFieldHorn::MergeGroup(const std::vector<VolumeProfile>& pieces,
				  std::vector<RZPoint>& outInner,
				  std::vector<RZPoint>& outOuter) const
{
  outInner.clear();
  outOuter.clear();
 
  for (const auto& piece : pieces) {
    G4AffineTransform pieceToAssembly = piece.localToGlobal*fGlobalToAssembly;
    G4double dz;
    G4bool flipped;
    if (!ReduceToZOffset(pieceToAssembly, dz, flipped)) {
      G4cout << "MagField: skipping " << piece.physName
             << " - does not reduce to a shared-axis translation."
             << G4endl;
      continue;
    }
    for (const auto& pt : piece.innerProfile) {
      G4double zLocal = flipped ? -pt.z : pt.z;
      outInner.push_back({dz + zLocal, pt.r});
    }
    for (const auto& pt : piece.outerProfile) {
      G4double zLocal = flipped ? -pt.z : pt.z;
      outOuter.push_back({dz + zLocal, pt.r});
    }
  }
 
  std::sort(outInner.begin(), outInner.end(),
            [](const RZPoint& a, const RZPoint& b) { return a.z < b.z; });
  std::sort(outOuter.begin(), outOuter.end(),
            [](const RZPoint& a, const RZPoint& b) { return a.z < b.z; });
}
  
void LBNFMagFieldHorn::CollectBoundaries() const
{
  fCollectedIC.clear();
  fCollectedOC.clear();
 
  G4VPhysicalVolume* world =
      G4TransportationManager::GetTransportationManager()
          ->GetNavigatorForTracking()->GetWorldVolume();
 
  if (!world) {
    G4cout << "MagField: Warning - world volume not available yet; "
           << "CollectBoundaries must be called after geometry construction."
           << G4endl;
    return;
  }
 
  G4AffineTransform identity; // world local frame == global frame
  WalkVolumeTree(world, identity);
 
  if (fCollectedIC.empty() && fCollectedOC.empty()) {
    G4cout << "MagField: Warning - no volumes matching \"" << kICTag
           << "\" or \"" << kOCTag << "\" were found." << G4endl;
    fBoundariesCollected = true;
    return;
  }
 
  // Assembly frame reference: first IC piece if present, else first OC piece.
  fAssemblyToGlobal = !fCollectedIC.empty()
      ? fCollectedIC.front().localToGlobal
      : fCollectedOC.front().localToGlobal;
  fGlobalToAssembly = fAssemblyToGlobal.Inverse();
 
  MergeGroup(fCollectedIC, fICInnerProfile, fICOuterProfile);
  MergeGroup(fCollectedOC, fOCInnerProfile, fOCOuterProfile);
 
  fBoundariesCollected = true;

  std::ostringstream RZout;
  RZout<<fInstanceName<<" RZ points\n";
  RZout<<"ICInner"<<fInstanceName<<" = [";
  for (auto ic : fICInnerProfile) {
    RZout<<"("<<ic.z<<", "<<ic.r<<"), ";
  }
  RZout<<"]\n";
  RZout<<"ICOuter"<<fInstanceName<<" = [";
  for (auto ic : fICOuterProfile) {
    RZout<<"("<<ic.z<<", "<<ic.r<<"), ";
  }
  RZout<<"]\n";
  RZout<<"OCInner"<<fInstanceName<<" = [";
  for (auto ic : fOCInnerProfile) {
    RZout<<"("<<ic.z<<", "<<ic.r<<"), ";
  }
  RZout<<"]\n";
  RZout<<"OCOuter"<<fInstanceName<<" = [";
  for (auto ic : fOCOuterProfile) {
    RZout<<"("<<ic.z<<", "<<ic.r<<"), ";
  }
  RZout<<"]\n";
  LOG_DEBUG<<RZout.str();  
}
 
G4double LBNFMagFieldHorn::InterpAt(const std::vector<RZPoint>& table, G4double z)
{
  if (table.empty()) return 0.0;
  if (z <= table.front().z) return 0;// outside of horn returning 0
  if (z >= table.back().z)  return 0;// outside of horn returning 0
 
  for (std::size_t i = 0; i + 1 < table.size(); ++i) {
    if (z >= table[i].z && z <= table[i + 1].z) {
      G4double t = (z - table[i].z) / (table[i + 1].z - table[i].z);
      return table[i].r + t * (table[i + 1].r - table[i].r);
    }
  }
  return 0.0; 
}


