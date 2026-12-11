// Replays recorded CSV files through the REAL gesture.cpp, as if the board were running.
// Calls gestureRead() every 8 ms of simulated time, like the main sketch does.
// Usage: replay <file.csv> ...      Prints one line per detected gesture and a summary per file.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include "Arduino.h"
#include "gesture.h"   // found through the -I folder given to run_host_test.sh

uint32_t g_now_us = 0;
FakeSerial Serial;
#include "Arduino_BMI270_BMM150.h"
FakeIMU IMU;

struct Row { double t; float gx, gy, gz; };
static std::vector<Row> rows;
static size_t nextRow = 0;

bool FakeIMU::gyroscopeAvailable() {
  return nextRow < rows.size() && rows[nextRow].t * 1000.0 <= g_now_us;
}
void FakeIMU::readGyroscope(float& x, float& y, float& z) {
  x = rows[nextRow].gx; y = rows[nextRow].gy; z = rows[nextRow].gz; nextRow++;
}

int main(int argc, char** argv) {
  int bad = 0;
  for (int a = 1; a < argc; a++) {
    std::ifstream f(argv[a]);
    std::string line; std::getline(f, line);
    // columns: person,label,count,t_ms,ax,ay,az,gx,gy,gz
    rows.clear(); nextRow = 0; std::string label, person; double t0 = -1;
    while (std::getline(f, line)) {
      std::stringstream ss(line); std::string c; std::vector<std::string> v;
      while (std::getline(ss, c, ',')) v.push_back(c);
      if (v.size() < 10) continue;
      person = v[0]; label = v[1];
      double t = atof(v[3].c_str()); if (t0 < 0) t0 = t;
      rows.push_back({t - t0, (float)atof(v[7].c_str()), (float)atof(v[8].c_str()), (float)atof(v[9].c_str())});
    }
    // After the recording ends, the hand is still: 1.5 s of zero readings every 10 ms, like the real sensor keeps sending.
    // Without this a shake that lasts to the end of the file could never be seen to end (12/11, ShakeEnd).
    if (!rows.empty()) {
      double last = rows.back().t;
      for (double t = last + 10; t <= last + 1500; t += 10) rows.push_back({t, 0.0f, 0.0f, 0.0f});
    }
    g_now_us = 0;
    gestureBegin();
    int n_up = 0, n_down = 0, n_shake = 0, n_end = 0;
    bool open = false, pairsOk = true;
    std::string durations;  // shake lengths in ms, for a sanity check  // every Shake must be followed by exactly one ShakeEnd
    double endMs = rows.empty() ? 0 : rows.back().t + 100;  // the still tail is already in rows
    for (g_now_us = 0; g_now_us < endMs * 1000.0; g_now_us += 8000) {
      GestureEvent e = gestureRead();
      if (e.type == Gesture::FlickUp) n_up++;
      if (e.type == Gesture::FlickDown) n_down++;
      if (e.type == Gesture::Shake) { n_shake++; if (open) pairsOk = false; open = true; }
      if (e.type == Gesture::ShakeEnd) {
        n_end++; if (!open) pairsOk = false; open = false;
        durations += " " + std::to_string(e.durationMs);
      }
    }
    if (open) pairsOk = false;
    const char* base = strrchr(argv[a], '/'); base = base ? base + 1 : argv[a];
    // verdict: gesture files should only produce their own gesture; rest/other nothing
    bool ok = true;
    std::string L = label;
    if (L == "flick_up") ok = (n_down == 0 && n_shake == 0 && n_up > 0);
    else if (L == "flick_down") ok = (n_up == 0 && n_shake == 0 && n_down > 0);
    else if (L == "shake") ok = (n_up == 0 && n_down == 0 && n_shake > 0);
    else ok = (n_up + n_down + n_shake == 0);
    if (!pairsOk) ok = false;
    if (!ok) bad++;
    printf("%-4s %-40s %-10s up=%d down=%d shake=%d shake_end=%d%s%s\n", ok ? "ok" : "BAD", base, label.c_str(), n_up, n_down, n_shake, n_end,
           durations.empty() ? "" : "  ms:", durations.c_str());
  }
  printf("files with a wrong result: %d\n", bad);
  return bad ? 1 : 0;
}
