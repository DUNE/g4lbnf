//---------------------------------------------------------------------------// 
// $Id: LBNEDetectorConstruction.hh,v 1.5.2.22 2013/12/24 20:30:22 lebrun Exp $
//---------------------------------------------------------------------------// 

#ifndef LBNEDetectorConstruction_H
#define LBNEDetectorConstruction_H 1

#include <vector>

#include "G4VUserDetectorConstruction.hh"
#include "globals.hh"
#include "G4ThreeVector.hh"
#include "G4RotationMatrix.hh"
#include "G4UImessenger.hh"
#include "G4UIdirectory.hh"
#include "G4UIcmdWithABool.hh"
#include "G4UIcmdWithADoubleAndUnit.hh"
#include "LBNEVolumePlacements.hh"
#include "G4Element.hh"

class G4VSolid;
class G4LogicalVolume;
class G4VPhysicalVolume;
class G4Material;
class G4VisAttributes;

class LBNEMagneticField;
class LBNEMagneticFieldIC;
class LBNEMagneticFieldOC;
// After discussing how to support LBNFnano, we might uncomment the line with "LBNFNano" variables. 
// Actually, having declared should not cuase problems 
class LBNFNanoMagneticField;

class LBNEDetectorConstruction : public G4VUserDetectorConstruction
{
public:
  
  LBNEDetectorConstruction();
  ~LBNEDetectorConstruction();
  
  // We will construct the conventional HEP LBNF nano detector using 
  // standard G4 Hits.. Hence, this. 
  // For LBNF Nano.. 
  // virtual void ConstructSDandField();
 
  void Initialize();

  G4VPhysicalVolume* Construct();
  
  void CheckOverlaps();
    
  void InitializeSubVolumes();
  void InitializeMaterials();
  void SetConstructTarget(bool val) { fConstructTarget = val; }
  void SetSimulationType(G4String val) { fSimulationType = val; }
  void SetBeamlineAngle(G4double angle) { fBeamlineAngle = angle; }
  inline G4double GetBeamlineAngle() const { return fBeamlineAngle; }
  G4LogicalVolume* GetPreMuonDetectorLogical(){return PreTrackingPlaneLogical;}
  G4LogicalVolume* GetMuonDetectorLogical(){ return TrackingPlaneLogical; }
  G4LogicalVolume* GetSecondMuonDetectorLogical(){return SecondTrackingPlaneLogical;}
  G4LogicalVolume* GetStoppedMuonDetector() {return StoppedMuonDetectorLogical;}
  G4LogicalVolume* GetPreTargetPlaneLogical(){ return TrackingPlanePreTargetLogical; }  // PreTarget Tracking Plane for backscatter & Be Wires --Pierce Weatherly 20210924  fDistanceTrkPlanePreTarget
  G4LogicalVolume* GetHorn1PlaneLogical(){ return TrackingPlaneH1Logical;}  //Amit Bashyal
  G4LogicalVolume* GetHorn2PlaneLogical(){return TrackingPlaneH2Logical;}  //Amit Bashyal
  G4LogicalVolume* GetHorn3PlaneLogical(){return TrackingPlaneH3Logical;} // Sudeshna Ganguly
  G4LogicalVolume* GetDecayPipePlaneLogical(){return TrackingPlaneDPLogical;}  //Amit Bashyal
  G4LogicalVolume* GetHaDeSPlaneLogical(){ return TrackingPlaneHaDeSLogical; }  // HaDeS	-Pierce Weathelry

  bool HasBeenConstructed() const {return fHasBeenConstructed; }

  bool UseParameterizedMuonShielding() {return fUseParameterizedMuonShielding;}
  G4int GetAlc1ShieldingLayers() {return fAlc1ShieldingLayers;}
  G4int GetAlc2ShieldingLayers() {return fAlc2ShieldingLayers;}
  

