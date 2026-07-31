#ifndef LBNFMAGFIELDSTRIPLINE_HH
#define LBNFMAGFIELDSTRIPLINE_HH 1

#include "G4MagneticField.hh"
#include "G4AffineTransform.hh"
#include "G4ThreeVector.hh"
#include "G4TwoVector.hh"
#include <memory>
#include <vector>

class LBNFMagFieldStripline : public G4MagneticField {
public:
  explicit LBNFMagFieldStripline(G4String instancename);
  ~LBNFMagFieldStripline() override;

  void GetFieldValue(const G4double point[4], G4double* field) const override;

  // Find the region, perperdicular distance to the nearest line and the directional cosines for the field
  int findFieldRegion(const G4TwoVector& xyPos, double& dist, G4ThreeVector& dirCos) const;

  // For the 45 deg plates directly connected to the outer conductor
  int findOCFieldRegion(const G4TwoVector& xyPos, double& dist, G4ThreeVector& dirCos) const;

  // Dump B field to a file; dimension limits in cm                                                                
  void dumpFieldToFile(const std::string& fileName, double zMin, double zMax0, double rMax) const;

  double shortestDist(double d1, double d2) const {return d1 < d2 ? d1 : d2;};
  
  // Distance in the xy plane between two points
  double distance(const G4TwoVector& P1, const G4TwoVector& P2) const {return (P1-P2).mag();}
  
  // Structure to define boundary vector lines in the xy plane                                                     
  struct LineEqn {
    LineEqn(const G4TwoVector& point1, const G4TwoVector& point2) {
      fPoint1 = point1;
      fPoint2 = point2;
      fDir = (point2 - point1).unit(); // unit direction n
      // Vector eqn: v = p1 + t*n, t = length along n from point p1
      // General point x,y on line: x = p1x + t*nx; y = p1y + t*ny
      // Equating t => x*ny - y*nx + (p1y*nx - p1x*ny) = 0
      // ax + by + c = 0 => a = ny; b = -nx; c = (p1y*nx - p1x*ny)
      fA = fDir.y();
      fB = -fDir.x();
      if (fabs(fB) < 1e-10) {fB = 0.0;} // to avoid -zero
      fC = fPoint1.y()*fDir.x() - fPoint1.x()*fDir.y();
    }

    // Perpendicular distance of the x,y point from the line
    double perpDist(const G4TwoVector& point) const {
      const G4TwoVector displace = fPoint1 - point;
      const double dotProd = displace.dot(fDir);
      const G4TwoVector perpVect = displace - fDir*dotProd;
      return perpVect.mag();
    }

    // Distance of the x,y point from the line point fPoint1
    double distFromLinePoint1(const G4TwoVector& point) const {
      const G4TwoVector displace = fPoint1 - point;
      return displace.mag();
    }

    // Distance of the x,y point from the line point fPoint2
    double distFromLinePoint2(const G4TwoVector& point) const {
      const G4TwoVector displace = fPoint2 - point;
      return displace.mag();
    }

    // Check if a given point is above the line y = -(ax + c)/b,
    // or is to the right of a vertical line (b = 0)
    bool isAboveOrRight(const G4TwoVector& point) const {
      bool result(false);
      const double x = point.x();
      const double y = point.y();
      if (fabs(fB) > 0.0) {
	const double yLine = -(fA*x + fC)/fB;
	if (y > yLine) {result = true;}
      } else if (fabs(fA) > 0.0) {
	// Vertical line
	const double xLine = -fC/fA;
	if (x > xLine) {result = true;}
      }
      return result;
    }

    // Data members
    G4TwoVector fPoint1, fPoint2, fDir;
    double fA, fB, fC;
  };

private:
  G4String fInstanceName;
  G4bool fIsFirst;
  G4AffineTransform fToLocal;

  // Horn current info
  double fCurrent, fCurrentSign;

  // Is the stripline downstream or upstream
  bool fDownstream;
    
  // Surface boundary parameters
  double fMaxR, fL, fZ0, fThick, fOuterWidth;
  // Field boundaries
  double fZMin, fZMax, fZ1Min, fZ1Max, fZ2Min, fZ2Max;
  // 1/sqrt(2) for cos45 and sin45
  double fInvSqrtTwo;

  // Corner points
  std::vector<G4ThreeVector> fCorners;
  std::vector<G4TwoVector> fCornersXY;
    
  // Vector of boundary lines
  std::vector<LineEqn> fLines;
  // Number of lines
  int fN;

  // Vectors for field directions in the xy plane and along z
  G4ThreeVector fUpperClock, fUpperAnticlock; // x > 0, y > 0
  G4ThreeVector fLowerClock, fLowerAnticlock; // x > 0, y < 0
  G4ThreeVector fAlongZ, fAlongNegZ;
  // Lower field sections with clockwise direction plus negative z
  G4ThreeVector fUpperClockNegZ, fLowerClockNegZ;

};

#endif
