#include "LBNFGeoTargetHall.hh"
#include "LBNFGeoComponentFactory.hh"
#include "G4Material.hh"
#include "G4Box.hh"
#include "G4LogicalVolume.hh"
#include "G4PVPlacement.hh"

#include <algorithm>
#include <cmath>
#include <map>

// Simplified model of the target shield pile, from the upstream end of the chase to the start
// of the decay pipe volume (the shielding around the decay pipe snout is not part of it).
// Dimensions follow the LBNF Beamline TDR (Table 3.15, Figs. 3.109 and 3.110). Blocks which are
// separated by gaps of about a cm or less are merged, cooling panels are counted as steel, and
// the support structures, module and horn support penetrations are left out.
//
// The hall volume follows the beam, which is pitched down by 101 mrad, while the pile is built
// level. The steel floor, steel walls, concrete and hatch covers are therefore boxes rotated
// about the x axis. The T-blocks above the chase are stepped one by one to follow the beam, so
// these are boxes in the beam frame instead: their inner faces are within about 2 cm of the
// design, while the risers on their outer (top) side are skewed by up to 27 cm.
namespace {
  const G4double m  = CLHEP::m;
  const G4double in = 25.4 * CLHEP::mm;

  const G4double kPitch = 101 * CLHEP::mrad;
  const G4double kCos = std::cos(kPitch);
  const G4double kSin = std::sin(kPitch);
  const G4double kTan = std::tan(kPitch);

  // Half widths of the chase: full, and between the cooling panels which cover the walls
  // from kPanelH0 to kPanelH1
  const G4double kChaseX  = 44 * in;
  const G4double kPanelX  = 39 * in;
  const G4double kPanelH0 = -2.13 * m;
  const G4double kPanelH1 = 20.03 * m;
  // Outer faces of the steel: 72in thick sides up to the downstream end of horn A, 52in after
  const G4double kSteelXUS = kChaseX + 72 * in;
  const G4double kSteelXDS = kChaseX + 52 * in;
  const G4double kSteelStepH = 1.915 * m;
  const G4double kSteelStartH = -7.055 * m;     // upstream end of the chase
  const G4double kEndPlateH = -7.22 * m;        // upstream face of the end plate of the chase
  const G4double kUpstreamSteelH = kEndPlateH - 12 * in;  // upstream face of the steel
  // Nitrogen filled gaps between the steel and the concrete bunker
  const G4double kSideGap = 0.17 * m;
  const G4double kFeetGap = 6 * in;
  const G4double kHallFloorV = 4.66 * m;        // floor of the target hall, top of the concrete bunker
  const G4double kHatchV = 5.648 * m;           // bottom of the hatch covers, top of the battlement
  const G4double kBeamHole = 0.27 * m;          // half size of the openings for the primary beam pipe
  const G4double kToEnd = 1 * CLHEP::km;        // for blocks reaching the downstream end of the hall

  const G4double kSteelStagger    = 0.5 * m;
  const G4double kConcreteStagger = 1.0 * m;

  const G4String kSteel    = "ShieldingSteel";
  const G4String kConcrete = "Concrete";
  const G4String kPoly     = "BoratedPoly";

  // z of the level (real world vertical) plane at h, at height y in the beam frame
  G4double ZAt(G4double h, G4double y) { return h / kCos - y * kTan; }
}

LBNFGeoTargetHall::LBNFGeoTargetHall(const G4String& instanceName)
    : LBNFGeoComponent(instanceName) {
  auto& PR = LBNFParameterRegistry::Instance();
  fEnabled=PR.Register<G4bool>(fInstanceName, "Enabled", "", true);
  // The default transverse size fits the target shield pile. The box has to stay centered on the beam axis.
  fWidth  = PR.Register<G4double>(instanceName, "Width",  "m",  12.2 * CLHEP::m);
  fHeight = PR.Register<G4double>(instanceName, "Height", "m",  17.2 * CLHEP::m);
  fLength = PR.Register<G4double>(instanceName, "Length", "m", 22.22 * CLHEP::m); // actual box is twice as long, this should be distance to beginning of decay pipe volume
  fShieldingEnabled = PR.Register<G4bool>(instanceName, "ShieldingEnabled", "", true);
}

