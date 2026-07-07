#pragma once
#include <iostream>
#include <vector>

struct particle_t {
    int pdg;
    std::string name;
    std::string latex;
};

std::vector<particle_t> ptable = {
  {  14, "nu_mu"    , "#nu_{#mu}"       },
  { -14, "nu_mu_bar", "#bar{#nu}_{#mu}" },
  {  12, "nu_e"     , "#nu_{e}"         },
  { -12, "nu_e_bar" , "#bar{#nu}_{e}"   },
  { 321, "kplus"    , "K^{+}"           },
  {-321, "kminus"   , "K^{-}"           },
  { 130, "k0l"      , "K^{0}_{L}"       },
  { 211, "piplus"   , "#pi^{+}"         },
  {-211, "piminus"  , "#pi^{-}"         },
  { -13, "muplus"   , "#mu^{+}"         },
  {  13, "muminus"  , "#mu^{-}"         },
  {2212, "p"        , "p"               },
  {2112, "n"        , "n"               },
  {9999, "other"    , "other"           }
};

int getPDGcode(std::string name)
{
  for (const auto& p : ptable) 
    if (p.name == name) return p.pdg;
  std::cout<<"Particle "<<name<<" not in particle table"<<std::endl;
  std::exit(EXIT_FAILURE);
}

std::string getParticleName(int pdg)
{
  for (const auto& p : ptable) 
    if (p.pdg == pdg) return p.name;
  std::cout<<"Particle "<<pdg<<" not in particle table"<<std::endl;
  std::exit(EXIT_FAILURE);
}

std::string getParticleNameLtx(int pdg)
{
  for (const auto& p : ptable) 
    if (p.pdg == pdg) return p.latex;
   std::cout<<"Particle "<<pdg<<" not in particle table"<<std::endl;
   std::exit(EXIT_FAILURE);
}

std::string getParticleNameLtx(std::string name)
{
  return getParticleNameLtx(getPDGcode(name));
}
