#include "LBNFMagFieldStripline.hh"
#include "LBNFParameterRegistry.hh"
#include "LBNFLogger.hh"
#include "G4TransportationManager.hh"
#include <cmath>
#include "TFile.h"
#include "TTree.h"

LBNFMagFieldStripline::LBNFMagFieldStripline(G4String instancename)
  : fInstanceName(instancename),
    fIsFirst(false),
    fCurrentSign(1.0),
    fMaxR(0.0),
    fL(0.0),
    fZ0(0.0),
    fThick(0.0),
    fOuterWidth(0.0),    
    fZMin(0.0),
    fZMax(0.0),
    fZ1Min(0.0),
    fZ1Max(0.0),
    fZ2Min(0.0),
    fZ2Max(0.0),
    fInvSqrtTwo(1.0/sqrt(2.0)),
    fCorners(),
    fCornersXY(),
    fLines(),
    fN(0),
    fUpperClock(G4ThreeVector(fInvSqrtTwo, -fInvSqrtTwo, 0.0)),
    fUpperAnticlock(G4ThreeVector(-fInvSqrtTwo, fInvSqrtTwo, 0.0)),
    fLowerClock(G4ThreeVector(-fInvSqrtTwo, -fInvSqrtTwo, 0.0)),
    fLowerAnticlock(G4ThreeVector(fInvSqrtTwo, fInvSqrtTwo, 0.0)),
    fAlongZ(G4ThreeVector(0.0, 0.0, 1.0)),
    fAlongNegZ(G4ThreeVector(0.0, 0.0, -1.0)),
    fUpperClockNegZ(G4ThreeVector(0.5, -0.5, -fInvSqrtTwo)),
    fLowerClockNegZ(G4ThreeVector(-0.5, -0.5, -fInvSqrtTwo))
{
  auto& PR=LBNFParameterRegistry::Instance();
  G4Transform3D misTrans=PR.GetValue<G4Transform3D>(fInstanceName,"MisalignTransform");
  fToLocal=G4AffineTransform(misTrans.getRotation(),misTrans.getTranslation());    

  fDownstream=PR.GetValue<G4bool>(fInstanceName,"IsDownstream");
  fCurrent=PR.GetValue<G4double>("Horn","Current");
  LOG_INFO<<"Horn current set to "<<fCurrent/CLHEP::ampere/1000.<<" kA";

  // Check if we need to reverse the current direction
  if (fCurrent < 0.0) {fCurrentSign = -1.0;}

  //looks like that is the start of Horn volume
  G4double zStart=PR.GetValue<G4double>(PR.GetValue<G4String>(fInstanceName,"HornName"),"ZStartEngStripL");
  G4Transform3D g2l=PR.GetValue<G4Transform3D>(PR.GetValue<G4String>(fInstanceName,"HornName"),"Global2Local");
  G4cout <<"my guess at glob "<<g2l.getTranslation()<<G4endl;
  fMaxR = PR.GetValue<G4double>(fInstanceName,"MaxR"); // container volume radius
  fL = PR.GetValue<G4double>(fInstanceName,"Length"); // container volume length
  fThick = PR.GetValue<G4double>(fInstanceName,"Thickness"); // common stripline thickness
  // xy width of 45 deg plates directly connected to OC
  fOuterWidth = PR.GetValue<G4double>(fInstanceName,"OuterWidth");
  G4double mvLength=PR.GetValue<G4double>(fInstanceName,"MotherVolumeLength"); //I think this is containerInfo->fParams[2]
  if (fDownstream) {
    G4cout<<"zStart = " <<zStart/CLHEP::cm<<" cm, mvLength = "<<mvLength/CLHEP::cm<<" cm"<<G4endl;
    fZ0 = g2l.getTranslation()[2]+ zStart; // start z in global coords
    fZMin = fZ0;
    fZMax = fZ0 + fL;
    
    // z start of stripline connected to outer conductor
    fZ1Min = fThick + fZ0; // add stripline thickness
    // z start of most of the common stripline volumes
    fZ1Max = fZ1Min + PR.GetValue<G4double>(fInstanceName,"ConnALength"); // adds connALength
    fZ2Min = fZ1Max;
    // z end of the common stripline volumes
    fZ2Max = fZ2Min + PR.GetValue<G4double>(fInstanceName,"ConnBLength"); // adds connBLength
    
  } else {
    // Upstream, so we need to subtract lengths as we go to more negative z
    fZ0 = g2l.getTranslation()[2] + zStart; // start z in global coords
    
    fZMin = fZ0 - fL;
    fZMax = fZ0;
    
    // z start of stripline connected to outer conductor
    fZ1Max = fZ0 - fThick;
    // z start of most of the common stripline volumes
    fZ1Min = fZ1Max - PR.GetValue<G4double>(fInstanceName,"ConnALength"); // subtract connALength
    fZ2Max = fZ1Min;
    // z end of the common stripline volumes
    fZ2Min = fZ2Max - PR.GetValue<G4double>(fInstanceName,"ConnBLength"); // subtract connBLength
  }
		 
  std::cout << "Stripline field boundary: maxR = " << fMaxR/CLHEP::cm << " cm, L = "
	    << fL/CLHEP::cm << " cm, global z0 = " << fZ0/CLHEP::cm << " cm" << std::endl;
  std::cout << "Stripline thickness = " << fThick << " mm, fZ1Min = " << fZ1Min/CLHEP::cm
	    << " cm, fZ1Max = " << fZ1Max/CLHEP::cm << " cm, fZ2Min = " << fZ2Min/CLHEP::cm
	    << " cm, fZ2Max = " << fZ2Max/CLHEP::cm << " cm, xy width of 45 deg plates next to OC = "
	    << fOuterWidth/CLHEP::cm << std::endl;

  //G4LogicalVolume* striplineContainer = containerInfo->fCurrent;

  // Corner points
  fCorners = PR.GetValue<std::vector<G4ThreeVector> >(fInstanceName,"Corners");
  int nCorners = fCorners.size();
  // Corners stored as xy points only
  fCornersXY.reserve(nCorners);
    
  // Construct boundary lines from the corners, as well as 4 extra lines for special checks
  fLines.reserve(nCorners+4);
    
  for (int i = 0; i < nCorners; i++) {
	
    int j = i;
    int k = i+1;
    // Last line joins last point with first one
    if (i == fN-1) {j = i; k = 0;}
	
    const G4ThreeVector c1 = fCorners[j];
    const G4ThreeVector c2 = fCorners[k];
    // x and y are in mm
    const G4TwoVector t1(c1.x(), c1.y());
    const G4TwoVector t2(c2.x(), c2.y());
    LineEqn line(t1, t2);
    fLines.push_back(line);
    //std::cout<<"Line "<<i<<": a = "<<line.fA<<", b = "<<line.fB<<", c = "<<line.fC
    //	   <<", c1 = ("<<c1.x()<<","<<c1.y()<<"), c2 = ("<<c2.x()<<","<<c2.y()<<")"<<std::endl;

    // Add c1 point to the internal vector of corners in the xy plane
    fCornersXY.push_back(t1);
	
  }

  // Add two lines that define the interfaces where the 45 degree starting
  // sections bend and join the vertical one, above and below y = 0, near x = 50 cm
  for (int i = 0; i < 2; i++) {
    int j = 10 - 4*i; // point index 10 or 6
    int k = j + 3;    // point index 13 or 9
    const G4ThreeVector c1 = fCorners[j];
    const G4ThreeVector c2 = fCorners[k];
    const G4TwoVector t1(c1.x(), c1.y());
    const G4TwoVector t2(c2.x(), c2.y());
    LineEqn line(t1, t2);
    fLines.push_back(line);
    //std::cout<<"Line "<<i+nCorners<<": a = "<<line.fA<<", b = "<<line.fB<<", c = "<<line.fC
    //	   <<", c1 = ("<<c1.x()<<","<<c1.y()<<"), c2 = ("<<c2.x()<<","<<c2.y()<<")"<<std::endl;
  }

  // Finally add two lines that define the lower 45 deg boundary for the plates that
  // directly connect to the outer conductor flange. These extend at lower z values than
  // the rest of the stripline structure, and we need a high field inside this region
  const double displace = fOuterWidth*fInvSqrtTwo;
    
  for (int i = 0; i < 2; i++) {
    int j = 11 - 4*i; // point index 11 or 7
    int k = j+1;      // point index 12 or 8
    const double dySign = i == 0 ? -1.0 : 1.0;
    const G4ThreeVector c1 = fCorners[j];
    const G4ThreeVector c2 = fCorners[k];
    const G4TwoVector t1(c1.x()+displace, c1.y()+dySign*displace);
    const G4TwoVector t2(c2.x()+displace, c2.y()+dySign*displace);
    LineEqn line(t1, t2);
    fLines.push_back(line);
    //std::cout<<"Line "<<i+nCorners+2<<": a = "<<line.fA<<", b = "<<line.fB<<", c = "<<line.fC
    //	   <<", t1 = ("<<t1.x()<<","<<t1.y()<<"), t2 = ("<<t2.x()<<","<<t2.y()<<")"<<std::endl;
  }

  fN = fLines.size();
}