void LBNFGeoTargetHall::Construct(G4LogicalVolume* motherLV) {
  auto& PR = LBNFParameterRegistry::Instance();

  auto solid = new G4Box(fInstanceName+"Solid", fWidth/2., fHeight/2., fLength); // box twice as long so it is centered at z=0
  fTopLV = new G4LogicalVolume(solid, G4Material::GetMaterial("Air"), fInstanceName);
  G4ThreeVector topPos(0, 0, 0); 
  G4RotationMatrix* topRot=new G4RotationMatrix();
  G4Transform3D nominalPos(*topRot, topPos);
  new G4PVPlacement(nominalPos, fTopLV,
		    fInstanceName, motherLV, false, 0, true);

  // Target hall placed in world volume which is aligned, so no need to look up its alignment 
  PR.Register<G4Transform3D>(fInstanceName,"Global2Local","",nominalPos);

  if (fShieldingEnabled) ConstructShielding();
}

void LBNFGeoTargetHall::ConstructShielding() {
  fShieldBlocks.clear();
  AddTBlocks();
  AddSteelPile();
  AddUpstreamEnd();
  AddConcreteBunker();
  AddHatchCovers();

  // The shielding has to fit in the hall
  G4double maxX = 0, maxY = 0, maxZ = 0;
  for (const auto& block : fShieldBlocks) {
    for (G4int corner = 0; corner < 8; ++corner) {
      const G4Point3D point = block.transform *
	G4Point3D((corner & 1 ? 1 : -1) * block.halfSize.x(),
		  (corner & 2 ? 1 : -1) * block.halfSize.y(),
		  (corner & 4 ? 1 : -1) * block.halfSize.z());
      maxX = std::max(maxX, std::abs(point.x()));
      maxY = std::max(maxY, std::abs(point.y()));
      maxZ = std::max(maxZ, std::abs(point.z()));
    }
  }
  const G4double tolerance = 1e-6 * CLHEP::mm;
  if (maxX > fWidth/2 + tolerance || maxY > fHeight/2 + tolerance || maxZ > fLength + tolerance) {
    G4Exception("LBNFGeoTargetHall::ConstructShielding", " ", FatalException,
		("The target hall shielding does not fit in " + fInstanceName + ". It needs Width > " +
		 std::to_string(2 * maxX / m) + " m, Height > " + std::to_string(2 * maxY / m) +
		 " m and Length > " + std::to_string(maxZ / m) + " m. Otherwise set " +
		 fInstanceName + " ShieldingEnabled to false.").c_str());
  }

  std::map<G4String, G4int> nPlaced;
  for (const auto& block : fShieldBlocks) {
    const G4int copyNo = nPlaced[block.group]++;
    const G4String name = fInstanceName + block.group + "_" + std::to_string(copyNo);
    auto solid = new G4Box(name + "Solid", block.halfSize.x(), block.halfSize.y(), block.halfSize.z());
    auto logical = new G4LogicalVolume(solid, G4Material::GetMaterial(block.material), name);
    new G4PVPlacement(block.transform, logical, name, fTopLV, false, copyNo, true);
  }
  LOG_INFO << "Built the shielding of " << fInstanceName << " out of " << fShieldBlocks.size()
	   << " blocks, which extend to |x| = " << maxX / m << " m and |y| = " << maxY / m << " m.";
}

void LBNFGeoTargetHall::AddTBlocks() {
  // Start of the block (h, at the level of the chase ceiling), height of the chase ceiling
  // straight above the beam axis, and block thickness. Wide blocks span the full chase, the
  // other ones fit between the walls which are thicker by the cooling panels.
  struct TBlock { G4double h0, ceiling, thickness; G4bool wide; };
  // The wide blocks end where their top reaches the upstream end of the cooling panels
  const G4double wideEndH = kPanelH0 - 92.5 * in * kSin * kCos;
  const std::vector<TBlock> blocks = {
    {kSteelStartH, 1.080 * m, 92.5 * in, true },  // upstream of and above the baffle
    {wideEndH,   1.080 * m,  92.5 * in, false},
    {-2.225 * m, 1.121 * m,  92.5 * in, false},
    {-1.640 * m, 1.180 * m,  92.5 * in, false},
    {-1.056 * m, 1.061 * m,  92.5 * in, false},
    {-0.730 * m, 1.075 * m, 106.5 * in, false},  // horn A
    { 1.915 * m, 1.012 * m, 116.5 * in, false},  // between horns A and B
    { 2.296 * m, 0.945 * m, 116.5 * in, false},
    { 3.169 * m, 1.021 * m, 116.5 * in, false},
    { 3.577 * m, 1.075 * m, 106.5 * in, false},  // horn B
    { 7.040 * m, 1.000 * m, 106.5 * in, false},
    {14.630 * m, 0.927 * m, 116.5 * in, false},
    {15.240 * m, 1.000 * m, 106.5 * in, false},
    {16.380 * m, 1.075 * m, 106.5 * in, false},  // horn C
    {19.300 * m, 1.000 * m, 106.5 * in, false},
    {kPanelH1,   1.000 * m, 106.5 * in, true },
    {20.610 * m, 1.111 * m, 106.5 * in, true },
    {21.180 * m, 1.169 * m, 106.5 * in, true },
    {21.750 * m, 1.228 * m, 106.5 * in, true },  // continues to the end of the hall
  };

  for (size_t i = 0; i < blocks.size(); ++i) {
    const auto& block = blocks[i];
    const G4double yCeiling = block.ceiling * kCos;
    const G4double yPrevious = (i > 0 ? blocks[i-1].ceiling : block.ceiling) * kCos;
    const G4double z0 = ZAt(block.h0, 0.5 * (yPrevious + yCeiling));
    G4double z1 = fLength;
    if (i + 1 < blocks.size())
      z1 = std::min(z1, ZAt(blocks[i+1].h0, 0.5 * (yCeiling + blocks[i+1].ceiling * kCos)));
    if (z1 <= z0) continue;
    const G4double halfWidth = block.wide ? kChaseX : kPanelX;
    AddBeamBox("ShieldTBlock", kSteel, -halfWidth, halfWidth,
	       yCeiling, yCeiling + block.thickness * kCos, z0, z1);
  }
}