  //Set boolean for simple geometry of Absorber
  void SetConstructSimpAbsorber(G4bool aBool) { fConstructSimpAbsorber = aBool; }
  //Set boolean for simple geometry of Absorber
  void SetConstructSculptedAbsorber(G4bool aBool) { fConstructSculptedAbsorber = aBool; }
  //Disable construction of the spoiler
  void SetDisableSpoiler(G4bool aBool){ fDisableSpoiler = aBool;}
  //Disable scalloping on aluminum layers
  void SetDisableSculptedLayers(G4bool aBool){ fDisableSculptedLayers = aBool;}
  //Disable adding the mask layers
  void SetDisableMask(G4bool aBool){ fDisableMask = aBool;}
  //Expand the Al core layers to 2.5x2.5 m
  void SetExpandAlLayers(G4bool aBool){ fExpandAlLayers = aBool;}
  //Remove layers from the downstream end of the absorber
  void SetRemoveLayers(G4int anInt){ fRemoveLayers = anInt;}

  void UseParameterizedMuonShielding(G4bool aBool) {fUseParameterizedMuonShielding = aBool;}
  void SetAlc1ShieldingLayers(G4int anInt) {fAlc1ShieldingLayers = anInt;}
  void SetAlc2ShieldingLayers(G4int anInt) {fAlc2ShieldingLayers = anInt;}
  
private:

   bool fHasBeenConstructed; // The construct method has been called (only once per run...) 

  // Geometric instantiations
  LBNEVolumePlacements*                  fPlacementHandler;
   
  // Horn current value
  G4double fHornCurrent;
  G4double fSkinDepthInnerRad; // For systematic uncertainties on the Horn1 current 
  std::vector<double> fDeltaEccentricityIO; // For systematic transverse shift of the Inner vs Outer Conductor. 
  std::vector<double> fDeltaEllipticityI; // For systematic due to deformation of Inner conductor.
  std::vector<double> fCurrentEqualizerLongAbsLength; // For systematic studies of imperfect current equaliztion sections.  
  std::vector<double> fCurrentEqualizerQuadAmpl; // 
  std::vector<double> fCurrentEqualizerOctAmpl; // 
  std::vector<double> fCurrentMultiplier; // 
  std::vector<std::string> fFileNameFieldMapForCE; // file name from pre-build maps. 

  // Tracking Plane Half-Thickness for global tuning
  G4double fTrackingPlanesHalfThickness;

  // Dimensions of (world-volume) pertinent features
  G4double fRockRadius;
  G4double fRockLength;
  G4double fRockX;
  G4double fRockY;
  G4double fRockZ;
  G4double fBeamlineAngle;
  G4double fDecayPipeWallThickness;
  G4double fTargetHallX;
  G4double fTargetHallY;
  G4double fTargetHallZ;
  G4double fDecayHallShieldingX;
  G4double fDecayHallShieldingY;
  G4double fDecayHallShieldingZ;
  G4double fDecayHallZ;
  G4double fAbsorberHallX;
  G4double fAbsorberHallY;
  G4double fAbsorberHallZ;
  // Flags that can be set by messenger
  bool fConstructTarget;
  G4String fSimulationType;
  bool fConstructSimpAbsorber;
  bool fConstructSculptedAbsorber;
  bool fDisableSculptedLayers;
  bool fDisableSpoiler;
  bool fDisableMask;
  bool fExpandAlLayers;
  int fRemoveLayers;//remove DS layers in the sculpted absorber
  // Define steel, concrete downstream width of absorber and simple geometry variables
  G4double fDwStrAbsSteelWidth; 
  G4double fDwStrAbsConcreteWidth;

  //muon monitor shielding
  bool fUseParameterizedMuonShielding;
  G4int fAlc1ShieldingLayers;
  G4int fAlc2ShieldingLayers;
  
  void PrintDetectorGeometry();
  void PrintDetectorGeometry(const G4String &desc, 
           const G4String &name);
  void GetWorldTransformation(G4VPhysicalVolume *physvol,
            G4RotationMatrix &WorldRotation,
            G4ThreeVector    &WorldTranslation);
  void PrintSolidDescription(const G4VSolid *solidvol,
           const G4LogicalVolume *logvol,
           G4RotationMatrix &WorldRotation,
           G4ThreeVector    &WorldTranslation);
//
// New v3.x construction.
//	   
  void ConstructUpstreamTarget(G4PVPlacement *phys); 
   
//
//LBNE stuff

