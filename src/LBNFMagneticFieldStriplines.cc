#include "TFile.h"
#include "TTree.h"

#include "LBNFMagneticFieldStriplines.hh"
#include "G4SystemOfUnits.hh"

#include <cmath>
#include <iostream>

LBNFMagneticFieldStriplines::LBNFMagneticFieldStriplines(double maxR, double length, double z0):
    fMaxR(maxR),
    fL(length),
    fZ0(z0)
{
    std::cout << "Stripline field boundary: maxR = " << fMaxR/CLHEP::cm << " cm, L = "
	      << fL/CLHEP::cm << " cm, global z0 = " << fZ0/CLHEP::cm << " cm" << std::endl;
}

void LBNFMagneticFieldStriplines::GetFieldValue(const double point[3], double *BField) const
{
    for (int i = 0; i < 3; i++) {BField[i] = 0.0;}

    // x, y, z coordinates (mm)
    const double x = point[0];
    const double y = point[1];
    const double z = point[2];
    const double r = sqrt(x*x + y*y);

    // Check if point is inside the stripline volume boundary
    if (z >= fZ0 && z <= fZ0 + fL && r <= fMaxR) {

	// Set the field components (tesla)
	BField[0] = 0.0;
	BField[1] = 0.0;
	BField[2] = 0.0*CLHEP::tesla; // no field for now

    }

}

void LBNFMagneticFieldStriplines::dumpFieldToFile(const std::string &fileName, double zMin,
						  double zMax, double rMax) const {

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
    int NX(101), NY(101), NZ(501);
    double dx = (x2 - x1)/((NX - 1)*1.0);
    double dy = (y2 - y1)/((NY - 1)*1.0);
    double dz = (z2 - z1)/((NZ - 1)*1.0);
    
    for (iX = 0; iX < NX; iX++) {

        x = iX*dx + x1;
	
        for (iY = 0; iY < NY; iY++) {

            y = iY*dy + y1;

	    r = sqrt(x*x + y*y);
	    
            for (iZ = 0; iZ < NZ; iZ++) {

                z = iZ*dz + z1;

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
