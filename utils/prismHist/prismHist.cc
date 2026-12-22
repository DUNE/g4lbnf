// Reference: /utils/beamHist/beamHist.cc
// prismHist - neutrino flux histograms from dk2nu files, one detector per run:
//
//   --detector ND   DUNE-PRISM: flux against energy and off-axis position at the near detector
//   --detector FD   spectra at the far detector
//
// bsim::calcEnuWgt (dk2nu library) gives, for a decay and a point, the energy of
// a neutrino that goes to the point and the probability wgt that it crosses a
// disc of 1 m radius there. With one evaluation per decay at the center of every
// off-axis bin (ND) or at the point detector (FD),
//
//   content(E bin) = (1 / POT) * sum over decays of nimpwt * wgt / pi
//
// in neutrinos / m^2, with POT the sum of dkmeta.pots over the files. Off-axis
// position p (m) is the beam-frame point (-100 p, --y, --z) cm. Parents,
// secondaries and cross sections are those of utils/beamHist.
//
//   direct   prismHist --detector ND -i g4lbne_*.dk2nu.root -o flux_ND.root
//   grid     prismHist --detector ND -i ... --raw -o chunk_N.root   (sums, not divided by POT)
//            hadd merged.root chunk_*.root
//            prismHist --finalize merged.root -o flux_ND.root
//
// Options: prismHist --help. Histograms: docs/utils/prismHist.md
//
// The lines of --angle (flux against the off-axis angle, as flux_vsTheta of eventRatesPrism) are in comments until
// they are tested: search for "angle" and take the "// " off the code lines.

#include <glob.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <map>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "TFile.h"
#include "TGraph.h"
#include "TH1D.h"
#include "TH2D.h"
#include "TKey.h"
#include "TParameter.h"
#include "TROOT.h"
#include "TString.h"
#include "TTree.h"
#include "TVector3.h"

#include "dk2nu/tree/calcLocationWeights.h"
#include "dk2nu/tree/dk2nu.h"
#include "dk2nu/tree/dkmeta.h"

struct Flavor {
  int pdg;
  std::string name;   // in histogram names
  std::string genie;  // in the graph names of a GENIE xsec_graphs.root
  std::string tex;    // in histogram titles
};

const std::vector<Flavor> kFlavors = {
    {14, "numu", "nu_mu", "#nu_{#mu}"},
    {-14, "numubar", "nu_mu_bar", "#bar{#nu}_{#mu}"},
    {12, "nue", "nu_e", "#nu_{e}"},
    {-12, "nuebar", "nu_e_bar", "#bar{#nu}_{e}"},
};

// The two breakdowns of beamHist. Parent: the particle whose decay made the
// neutrino (decay.ptype). Secondary: the particle that left the first proton
// interaction (ancestor[1]). The last entry of each list takes everything else.
struct Species {
  int pdg;
  std::string name;
};

const std::vector<Species> kParents = {
    {211, "piplus"}, {-211, "piminus"}, {321, "kplus"},   {-321, "kminus"},
    {130, "k0l"},    {-13, "muplus"},   {13, "muminus"},  {0, "other"},
};
const std::vector<Species> kSecondaries = {
    {211, "piplus"}, {-211, "piminus"}, {321, "kplus"},  {-321, "kminus"}, {130, "k0l"},
    {-13, "muplus"}, {13, "muminus"},   {2212, "p"},     {2112, "n"},      {0, "other"},
};

int indexOf(const std::vector<Species>& list, int pdg) {
  for (size_t i = 0; i + 1 < list.size(); i++)
    if (list[i].pdg == pdg) return i;
  return list.size() - 1;  // "other"
}

// calcEnuWgt gives the weight for a disc of 100 cm radius
const double kDiscAreaM2 = M_PI;

// Event rates, as in beamHist. The graphs <nu>_Ar40/<xsec> of a GENIE
// xsec_graphs.root give the cross section per argon nucleus in 1e-38 cm^2:
//   kXsecFactor = (Ar40 nuclei per kton) * (1e-38 cm^2) * (1e-4 m^2 / cm^2)
const std::string kXsecTarget = "Ar40";
const double kXsecFactor = 1e6 / (40. * 1.66e-27) * 1e-38 * 1e-4;

// A histogram holds sums of weights, and has this prefix in its name, until
// normalize() divides it by the POT
const std::string kRawPrefix = "raw_";

struct Point {
  std::string name;  // in histogram names
  double x, y, z;    // cm, beam frame
};

const Point kFarDetector = {"DUNEFD", 0., 0., 129700000.};

struct Config {
  std::vector<std::string> inputs;  // dk2nu files, glob patterns allowed
  std::string output = "prismHist.root";
  std::string detector;       // ND or FD
  std::string finalize;       // a --raw file, or a hadd of them, to divide by its POT
  bool raw = false;           // write the sums, not divided by POT
  bool skipBadFiles = false;  // leave out unusable input files instead of stopping
  double zDet = 57400.;       // cm, beam-frame z of the off-axis points, as in beamHist (eventRatesPrism: 56211.79)
  double yDet = 0.;           // cm, beam-frame y of the off-axis points
  double height = 0.;         // cm, also average the flux over this height around yDet; 0: do not
  bool decayPosition = false;  // also make the histograms against the z position of the decay
  // bool angle = false;          // also make the flux against the off-axis angle of the neutrino
  double offAxisMin = -4., offAxisMax = 36.95, offAxisStep = 0.05;  // m
  // GeV. The energy axis starts at 0 and has bins of eStep up to eBreak, and
  // of eStepHigh from there to eMax. With eBreak >= eMax all bins are eStep.
  double eMax = 120., eStep = 0.005, eBreak = 60., eStepHigh = 0.025;
  double breakdownEStep = 0.1;  // GeV, energy bins of the off-axis breakdowns; 0: none
  std::vector<Point> points;  // 1-D spectra at these points: kFarDetector for FD, and every --point
  std::string xsecFile;               // GENIE xsec_graphs.root; empty: no event rates
  std::vector<std::string> xsecList;  // cross sections of xsecFile; empty without xsecFile