  void ConstructLBNEHadronAbsorberSimple(G4VPhysicalVolume* vPhys); //simpler absorber
  void ConstructLBNEHadronAbsorberSculpted(G4VPhysicalVolume* vPhys); //simpler absorber
  void ConstructLBNEHadronAbsorber(G4VPhysicalVolume* vPhys);
  void ConstructLBNEShieldingHorn1(G4VPhysicalVolume* vPhys); // And target 
  void ConstructLBNEShieldingHorn2(G4PVPlacement* vPhys);
  void ConstructLBNEShieldingBetweenHorns(G4VPhysicalVolume* tunnel);
  void ConstructLBNFShielding(G4VPhysicalVolume* vPhys); // And target 
  void LBNEDetermineTargetHallShieldingClosestApproach(G4int ii);
  void ConstructLBNEPreTargetTrackingPlane(G4VPhysicalVolume* tunnel); // -Pierce Weatherly 20210927
  void ConstructLBNEHorn1TrackingPlane(G4VPhysicalVolume* tunnel); //Amit Bashyal	
  void ConstructLBNEHorn2TrackingPlane(G4VPhysicalVolume* tunnel); //Amit Bashyal	
  void ConstructLBNEHorn3TrackingPlane(G4VPhysicalVolume* tunnel); // Sudeshna Ganguly
  void ConstructLBNEDecayPipeTrackingPlane(G4VPhysicalVolume* tunnel); //Amit Bashyal
  G4double fTgtHallShield_closest_yplus;
  G4double fTgtHallShield_closest_yminus;
  G4double fTgtHallShield_closest_xplus;
  G4double fTgtHallShield_closest_xminus;
  
  G4RotationMatrix fRotBeamlineAngle;

  void ConstructLBNETargetHall();
  void ConstructLBNETarget();

  void ConstructLBNEHorns();
  G4double fTrackingPlane_halfwidth;
  G4double fTrackingPlane_halfheight;
  G4double fTrackingPlane_X0;
  G4double fTrackingPlane_Y0;
  void ConstructLBNEHorn(G4int nhorn, G4int nparts, G4int jstart);
  G4double LBNEphornRgivenZ(G4double a, G4double b, G4double c, G4double z);
  
  void DropMarsTargetHorns(G4VPhysicalVolume *mother);
//
//


//
//Specifically Exact Numi Target
//This automatically constructs the NUMI baffle and budal monitor
   void ConstructNUMITarget(); //budal mon is constructed in this function
   void ConstructNUMIBaffle();
//
//

   ///use for testing gometry stuff
   void ConstructTesting();
  

   void InitializeMaterialsPostPreIdle();

 
//
  G4int GetMaterialCode(const G4String &matName);
  G4Material* GetMaterial(G4String matName);
  G4VisAttributes* GetMaterialVisAttrib(G4String matName);
  void DestroyMaterials();
  
  // Messenger
  G4UImessenger *fDetectorMessenger;
  // elements pointers
  G4Element *elC;
  G4Element *elN;
  G4Element *elO;
  G4Element *elFe;
  G4Element *elSi;
  G4Element *elAl;
  
  // Materials
  G4Material* Vacuum;
  G4Material* DecayPipeVacuum;
  G4Material* NumiDecayPipeHelium;
  G4Material* Air;
  G4Material* Water;
  G4Material* He;
  G4Material* Beryllium;
  G4Material* C;
  G4Material* Al;
  G4Material* Ar;
  G4Material* Pb;
  G4Material* Fe;
  G4Material* CT852;
  G4Material* Steel316;
  G4Material* TitaniumG5;
  G4Material* Titanium;
  G4Material* Concrete;
  G4Material* Shotcrete;
  G4Material* Rebar_Concrete;
  G4Material* Target;
  G4Material* HeliumTarget;
  G4Material* DolomiteRock;
  G4Material* DoloStone;
  G4Material* MaqShale;
  G4Material* Chert;
  G4Material* Pyrite;
  G4Material* MaqSiltstone;
  G4Material* var_Al;
  G4Material* var_Stl;
  G4Material* Slab_Stl;
  G4Material* Blu_Stl;
  G4Material* n1018_Stl;
  G4Material* A500_Stl;
  G4Material* M1018_Stl;
  G4Material* Alumina;
  G4Material* HeGas;
  G4Material* Drywall;
  G4Material* Paraffin;
  G4Material* graphiteBaffle;
  G4Material* DefaultMaterial;