LBNFMagFieldStripline::~LBNFMagFieldStripline() = default;

void LBNFMagFieldStripline::GetFieldValue(const G4double point[4], G4double* BField) const {  
  for (int i = 0; i < 3; i++) {BField[i] = 0.0;}

  // x, y, z coordinates (mm)
  const double x = point[0];
  const double y = point[1];
  const double z = point[2];
  const double r = sqrt(x*x + y*y);

  // To obtain the stripline field, we first find out which region in the xy plane the
  // global point is located and whether it is inside a high or low field region. We then
  // assume the stripline field is perpendicular to the current direction along the plates.
  // For the 45 deg surfaces emanating from the outer conductor, the current is along
  // the (pos or neg) z beam direction and so the field is parallel to the xy lines.    
  // Here, we use an anticlockwise xy direction inside the high field stripline volumes and
  // a clockwise xy direction for the returning low field regions in the surrounding air.
  // For the remaining plates, the current is perpendicular to the z axis and so
  // the field will only be along the z axis. In these regions, we take the field to be
  // along the +z (-z) direction inside the high (low) field areas
   
  // Use symmetry about the x = 0 axis
  const G4TwoVector xyPos(fabs(x), y);
  int region(0);
  double dist(0.0);
  // Directional cosines for the field, assuming |x| symmetry for now, corrected later
  // Bx = B*cosx, By = B*cosy, Bz = B*cosz; defaults to -z direction
  G4ThreeVector dirCos(0.0, 0.0, -1.0);
 
  //std::cout<<"Point ("<<x<<", "<<y<<", "<<z<<")"<<std::endl;

  // Find the region in the xy plane for the global point.
  // First check if it is inside the stripline volume z boundary
  if (z >= fZMin && z <= fZMax && r <= fMaxR) {

    // Check z is within the common limits
    if (z >= fZ2Min && z <= fZ2Max) {
      // Most of the stripline regions
      //std::cout<<"Main region: z = "<<z<<"; "<<fZ2<<", "<<fZ3<<std::endl;
      region = findFieldRegion(xyPos, dist, dirCos);
	    
    } else if (z >= fZ1Min && z <= fZ1Max) {
      // The 45 deg striplines connected to the outer conductor
      //std::cout<<"Other region: z = "<<z<<"; "<<fZ1<<", "<<fZ2<<std::endl;
      region = findOCFieldRegion(xyPos, dist, dirCos);

    }
  }

  // Set B field magnitude depending on which region the point is located
  double B(0.0);
  if (region > 0) {

    // Positive region => high field
    B = 0.20;
    // Near stripline surfaces
    if (dist <= fThick) {B = 0.04;}

  } else if (region < 0) {

    // Negative air regions with low field. Use B = 0.04 T [d/(r+d)]^2 for a dipole field
    // (neighbouring antiparallel surface currents), where d is the stripline thickness and
    // r is the perpendicular distance to the nearest surface; B = 0.04 T when r = 0
    const double ratio(fThick/(dist+fThick));
    B = 0.04*ratio*ratio;
  }

  // Modify directional cosines for x < 0
  if (x < 0.0) {
    if (y > 0.0) {
      // Rotate 90 degrees anticlockwise in xy
      dirCos.rotateZ(0.5*M_PI);
    } else {
      // Rotate 90 degrees clockwise in xy
      dirCos.rotateZ(-0.5*M_PI);
    }
  }

  // Set the field components (tesla)
  const double BValue = B*fCurrentSign*CLHEP::tesla;
  BField[0] = dirCos.x()*BValue;
  BField[1] = dirCos.y()*BValue;
  BField[2] = dirCos.z()*BValue;

  //std::cout<<"Field = "<<BField[0]<<", "<<BField[1]<<", "<<BField[2]<<std::endl;
    
  
  /*
    G4ThreeVector globalField = globalToLocal.Inverse().TransformAxis(localField);

    field[0] = globalField.x();
    field[1] = globalField.y();
    field[2] = globalField.z();
  */
}