  bool offAxis() const { return detector == "ND"; }

  // Bin edges of the energy axis
  std::vector<double> eEdges() const {
    const double eLow = std::min(eBreak, eMax);
    const int nLow = (int)std::lround(eLow / eStep);
    const int nHigh = eBreak < eMax ? (int)std::lround((eMax - eBreak) / eStepHigh) : 0;
    std::vector<double> edges;
    for (int i = 0; i < nLow; i++) edges.push_back(i * eStep);
    edges.push_back(eLow);
    for (int i = 1; i < nHigh; i++) edges.push_back(eBreak + i * eStepHigh);
    if (nHigh > 0) edges.push_back(eMax);
    return edges;
  }
  // Bin edges of the energy axis of the off-axis breakdowns
  std::vector<double> breakdownEdges() const {
    const int n = (int)std::lround(eMax / breakdownEStep);
    std::vector<double> edges;
    for (int i = 0; i < n; i++) edges.push_back(i * breakdownEStep);
    edges.push_back(eMax);
    return edges;
  }
  // Bin edges of the decay position axis, m: 0.5 m bins over the range of eventRatesPrism
  static std::vector<double> decayEdges() {
    std::vector<double> edges;
    for (int i = 0; i <= 520; i++) edges.push_back(-10. + 0.5 * i);
    return edges;
  }
  // Bin edges of the off-axis angle axis, degrees: 0.05 degree bins over the range of eventRatesPrism
  // static std::vector<double> angleEdges() {
  //   std::vector<double> edges;
  //   for (int i = 0; i <= 220; i++) edges.push_back(-3. + 0.05 * i);
  //   return edges;
  // }
  int nOffAxis() const { return (int)std::lround((offAxisMax - offAxisMin) / offAxisStep); }

  // Recorded with every chunk. Chunks that are merged must agree on it.
  std::string settings() const {
    std::ostringstream s;
    s << std::setprecision(12) << "detector=" << detector;
    if (offAxis())
      s << " z=" << zDet << " y=" << yDet << " offaxis=" << offAxisMin << ":" << offAxisMax << ":"
        << offAxisStep << " breakdownE=" << breakdownEStep;
    if (height > 0) s << " height=" << height;
    if (decayPosition) s << " decayposition";
    // if (angle) s << " angle";
    s << " E=0:" << eStep << ":" << eBreak << ":" << eStepHigh << ":" << eMax;
    for (const auto& p : points) s << " " << p.name << "=" << p.x << "," << p.y << "," << p.z;
    s << " xsec=" << (xsecFile.empty() ? "none" : xsecFile.substr(xsecFile.find_last_of('/') + 1));
    for (const auto& xs : xsecList) s << "," << xs;
    return s.str();
  }
};

// The off-axis histograms of one flavor
struct PrismHists {
  TH2D* flux = nullptr;
  TH2D* heightAverage = nullptr;   // only with --height
  TH2D* decayZ = nullptr;          // only with --decay-position
  // TH2D* angle = nullptr;           // only with --angle
  std::vector<TH2D*> byParent;     // in the order of kParents; empty without breakdowns
  std::vector<TH2D*> bySecondary;  // in the order of kSecondaries; empty without breakdowns
};

// The spectra of one flavor at one point detector
struct PointHists {
  TH1D* flux = nullptr;
  TH1D* decayZ = nullptr;          // only with --decay-position
  std::vector<TH1D*> byParent;     // in the order of kParents
  std::vector<TH1D*> bySecondary;  // in the order of kSecondaries
  std::vector<TH1D*> events;       // in the order of Config::xsecList
};

struct Hists {
  std::vector<TH1*> all;    // every histogram; this is what is normalized and written
  TTree* chunks = nullptr;  // MetaTree: one entry per run that is part of the sums
  double pot = 0.;          // POT of all dk2nu files that are part of the sums
  int nfiles = 0;           // number of those files
  // the same histograms as the event loop fills them (empty after --finalize)
  std::vector<PrismHists> prism;               // [flavor]; empty unless --detector ND
  std::vector<std::vector<PointHists>> point;  // [point][flavor]
};

// ------------------------------------------------------------ the event loop

// Expands glob patterns. A name that matches nothing is kept, so that it is
// reported as unreadable instead of being dropped silently. As in beamHist, a
// /pnfs path is read through xrootd.
std::vector<std::string> expandInputs(const std::vector<std::string>& patterns) {
  std::vector<std::string> files;
  for (const auto& p : patterns) {
    glob_t g;
    if (glob(p.c_str(), GLOB_TILDE, NULL, &g) == 0)
      files.insert(files.end(), g.gl_pathv, g.gl_pathv + g.gl_pathc);
    else
      files.push_back(p);
    globfree(&g);
  }
  const std::string full = "/pnfs/fnal.gov/usr", brief = "/pnfs";  // /pnfs/dune is /pnfs/fnal.gov/usr/dune
  const std::string door = "root://fndcadoor.fnal.gov:1094" + full;
  for (auto& f : files) {
    if (f.rfind(full + "/", 0) == 0)
      f.replace(0, full.size(), door);
    else if (f.rfind(brief + "/", 0) == 0)
      f.replace(0, brief.size(), door);
  }
  return files;
}

