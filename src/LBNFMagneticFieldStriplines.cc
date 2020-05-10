#include "TFile.h"
#include "TTree.h"

#include "LBNFMagneticFieldStriplines.hh"
#include "G4LogicalVolume.hh"
#include "G4SystemOfUnits.hh"
#include "G4ThreeVector.hh"

#include <iostream>

LBNFMagneticFieldStriplines::LBNFMagneticFieldStriplines(const LBNEVolumePlacementData* containerInfo,
							 double zStart, double hornCurrent):
    fHornCurrent(hornCurrent), // need to know if the horn current is positive or negative
    fCurrentSign(1.0),
    fMaxR(0.0),
    fL(0.0),
    fZ0(0.0),
    fThick(0.0),
    fZ1(0.0),
    fZ2(0.0),
    fZ3(0.0),
    fOuterWidth(0.0),
    fCorners(),
    fCornersXY(),
    fLines(),
    fN(0)
    
{
    // Check if we need to reverse the current direction
    if (fHornCurrent < 0.0) {fCurrentSign = -1.0;}
    
    if (containerInfo) {
	fMaxR = containerInfo->fParams[0]; // container volume radius
	fL = containerInfo->fParams[1]; // container volume length
	fZ0 = containerInfo->fParams[2] + zStart; // start z in global coords
	fThick = containerInfo->fParams[3]; // common stripline thickness
	// z start of stripline connected to outer conductor
	fZ1 = fThick + fZ0;
	// z start of most of the common stripline volumes
	fZ2 = fZ1 + containerInfo->fParams[4];
	// z end of the common stripline volumes
	fZ3 = fZ2 + containerInfo->fParams[5];
	// xy width of 45 deg plates directly connected to OC
	fOuterWidth = containerInfo->fParams[6];
    }

    std::cout << "Stripline field boundary: maxR = " << fMaxR/CLHEP::cm << " cm, L = "
	      << fL/CLHEP::cm << " cm, global z0 = " << fZ0/CLHEP::cm << " cm" << std::endl;
    std::cout << "Stripline thickness = " << fThick << " mm, fZ1 = " << fZ1/CLHEP::cm
	      << " cm, fZ2 = " << fZ2/CLHEP::cm << " cm, fZ3 = " << fZ3/CLHEP::cm
	      << ", xy width of 45 deg plates next to OC = " << fOuterWidth/CLHEP::cm << std::endl;

    //G4LogicalVolume* striplineContainer = containerInfo->fCurrent;
    const LBNEVolumePlacements *aPlacementHandler = LBNEVolumePlacements::Instance();
    // Corner points
    fCorners = aPlacementHandler->GetHornBStriplineCorners();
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
	std::cout<<"Line "<<i<<": a = "<<line.fA<<", b = "<<line.fB<<", c = "<<line.fC
		 <<", c1 = ("<<c1.x()<<","<<c1.y()<<"), c2 = ("<<c2.x()<<","<<c2.y()<<")"<<std::endl;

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
	std::cout<<"Line "<<i+nCorners<<": a = "<<line.fA<<", b = "<<line.fB<<", c = "<<line.fC
		 <<", c1 = ("<<c1.x()<<","<<c1.y()<<"), c2 = ("<<c2.x()<<","<<c2.y()<<")"<<std::endl;
    }

    // Finally add two lines that define the lower 45 deg boundary for the plates that
    // directly connect to the outer conductor flange. These extend at lower z values than
    // the rest of the stripline structure, and we need a high field inside this region
    const double invSqrtTwo = 1.0/sqrt(2.0);
    const double displace = fOuterWidth*invSqrtTwo;
    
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
	std::cout<<"Line "<<i+nCorners+2<<": a = "<<line.fA<<", b = "<<line.fB<<", c = "<<line.fC
		 <<", t1 = ("<<t1.x()<<","<<t1.y()<<"), t2 = ("<<t2.x()<<","<<t2.y()<<")"<<std::endl;
    }

    fN = fLines.size();
    
}

