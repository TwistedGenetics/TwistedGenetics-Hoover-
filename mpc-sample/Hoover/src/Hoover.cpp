// Hoover for the Akai MPC Sample (MPC SXL) - the microKORG 2 engine as a
// playable synth. The oscillator is mpc-sample/engine/hoover_dsp.h; everything
// around it (envelopes, filter, glide...) is mpc-sample/shared/sxl_synth.h.
//
// In REESE the sub goes round Drive and the filter: clean, mono, always solid.
// The other characters keep the synth's own path, sub through Drive.
//
// Copyright (c) 2026 TwistedGenetics. BSD-3-Clause, see LICENSE.
//
// Parameters are in screen order, three to a page (K1 K2 K3). Ids, order and
// the uid are permanent once projects use them: append new ones at the end.

#define HOOVER_SAMPLE_RATE 44100.f

#include "../../shared/sxl_synth.h"
#include "../../engine/hoover_dsp.h"

using namespace mpc;

enum Params {
  kCharacter, kDetune, kCutoff,   // MAIN
  kDive, kDiveTime, kGlide,       // SWOOP
  kPwm, kPwmRate, kChorus,        // MOVEMENT
  kSub, kDrive, kDrift,           // BODY
  kReso, kEnvAmt, kEnvVel,        // FILTER
  kAttack, kDecay, kSustain,      // AMP
  kRelease, kVelocity, kVolume,   // AMP 2
  kPlay, kBend, kFiltType,        // PLAY
  kPreset, kOctave, kFine,        // PRESET
  kNumParams                      // then sxl_mod.h's: LFOs, drawn LFO, matrix, steps, then sxl_motion.h's
};
constexpr int kNumSound = kFiltType + 1;  // what a preset sets

struct Preset { const char *name; float v[kNumSound]; };
enum { HOOV, MENT, REESE, RAVE };
enum { LP24, LP12, BP, HP };
enum { MONO, LEG, POLY };

static const Preset kPresets[] = {
#include "presets.inc"
};
constexpr int kNumPresets = (int)(sizeof(kPresets) / sizeof(kPresets[0]));
static_assert(kNumPresets == 24, "24 presets");

// The last eight presets move: what each one's LFOs do. The first 16 have none.
enum { CUT = sxl::kDstCutoff, RES = sxl::kDstReso, VOL = sxl::kDstVolume, R1 = sxl::kDstL1Rate, DET = sxl::kDstEngine, DIV, PW, CHO, SB, DRV };
static sxl::ModSpec modOf(int preset) {
  using namespace sxl;
  ModSpec m;
  switch (preset) {
    case 16:  // Wobble 1/8
      m.lfo1 = {kSine, rateFor("1/8"), kSyncTrig}; m.phase1 = 75;
      m.slot[0] = {kSrcLfo1, CUT, 42}; m.slot[1] = {kSrcLfo1, DRV, 20};
      break;
    case 17:  // Slow Sweep
      m.lfo1 = {kTri, rateFor("4 BARS"), kSync}; m.lfo2 = {kSine, rateAt(0.11f), kFree};
      m.slot[0] = {kSrcLfo1, CUT, 38}; m.slot[1] = {kSrcLfo2, DET, 25};
      break;
    case 18:  // Drawn Growl
      m.shape = kGrowl; m.drawRate = rateFor("1 BAR"); m.smooth = 45;
      m.slot[0] = {kSrcDraw, CUT, 40}; m.slot[1] = {kSrcDraw, DRV, 30}; m.slot[2] = {kSrcVelocity, RES, 15};
      break;
    case 19:  // Stepper
      m.shape = kRandomT; m.drawRate = rateFor("1 BAR");
      m.slot[0] = {kSrcDraw, CUT, 45}; m.slot[1] = {kSrcKey, CUT, 15};
      break;
    case 20:  // Gated Rs
      m.shape = kGate; m.length = 8; m.drawRate = rateFor("1/2"); m.smooth = 12; m.lfo1 = {kSine, rateFor("2 BARS"), kSync};
      m.slot[0] = {kSrcDraw, VOL, 85}; m.slot[1] = {kSrcLfo1, CUT, 25};
      break;
    case 21:  // Talker
      m.shape = kWub; m.drawRate = rateFor("1/2"); m.drawRun = kSyncTrig; m.smooth = 60;
      m.slot[0] = {kSrcDraw, CUT, 30}; m.slot[1] = {kSrcDraw, CHO, 40};
      break;
    case 22:  // Speeding Up
      m.lfo1 = {kSine, rateAt(3.f), kTrig}; m.phase1 = 75; m.lfo2 = {kSawUp, rateFor("1/2"), kSyncOne};
      m.slot[0] = {kSrcLfo1, CUT, 38}; m.slot[1] = {kSrcLfo2, R1, 50};
      break;
    case 23:  // Random 16
      m.lfo1 = {kSampleHold, rateFor("1/16"), kSync}; m.lfo2 = {kWander, rateAt(0.4f), kFree};
      m.slot[0] = {kSrcLfo1, CUT, 35}; m.slot[1] = {kSrcLfo2, DET, 30};
      break;
    default: break;
  }
  return m;
}