// Cross-section graphs [flavor][xsec] from the GENIE file, as in beamHist.
// Without --xsec-graph-file every flavor has an empty list.
std::vector<std::vector<TGraph*>> loadXsec(const Config& c) {
  std::vector<std::vector<TGraph*>> graphs(kFlavors.size());
  if (c.xsecFile.empty()) return graphs;
  std::unique_ptr<TFile> f(TFile::Open(c.xsecFile.c_str(), "READ"));
  if (!f || f->IsZombie()) throw std::runtime_error("Cannot open " + c.xsecFile);
  for (size_t k = 0; k < kFlavors.size(); k++)
    for (const auto& xs : c.xsecList) {
      const std::string name = kFlavors[k].genie + "_" + kXsecTarget + "/" + xs;
      auto* g = dynamic_cast<TGraph*>(f->Get(name.c_str()));
      if (!g) throw std::runtime_error(c.xsecFile + " has no graph " + name);
      graphs[k].push_back(static_cast<TGraph*>(g->Clone()));  // the copy outlives the file
    }
  std::cout << "Cross sections on " << kXsecTarget << " from " << c.xsecFile << std::endl;
  return graphs;
}

// Makes one empty histogram and adds it to r.all
template <class H, class... Axes>
H* bookOne(Hists& r, const std::string& name, const std::string& title, Axes... axes) {
  auto* h = new H((kRawPrefix + name).c_str(), title.c_str(), axes...);
  h->Sumw2();
  h->SetDirectory(0);
  r.all.push_back(h);
  return h;
}

void book(const Config& c, Hists& r) {
  const std::string fromParent = "flux from the decay of ", fromSecondary = "flux, first proton interaction gave ";
  const std::string birth = "flux by decay position", birthZ = "decay position z (m)";
  const std::vector<double> e = c.eEdges(), z = c.decayEdges();

  for (size_t k = 0; c.offAxis() && k < kFlavors.size(); k++) {
    const Flavor& f = kFlavors[k];
    const std::string energy = f.tex + " energy (GeV)";
    auto offAxis = [&](const std::string& quantity, const std::string& what, const std::string& axis,
                       const std::vector<double>& edges) {
      return bookOne<TH2D>(r, "Unosc_" + f.name + "_" + quantity + "_DUNEPRISM_LAr_center",
                           f.tex + " " + what + ";" + axis + ";off-axis position (m);" + f.tex + " / m^{2} / POT",
                           (int)edges.size() - 1, edges.data(), c.nOffAxis(), c.offAxisMin, c.offAxisMax);
    };
    PrismHists h;
    h.flux = offAxis("flux", "flux", energy, e);
    if (c.height > 0)
      h.heightAverage = offAxis("flux_height_average", Form("flux averaged over a height of %g cm", c.height), energy, e);
    if (c.decayPosition) h.decayZ = offAxis("prod_zloc", birth, birthZ, z);
    // as flux_vsTheta of eventRatesPrism: every off-axis bin adds its flux at the angle under which the neutrino arrives
    // if (c.angle) {
    //   const std::vector<double> a = c.angleEdges(), coarse = c.breakdownEStep > 0 ? c.breakdownEdges() : e;
    //   h.angle = bookOne<TH2D>(r, "Unosc_" + f.name + "_flux_vsTheta_DUNEPRISM_LAr_center",
    //                           f.tex + " flux by off-axis angle;" + energy + ";off-axis angle #theta_{zx} (deg);" + f.tex + " / m^{2} / POT",
    //                           (int)coarse.size() - 1, coarse.data(), (int)a.size() - 1, a.data());
    // }
    if (c.breakdownEStep > 0) {
      const std::vector<double> coarse = c.breakdownEdges();
      for (const auto& s : kParents)
        h.byParent.push_back(offAxis("flux_parent_" + s.name, fromParent + s.name, energy, coarse));
      for (const auto& s : kSecondaries)
        h.bySecondary.push_back(offAxis("flux_secondary_" + s.name, fromSecondary + s.name, energy, coarse));
    }
    r.prism.push_back(h);
  }

  for (const auto& p : c.points) {
    r.point.emplace_back();
    for (const auto& f : kFlavors) {
      auto spectrum = [&](const std::string& quantity, const std::string& what,
                          const std::string& unit) {
        return bookOne<TH1D>(r, "Unosc_" + f.name + "_" + quantity + "_" + p.name,
                             f.tex + " " + what + " at " + p.name + ";" + f.tex + " energy (GeV);" + unit,
                             (int)e.size() - 1, e.data());
      };
      const std::string perArea = f.tex + " / m^{2} / POT";
      PointHists h;
      h.flux = spectrum("flux", "flux", perArea);
      if (c.decayPosition)
        h.decayZ = bookOne<TH1D>(r, "Unosc_" + f.name + "_prod_zloc_" + p.name,
                                 f.tex + " " + birth + " at " + p.name + ";" + birthZ + ";" + perArea,
                                 (int)z.size() - 1, z.data());
      for (const auto& s : kParents)
        h.byParent.push_back(spectrum("flux_parent_" + s.name, fromParent + s.name, perArea));
      for (const auto& s : kSecondaries)
        h.bySecondary.push_back(spectrum("flux_secondary_" + s.name, fromSecondary + s.name, perArea));
      for (const auto& xs : c.xsecList)
        h.events.push_back(spectrum(xs, xs + " events", "events / kton / POT"));
      r.point.back().push_back(h);
    }
  }
}

