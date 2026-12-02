#include "lib/readF.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>
using namespace std;

// defaults (overwritten by the config file)
string mode = "tank";
double g = 9.8;
double d = 1000.0;
double p_atm = 101325.0;
double inlet_v = 2.00;
double inlet_p = 200000;
double p_vapor = 2300;
double lSys = 10.00;

static string trim(const string &s) {
  size_t b = s.find_first_not_of(" \t\r\n");
  if (b == string::npos)
    return "";
  size_t e = s.find_last_not_of(" \t\r\n");
  return s.substr(b, e - b + 1);
}

static bool fail(int line, const string &msg) {
  cerr << "config error (line " << line << "): " << msg << "\n";
  return false;
}

bool readConfig(const string &path, vector<pipe> &pipes) {
  ifstream f(path);
  if (!f) {
    cerr << "cannot open " << path << "\n";
    return false;
  }

  pipes.clear();
  string line;
  int n = 0;

  while (getline(f, line)) {
    n++;

    size_t c = line.find('#'); // strip comments
    if (c != string::npos)
      line.erase(c);
    line = trim(line);
    if (line.empty())
      continue;

    // pipe segment: {area, height, position}
    if (line[0] == '{') {
      size_t close = line.find('}');
      if (close == string::npos)
        return fail(n, "missing '}'");
      string body = line.substr(1, close - 1);
      replace(body.begin(), body.end(), ',', ' ');
      istringstream ss(body);
      pipe s;
      if (!(ss >> s.a >> s.h >> s.p))
        return fail(n, "segment needs 3 numbers: {area, height, position}");
      pipes.push_back(s);
      continue;
    }

    // key = value
    size_t eq = line.find('=');
    if (eq == string::npos)
      return fail(n, "expected 'key = value'");
    string key = trim(line.substr(0, eq));
    string val = trim(line.substr(eq + 1));

    try {
      if (key == "mode")
        mode = val;
      else if (key == "g")
        g = stof(val);
      else if (key == "d")
        d = stof(val);
      else if (key == "p_atm")
        p_atm = stof(val);
      else if (key == "inlet_v")
        inlet_v = stof(val);
      else if (key == "inlet_p")
        inlet_p = stof(val);
      else if (key == "p_vapor")
        p_vapor = stof(val);
      else if (key == "lSys")
        lSys = stof(val);
      else
        cerr << "warning (line " << n << "): unknown key '" << key << "'\n";
    } catch (...) {
      return fail(n, "bad number for '" + key + "'");
    }
  }

  // validation
  if (mode != "tank" && mode != "inlet")
    return fail(0, "mode must be 'tank' or 'inlet'");
  if (pipes.size() < 2)
    return fail(0, "need at least 2 pipe segments");
  if (fabs(pipes.front().p) > 1e-4)
    return fail(0, "first segment position must be 0.0");
  if (fabs(pipes.back().p - lSys) > 1e-4)
    return fail(0, "last segment position must equal lSys");
  for (size_t i = 0; i < pipes.size(); i++) {
    if (pipes[i].a <= 0)
      return fail(0, "pipe area must be > 0");
    if (i > 0 && pipes[i].p <= pipes[i - 1].p)
      return fail(0, "positions must be increasing");
  }
  if (mode == "tank" && pipes.back().h >= 0)
    cerr << "warning: tank mode but the outlet is not below the water level "
            "(no flow)\n";

  return true;
}