int LBNFMagFieldStripline::findOCFieldRegion(const G4TwoVector& xy, double& dist,
					      G4ThreeVector& dirCos) const {
  // Initialise region to zero; +ve = high field, -ve = low field
  int region(0);
  // Initialise distance from nearest line to zero
  dist = 0.0;

  // Expecting to find the correct number of lines!
  if (fN < 21) {return region;}

  // Compare different line combinations    
  if (fLines[10].isAboveOrRight(xy) && !fLines[11].isAboveOrRight(xy) &&
      !fLines[12].isAboveOrRight(xy) && fLines[20].isAboveOrRight(xy)) {
    // Upper 45 degree line connected to outer conductor flange
    dist = shortestDist(fLines[10].perpDist(xy), fLines[11].perpDist(xy));
    const double dist2 = shortestDist(fLines[12].perpDist(xy), fLines[20].perpDist(xy));
    if (dist2 < dist) {dist = dist2;}
    // High field going anticlockwise in the upper quadrant
    region = 19;
    dirCos = fUpperAnticlock;

  } else if (fLines[6].isAboveOrRight(xy) && fLines[7].isAboveOrRight(xy) &&
	     !fLines[8].isAboveOrRight(xy) && !fLines[21].isAboveOrRight(xy)) {
    // Lower 45 degree line connected to outer conductor flange
    dist = shortestDist(fLines[6].perpDist(xy), fLines[7].perpDist(xy));
    const double dist2 = shortestDist(fLines[8].perpDist(xy), fLines[21].perpDist(xy));
    if (dist2 < dist) {dist = dist2;}	
    // High field going anticlockwise in the lower quadrant
    region = 20;
    dirCos = fLowerAnticlock;

  } else if (fLines[11].isAboveOrRight(xy)) {
    // Upper y > 0 air boundary above 45 deg plane. Calculate closest
    // distance from either the 45 plane or from its two corners
    if (fLines[10].isAboveOrRight(xy) && !fLines[12].isAboveOrRight(xy)) {
      dist = fLines[11].perpDist(xy);
    } else {
      dist = shortestDist(fLines[11].distFromLinePoint1(xy),
			  fLines[11].distFromLinePoint2(xy));
    }
    // Low field going clockwise in the upper quadrant
    region = -21;
    dirCos = fUpperClock;

  } else if (!fLines[11].isAboveOrRight(xy) &&
	     fLines[20].isAboveOrRight(xy) && xy.y() > 0.0 &&
	     (!fLines[10].isAboveOrRight(xy) || fLines[12].isAboveOrRight(xy)) ) {
    // Air region between the boundaries of the upper 45 deg plane, y > 0
    dist = shortestDist(fLines[10].perpDist(xy), fLines[12].perpDist(xy));
    region = -22;
    // Low field going clockwise in the upper quadrant
    dirCos = fUpperClock;

  } else if (!fLines[20].isAboveOrRight(xy) && fLines[21].isAboveOrRight(xy)) {
    // Air region within the 45 deg boundaries above and below the y axis.
    // Calculate closest distance from both 45 planes and their corners
    if (xy.y() > 0.0) {
      if (fLines[10].isAboveOrRight(xy) && !fLines[12].isAboveOrRight(xy)) {
	dist = fLines[20].perpDist(xy);
      } else {
	dist = shortestDist(fLines[20].distFromLinePoint1(xy),
			    fLines[20].distFromLinePoint2(xy));
      }
      dirCos = fUpperClock;
    } else {
      // y < 0
      if (fLines[6].isAboveOrRight(xy) && !fLines[8].isAboveOrRight(xy)) {
	dist = fLines[21].perpDist(xy);
      } else {
	dist = shortestDist(fLines[21].distFromLinePoint1(xy),
			    fLines[21].distFromLinePoint2(xy));
      }
      dirCos = fLowerClock;
    }
    region = -23;

  } else if (fLines[7].isAboveOrRight(xy) &&
	     !fLines[21].isAboveOrRight(xy) && xy.y() < 0.0 &&
	     (!fLines[6].isAboveOrRight(xy) || fLines[8].isAboveOrRight(xy)) ) {
    // Air region between the boundaries of the lower 45 deg plane
    dist = shortestDist(fLines[6].perpDist(xy), fLines[8].perpDist(xy));
    region = -24;
    // Low field going clockwise
    dirCos = fLowerClock;

  } else if (!fLines[7].isAboveOrRight(xy)) {
    // Air region below the lower quadrant of the 45 deg plane
    dist = shortestDist(fLines[7].distFromLinePoint1(xy),
			fLines[7].distFromLinePoint2(xy));
    region = -25;
    // Low field going clockwise
    dirCos = fLowerClock;

  }

  return region;
    
}