// Energy (GeV) of a neutrino from this decay that goes to the point, and
// w = nimpwt * wgt / pi, the number of such neutrinos per m^2 there.
//
// Status of calcEnuWgt: 0 fine. 1 parent type unknown, 2 neutrino type
// impossible in a muon decay: skipDecay, it is the same at every point. 3 muon
// decay without the kinematics of the muon's parent: the weight is the
// unpolarized one and is used, as in eventRatesPrism and beamHist. 4 negative
// polarization weight at this point: skipPoint.
enum class Weight { ok, skipPoint, skipDecay };

Weight weightAt(const bsim::Dk2Nu* dk2nu, const TVector3& point, double& enu, double& w) {
  double wgt = 0;
  const int status = bsim::calcEnuWgt(dk2nu, point, enu, wgt);
  if (status == 1 || status == 2) return Weight::skipDecay;
  if ((status != 0 && status != 3) || !std::isfinite(enu) || !std::isfinite(wgt) || enu < 0 || wgt < 0)
    return Weight::skipPoint;
  w = dk2nu->decay.nimpwt * wgt / kDiscAreaM2;
  return Weight::ok;
}

// One decay into the off-axis histograms: one evaluation at the center of every
// off-axis bin, and with --height one more at ownHeight (cm) for the height
// average. Returns false if dk2nu cannot weight this decay.
bool addPrism(const Config& c, const bsim::Dk2Nu* dk2nu, PrismHists& h, int parent, int secondary,
              double ownHeight, Long64_t& nRejected) {
  TH2D* byParent = h.byParent.empty() ? nullptr : h.byParent[parent];
  TH2D* bySecondary = h.bySecondary.empty() ? nullptr : h.bySecondary[secondary];
  const int n = c.nOffAxis();
  for (int i = 0; i < n; i++) {
    const double offAxis = c.offAxisMin + (i + 0.5) * c.offAxisStep;  // m, bin center
    double enu = 0, w = 0;
    const Weight weight = weightAt(dk2nu, TVector3(-100. * offAxis, c.yDet, c.zDet), enu, w);
    if (weight == Weight::skipDecay) return false;
    if (weight == Weight::skipPoint) {
      nRejected++;
      continue;
    }
    h.flux->Fill(enu, offAxis, w);  // energies above eMax go to the overflow bin
    if (byParent) byParent->Fill(enu, offAxis, w);
    if (bySecondary) bySecondary->Fill(enu, offAxis, w);
    if (h.decayZ) h.decayZ->Fill(dk2nu->decay.vz / 100., offAxis, w);
    // angle between the beam axis and the way of the neutrino from its decay to this bin, in the horizontal plane
    // if (h.angle)
    //   h.angle->Fill(enu, std::atan2(100. * offAxis + dk2nu->decay.vx, c.zDet - dk2nu->decay.vz) * 180. / M_PI, w);
    if (h.heightAverage) {
      if (weightAt(dk2nu, TVector3(-100. * offAxis, ownHeight, c.zDet), enu, w) == Weight::ok)
        h.heightAverage->Fill(enu, offAxis, w);
      else
        nRejected++;
    }
  }
  return true;
}

// Spectra at one point detector: flux, flux by parent and by secondary, events.
// Returns false if dk2nu cannot weight this decay.
bool addPoint(const Point& p, const bsim::Dk2Nu* dk2nu, PointHists& h, int parent, int secondary,
              const std::vector<TGraph*>& xsec, Long64_t& nRejected) {
  double enu = 0, w = 0;
  const Weight weight = weightAt(dk2nu, TVector3(p.x, p.y, p.z), enu, w);
  if (weight == Weight::skipDecay) return false;
  if (weight == Weight::skipPoint) {
    nRejected++;
    return true;
  }
  h.flux->Fill(enu, w);
  if (h.decayZ) h.decayZ->Fill(dk2nu->decay.vz / 100., w);
  h.byParent[parent]->Fill(enu, w);
  h.bySecondary[secondary]->Fill(enu, w);
  // a graph is extrapolated below its first point, where it can go negative
  for (size_t k = 0; k < h.events.size(); k++)
    h.events[k]->Fill(enu, w * std::max(0., xsec[k]->Eval(enu)) * kXsecFactor);
  return true;
}