void LBNFMagneticFieldStriplines::GetFieldValue(const double point[3], double *BField) const
{
    for (int i = 0; i < 3; i++) {BField[i] = 0.0;}

    // x, y, z coordinates (mm)
    const double x = point[0];
    const double y = point[1];
    const double z = point[2];
    const double r = sqrt(x*x + y*y);

    // Use symmetry about the x = 0 axis
    const G4TwoVector xyPos(fabs(x), y);
    int region(0);
    double dist(0.0);

    //std::cout<<"Point ("<<x<<", "<<y<<", "<<z<<")"<<std::endl;
    
    // Check if point is inside the stripline volume z boundary
    if (z >= fZ0 && z <= fZ0 + fL && r <= fMaxR) {

	// Check z is within the common limits
	if (z >= fZ2 && z <= fZ3) {
	    // Most of the stripline regions
	    //std::cout<<"Main region: z = "<<z<<"; "<<fZ2<<", "<<fZ3<<std::endl;
	    region = findFieldRegion(xyPos, dist);
	    
	} else if (z >= fZ1 && z <= fZ2) {
	    // The 45 deg striplines connected to the outer conductor
	    //std::cout<<"Other region: z = "<<z<<"; "<<fZ1<<", "<<fZ2<<std::endl;
	    region = findOCFieldRegion(xyPos, dist);

	}
    }

    // Assume the stripline field is only along the z direction:
    // +z inside striplines, -z outside (in air). Not strictly correct owing to the
    // interaction of opposite current directions between neighbouring interior lines,
    // and the varying orientation of the stripline currents as we follow them around,
    // but this will allow us to estimate the "order of magnitude effects" of any
    // horizontal/vertical deflections for focused particles as they leave the horn
    
    double Bx(0.0), By(0.0), Bz(0.0);

    // Set Bz depending on which region the point is located
    if (region > 0) {

	// Positive region => high field
	Bz = 0.20;
	// Near stripline surfaces
	if (dist <= fThick) {Bz = 0.04;}

    } else if (region < 0) {

	// Negative air regions with low field
	if (dist > 0.0) {
	    // Use 1/r^2 dipole law where r (dist) is relative to the stripline
	    // thickness, otherwise the field will be too high for r < fThick;
	    // Field = 0.04 T when dist = 0; use opposite z direction
	    const double ratio(fThick/(dist+fThick));
	    Bz = -0.04*ratio*ratio;
	}
    }

    // Set the field components (tesla)
    BField[0] = Bx*fCurrentSign*CLHEP::tesla;
    BField[1] = By*fCurrentSign*CLHEP::tesla;
    BField[2] = Bz*fCurrentSign*CLHEP::tesla;

    //std::cout<<"Field = "<<BField[0]<<", "<<BField[1]<<", "<<BField[2]<<std::endl;
    
}