int LBNFMagFieldStripline::findFieldRegion(const G4TwoVector& xy, double& dist,
						 G4ThreeVector& dirCos) const {

  // Initialise region to zero; +ve = high field, -ve = low field
  int region(0);
  // Initialise distance from nearest line to zero
  dist = 0.0;
  // Initialise directional cosine to be -z for most of the air regions
  dirCos = fAlongNegZ;

  // Expecting to find the correct number of lines!
  if (fN < 19) {return region;}

  // Check different line combinations within their own single if statement. This will be slightly
  // inefficient, since function calls will be repeated, but avoids complicated nested logic.
  // To speed this up, the conditional statements are essentially ordered along increasing |x|

  if (!fLines[1].isAboveOrRight(xy) && !fLines[16].isAboveOrRight(xy)) {
    // x < 10, y < 55 air region
    // Check if we are near the corners associated with the "bracket ]" striplines, which
    // will contribute more to the field instead of the top line (numbered 16).
    // Check if we are below line 12, the tip of the 45 deg section (normal pointing to the top)
    if (!fLines[11].isAboveOrRight(xy)) {
      // corners 8, 9 and 11, 12
      dist = shortestDist(distance(xy, fCornersXY[8]), distance(xy, fCornersXY[9]));
      const double dist2 = shortestDist(distance(xy, fCornersXY[11]), distance(xy, fCornersXY[12]));
      if (dist2 < dist) {dist = dist2;}
      // Change field directional sense if we are above or below y = 0
      if (xy.y() > 0.0) {
	dirCos = fUpperClock;
      } else {
	dirCos = fLowerClock;
      }
    } else {
      // Distance from the top stripline 16
      dist = fLines[16].perpDist(xy);
      // Direction = clockwise + negative z owing to the top line
      dirCos = fUpperClockNegZ;
    }
    region = -1;

  } else if (!fLines[0].isAboveOrRight(xy) && !fLines[1].isAboveOrRight(xy) &&
	     fLines[16].isAboveOrRight(xy)) {
    // x < 10, 55 < y < 80 high field
    dist = shortestDist(fLines[0].perpDist(xy), fLines[16].perpDist(xy));
    // Check if we are near the vertical boundary at x ~ 10 cm
    if (xy.y() > fCornersXY[2].y()-fThick) {
      const double dist2 = fLines[1].perpDist(xy);
      if (dist2 < dist) {dist = dist2;}
    }
    region = 2;
    // Assume high field is only along the +z direction
    dirCos = fAlongZ;

  } else if (fLines[0].isAboveOrRight(xy) && !fLines[1].isAboveOrRight(xy)) {
    // x < 10, y > 80 air
    dist = fLines[0].perpDist(xy);
    region = -3;

  } else if (fLines[1].isAboveOrRight(xy) && fLines[2].isAboveOrRight(xy) &&
	     !fLines[3].isAboveOrRight(xy)) {
    // 10 < x < 85, y > 80 air region
    if (xy.y() > fCornersXY[1].y()) {
      dist = shortestDist(fLines[1].distFromLinePoint1(xy), fLines[2].perpDist(xy));
    } else {
      dist = shortestDist(fLines[1].perpDist(xy), fLines[2].perpDist(xy));
    }
    region = -4;

  } else if (fLines[1].isAboveOrRight(xy) && !fLines[2].isAboveOrRight(xy) &&
	     !fLines[15].isAboveOrRight(xy) && fLines[16].isAboveOrRight(xy)) {
    // 10 < x < 75, 55 < y < 65 high field region
    dist = shortestDist(fLines[2].perpDist(xy), fLines[16].perpDist(xy));
    region = 5;
    // Field only along z
    dirCos = fAlongZ;

  } else if (fLines[11].isAboveOrRight(xy) && !fLines[16].isAboveOrRight(xy)) {	
    // x > 10, y < 55 but above 45 deg line for x = 30 mid-section
    if (!fLines[10].isAboveOrRight(xy)) {
      // Below 45 deg slice near corner 12
      dist = shortestDist(distance(xy, fCornersXY[11]), fLines[16].perpDist(xy));
    } else if (fLines[12].isAboveOrRight(xy)) {
      // Above slice near corner 13
      dist = shortestDist(distance(xy, fCornersXY[12]), fLines[16].perpDist(xy));
    } else {
      // Between slice bounded by lines 10 and 12
      dist = shortestDist(fLines[11].perpDist(xy), fLines[16].perpDist(xy));
    }
    region = -6;
    // Assume xy clockwise direction plus neg z from neighbouring top line
    dirCos = fUpperClockNegZ;
	
  } else if (fLines[1].isAboveOrRight(xy) && fLines[7].isAboveOrRight(xy) &&
	     fLines[8].isAboveOrRight(xy) && !fLines[9].isAboveOrRight(xy) &&
	     !fLines[10].isAboveOrRight(xy) && !fLines[11].isAboveOrRight(xy)) {
    // x > 10 with y bounded by the "bracket ]" shape containing the upper & lower
    // 45 degree lines, joined by the vertical one passing y = 0
    dist = fLines[8].perpDist(xy);
    const double dist2 = shortestDist(fLines[9].perpDist(xy), fLines[10].perpDist(xy));
    if (dist2 < dist) {dist = dist2;}
    region = -7;
    // Low xy field is clockwise. Also add neg z if near vertical mid-section
    // between corners 10 and 11
    const double yCoord = xy.y();
    if (yCoord > fCornersXY[9].y() && yCoord < fCornersXY[10].y()) {
      if (yCoord > 0.0) {
	dirCos = fUpperClockNegZ;
      } else {
	dirCos = fLowerClockNegZ;
      }
    } else {
      if (yCoord > 0.0) {
	dirCos = fUpperClock;
      } else {
	dirCos = fLowerClock;
      }
    }

  } else if (fLines[1].isAboveOrRight(xy) && !fLines[7].isAboveOrRight(xy)) {
    // x > 10 with y below the negative 45 degree line (starting at y = -50cm)
    if (!fLines[6].isAboveOrRight(xy)) {
      // Below 45 deg "slice" near corner 8
      dist = distance(xy, fCornersXY[7]);
    } else if (fLines[8].isAboveOrRight(xy)) {
      // Above slice near corner 9
      dist = distance(xy, fCornersXY[8]);
    } else {
      // Between slice bounded by lines 6 and 8
      dist = fLines[7].perpDist(xy);
    }
    region = -8;
    // Low field xy clockwise direction
    dirCos = fLowerClock;

  } else if (fLines[10].isAboveOrRight(xy) && !fLines[11].isAboveOrRight(xy) &&
	     !fLines[12].isAboveOrRight(xy) && fLines[18].isAboveOrRight(xy)) {
    // Upper 45 degree high field mid-section
    dist = shortestDist(fLines[10].perpDist(xy), fLines[11].perpDist(xy));
    const double dist2 = fLines[12].perpDist(xy);
    if (dist2 < dist) {dist = dist2;}	
    region = 9;
    // Anticlockwise xy direction
    dirCos = fUpperAnticlock;

  } else if (!fLines[5].isAboveOrRight(xy) && fLines[9].isAboveOrRight(xy) &&
	     !fLines[18].isAboveOrRight(xy) && fLines[19].isAboveOrRight(xy)) {
    // Middle vertical high field section joining the two 45 degree lines near x = 50 cm
    if (fLines[4].isAboveOrRight(xy) && !fLines[14].isAboveOrRight(xy)) {
      // Mid-section, where y lies between lines 4 and 14
      dist = fLines[9].perpDist(xy);
    } else {
      // Top and bottom
      dist = shortestDist(fLines[5].perpDist(xy), fLines[9].perpDist(xy));
    }
    region = 10;
    // Use z component only, even though it is close to the 45 deg lines
    dirCos = fAlongZ;

  } else if (fLines[6].isAboveOrRight(xy) && fLines[7].isAboveOrRight(xy) &&
	     !fLines[8].isAboveOrRight(xy) && !fLines[19].isAboveOrRight(xy)) {
    // Bottom 45 degree high field mid-section
    dist = shortestDist(fLines[6].perpDist(xy), fLines[7].perpDist(xy));
    const double dist2 = fLines[8].perpDist(xy);
    if (dist2 < dist) {dist = dist2;}	
    region = 11;
    // High field anticlockwise direction
    dirCos = fLowerAnticlock;

  } else if (!fLines[11].isAboveOrRight(xy) && fLines[12].isAboveOrRight(xy) &&
	     fLines[18].isAboveOrRight(xy) && !fLines[15].isAboveOrRight(xy) &&
	     !fLines[16].isAboveOrRight(xy)) {
    // Triangular air gap between upper 45 deg planes up to vertical section near x = 75 cm
    dist = fLines[12].perpDist(xy);
    const double dist2 = shortestDist(fLines[15].perpDist(xy), fLines[16].perpDist(xy));
    if (dist2 < dist) {dist = dist2;}
    region = -12;
    // Low field xy clockwise direction with -z from neighbouring top stripline
    dirCos = fUpperClockNegZ;
	
  } else if (!fLines[6].isAboveOrRight(xy) && fLines[7].isAboveOrRight(xy) &&
	     !fLines[19].isAboveOrRight(xy)) {
    // Triangular air gap bounded by the edges of the lower 45 deg planes
    dist = fLines[6].perpDist(xy);
    region = -13;
    // Low field xy clockwise direction
    dirCos = fLowerClock;

  } else if (fLines[13].isAboveOrRight(xy) && fLines[14].isAboveOrRight(xy) &&
	     !fLines[15].isAboveOrRight(xy) && !fLines[18].isAboveOrRight(xy)) {
    // The mid-section air gap from y = 5 cm up to 45 deg slice, x > 55 cm
    dist = fLines[13].perpDist(xy);
    const double dist2 = shortestDist(fLines[14].perpDist(xy), fLines[15].perpDist(xy));
    if (dist2 < dist) {dist = dist2;}	
    region = -14;
    // Assume low field -z direction, since the horizontal and vertical lines dominate
    dirCos = fAlongNegZ;

  } else if (fLines[4].isAboveOrRight(xy) && fLines[5].isAboveOrRight(xy) &&
	     !fLines[14].isAboveOrRight(xy) && !fLines[15].isAboveOrRight(xy)) {
    // High field horizontal mid section 50 < x < 75, |y| < 5
    dist = shortestDist(fLines[4].perpDist(xy), fLines[14].perpDist(xy));
    region = 15;
    dirCos = fAlongZ;
	
  } else if (!fLines[3].isAboveOrRight(xy) && !fLines[4].isAboveOrRight(xy) &&
	     fLines[5].isAboveOrRight(xy) && fLines[19].isAboveOrRight(xy)) {
    // The mid-section air extending between the horizontal line and the lower 45 deg one
    // near 50 < x < 85, y < -5. Check if we are above or below the y coordinate of corner 7
    if (xy.y() > fCornersXY[6].y()) {
      dist = shortestDist(fLines[4].perpDist(xy), fLines[5].perpDist(xy));
      // Low field -z direction from the nearby horizontal/vertical lines
      dirCos = fAlongNegZ;
    } else {
      dist = shortestDist(distance(xy, fCornersXY[6]), fLines[5].perpDist(xy));
      // Low field clockwise direction dominated by the 45 deg plate
      dirCos = fLowerClock;
    }
    region = -16;

  } else if (!fLines[2].isAboveOrRight(xy) && !fLines[3].isAboveOrRight(xy) &&
	     fLines[4].isAboveOrRight(xy) && fLines[15].isAboveOrRight(xy)) {
    // High field vertical section between 75 < x < 85 cm
    if (fLines[16].isAboveOrRight(xy)) {
      // Above line 16
      dist = shortestDist(fLines[2].perpDist(xy), fLines[3].perpDist(xy));
    } else if (!fLines[14].isAboveOrRight(xy)) {
      // Below line 14
      dist = shortestDist(fLines[3].perpDist(xy), fLines[4].perpDist(xy));
    } else {
      dist = shortestDist(fLines[3].perpDist(xy), fLines[15].perpDist(xy));
    }
    region = 17;
    dirCos = fAlongZ;
		
  } else if (fLines[3].isAboveOrRight(xy)) {
    // Air beyond striplines x > 85 cm
    dist = fLines[3].perpDist(xy);
    // If y > 85 cm or y < -5 cm, also include the separation from the
    // horizontal lines otherwise we will be underestimating the distance
    if (fLines[2].isAboveOrRight(xy)) {
      // Above corner 4
      dist = distance(xy, fCornersXY[3]);
    } else if (!fLines[4].isAboveOrRight(xy)) {
      // Below corner 5
      dist = distance(xy, fCornersXY[4]);
    }
    region = -18;
    // Low field along -z
    dirCos = fAlongNegZ;
  }
    
  return region;

}