// Reads all input files. A file must hold both dk2nu trees and a POT. Its POT
// is counted only after all its decays were read, so that POT and decays
// cannot get out of step.
Hists fill(const Config& c, const std::vector<std::vector<TGraph*>>& xsec) {
  const auto files = expandInputs(c.inputs);
  std::cout << "Detector " << c.detector << ". Reading " << files.size() << " files, first: " << files[0]
            << std::endl;
  Hists r;
  book(c, r);
  double bytes = 0;
  for (const TH1* h : r.all) bytes += 16. * h->GetNcells();  // 8 for the content, 8 for its error
  std::cout << r.all.size() << " histograms, " << bytes / 1e9 << " GB" << std::endl;

  bsim::Dk2Nu dk2nuObject;
  bsim::DkMeta dkmetaObject;
  bsim::Dk2Nu* dk2nu = &dk2nuObject;
  bsim::DkMeta* dkmeta = &dkmetaObject;

  std::string firstUsed;  // first file that is part of the sums
  int nSkipped = 0;
  Long64_t nRead = 0, nUsed = 0, nOtherFlavor = 0, nBadWeight = 0, nUnsupported = 0, nRejected = 0, nNoChain = 0;

  for (const auto& fname : files) {
    // a file is checked completely before any of it is filled
    std::string problem;
    double filePot = 0;
    TTree* dk2nuTree = nullptr;
    TTree* dkmetaTree = nullptr;
    std::unique_ptr<TFile> f(TFile::Open(fname.c_str(), "READ"));
    if (!f || f->IsZombie()) {
      problem = "cannot be opened";
    } else {
      dk2nuTree = dynamic_cast<TTree*>(f->Get("dk2nuTree"));
      dkmetaTree = dynamic_cast<TTree*>(f->Get("dkmetaTree"));
      if (!dk2nuTree || !dkmetaTree) {
        problem = "has no dk2nuTree or no dkmetaTree";
      } else if (dk2nuTree->SetBranchAddress("dk2nu", &dk2nu) < 0 ||
                 dkmetaTree->SetBranchAddress("dkmeta", &dkmeta) < 0) {
        problem = "has no readable dk2nu or dkmeta branch";
      } else {
        bool readable = true;
        for (Long64_t i = 0; i < dkmetaTree->GetEntries(); i++) {
          readable = readable && dkmetaTree->GetEntry(i) > 0;
          filePot += dkmeta->pots;
        }
        if (!readable || !(filePot > 0) || !std::isfinite(filePot))
          problem = "has no readable POT in its dkmetaTree";
      }
    }
    if (!problem.empty()) {
      if (!c.skipBadFiles)
        throw std::runtime_error(fname + " " + problem + " (--skip-bad-files leaves such files out)");
      std::cout << "Skipping " << fname << ": " << problem << std::endl;
      nSkipped++;
      continue;
    }

    const Long64_t n = dk2nuTree->GetEntries();
    Long64_t nUsedInFile = 0;
    for (Long64_t i = 0; i < n; i++, nRead++) {
      // the histograms already hold part of this file, so it cannot be skipped any more
      if (dk2nuTree->GetEntry(i) <= 0)
        throw std::runtime_error("Read error in " + fname + " at entry " + std::to_string(i));
      if (nRead % 100000 == 0) std::cout << "  " << nRead << " decays" << std::endl;

      int iflav = -1;
      for (size_t k = 0; k < kFlavors.size(); k++)
        if (dk2nu->decay.ntype == kFlavors[k].pdg) iflav = k;
      const double nimpwt = dk2nu->decay.nimpwt;
      const int parent = indexOf(kParents, dk2nu->decay.ptype);
      // A file written without the ancestor chain (Config KeepDk2Nu) has one dummy entry in its place
      const bool hasChain = dk2nu->ancestor.size() > 1;
      const int secondary = indexOf(kSecondaries, hasChain ? dk2nu->ancestor[1].pdg : 0);
      if (iflav < 0) {
        nOtherFlavor++;
      } else if (!(nimpwt > 0) || !std::isfinite(nimpwt)) {
        nBadWeight++;
      } else {
        // height average: multiples of the golden ratio spread the decays evenly over the height, and depend
        // only on the entry number, so that merged jobs give the result of a single run
        const double ownHeight = c.yDet + c.height * (std::fmod((i + 0.5) * 0.6180339887498949, 1.) - 0.5);
        // a decay that dk2nu cannot weight fails at its first evaluation, before anything is filled
        bool weighted = !c.offAxis() || addPrism(c, dk2nu, r.prism[iflav], parent, secondary, ownHeight, nRejected);
        for (size_t p = 0; weighted && p < c.points.size(); p++)
          weighted = addPoint(c.points[p], dk2nu, r.point[p][iflav], parent, secondary, xsec[iflav], nRejected);
        if (weighted) {
          nUsedInFile++;
          if (!hasChain) nNoChain++;
        } else {
          nUnsupported++;
        }
      }
    }
    if (n > 0 && nUsedInFile == 0)
      throw std::runtime_error("None of the " + std::to_string(n) + " decays in " + fname +
                               " could be used; is its dk2nu branch what this program expects?");
    nUsed += nUsedInFile;
    r.pot += filePot;
    if (r.nfiles++ == 0) firstUsed = fname;
  }

  if (r.nfiles == 0) throw std::runtime_error("No usable input file");
  std::cout << "Files read: " << r.nfiles << ", skipped: " << nSkipped << "\n"
            << "POT from dkmetaTree: " << r.pot << "\n"
            << "Decays: " << nRead << " read, " << nUsed << " used. Not used: " << nOtherFlavor
            << " of a flavor that is not histogrammed, " << nBadWeight
            << " with zero or bad importance weight, " << nUnsupported
            << " with a parent or decay that dk2nu cannot weight.\n"
            << "Rejected weight evaluations of used decays: " << nRejected << std::endl;
  if (nUsed == 0) std::cout << "Warning: no decay was used, all histograms are empty" << std::endl;
  if (nNoChain > 0)
    std::cout << "Warning: " << nNoChain << " used decays have no ancestor chain (dk2nu files written with Config KeepDk2Nu "
              << "and without \"ancestor\" or \"ppfx\"). Their flux is in the secondary \"other\"." << std::endl;

  // The record of this run. hadd appends the records of all chunks, so a
  // merged file shows what went into it, and --finalize gets the POT from it.
  r.chunks = new TTree("MetaTree", "One entry per prismHist run");
  r.chunks->SetDirectory(0);
  std::string settings = c.settings();
  r.chunks->Branch("first_input", &firstUsed);
  r.chunks->Branch("pot", &r.pot);
  r.chunks->Branch("nfiles", &r.nfiles);
  r.chunks->Branch("decays", &nRead);
  r.chunks->Branch("settings", &settings);
  r.chunks->Fill();
  r.chunks->ResetBranchAddresses();
  return r;
}