void LBNFGeoTargetHall::AddSteelPile() {
  // Steel under the chase, over the full width of the pile. Its top is the floor of the chase.
  struct Slab { G4double h0, h1, xOut, vBottom, vTop; };
  const std::vector<Slab> floor = {
    {kSteelStartH, -0.660 * m, kSteelXUS, -3.606 * m, -1.718 * m},
    {-0.660 * m,    1.190 * m, kSteelXUS, -4.225 * m, -1.718 * m},
    { 1.190 * m,  kSteelStepH, kSteelXUS, -4.225 * m, -2.338 * m},
    {kSteelStepH,   5.480 * m, kSteelXDS, -4.225 * m, -2.338 * m},
    { 5.480 * m,    7.345 * m, kSteelXDS, -4.845 * m, -2.338 * m},
    { 7.345 * m,   11.630 * m, kSteelXDS, -4.845 * m, -2.958 * m},
    {11.630 * m,   13.490 * m, kSteelXDS, -5.310 * m, -2.958 * m},
    {13.490 * m,     kPanelH1, kSteelXDS, -5.310 * m, -3.563 * m},
    {kPanelH1,         kToEnd, kSteelXDS, -5.310 * m, -3.915 * m},
  };
  for (const auto& slab : floor)
    AddLevelBox("ShieldSteelFloor", kSteel, -slab.xOut, slab.xOut, slab.h0, slab.h1,
		slab.vBottom, slab.vTop, kSteelStagger);

  // Steel on both sides of the chase and of the T-blocks, standing on the floor steel.
  // The tops of the columns follow the tops of the T-blocks.
  struct Column { G4double h0, h1, xIn, xOut, vBottom, vTop; };
  const std::vector<Column> walls = {
    {kSteelStartH, -5.000 * m, kChaseX, kSteelXUS, -1.718 * m, 4.040 * m},
    {-5.000 * m,     kPanelH0, kChaseX, kSteelXUS, -1.718 * m, 3.791 * m},
    {kPanelH0,     -0.730 * m, kPanelX, kSteelXUS, -1.718 * m, 3.600 * m},
    {-0.730 * m,    1.190 * m, kPanelX, kSteelXUS, -1.718 * m, 3.757 * m},
    { 1.190 * m,  kSteelStepH, kPanelX, kSteelXUS, -2.338 * m, 3.623 * m},
    {kSteelStepH,   3.577 * m, kPanelX, kSteelXDS, -2.338 * m, 3.672 * m},
    { 3.577 * m,    5.400 * m, kPanelX, kSteelXDS, -2.338 * m, 3.325 * m},
    { 5.400 * m,    7.345 * m, kPanelX, kSteelXDS, -2.338 * m, 3.134 * m},
    { 7.345 * m,    9.400 * m, kPanelX, kSteelXDS, -2.958 * m, 2.856 * m},
    { 9.400 * m,   11.450 * m, kPanelX, kSteelXDS, -2.958 * m, 2.648 * m},
    {11.450 * m,   13.490 * m, kPanelX, kSteelXDS, -2.958 * m, 2.441 * m},
    {13.490 * m,   15.700 * m, kPanelX, kSteelXDS, -3.563 * m, 2.225 * m},
    {15.700 * m,   17.850 * m, kPanelX, kSteelXDS, -3.563 * m, 2.040 * m},
    {17.850 * m,     kPanelH1, kPanelX, kSteelXDS, -3.563 * m, 1.860 * m},
    {kPanelH1,         kToEnd, kChaseX, kSteelXDS, -3.915 * m, 1.700 * m},
  };
  for (const auto& column : walls) {
    for (G4int side : {-1, 1}) {
      AddLevelBox("ShieldSteelWall", kSteel,
		  side > 0 ? column.xIn : -column.xOut, side > 0 ? column.xOut : -column.xIn,
		  column.h0, column.h1, column.vBottom, column.vTop, kSteelStagger);
    }
  }
}