void LBNFMagFieldStripline::dumpFieldToFile(const std::string &fileName, double zMin,
					     double zMax, double rMax) const {

  std::cout<<"Dumping stripline field to "<<fileName<<": z = "<<zMin<<" to "
	   <<zMax<<" cm and rMax = "<<rMax<<" cm "<<std::endl;
    
  TFile* outFile = TFile::Open(fileName.c_str(), "recreate");
  TTree* outTree = new TTree("Data", "Data");
  outTree->SetDirectory(outFile);

  double x, y, z, r, Bx, By, Bz, Br, B;
  int iX, iY, iZ;
  outTree->Branch("x",  &x,  "x/D");
  outTree->Branch("y",  &y,  "y/D");
  outTree->Branch("z",  &z,  "z/D");
  outTree->Branch("ix", &iX, "ix/I");
  outTree->Branch("iy", &iY, "iy/I");
  outTree->Branch("iz", &iZ, "iz/I");
  outTree->Branch("r",  &r,  "r/D");
  outTree->Branch("Bx", &Bx, "Bx/D");
  outTree->Branch("By", &By, "By/D");
  outTree->Branch("Bz", &Bz, "Bz/D");
  outTree->Branch("Br", &Br, "Br/D");
  outTree->Branch("B",  &B,  "B/D");

  // Dimensions in cm
  double x1 = -rMax;
  double x2 = rMax;
  double y1 = -rMax;
  double y2 = rMax;
  double z1 = zMin;
  double z2 = zMax;
  double dx(0.5), dy(0.5), dz(0.5);
  int NX = int((x2 - x1)/dx);
  int NY = int((y2 - y1)/dy);
  int NZ = int((z2 - z1)/dz);
    
  for (iX = 0; iX < NX; iX++) {

    // Use bin centre coordinates
    x = (iX+0.5)*dx + x1;
	
    for (iY = 0; iY < NY; iY++) {

      y = (iY+0.5)*dy + y1;

      r = sqrt(x*x + y*y);
	    
      for (iZ = 0; iZ < NZ; iZ++) {

	z = (iZ+0.5)*dz + z1;

	// position in mm
	double pointArr[3] = {x*10.0, y*10.0, z*10.0};
	double BFArr[3] = {0.0, 0.0, 0.0};

	// Find the field components (in tesla)
	this->GetFieldValue(pointArr, &BFArr[0]);

	Bx = BFArr[0]/CLHEP::tesla;
	By = BFArr[1]/CLHEP::tesla;
	Bz = BFArr[2]/CLHEP::tesla;
	Br = sqrt(Bx*Bx + By*By);
	B = sqrt(Br*Br + Bz*Bz);

	outTree->Fill();

      }
    }
  }

  outFile->cd();
  outTree->Write();
  outFile->Close();

}   
