// Alias measurement for Hoover: each mode on a held note at 48 kHz with
// modulation off (detune, chorus, drift, PWM depth, dive, sub and drive at 0),
// worst folded harmonic in dBc (see alias.h). High C (C6, 1046.5 Hz) and C4
// (261.6 Hz); the band-limited modes must stay below -90 dBc. Then the time
// for 8 voices on high notes (desktop, relative only).
//
// Build & run:  ./test/run.sh
#include <chrono>
#include <cmath>
#include <cstdio>
#include <vector>
#include "alias.h"
#include "hoover_dsp.h"

using namespace hoover;

static void staticPatch(Engine &e, int mode) {
  e.params = Params();
  e.params.mode = mode;
  e.params.detune = 0.f;
  e.params.dive = 0.f;
  e.params.pwm = 0.f;
  e.params.chorus = 0.f;
  e.params.sub = 0.f;
  e.params.drive = 0.f;
  e.params.drift = 0.f;
}

int main() {
  int bad = 0;
  static const char *kNames[kNumModes] = {"HOOVER", "MENTASM", "REESE", "RAVE"};
  printf("== aliasing: worst folded harmonic, dBc (48 kHz, modulation off) ==\n");
  for (int m = 0; m < kNumModes; ++m)
    for (float note : {84.f, m == kModeMentasm ? 61.f : 60.f}) {
      // (MENTASM's lower note is C#4: at C4 its octave-down member's folds all land
      // within a few Hz of a harmonic at 48 kHz, where they can't be told apart)
      Engine e;
      staticPatch(e, m);
      e.trigger(0, true);
      const int skip = 48000, len = 1 << 15;
      std::vector<float> x(skip + len);
      e.render(0, note, x.data(), (int)x.size());
      x.erase(x.begin(), x.begin() + skip);
      const double f = 440.0 * std::pow(2.0, (note - 69.0) / 12.0);
      std::vector<double> fs{alias::findFund(x, f, 48000)};
      if (m == kModeMentasm) fs.push_back(fs[0] * 0.5);  // its octave-down member
      const double d = alias::worstFold(x, fs, 48000);
      const bool ok = d < -90.0;
      if (!ok) ++bad;
      printf("  %-7s note %3d (%7.1f Hz): %7.1f dBc  %s\n", kNames[m], (int)note, f, d, ok ? "ok" : "FAIL");
    }

  // DC: naive ramps with minimum-phase steps sit slope x the step's mean lag
  // off centre unless the ramp is lowered by it (kMinBlepDelay = the table's
  // residual area averaged over phases). REESE, high note: must average ~0.
  {
    Engine e;
    staticPatch(e, kModeReese);
    e.trigger(0, true);
    std::vector<float> x(48000 * 4);
    e.render(0, 96.f, x.data(), (int)x.size());
    double m = 0;
    for (size_t i = 48000; i < x.size(); ++i) m += x[i];
    m /= (double)(x.size() - 48000);
    const double rel = m / 0.32;  // per unit of saw (outTrim 0.32, 2 saws x 0.7071)
    const bool ok = std::fabs(rel) < 1e-3;
    if (!ok) ++bad;
    printf("== DC: REESE saws at C7, mean %+.2e of full scale  %s\n", rel, ok ? "ok" : "FAIL");
  }

  printf("== speed, 8 voices on high notes, default settings (desktop, relative only) ==\n");
  for (int m = 0; m < kNumModes; ++m) {
    Engine e;
    e.params.mode = m;
    for (int v = 0; v < kMaxVoices; ++v) e.trigger(v, true);
    float buf[kMaxBlock];
    const int blocks = 20000;
    const auto t0 = std::chrono::steady_clock::now();
    for (int b = 0; b < blocks; ++b)
      for (int v = 0; v < kMaxVoices; ++v) e.render(v, 72.f + 2 * v, buf, kMaxBlock);
    const double us = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count();
    printf("  %-7s %.2f us per 64-sample buffer\n", kNames[m], us / blocks);
  }
  printf(bad ? "FAILED (%d)\n" : "aliasing ok\n", bad);
  return bad ? 1 : 0;
}