int LBNFMagneticFieldStriplines::findFieldRegion(const G4TwoVector& xy, double& dist) const {

    // Initialise region to zero; +ve = high field, -ve = low field
    int region(0);
    dist = 0.0;

    // Expecting to find the correct number of lines!
    if (fN < 19) {return region;}

    // Check different line combinations within their own single if statement. This will be slightly
    // inefficient, since function calls will be repeated, but avoids complicated nested logic.
    // To speed this up, the conditional statements are essentially ordered along increasing |x|

    if (!fLines[1].isAboveOrRight(xy) && !fLines[16].isAboveOrRight(xy)) {
	// x < 10, y < 55 air region
	// Check if we are near the corners associated with the "bracket ]" striplines, which
	// will contribute more to the field instead of the top line (numbered 16)
	if (!fLines[11].isAboveOrRight(xy)) {
	    // corners 8, 9 and 11, 12
	    dist = shortestDist(distance(xy, fCornersXY[8]), distance(xy, fCornersXY[9]));
	    const double dist2 = shortestDist(distance(xy, fCornersXY[11]), distance(xy, fCornersXY[12]));
	    if (dist2 < dist) {dist = dist2;}
	} else {
	    // Distance from the top stripline 16
	    dist = fLines[16].perpDist(xy);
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

    } else if (fLines[0].isAboveOrRight(xy) && !fLines[1].isAboveOrRight(xy)) {
	// x < 10, y > 80 air
	dist = fLines[0].perpDist(xy);
	region = -3;

    } else if (fLines[1].isAboveOrRight(xy) && fLines[2].isAboveOrRight(xy) &&
	       !fLines[3].isAboveOrRight(xy)) {
	// 10 < x < 85, y > 80 air region
	if (xy.y() > fCornersXY[1].y()) {
	    dist = shortestDist(fLines[1].distFromLinePoint(xy), fLines[2].perpDist(xy));
	} else {
	    dist = shortestDist(fLines[1].perpDist(xy), fLines[2].perpDist(xy));
	}
	region = -4;

    } else if (fLines[1].isAboveOrRight(xy) && !fLines[2].isAboveOrRight(xy) &&
	       !fLines[15].isAboveOrRight(xy) && fLines[16].isAboveOrRight(xy)) {
	// 10 < x < 75, 55 < y < 65 high field region
	dist = shortestDist(fLines[2].perpDist(xy), fLines[16].perpDist(xy));
	region = 5;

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
	
    } else if (fLines[1].isAboveOrRight(xy) && fLines[7].isAboveOrRight(xy) &&
	       fLines[8].isAboveOrRight(xy) && !fLines[9].isAboveOrRight(xy) &&
	       !fLines[10].isAboveOrRight(xy) && !fLines[11].isAboveOrRight(xy)) {
	// x > 10 with y bounded by the "bracket ]" shape containing the upper & lower
	// 45 degree lines, joined by the vertical one passing y = 0
	dist = fLines[8].perpDist(xy);
	const double dist2 = shortestDist(fLines[9].perpDist(xy), fLines[10].perpDist(xy));
	if (dist2 < dist) {dist = dist2;}
	region = -7;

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

    } else if (fLines[10].isAboveOrRight(xy) && !fLines[11].isAboveOrRight(xy) &&
	       !fLines[12].isAboveOrRight(xy) && fLines[18].isAboveOrRight(xy)) {
	// Top 45 degree high field mid-section
	dist = shortestDist(fLines[10].perpDist(xy), fLines[11].perpDist(xy));
	const double dist2 = fLines[12].perpDist(xy);
	if (dist2 < dist) {dist = dist2;}	
	region = 9;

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

    } else if (fLines[6].isAboveOrRight(xy) && fLines[7].isAboveOrRight(xy) &&
	       !fLines[8].isAboveOrRight(xy) && !fLines[19].isAboveOrRight(xy)) {
	// Bottom 45 degree high field mid-section
	dist = shortestDist(fLines[6].perpDist(xy), fLines[7].perpDist(xy));
	const double dist2 = fLines[8].perpDist(xy);
	if (dist2 < dist) {dist = dist2;}	
	region = 11;

    } else if (!fLines[11].isAboveOrRight(xy) && fLines[12].isAboveOrRight(xy) &&
	       fLines[18].isAboveOrRight(xy) && !fLines[15].isAboveOrRight(xy) &&
	       !fLines[16].isAboveOrRight(xy)) {
	// Triangular air gap between upper 45 deg planes up to vertical section near x = 75 cm
	dist = fLines[12].perpDist(xy);
	const double dist2 = shortestDist(fLines[15].perpDist(xy), fLines[16].perpDist(xy));
	if (dist2 < dist) {dist = dist2;}
	region = -12;

    } else if (!fLines[6].isAboveOrRight(xy) && fLines[7].isAboveOrRight(xy) &&
	       !fLines[19].isAboveOrRight(xy)) {
	// Triangular air gap between lower 45 deg planes
	// vertical mid-section
	dist = fLines[6].perpDist(xy);
	region = -13;

    } else if (fLines[13].isAboveOrRight(xy) && fLines[14].isAboveOrRight(xy) &&
	       !fLines[15].isAboveOrRight(xy) && !fLines[18].isAboveOrRight(xy)) {
	// The mid-section air gap from y = 5 cm up to 45 deg slice, x > 55 cm
	dist = fLines[13].perpDist(xy);
	const double dist2 = shortestDist(fLines[14].perpDist(xy), fLines[15].perpDist(xy));
	if (dist2 < dist) {dist = dist2;}	
	region = -14;

    } else if (fLines[4].isAboveOrRight(xy) && fLines[5].isAboveOrRight(xy) &&
	       !fLines[14].isAboveOrRight(xy) && !fLines[15].isAboveOrRight(xy)) {
	// High field horizontal mid section 50 < x < 75, |y| < 5
	dist = shortestDist(fLines[4].perpDist(xy), fLines[14].perpDist(xy));
	region = 15;
	
    } else if (!fLines[3].isAboveOrRight(xy) && !fLines[4].isAboveOrRight(xy) &&
	       fLines[5].isAboveOrRight(xy) && fLines[19].isAboveOrRight(xy)) {
	// The mid-section air gap below the lower 45 deg line, 50 < x < 85, y < -5.
	// Check if we are above or below the y coordinate of corner 7
	if (xy.y() > fCornersXY[6].y()) {
	    dist = shortestDist(fLines[4].perpDist(xy), fLines[5].perpDist(xy));
	} else {
	    dist = shortestDist(distance(xy, fCornersXY[6]), fLines[5].perpDist(xy));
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
    }
    
    return region;

}

int LBNFMagneticFieldStriplines::findOCFieldRegion(const G4TwoVector& xy, double& dist) const {

    // Initialise region to zero; +ve = high field, -ve = low field
    int region(0);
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
	region = 19;

    } else if (fLines[6].isAboveOrRight(xy) && fLines[7].isAboveOrRight(xy) &&
	       !fLines[8].isAboveOrRight(xy) && !fLines[21].isAboveOrRight(xy)) {
	// Lower 45 degree line connected to outer conductor flange
	dist = shortestDist(fLines[6].perpDist(xy), fLines[7].perpDist(xy));
	const double dist2 = shortestDist(fLines[8].perpDist(xy), fLines[21].perpDist(xy));
	if (dist2 < dist) {dist = dist2;}	
	region = 20;

    } else if (fLines[11].isAboveOrRight(xy)) {
	// Upper y > 0 air boundary
	dist = fLines[11].distFromLinePoint(xy);
	region = -21;

    } else if (!fLines[11].isAboveOrRight(xy) && fLines[20].isAboveOrRight(xy) &&
	       (!fLines[10].isAboveOrRight(xy) || fLines[12].isAboveOrRight(xy)) ) {
	// Mid y > 0 air boundary
	dist = shortestDist(fLines[10].perpDist(xy), fLines[12].perpDist(xy));
	region = -22;

    } else if (!fLines[20].isAboveOrRight(xy) && fLines[21].isAboveOrRight(xy)) {
	// Lower air boundary above and below y axis
	dist = shortestDist(fLines[20].distFromLinePoint(xy), fLines[21].distFromLinePoint(xy));
	region = -23;

    } else if (fLines[7].isAboveOrRight(xy) && !fLines[21].isAboveOrRight(xy) &&
	       (!fLines[6].isAboveOrRight(xy) || fLines[8].isAboveOrRight(xy)) ) {
	// Mid y < 0 air boundary
	dist = shortestDist(fLines[6].perpDist(xy), fLines[8].perpDist(xy));
	region = -24;

    } else if (!fLines[7].isAboveOrRight(xy)) {
	// Lower y < 0 air boundary
	dist = fLines[7].distFromLinePoint(xy);
	region = -25;
    }

    return region;
    
}

void LBNFMagneticFieldStriplines::dumpFieldToFile(const std::string &fileName) const {

    this->dumpFieldToFile(fileName, 750.0, 800.0, 90.0);
    
}

void LBNFMagneticFieldStriplines::dumpFieldToFile(const std::string &fileName, double zMin,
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