void LBNFGeoTargetHall::AddUpstreamEnd() {
  // End plate of the chase, with the 12in thick steel slab upstream of it
  const G4double vBottom = -3.606 * m - kFeetGap;
  const G4double vSlab0 = -1.85 * m, vSlab1 = 3.67 * m;
  AddLevelBox("ShieldSteelUpstream", kSteel, -kSteelXUS, kSteelXUS,
	      kEndPlateH, kSteelStartH, vBottom, vSlab0, kSteelStagger);
  AddLevelBoxWithBeamHole("ShieldSteelUpstream", kSteel, -kSteelXUS, kSteelXUS,
			  kUpstreamSteelH, kSteelStartH, vSlab0, vSlab1);
  AddLevelBox("ShieldSteelUpstream", kSteel, -kSteelXUS, kSteelXUS,
	      kEndPlateH, kSteelStartH, vSlab1, 4.64 * m, kSteelStagger);
  // 120in thick concrete wall
  AddLevelBoxWithBeamHole("ShieldConcreteUpstream", kConcrete,
			  -(kSteelXUS + kSideGap + 40 * in), kSteelXUS + kSideGap + 96 * in,
			  kUpstreamSteelH - 120 * in, kUpstreamSteelH,
			  vBottom - 40 * in, kHallFloorV);
}

void LBNFGeoTargetHall::AddConcreteBunker() {
  const G4double xInUS = kSteelXUS + kSideGap;
  const G4double xInDS = kSteelXDS + kSideGap;

  // 40in thick floor, under the steel
  struct Slab { G4double h0, h1, xIn, vTop; };
  const std::vector<Slab> floor = {
    {kUpstreamSteelH, -0.660 * m, xInUS, -3.606 * m - kFeetGap},
    {-0.660 * m,     kSteelStepH, xInUS, -4.225 * m - kFeetGap},
    {kSteelStepH,      5.480 * m, xInDS, -4.225 * m - kFeetGap},
    { 5.480 * m,      11.630 * m, xInDS, -4.845 * m - kFeetGap},
    {11.630 * m,          kToEnd, xInDS, -5.310 * m - kFeetGap},
  };
  for (const auto& slab : floor)
    AddLevelBox("ShieldConcreteFloor", kConcrete, -slab.xIn, slab.xIn, slab.h0, slab.h1,
		slab.vTop - 40 * in, slab.vTop, kConcreteStagger);

  // Walls, from the bottom of the concrete floor up to the floor of the target hall.
  // Thicknesses are given for beam left (+x) and beam right (-x).
  struct Wall { G4double h0, h1, xIn, left, right, vBottom; };
  const std::vector<Wall> walls = {
    {kUpstreamSteelH, -0.660 * m, xInUS,  96 * in,  40 * in, -3.606 * m - kFeetGap - 40 * in},
    {-0.660 * m,     kSteelStepH, xInUS,  85 * in, 112 * in, -4.225 * m - kFeetGap - 40 * in},
    {kSteelStepH,      5.480 * m, xInDS, 112 * in, 112 * in, -4.225 * m - kFeetGap - 40 * in},
    { 5.480 * m,      11.630 * m, xInDS, 112 * in, 112 * in, -4.845 * m - kFeetGap - 40 * in},
    {11.630 * m,      16.380 * m, xInDS, 112 * in, 112 * in, -5.310 * m - kFeetGap - 40 * in},
    {16.380 * m,          kToEnd, xInDS,  85 * in,  40 * in, -5.310 * m - kFeetGap - 40 * in},
  };
  for (const auto& wall : walls) {
    AddLevelBox("ShieldConcreteWall", kConcrete, wall.xIn, wall.xIn + wall.left,
		wall.h0, wall.h1, wall.vBottom, kHallFloorV, kConcreteStagger);
    AddLevelBox("ShieldConcreteWall", kConcrete, -wall.xIn - wall.right, -wall.xIn,
		wall.h0, wall.h1, wall.vBottom, kHallFloorV, kConcreteStagger);
  }
}