// The filter envelope's own parameters, after everything else.
constexpr int kFilter = kNumParams + sxl::kNumModParams + sxl::kNumMotionParams;
constexpr int kShapes = kFilter + 6;  // and the saved shapes'
// The table's EDec column is the filter decay; that slot's knob is Env Vel.
static std::vector<float> soundOf(int p) {
  std::vector<float> v(kPresets[p].v, kPresets[p].v + kNumSound);
  v[kEnvVel] = std::round(0.7f * v[kVelocity]);
  return v;
}
static std::vector<float> filterOf(int p) {
  const float decay = kPresets[p].v[kEnvVel];
  return {0.f, decay, 0.f, decay, 0.f, 0.f};
}

class HooverSynth : public sxl::SxlSynth {
 public:
  static PluginInfo makeInfo() {
    PluginInfo i;
    i.name = "Hoover";
    i.vendor = "Twisted Genetics";
    i.uniqueId = MPC_FOURCC('T', 'G', 'h', 'v');
    i.version = 600;
    i.isInstrument = true;
    i.numInputs = 0;
    i.numOutputs = 2;
    return i;
  }

  HooverSynth() : SxlSynth(makeInfo()) {
    const float *d = kPresets[0].v;
    // Units are part of the value text (formatValue), so the unit label stays empty.
    // Character is parameter 0, which the host nudges on every load: it is
    // only read inside process(), so that is silent.
    addParam(choiceParam("character", "Character", {"HOOVER", "MENTASM", "REESE", "RAVE"}, (int)d[kCharacter]));
    addParam(floatParam("detune", "Detune", 0, 100, d[kDetune], "", 0));
    addParam(logParam("cutoff", "Cutoff", 40, 18000, d[kCutoff], "", 0));
    addParam(intParam("dive", "Dive", -24, 24, (int)d[kDive], ""));
    addParam(floatParam("divetime", "Dive Time", 0, 100, d[kDiveTime], "", 0));
    addParam(floatParam("glide", "Glide", 0, 1000, d[kGlide], "", 0, 0.5f));
    addParam(floatParam("pwm", "PWM", 0, 100, d[kPwm], "", 0));
    addParam(floatParam("pwmrate", "PWM Rate", 0, 100, d[kPwmRate], "", 0));
    addParam(floatParam("chorus", "Chorus", 0, 100, d[kChorus], "", 0));
    addParam(floatParam("sub", "Sub", 0, 100, d[kSub], "", 0));
    addParam(floatParam("drive", "Drive", 0, 100, d[kDrive], "", 0));
    addParam(floatParam("drift", "Drift", 0, 100, d[kDrift], "", 0));
    addParam(floatParam("reso", "Reso", 0, 100, d[kReso], "", 0));
    addParam(floatParam("envamt", "Env Amt", -100, 100, d[kEnvAmt], "", 0));
    addParam(floatParam("envvel", "Env Vel", 0, 100, soundOf(0)[kEnvVel], "", 0));
    addParam(logParam("attack", "Attack", 1, 4000, d[kAttack], "", 0));
    addParam(logParam("decay", "Decay", 5, 8000, d[kDecay], "", 0));
    addParam(floatParam("sustain", "Sustain", 0, 100, d[kSustain], "", 0));
    addParam(logParam("release", "Release", 4, 8000, d[kRelease], "", 0));
    addParam(floatParam("velocity", "Velocity", 0, 100, d[kVelocity], "", 0));
    addParam(floatParam("volume", "Volume", 0, 100, d[kVolume], "", 0));
    addParam(choiceParam("play", "Play", {"MONO", "LEGATO", "POLY"}, (int)d[kPlay]));
    addParam(intParam("bend", "Bend", 0, 24, (int)d[kBend], ""));
    addParam(choiceParam("filttype", "Filter", {"LP 24", "LP 12", "BAND", "HIGH"}, (int)d[kFiltType]));
    std::vector<std::string> names;
    for (const Preset &p : kPresets) names.push_back(p.name);
    addMyNames(names);
    addParam(choiceParam("preset", "Preset", names, 0));
    addParam(intParam("octave", "Octave", -3, 3, 0));
    addParam(floatParam("fine", "Fine", -100, 100, 0, "", 0));
    addModParams();
    addMotionParams();
    addFilterParams(filterOf(0));
    addShapeParams();
    addMyParams();
    if (numParams() != kShapes + kNumShapeParams + kNumMyParams) mpc::log("Hoover: parameter count mismatch");
    for (int k = 0; k < kNumPresets; ++k) {
      std::vector<float> v = soundOf(k);
      v.insert(v.end(), {(float)k, 0.f, 0.f});
      const std::vector<float> m = modOf(k).values();
      v.insert(v.end(), m.begin(), m.end());
      const std::vector<float> r = motionDefaults();
      v.insert(v.end(), r.begin(), r.end());
      const std::vector<float> f = filterOf(k);
      v.insert(v.end(), f.begin(), f.end());
      v.insert(v.end(), {1.f, 1.f, 0.f, 1.f, 1.f, 0.f});  // SHAPES, MY PRESETS
      addProgram(kPresets[k].name, v);
    }
  }