// --------------------------------------------------- --finalize and output

// Reads a --raw file or a hadd of --raw files: every histogram with the raw
// prefix, whatever points and cross sections the chunks were made with. The
// POT is the sum over the chunks recorded in its MetaTree.
Hists readRaw(const std::string& name) {
  TFile in(name.c_str(), "READ");
  if (in.IsZombie()) throw std::runtime_error("Cannot open " + name);
  const std::string notRaw = name + " is not a --raw file or a hadd of --raw files";
  auto* chunks = dynamic_cast<TTree*>(in.Get("MetaTree"));
  if (!chunks || in.Get("total_pots")) throw std::runtime_error(notRaw);

  Hists r;
  std::string settingsObject, firstSettings;
  std::string* settings = &settingsObject;
  double pot = 0;
  int nfiles = 0;
  if (chunks->SetBranchAddress("settings", &settings) < 0 ||
      chunks->SetBranchAddress("pot", &pot) < 0 || chunks->SetBranchAddress("nfiles", &nfiles) < 0)
    throw std::runtime_error(notRaw);
  for (Long64_t i = 0; i < chunks->GetEntries(); i++) {
    if (chunks->GetEntry(i) <= 0) throw std::runtime_error("Cannot read the MetaTree of " + name);
    if (i == 0) firstSettings = *settings;
    if (*settings != firstSettings)
      throw std::runtime_error("The chunks in " + name + " were made with different settings:\n  " +
                               firstSettings + "\n  " + *settings);
    r.pot += pot;
    r.nfiles += nfiles;
  }
  chunks->ResetBranchAddresses();
  if (!(r.pot > 0)) throw std::runtime_error(notRaw + ": it records no POT");
  gROOT->cd();  // the copy must not belong to the input file, which is closed on return
  r.chunks = chunks->CloneTree(-1);
  r.chunks->SetDirectory(0);

  TIter nextKey(in.GetListOfKeys());
  while (auto* key = static_cast<TKey*>(nextKey())) {
    if (std::string(key->GetName()).rfind(kRawPrefix, 0) != 0) continue;
    auto* h = dynamic_cast<TH1*>(key->ReadObj());
    if (!h) throw std::runtime_error(notRaw + ": " + key->GetName() + " is not a histogram");
    h->SetDirectory(0);
    r.all.push_back(h);
  }
  if (r.all.empty()) throw std::runtime_error(notRaw + ": it has no " + kRawPrefix + " histograms");
  std::cout << "Read " << r.all.size() << " histograms of " << r.chunks->GetEntries() << " chunks, "
            << r.nfiles << " dk2nu files, POT " << r.pot << std::endl;
  return r;
}

// Divides the sums by the POT and takes the raw prefix off the names
void normalize(Hists& r) {
  for (TH1* h : r.all) {
    h->Scale(1. / r.pot);
    h->SetName(std::string(h->GetName()).substr(kRawPrefix.size()).c_str());
  }
}

// Writes the histograms and the MetaTree. A final file also gets the POT
// parameters of the eventRatesPrism files, which hadd adds up, and nfinal:
// it is 1, and N if N final files were merged by mistake, which gives
// histograms N times too large.
void write(TFile& out, const Hists& r, bool isFinal) {
  out.cd();
  for (TH1* h : r.all) h->Write();
  r.chunks->Write();
  if (isFinal) {
    TParameter<double>("total_pots", r.pot).Write();
    TParameter<int>("nfiles", r.nfiles).Write();
    // with this, the factor K = potperfile * nfiles / total_pots of the old procedure is 1
    TParameter<double>("potperfile", r.pot / r.nfiles).Write();
    TParameter<int>("nfinal", 1).Write();
  }
  out.Close();
  if (out.TestBit(TFile::kWriteError))
    throw std::runtime_error(std::string("Error while writing ") + out.GetName() + " (disk full?)");
}

// ------------------------------------------------------------- command line