  // Logical volumes
  //
  G4LogicalVolume* ROCK_log;
  G4LogicalVolume* TRGT_lv;
  // G4LogicalVolume* lvTUNE;
  G4LogicalVolume* BLK_log[100]; 
  G4LogicalVolume* CShld_log[16];
  G4LogicalVolume* TGAR_log;
  G4LogicalVolume* Horn_PM_lv[8];
  G4LogicalVolume* LVCPipe[20];
  G4LogicalVolume* LVCPipeW[20];
  G4LogicalVolume* HadrBox_log;
  G4LogicalVolume* ShldBox_log;
  G4LogicalVolume* PreTrackingPlaneLogical;
  G4LogicalVolume* TrackingPlaneLogical;
  //second tracking plane logical volume
  G4LogicalVolume* SecondTrackingPlaneLogical;
  //for Stopped Muon Detection
  G4LogicalVolume* StoppedMuonDetectorLogical;
  //for PreTarget
  G4LogicalVolume* TrackingPlanePreTargetLogical;   // PreTarget Tracking Plane for backscatter & Be Wires --Pierce Weatherly 20210924	
  // Horn & Decay Pipe Tracking Planes
  G4LogicalVolume* TrackingPlaneH1Logical;
  G4LogicalVolume* TrackingPlaneH2Logical;
  G4LogicalVolume* TrackingPlaneH3Logical;
  G4LogicalVolume* TrackingPlaneDPLogical;
  // For HaDeS 
  G4LogicalVolume* TrackingPlaneHaDeSLogical; //	HadronMonitorLogical;	// HaDeS	20210803 -Pierce Weatherly
  // Physical volumes
  //
  G4VPhysicalVolume* fRock;
  G4VPhysicalVolume* fRvTUNE;
  G4VPhysicalVolume* TGAR;
  G4VPhysicalVolume* TRGT;
  G4VPhysicalVolume* PHORN[8];
  G4VPhysicalVolume* PVCPipe[20];
  G4VPhysicalVolume* CNT[20];
  G4VPhysicalVolume* HadrBox;
  G4VPhysicalVolume* ShldBox;
  
  //Solids
  //
  G4VSolid* BLK_solid[100];
  G4VSolid* CShld_solid[16];
  G4VSolid* Horn_PM[8];

 //
 // For the implementation of perfect focusing.  : The z coord where it is applied. 
 // Default value is very large (but a valid double precision) 
 //
 double fZCoordForPerfectFocusing; 
 mutable double fRCoordOutOfTarget;  // Mutable, because set as we are building the geometry.. 
  //
  // August, Sept 2016. Start constructing the propose LBNFNano Spectrometer. 
  //
  bool fConstructLBNFNano;
  bool fInstallLBNFNanoUpstreamMicroStrip;
  bool fInstallLBNFNanoMiddleMicroStrip;
  bool fInstallLBNFNanoDownstreamMicroStrip;
  bool fInstallLBNFNanoMagnetUpstr;
  bool fInstallLBNFNanoMagnetDwnstr;
  bool fInstallLBNFNanoCerenkov;
  bool fInstallLBNFNanoCalorimeter;
  double fLengthUpstrLBNFNanoMagnet; // Needed to establish the 1rst order field map. 
  double fZPosUpstrLBNFNanoMagDwnstrEdge;
  double fXWidthUpstrLBNFNanoField, fYWidthUpstrLBNFNanoField;
  double fLengthDwnstrLBNFNanoMagnet; 
  double fZPosDwnstrLBNFNanoMagDwnstrEdge;
  double fXWidthDwnstrLBNFNanoField, fYWidthDwnstrLBNFNanoField;
  G4LogicalVolume *fLBNFNanoLogVol;
  // To be transfered to the output file.... 
  std::vector<std::pair<char, double> > fSiliconPlaneDataLBNFNano;
  LBNFNanoMagneticField *fLBNFNanoMagneticField;
 
 public:
 
  inline void SetHornCurrent(G4double val) { fHornCurrent = val; }
  inline double GetHornCurrent() const {return fHornCurrent; }
  inline void SetSkinDepthInnerRad(G4double val) { fSkinDepthInnerRad = val; }
  inline void SetDeltaEccentricityIO(size_t kH, G4double val) { if (kH < 3) fDeltaEccentricityIO[kH] = val;}
  inline void SetDeltaEllipticityI(size_t kH, G4double val) { if (kH < 3) fDeltaEllipticityI[kH] = val;}
  