  bool formatValue(int i, float v, std::string &out) override {
    if (i == kPreset) return formatPreset(v, out);
    if (i >= kShapes + kNumShapeParams) return formatMy(i - kShapes - kNumShapeParams, v, out);
    if (i >= kShapes) return formatShape(i - kShapes, v, out);
    if (i >= kFilter) return formatFilter(i - kFilter, v, out);
    if (i >= moBase()) return formatMotion(i - moBase(), v, out);
    if (i >= kNumParams) return formatMod(i - kNumParams, v, out);
    switch (i) {
      case kCutoff: out = sxl::hzText(v); return true;
      case kAttack: case kDecay: case kRelease: case kGlide: out = sxl::msText(v); return true;
      case kEnvAmt: out = sxl::signedText(v, "%"); return true;
      case kDive: out = sxl::signedText(v, " st"); return true;
      case kOctave: out = sxl::signedText(v); return true;
      case kFine: out = sxl::signedText(v, " ct"); return true;
      case kBend: out = std::to_string((int)std::lround(v)) + " st"; return true;
      case kCharacter: case kFiltType: case kPlay: case kPreset: return false;
      default: out = sxl::pct(v); return true;
    }
  }

 protected:
  int presetParam() const override { return kPreset; }
  int factoryPresets() const override { return kNumPresets; }
  int modBase() const override { return kNumParams; }
  int shapeBase() const override { return kShapes; }
  std::vector<std::string> engineDests() const override { return {"DETUNE", "DIVE", "PWM", "CHORUS", "SUB", "DRIVE"}; }
  void loadPreset(int p) override {
    const std::vector<float> v = soundOf(p), f = filterOf(p);
    for (int i = 0; i < kNumSound; ++i) set(i, v[(size_t)i]);
    for (int i = 0; i < kNumFilterParams; ++i) set(kFilter + i, f[(size_t)i]);
    set(kOctave, 0.f);
    const std::vector<float> m = modOf(p).values();
    for (int i = 0; i < sxl::kNumModParams; ++i) set(kNumParams + i, m[(size_t)i]);
  }
  void readCommon(sxl::Common &c) override {
    c.cutoff = live(kCutoff); c.reso = live(kReso) * 0.01f;
    c.envAmt = live(kEnvAmt) * 0.01f; c.envVel = live(kEnvVel) * 0.01f; c.filterType = getInt(kFiltType);
    readFilter(c, kFilter);
    c.attackMs = live(kAttack); c.decayMs = live(kDecay); c.sustain = live(kSustain) * 0.01f; c.releaseMs = live(kRelease);
    c.velocity = live(kVelocity) * 0.01f; c.volume = sxl::volumeGain(live(kVolume));
    c.glideMs = live(kGlide); c.playMode = getInt(kPlay); c.bendRange = live(kBend);
    c.transpose = 12.f * getInt(kOctave) + live(kFine) * 0.01f;
  }
  void readEngineParams() override {
    hoover::Params &p = eng_.params;
    mode_ = getInt(kCharacter);
    p.detune = live(kDetune) * 0.01f;
    p.dive = live(kDive) * (1.f / 24.f);
    p.diveTime = live(kDiveTime) * 0.01f;
    p.pwm = live(kPwm) * 0.01f;
    p.pwmRate = live(kPwmRate) * 0.01f;
    p.chorus = live(kChorus) * 0.01f;
    p.sub = live(kSub) * 0.01f;
    p.drive = live(kDrive) * 0.01f;
    p.drift = live(kDrift) * 0.01f;
    p.transpose = 0.f;
  }
  void engineReset() override {
    eng_.reset();
    readEngineParams();
    for (Block &b : blk_) { b.pos = kBlock; b.mode = mode_; b.fadeIn = false; }
  }
  void engineTrigger(int v, bool fresh) override {
    eng_.trigger(v, fresh);
    if (fresh) { blk_[v].pos = kBlock; blk_[v].mode = mode_; blk_[v].fadeIn = false; }
  }
  // The engine moves its drift once per block, so it always gets the synth's
  // 64 samples, whatever we are asked for: the movement stays the same speed.
  void engineRender(int v, float note, float *out, float *clean, int n) override {
    Block &b = blk_[v];
    for (int i = 0; i < n; ++i) {
      if (b.pos >= kBlock) fill(v, note);
      out[i] = b.out[b.pos];
      clean[i] = b.sub[b.pos++];
    }
  }