void printHelp() {
  const Config d;
  std::cout << std::setprecision(10)
            << "Usage: prismHist --detector ND|FD -i FILES... [-o OUT] [options]\n"
            << "       prismHist --finalize MERGED_RAW [-o OUT]\n\n"
            << "  --detector ND|FD      ND: flux against off-axis position at the near detector\n"
            << "                        FD: spectra at the far detector, the point " << kFarDetector.name
            << " at\n                        " << kFarDetector.x << " " << kFarDetector.y << " "
            << kFarDetector.z << " cm\n"
            << "  -i, --input FILES...  dk2nu files; glob patterns may be quoted\n"
            << "  -o, --output FILE     output file [" << d.output << "]\n"
            << "  --raw                 write the sums, not divided by POT, for hadd then --finalize\n"
            << "  --finalize FILE       divide a --raw file, or a hadd of them, by its POT\n"
            << "  --skip-bad-files      leave out unusable input files instead of stopping\n"
            << "  --emax GEV            upper edge of the energy axis [" << d.eMax << "]\n"
            << "  --estep GEV           energy bin width up to --ebreak [" << d.eStep << "]\n"
            << "  --ebreak GEV          energy from which the bins are wider; >= emax: nowhere ["
            << d.eBreak << "]\n"
            << "  --estep-high GEV      energy bin width from --ebreak to --emax [" << d.eStepHigh << "]\n"
            << "  --point NAME X Y Z    also spectra at this point detector, position in cm; may be\n"
            << "                        repeated; the name " << kFarDetector.name << " moves the far detector\n"
            << "  --decay-position      also the flux against the z position of the decay\n"
            << "  --xsec-graph-file F   GENIE xsec_graphs.root: also event rates at the point detectors\n"
            << "  --xsec-list A,B       cross sections of that file to use [tot_cc,tot_nc]\n"
            << "Only with --detector ND:\n"
            << "  --z CM                beam-frame z of the off-axis sampling points [" << d.zDet << "]\n"
            << "  --y CM                beam-frame y of the off-axis sampling points [" << d.yDet << "]\n"
            << "  --height CM           also the flux averaged over this height, centered at --y; 0: do not\n"
            << "                        make it [" << d.height << "]\n"
            // << "  --angle               also the flux against the off-axis angle of the neutrino (degrees)\n"
            << "  --offaxis-min M       first off-axis edge; positive = negative beam-frame x ["
            << d.offAxisMin << "]\n"
            << "  --offaxis-max M       last off-axis edge [" << d.offAxisMax << "]\n"
            << "  --offaxis-step M      off-axis bin width [" << d.offAxisStep << "]\n"
            << "  --breakdown-estep GEV energy bin width of the off-axis histograms by parent and by\n"
            << "                        secondary; 0: do not make them [" << d.breakdownEStep << "]" << std::endl;
}

// Returns false if help was asked for
bool parseArgs(int argc, char* argv[], Config& c) {
  const std::map<std::string, double*> numbers = {
      {"--emax", &c.eMax}, {"--estep", &c.eStep}, {"--ebreak", &c.eBreak}, {"--estep-high", &c.eStepHigh}};
  const std::map<std::string, double*> offAxisNumbers = {
      {"--z", &c.zDet},
      {"--y", &c.yDet},
      {"--height", &c.height},
      {"--offaxis-min", &c.offAxisMin},
      {"--offaxis-max", &c.offAxisMax},
      {"--offaxis-step", &c.offAxisStep},
      {"--breakdown-estep", &c.breakdownEStep}};
  std::string offAxisOption;  // an option that was given and applies only to --detector ND
  const std::map<std::string, bool*> flags = {
      {"--raw", &c.raw}, {"--skip-bad-files", &c.skipBadFiles}, {"--decay-position", &c.decayPosition}};
  // "-4" is a value; "-o" and "--output" are options
  auto isOption = [](const std::string& a) {
    return a.rfind("--", 0) == 0 || a == "-i" || a == "-o" || a == "-h";
  };
  bool settingsGiven = false;  // anything but input, output, finalize
  std::vector<std::string> xsecList = {"tot_cc", "tot_nc"};
  bool xsecListGiven = false;

  for (int i = 1; i < argc; i++) {
    const std::string a = argv[i];
    auto value = [&]() -> std::string {
      if (i + 1 >= argc || isOption(argv[i + 1])) throw std::runtime_error("Option " + a + " needs a value");
      return argv[++i];
    };
    auto number = [&]() {
      const std::string v = value();
      char* end = nullptr;
      const double x = std::strtod(v.c_str(), &end);
      if (v.empty() || *end != '\0' || !std::isfinite(x))
        throw std::runtime_error("Bad value '" + v + "' for " + a);
      return x;
    };
    if (a == "-h" || a == "--help") {
      printHelp();
      return false;
    } else if (a == "-i" || a == "--input") {
      c.inputs.push_back(value());
      while (i + 1 < argc && !isOption(argv[i + 1])) c.inputs.push_back(argv[++i]);
      continue;
    } else if (a == "-o" || a == "--output") {
      c.output = value();
      continue;
    } else if (a == "--finalize") {
      c.finalize = value();
      continue;
    } else if (flags.count(a)) {
      *flags.at(a) = true;
    // } else if (a == "--angle") {
    //   c.angle = true;
    //   offAxisOption = a;
    } else if (a == "--detector") {
      c.detector = value();
      if (c.detector != "ND" && c.detector != "FD")
        throw std::runtime_error("--detector is ND or FD, not '" + c.detector + "'");
    } else if (numbers.count(a)) {
      *numbers.at(a) = number();
    } else if (offAxisNumbers.count(a)) {
      *offAxisNumbers.at(a) = number();
      offAxisOption = a;
    } else if (a == "--point") {
      Point p;
      p.name = value();
      if (!std::isalpha((unsigned char)p.name[0]) ||
          !std::all_of(p.name.begin(), p.name.end(), [](unsigned char ch) { return std::isalnum(ch) || ch == '_'; }))
        throw std::runtime_error("--point takes NAME X Y Z; '" + p.name + "' is not a name");
      p.x = number();
      p.y = number();
      p.z = number();
      auto same = std::find_if(c.points.begin(), c.points.end(), [&](const Point& q) { return q.name == p.name; });
      if (same != c.points.end())
        *same = p;
      else
        c.points.push_back(p);
    } else if (a == "--xsec-graph-file") {
      c.xsecFile = value();
    } else if (a == "--xsec-list") {
      xsecList.clear();
      std::stringstream list(value());
      for (std::string xs; std::getline(list, xs, ',');)
        if (!xs.empty()) xsecList.push_back(xs);
      if (xsecList.empty()) throw std::runtime_error("--xsec-list is empty");
      xsecListGiven = true;
    } else {
      throw std::runtime_error("Unknown option " + a + " (see --help)");
    }
    settingsGiven = true;
  }
  if (c.xsecFile.empty() && xsecListGiven) throw std::runtime_error("--xsec-list needs --xsec-graph-file");
  if (!c.xsecFile.empty()) c.xsecList = xsecList;

  if (c.finalize.empty() == c.inputs.empty())
    throw std::runtime_error("Give either --input or --finalize (see --help)");
  if (c.output.empty()) throw std::runtime_error("--output is empty");
  if (!c.finalize.empty() && settingsGiven)
    throw std::runtime_error("--finalize takes only --output: the settings of the chunks are used");
  if (c.output == c.finalize) throw std::runtime_error("--output would overwrite the --finalize input");
  if (!c.finalize.empty()) return true;

  if (c.detector.empty()) throw std::runtime_error("Give --detector ND or --detector FD (see --help)");
  if (!c.offAxis() && !offAxisOption.empty())
    throw std::runtime_error(offAxisOption + " applies only to --detector ND");
  if (c.height < 0) throw std::runtime_error("--height is negative");
  const bool farGiven = std::any_of(c.points.begin(), c.points.end(),
                                    [](const Point& p) { return p.name == kFarDetector.name; });
  if (c.detector == "FD" && !farGiven) c.points.insert(c.points.begin(), kFarDetector);
  if (c.points.empty() && !c.xsecFile.empty())
    throw std::runtime_error("--xsec-graph-file needs a point detector (--detector FD, or --point): "
                             "event rates are not made against off-axis position");
  return true;
}