void LBNFGeoTargetHall::AddHatchCovers() {
  // The hatch covers continue over the decay pipe snout, so here they reach the end of the hall
  const G4double h0 = -7.70 * m;
  const G4double xOut = 4.0 * m;
  const G4double vSteel = kHatchV;
  const G4double vPoly  = vSteel + 18 * in;
  AddLevelBox("ShieldHatchCover", kSteel, -xOut, xOut, h0, kToEnd, vSteel, vPoly, kSteelStagger);
  AddLevelBox("ShieldHatchPoly",  kPoly,  -xOut, xOut, h0, kToEnd, vPoly, vPoly + 6 * in, kSteelStagger);

  // Battlement: 18in thick steel around the opening in the floor of the target hall, which
  // carries the hatch covers
  const G4double xIn = xOut - 18 * in;
  for (G4int side : {-1, 1})
    AddLevelBox("ShieldBattlement", kSteel, side > 0 ? xIn : -xOut, side > 0 ? xOut : -xIn,
		h0, kToEnd, kHallFloorV, vSteel, kSteelStagger);
  AddLevelBox("ShieldBattlement", kSteel, -xIn, xIn, h0, h0 + 18 * in, kHallFloorV, vSteel, kSteelStagger);
}

void LBNFGeoTargetHall::AddBeamBox(const G4String& group, const G4String& material,
				   G4double x0, G4double x1, G4double y0, G4double y1,
				   G4double z0, G4double z1) {
  fShieldBlocks.push_back({group, material,
			   G4ThreeVector(0.5 * (x1 - x0), 0.5 * (y1 - y0), 0.5 * (z1 - z0)),
			   G4Transform3D(G4RotationMatrix(),
					 G4ThreeVector(0.5 * (x0 + x1), 0.5 * (y0 + y1), 0.5 * (z0 + z1)))});
}

void LBNFGeoTargetHall::AddLevelBox(const G4String& group, const G4String& material,
				    G4double x0, G4double x1, G4double h0, G4double h1,
				    G4double v0, G4double v1, G4double staggerStep) {
  // Level boxes are pitched up by kPitch with respect to the beam
  G4RotationMatrix rotation;
  rotation.rotateX(-kPitch);
  auto add = [&](G4double ha, G4double hb, G4double va, G4double vb) {
    if (hb - ha < 1 * CLHEP::mm) return;
    const G4double h = 0.5 * (ha + hb), v = 0.5 * (va + vb);
    fShieldBlocks.push_back({group, material,
			     G4ThreeVector(0.5 * (x1 - x0), 0.5 * (vb - va), 0.5 * (hb - ha)),
			     G4Transform3D(rotation, G4ThreeVector(0.5 * (x0 + x1),
								   h * kSin + v * kCos,
								   h * kCos - v * kSin))});
  };
  // How far downstream a box with its bottom at v can go before it crosses the end of the hall
  auto hEnd = [this](G4double v) { return (fLength + v * kSin) / kCos; };

  const G4double hCut = std::max(h0, std::min(h1, hEnd(v0)));
  add(h0, hCut, v0, v1);
  if (hCut >= h1) return;
  const G4int nLayers = std::max(1, G4int(std::ceil((v1 - v0) / staggerStep - 1e-9)));
  const G4double dv = (v1 - v0) / nLayers;
  for (G4int layer = 1; layer < nLayers; ++layer) {
    const G4double va = v0 + layer * dv;
    add(hCut, std::min(h1, hEnd(va)), va, va + dv);
  }
}

void LBNFGeoTargetHall::AddLevelBoxWithBeamHole(const G4String& group, const G4String& material,
						G4double x0, G4double x1, G4double h0, G4double h1,
						G4double v0, G4double v1) {
  // The beam axis is at v = -h * tan(pitch)
  const G4double va = -h1 * kTan - kBeamHole;
  const G4double vb = -h0 * kTan + kBeamHole;
  const G4double step = v1 - v0;
  AddLevelBox(group, material, x0, x1, h0, h1, v0, va, step);
  AddLevelBox(group, material, x0, x1, h0, h1, vb, v1, step);
  AddLevelBox(group, material, x0, -kBeamHole, h0, h1, va, vb, step);
  AddLevelBox(group, material, kBeamHole, x1, h0, h1, va, vb, step);
}
 
// Makes this builder selectable from a macro as /LBNF/geo/addComponent TargetHall TargetHall
REGISTER_GEOMETRY_COMPONENT(LBNFGeoTargetHall, "TargetHall")