 private:
  static constexpr int kBlock = 64;
  struct Block { float out[kBlock], sub[kBlock]; int pos = kBlock, mode = 0; bool fadeIn = false; };

  void fill(int v, float note) {
    Block &b = blk_[v];
    eng_.params.mode = b.mode;
    for (int d = 0; d < hoover::kNumModDest; ++d) eng_.mod[d][v] = v_[v].engine[d];
    if (b.mode == hoover::kModeReese) {
      eng_.renderSplit(v, note, b.out, b.sub, kBlock);
    } else {
      eng_.render(v, note, b.out, kBlock);
      std::fill(b.sub, b.sub + kBlock, 0.f);
    }
    // Character changed: fade this block out, switch, fade the next one in.
    const bool swap = mode_ != b.mode;
    if (swap || b.fadeIn)
      for (int i = 0; i < kBlock; ++i) {
        const float x = (i + 1) * (1.f / kBlock), g = swap ? 1.f - x : x;
        b.out[i] *= g;
        b.sub[i] *= g;
      }
    b.fadeIn = swap;
    b.mode = mode_;
    b.pos = 0;
  }

  hoover::Engine eng_;
  Block blk_[kMaxPoly];
  int mode_ = 0;
};

MPC_PLUGIN_ENTRY(HooverSynth)
