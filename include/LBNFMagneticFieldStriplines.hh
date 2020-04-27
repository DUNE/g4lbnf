#ifndef LBNFMagneticFieldStriplines_H
#define LBNFMagneticFieldStriplines_H 1

#include "G4MagneticField.hh"

class LBNFMagneticFieldStriplines : public G4MagneticField
{
public:

    // Constructor, specifying cylindrical mother volume starting z position
    // maximum radius and length (in default mm units)
    explicit LBNFMagneticFieldStriplines(double maxR, double length, double z0);

    virtual void GetFieldValue(const double point[3], double* BField) const;

    // Dump B field to a file; dimension limits in cm
    void dumpFieldToFile(const std::string& fileName, double zMin, double zMax0, double rMax) const;

private:

    double fMaxR, fL, fZ0;
    
};

#endif