// Stops before any work is done if the axes cannot be made. The numbers of
// bins are doubles here, so that an absurd bin width is refused, not wrapped.
void checkAxes(const Config& c) {
  // the number of bins of this width in this range; 0 if it is not a whole number of at least 1
  auto bins = [](double range, double width) {
    const double n = width > 0 ? range / width : 0.;
    return n > 0.5 && std::abs(n - std::round(n)) < 1e-6 ? std::round(n) : 0.;
  };
  const double nLow = bins(std::min(c.eBreak, c.eMax), c.eStep);
  const double nHigh = c.eBreak < c.eMax ? bins(c.eMax - c.eBreak, c.eStepHigh) : 0.;
  const bool offAxis = c.offAxis();
  const double nOffAxis = offAxis ? bins(c.offAxisMax - c.offAxisMin, c.offAxisStep) : 0.;
  const double nBreakdown = offAxis && c.breakdownEStep > 0 ? bins(c.eMax, c.breakdownEStep) : 0.;
  if (nLow == 0)
    throw std::runtime_error("--ebreak (or --emax, if it is smaller) must be a whole number of --estep bins");
  if (c.eBreak < c.eMax && nHigh == 0)
    throw std::runtime_error("--emax - --ebreak must be a whole number of --estep-high bins");
  if (offAxis && nOffAxis == 0)
    throw std::runtime_error("--offaxis-max - --offaxis-min must be a whole number of --offaxis-step bins");
  if (offAxis && (c.breakdownEStep < 0 || (c.breakdownEStep > 0 && nBreakdown == 0)))
    throw std::runtime_error("--emax must be a whole number of --breakdown-estep bins");
  // 16 bytes per bin: 8 for the content, 8 for its error
  const double bytes = 16. * (std::max(nLow + nHigh, nBreakdown) + 2.) * (offAxis ? nOffAxis + 2. : 1.);
  if (bytes > 1e9)
    throw std::runtime_error("One histogram would take " + std::to_string(bytes / 1e9) +
                             " GB, more than ROOT can write (1 GB); use wider bins or a smaller range");
}

int main(int argc, char* argv[]) {
  Config c;
  std::string part;  // the unfinished output; it gets its final name only when it is complete
  try {
    if (!parseArgs(argc, argv, c)) return 0;
    std::vector<std::vector<TGraph*>> xsec;
    if (c.finalize.empty()) {
      checkAxes(c);
      xsec = loadXsec(c);
    }

    // opened before the event loop, so that a bad output path fails at once
    TFile out((c.output + ".part").c_str(), "RECREATE");
    if (out.IsZombie()) throw std::runtime_error("Cannot write " + c.output + ".part");
    part = c.output + ".part";

    Hists r = c.finalize.empty() ? fill(c, xsec) : readRaw(c.finalize);
    if (!c.raw) normalize(r);
    write(out, r, !c.raw);
    if (std::rename(part.c_str(), c.output.c_str()) != 0)
      throw std::runtime_error("Cannot rename " + part + " to " + c.output);
    std::cout << "Wrote " << c.output << (c.raw ? " (sums: hadd, then --finalize)" : "") << std::endl;
  } catch (const std::exception& e) {
    std::cerr << "prismHist: " << e.what() << std::endl;
    if (!part.empty()) std::remove(part.c_str());
    return 1;
  }
  return 0;
}