  inline void SetZCoordForPerfectFocusing(double z) {fZCoordForPerfectFocusing = z;}
  inline double GetZCoordForPerfectFocusing() const {return fZCoordForPerfectFocusing;}
  inline void SetRCoordOutOfTarget(double r) const {fRCoordOutOfTarget = r;} // Pseudo Const, G4User inheritance too strict.. 
  inline double GetRCoordOutOfTarget() const {return fRCoordOutOfTarget;}
  inline LBNFNanoMagneticField* GetLBNFNanoMagneticField () const { return fLBNFNanoMagneticField;} 

   // Define downstream width of concrete and steel for simple geometry of absorber
  inline void SetDwStrAbsConcreteWidth(G4double l) { fDwStrAbsConcreteWidth = l;}
  inline void SetDwStrAbsSteelWidth(G4double l) { fDwStrAbsSteelWidth = l;}
  
  inline double GetDwStrAbsConcreteWidth() const { return fDwStrAbsConcreteWidth;}
  inline double GetDwStrAbsSteelWidth() const { return fDwStrAbsSteelWidth;}

   inline void SetCurrentEqualizerLongAbsLength(size_t kH, double v) {if (kH < 3) fCurrentEqualizerLongAbsLength[kH] = v;}
   inline void SetCurrentEqualizerQuadAmpl(size_t kH, double v) {if (kH < 3) fCurrentEqualizerQuadAmpl[kH] = v;}
   inline void SetFileNameFieldMapForCE(size_t kH, std::string s) 
       {if (kH < 3) fFileNameFieldMapForCE[kH] = s;}
   inline void SetCurrentEqualizerOctAmpl(size_t kH, double v) {if (kH < 3) fCurrentEqualizerOctAmpl[kH] = v;}
   inline void SetCurrentMultipiler(size_t kH, double v) {if (kH < 3) fCurrentMultiplier[kH] = v;}
  //
  // August, Sept/Oct 2016. Start constructing the propose LBNFNano Spectrometer.
  // Not ready for prime time, unless we plane the entire LBNFNano code  
  //
  /*
   inline void SetConstructLBNFNano(bool t) { 
      fConstructLBNFNano = t;
      if (t) {  
        fInstallLBNFNanoUpstreamMicroStrip = true;
        fInstallLBNFNanoMiddleMicroStrip = true;
        fInstallLBNFNanoDownstreamMicroStrip = true;
        fInstallLBNFNanoMagnetUpstr = true;
        fInstallLBNFNanoMagnetDwnstr = true;
        fInstallLBNFNanoCerenkov = false;
        fInstallLBNFNanoCalorimeter = false;
     }
   } 
   inline bool GetConstructLBNFNano() const { return fConstructLBNFNano; }
   inline double GetZEndofLBNFNano() const {
     LBNEVolumePlacements* volP=LBNEVolumePlacements::Instance(); 
     return (100.0 + volP->GetLBNFNanoPosition()[2] + 0.5*fLengthUpstrLBNFNanoMagnet); 
   } // Approximate.. This is the end of the chase.
   
   inline size_t GetNumSiliconPlane() const { return  fSiliconPlaneDataLBNFNano.size(); }
   inline char GetSilPlaneOrientLBNFNano(size_t k) const {
      if (k >= fSiliconPlaneDataLBNFNano.size()) return '?';
      return fSiliconPlaneDataLBNFNano[k].first;
   }
   inline double GetSilPlaneZPosLBNFNano(size_t k) const { 
      if (k >= fSiliconPlaneDataLBNFNano.size()) return '?';
      return fSiliconPlaneDataLBNFNano[k].second;
   }
   // 
   // To be used to digitize.. Possibly, fiducial cuts. Takes the largest, assumed to be the Downstream one. 
   inline double GetXWidthDwnstrLBNFNanoField() const { return fXWidthDwnstrLBNFNanoField; } 
   inline double GetYWidthDwnstrLBNFNanoField() const { return fYWidthDwnstrLBNFNanoField; } 
   */
 private:
   void checkMaterialInHAGDML(const G4LogicalVolume *lVol) const;
   void DoConstructLBNFNano();
};
#endif

