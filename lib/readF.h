#pragma once
#include <string>
#include <vector>

extern std::string mode;
extern double g;
extern double d;
extern double p_atm;
extern double inlet_v;
extern double inlet_p;
extern double p_vapor;
extern double lSys;

struct pipe {
  double a, h, p; // area (m^2), height (m), position along the pipe (m)
};

bool readConfig(const std::string &path, std::vector<pipe> &pipes);
