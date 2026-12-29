/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (OASE) */
#include "PluginProcessor.h"
#include "SwtdPresets.h"
#include "PluginEditor.h"
#include "SwtdWelcome.h"
#include <cmath>
#include "SwtdFolder.h"
#include "../common/SwtdReachXml.h"
#include "../dsp/EnvReach.h"

/* the ENV AMOUNT knobs: a project or a preset from before their longer reach is converted when it is read */
static bool isEnvAmount(const juce::String &id) { return id == "f1_env" || id == "f2_env"; }

/* ------------------------------------------------------------------------------- parameters --- */
juce::String drValueText(int i, float v)
{
    char t[48];
    dr_value_text(i, v, t, (int)sizeof t);
    return juce::String(t);
}

/* (settings of the instrument, not of the sound: a new program keeps them) */
static bool instrumentParam(int i) { return i >= P_INSTRUMENT; }

juce::AudioProcessorValueTreeState::ParameterLayout DrProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    std::vector<float> def((size_t)DR_NPARAM);
    dr_preset_values(0, def.data());          /* (a new instance opens with the INIT PATCH) */
    for (int i = 0; i < DR_NPARAM; i++) {
        const dr_param_t *d = dr_param_info(i);
        juce::ParameterID id{ d->id, 1 };
        float dv = instrumentParam(i) ? d->def : def[(size_t)i];
        if (d->kind == PK_CHOICE || d->kind == PK_SWITCH) {
            juce::StringArray ch;
            for (int k = 0; k < d->count; k++) ch.add(d->choice[k]);
            layout.add(std::make_unique<juce::AudioParameterChoice>(id, d->name, ch, (int)std::lround(dv)));
        } else {
            layout.add(std::make_unique<juce::AudioParameterFloat>(
                id, d->name, juce::NormalisableRange<float>(0.0f, 1.0f), dv,
                juce::AudioParameterFloatAttributes().withStringFromValueFunction([i](float v, int) { return drValueText(i, v); })));
        }
    }
    /* VCM (not part of a sound: the instrument's own voice cards, for every sound; 0 = off) */
    layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{ "vcm", 1 }, "VCM", juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), 0.0f,
                                                           juce::AudioParameterFloatAttributes().withLabel("%")));
    return layout;
}

DrProcessor::DrProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "OASE", createLayout())
{
    for (int i = 0; i < DR_NPARAM; i++) {
        params.push_back(apvts.getParameter(paramId(i)));
        raw.push_back(apvts.getRawParameterValue(paramId(i)));
        sent[i] = -1.0f;
    }
    for (auto &l : lfoShown) l.store(0);
    for (auto &k : keyDown) k.store(false);
    engine = dr_new(44100.0f);
    program = 0;
    uiScale.store(lastScale(false));
    uiScaleCompact.store(lastScale(true));
    uiLayout.store(1);                           /* (one format: the two rows) */
    uiPalette.store(lastPalette());
    uiFinish.store(lastLook("uiFinish", 0));
    uiLcd.store(lastLook("uiLcd", 0));
    uiTint.store(lastLook("uiTint", 0));
    keepLegacyBank();
    loadUserPresets();
    snapshotStored();
    setupRemote();
}

/* the phone remote: the filters, the envelopes, the oscillators and the mix, the LFOs, the effects, the keyboard modes,
 * ALL OFF and the programs (< >) */
void DrProcessor::setupRemote()
{
    using K = swtd::remote::Kind;
    for (auto [id, label] : {std::pair{"f1_freq", "F1 Freq"}, {"f1_res", "F1 Reso"}, {"f2_freq", "F2 Freq"}, {"f2_res", "F2 Reso"},
                             {"f1_env", "F1 Env 2"}, {"f2_env", "F2 Env 2"}, {"pf_f1lp", "F1 LP"}, {"pf_f2lp", "F2 LP"}})
        remote.addParam(id, label, "FILTERS");
    for (auto [id, label] : {std::pair{"e3_a", "Amp Attack"}, {"e3_d1", "Amp Decay"}, {"e3_s", "Amp Sustain"}, {"e3_r1", "Amp Release"},
                             {"e2_a", "Filter Attack"}, {"e2_d1", "Filter Decay"}, {"e2_s", "Filter Sustain"}, {"e2_r1", "Filter Release"}})
        remote.addParam(id, label, "ENVELOPES");
    for (auto [id, label] : {std::pair{"mx_o1", "Osc 1"}, {"mx_o2", "Osc 2"}, {"mx_sub1", "Sub 1"}, {"mx_ring", "Ring Mod"},
                             {"mx_noise", "Noise"}, {"o1_fm", "FM"}, {"o2_cents", "Detune"}, {"feedback", "Feedback"}})
        remote.addParam(id, label, "OSCILLATORS");
    for (auto [id, label] : {std::pair{"l1_rate", "LFO 1 Rate"}, {"l1_amt", "LFO 1 Amount"}, {"l2_rate", "LFO 2 Rate"}, {"l2_amt", "LFO 2 Amount"},
                             {"l3_rate", "LFO 3 Rate"}, {"l3_amt", "LFO 3 Amount"}, {"sh_rate", "S&H Rate"}, {"sh_amt", "S&H Amount"}})
        remote.addParam(id, label, "LFOS");
    for (auto [id, label] : {std::pair{"dst_mix", "Distortion"}, {"ph_mix", "Phaser"}, {"ch_mix", "Chorus"}, {"dl_mix", "Delay"},
                             {"dl_fb", "Feedback"}, {"rv_mix", "Reverb"}, {"rv_size", "Rev Size"}, {"level", "Level"}})
        remote.addParam(id, label, "FX");
    remote.addParam("arp_on", "Arp", "PERFORM", K::toggle);
    remote.addParam("arp_hold", "Hold", "PERFORM", K::toggle);
    remote.addParam("arp_tempo", "Tempo", "PERFORM");
    remote.addParam("uni_detune", "Unison Detune", "PERFORM");
    remote.addParam("porta_time", "Portamento", "PERFORM");
    remote.addParam("ribbon", "Ribbon", "PERFORM", K::fader);
    remote.addAction("alloff", "All Off", "PERFORM", [this] { panicRequest = 1; }, K::pad);
    remote.setPresetHooks([this](int d) {
                              const int n = numPatches();
                              if (n > 0)
                                  loadPatch((juce::jlimit(0, n - 1, program) + d + n) % n);
                          },
                          [this] { return getProgramName(program); });
    remote.start();
}


static juce::File settingsFile()
{
    return swtd::folder::of("OASE").getChildFile("settings.xml");
}
float DrProcessor::lastScale(bool compact)
{
    if (auto xml = juce::XmlDocument::parse(settingsFile()))
        if (const double s = xml->getDoubleAttribute(compact ? "uiScaleCompact" : "uiScale", 0.0); s > 0.0)
            return (float)juce::jlimit(0.15, 1.0, s);
    return 0.0f;   /* (0: never set - the editor then takes 70 % of the screen at most) */
}
int DrProcessor::lastLayout()
{
    if (auto xml = juce::XmlDocument::parse(settingsFile())) return juce::jlimit(0, 1, xml->getIntAttribute("uiLayout", 1));
    return 1;   /* (compact first: it fits a 1920 x 1080 screen; the long top is for wide screens) */
}
int DrProcessor::lastLook(const char *what, int def)
{
    if (auto xml = juce::XmlDocument::parse(settingsFile())) return juce::jlimit(0, 1, xml->getIntAttribute(what, def));
    return def;
}
void DrProcessor::rememberTint(int t)
{
    juce::XmlElement xml("OASESETTINGS");
    if (auto old = juce::XmlDocument::parse(settingsFile())) xml = *old;
    xml.setAttribute("uiTint", t);
    settingsFile().getParentDirectory().createDirectory();
    xml.writeTo(settingsFile());
}
void DrProcessor::rememberLook(int finish, int lcd)
{
    juce::XmlElement xml("OASESETTINGS");
    if (auto old = juce::XmlDocument::parse(settingsFile())) xml = *old;
    xml.setAttribute("uiFinish", finish);
    xml.setAttribute("uiLcd", lcd);
    settingsFile().getParentDirectory().createDirectory();
    xml.writeTo(settingsFile());
}
int DrProcessor::lastPalette()
{
    if (auto xml = juce::XmlDocument::parse(settingsFile())) return juce::jlimit(0, 1, xml->getIntAttribute("uiPalette", 0));
    return 0;
}
void DrProcessor::rememberUi(float s, float sc, int layout, int palette)
{
    juce::XmlElement xml("OASESETTINGS");
    if (auto old = juce::XmlDocument::parse(settingsFile())) xml = *old;
    if (s > 0.0f) xml.setAttribute("uiScale", (double)juce::jlimit(0.15f, 1.0f, s));
    if (sc > 0.0f) xml.setAttribute("uiScaleCompact", (double)juce::jlimit(0.15f, 1.0f, sc));
    xml.setAttribute("uiLayout", layout);
    xml.setAttribute("uiPalette", palette);
    settingsFile().getParentDirectory().createDirectory();
    xml.writeTo(settingsFile());
}

DrProcessor::~DrProcessor() { dr_free(engine); }

bool DrProcessor::isBusesLayoutSupported(const BusesLayout &layouts) const
{
    auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void DrProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    const juce::ScopedLock sl(stateLock);
    glide.prepare(sampleRate, params);
    scratch.assign((size_t)juce::jmax(samplesPerBlock, 4096), 0.0f);
    dr_set_rate(engine, (float)sampleRate);
    for (int i = 0; i < DR_NPARAM; i++) sent[i] = -1.0f;
    sendParams(true);
    std::fill(std::begin(mpeHeld), std::end(mpeHeld), 0);   /* (a lost note-off must not switch MPE on later) */
}

void DrProcessor::sendParams(bool all)
{
    for (int i = 0; i < DR_NPARAM; i++) {
        float v = raw[(size_t)i]->load();
        if (all || v != sent[i]) { if (!glide.to(i, v, all)) dr_param(engine, i, v); sent[i] = v; }
    }
    glide.settle([&](int i, float v) { dr_param(engine, i, v); });
}

void DrProcessor::setValue(int i, float v)
{
    auto *p = params[(size_t)i];
    p->setValueNotifyingHost(p->convertTo0to1(juce::jlimit(0.0f, dr_param_max(i), v)));
}

void DrProcessor::uiNote(int note, float vel)
{
    const juce::SpinLock::ScopedLockType sl(uiLock);
    if (uiEvents.size() < 128) uiEvents.push_back({ 0, note, vel });
}
void DrProcessor::uiWheel(float v)
{
    const juce::SpinLock::ScopedLockType sl(uiLock);
    if (uiEvents.size() < 128) uiEvents.push_back({ 1, 0, v });
}
void DrProcessor::uiBend(float v)
{
    const juce::SpinLock::ScopedLockType sl(uiLock);
    if (uiEvents.size() < 128) uiEvents.push_back({ 2, 0, v });
}

/* ------------------------------------------------------------------------------------ MIDI --- */
void DrProcessor::handleMidi(const juce::MidiMessage &m)
{
    /* a learned CC comes first (the fixed CCs below skip it); an MPE note's own CCs stay the note's */
    if (midiLearn.handle(m, *this, false))
        return;
    const int chn = m.getChannel();
    const int ch = chn;
    /* MPE switches itself on: the controller's MPE message (RPN 6 on channel 1), or notes held on two member
       channels (2..16) at once */
    if (ch >= 1 && ch <= 16) {
        if (m.isController()) {
            const int c = m.getControllerNumber(), v = m.getControllerValue();
            if (c == 101) mpeRpn[ch][0] = v;
            else if (c == 100) mpeRpn[ch][1] = v;
            else if (c == 6 && ch == 1 && mpeRpn[1][0] == 0 && mpeRpn[1][1] == 6) mpeAuto = v > 0;
        } else if (ch >= 2 && m.isNoteOn()) {
            for (int c = 2; c <= 16; c++) if (c != ch && mpeHeld[c] > 0) mpeAuto = true;
            mpeHeld[ch]++;
        } else if (ch >= 2 && m.isNoteOff() && mpeHeld[ch] > 0) mpeHeld[ch]--;
    }
    /* MPE: a note's own channel (2..16) carries its own bend, pressure and slide */
    const bool member = (value(P_MPE) > 0.5f || mpeAuto) && chn >= 2;
    if (m.isNoteOn()) { dr_note_on_ch(engine, chn, m.getNoteNumber(), m.getFloatVelocity()); keyDown[m.getNoteNumber() & 127].store(true); midiActivity.store(1); }
    else if (m.isNoteOff()) { dr_note_off_any(engine, chn, m.getNoteNumber(), value(P_MPE) > 0.5f || mpeAuto); keyDown[m.getNoteNumber() & 127].store(false); }
    else if (m.isPitchWheel()) {
        float b = (float)(m.getPitchWheelValue() - 8192) / 8192.0f;
        if (member) { static const float RANGE[3] = { 12.0f, 24.0f, 48.0f }; dr_ch_bend(engine, chn, b * RANGE[juce::jlimit(0, 2, (value(P_MPE) > 0.5f ? (int)std::lround(value(P_MPE_RANGE)) : 2))]); }
        else { dr_bend(engine, b); bendShown.store(b); }
    } else if (m.isChannelPressure()) {
        float p = (float)m.getChannelPressureValue() / 127.0f;
        if (member) dr_ch_pressure(engine, chn, p); else { dr_pressure(engine, p); pressShown.store(p); }
    } else if (m.isController()) {
        int cc = m.getControllerNumber(), v = m.getControllerValue();
        if (cc == 74 && member) dr_ch_slide(engine, chn, mpeSlide.map((float)v / 127.0f));
        else if (cc == 1) { dr_modwheel(engine, (float)v / 127.0f); wheelShown.store((float)v / 127.0f); }
        else if (cc == 64) dr_sustain(engine, v >= 64);
        else if (cc == 74) dr_brightness(engine, (float)v / 127.0f);   /* (around the cutoff knobs: never holds them) */
        else if (cc == 121) dr_sustain(engine, 0);   /* (all controllers back: the pedal is up) */
        else if (cc == 120 || cc == 123) { dr_all_off(engine); for (auto &k : keyDown) k.store(false); }
    } else if (m.isAllNotesOff()) dr_all_off(engine);
}

void DrProcessor::processBlock(juce::AudioBuffer<float> &buffer, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals noDenormals;
    const juce::ScopedTryLock sl(stateLock);
    int n = buffer.getNumSamples();
    if (!sl.isLocked()) { buffer.clear(); return; }
    if (auto *vcmp = apvts.getRawParameterValue("vcm")) dr_vcm(engine, vcmp->load() / 100.0f);   /* (VCM) */
    sendParams(false);
    if (panicRequest.exchange(0)) { dr_all_off(engine); for (auto &k : keyDown) k.store(false); }
    /* the host's tempo and place (the arpeggiator, the synced LFOs and delay) */
    double bpm = 0, ppq = 0; bool playing = false;
    if (auto *ph = getPlayHead())
        if (auto pos = ph->getPosition()) {
            if (auto b = pos->getBpm()) bpm = *b;
            if (auto q = pos->getPpqPosition()) ppq = *q;
            playing = pos->getIsPlaying();
        }
    hostBpm = bpm;
    dr_transport(engine, bpm, ppq, playing ? 1 : 0);
    {
        const juce::SpinLock::ScopedTryLockType ul(uiLock);
        if (ul.isLocked()) {
            for (auto &e : uiEvents) {
                if (e.type == 0) {
                    if (e.v > 0) { dr_note_on(engine, e.a, e.v); keyDown[e.a & 127].store(true); }
                    else { dr_note_off(engine, e.a); keyDown[e.a & 127].store(false); }
                } else if (e.type == 1) { dr_modwheel(engine, e.v); wheelShown.store(e.v); }
                else { dr_bend(engine, e.v); bendShown.store(e.v); }
            }
            uiEvents.clear();
        }
    }
    float *l = buffer.getWritePointer(0);
    float *r = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : nullptr;
    if (!r) { if (scratch.size() < (size_t)n) scratch.resize((size_t)n); r = scratch.data(); }
    int pos = 0;
    auto render = [&](int from, int len) {
        glide.render(len, [&](int i, float v) { dr_param(engine, i, v); },
                     [&](int at, int k) { dr_render(engine, l + from + at, r + from + at, k); });
    };
    for (const auto meta : midi) {
        int at = juce::jlimit(0, n, meta.samplePosition);
        if (at > pos) { render(pos, at - pos); pos = at; }
        handleMidi(meta.getMessage());
    }
    if (pos < n) render(pos, n - pos);
    if (buffer.getNumChannels() == 1) for (int i = 0; i < n; i++) l[i] = 0.5f * (l[i] + r[i]);
    for (int c = 2; c < buffer.getNumChannels(); c++) buffer.clear(c, 0, n);
    meter.store(dr_level(engine));
    voices.store(dr_active(engine));
    overload.store(dr_overload(engine));
    arpStep.store(dr_arp_step(engine));
    for (int k = 0; k < 4; k++) lfoShown[k].store(dr_lfo_now(engine, k));
    for (int k = 0; k < 3; k++) envShown[k].store(dr_env_now(engine, k));
}

/* -------------------------------------------------------------------------------- programs --- */
void DrProcessor::programValues(int index, std::vector<float> &v)
{
    v.resize((size_t)DR_NPARAM);
    if (index < DR_NPRESETS) dr_preset_values(index, v.data());
    else if (index - DR_NPRESETS < (int)userPresets.size()) v = userPresets[(size_t)(index - DR_NPRESETS)].v;
    else dr_preset_values(0, v.data());
}

void DrProcessor::setCurrentProgram(int index)
{
    /* from the host: the program it already shows is no change (it echoes its own value back, after a state too) */
    if (index < 0 || index >= DR_NPRESETS || index == getCurrentProgram()) return;
    loadPatch(index);
}

void DrProcessor::loadPatch(int index)
{
    if (index < 0 || index >= numPatches()) return;
    program = index;
    if (index < DR_NPRESETS) hostProgram = index;
    comparing = false;
    std::vector<float> v;
    programValues(index, v);
    for (int i = 0; i < DR_NPARAM; i++) {
        if (instrumentParam(i)) continue;
        auto *p = params[(size_t)i];
        p->setValueNotifyingHost(p->convertTo0to1(v[(size_t)i]));
    }
    snapshotStored();
    updateHostDisplay(ChangeDetails().withProgramChanged(true));
}

void DrProcessor::snapshotStored()
{
    stored.resize((size_t)DR_NPARAM);
    for (int i = 0; i < DR_NPARAM; i++) stored[(size_t)i] = value(i);
}

bool DrProcessor::edited() const
{
    if (stored.size() != (size_t)DR_NPARAM) return false;
    for (int i = 0; i < P_INSTRUMENT; i++) if (std::abs(value(i) - stored[(size_t)i]) > 1e-4f) return true;
    return false;
}

void DrProcessor::toggleCompare()
{
    if (!comparing) {
        edits.resize((size_t)DR_NPARAM);
        for (int i = 0; i < DR_NPARAM; i++) edits[(size_t)i] = value(i);
        for (int i = 0; i < P_INSTRUMENT; i++) setValue(i, stored[(size_t)i]);
        comparing = true;
    } else {
        for (int i = 0; i < P_INSTRUMENT; i++) setValue(i, edits[(size_t)i]);
        comparing = false;
    }
}

const juce::String DrProcessor::getProgramName(int index)
{
    if (index >= 0 && index < DR_NPRESETS) return DR_PRESETS[index].name;
    if (index >= DR_NPRESETS && index < numPatches()) return userPresets[(size_t)(index - DR_NPRESETS)].name;
    return {};
}

juce::File DrProcessor::presetFolder()
{
    return swtd::folder::of("OASE").getChildFile("Programs");
}

/* the factory is now the INIT PATCH and three SIGNATURE sounds; a player who had the plugin before keeps the old bank,
 * written once as their own into the Legacy folder (new players start without it). Their own are never touched. */
void DrProcessor::keepLegacyBank()
{
    bool usedBefore = settingsFile().existsAsFile() || swtd::folder::of("OASE").isDirectory() || swtd::folder::of("DROMEDAR").isDirectory();
    if (!welcome::firstRun("OASE", usedBefore))
        return;
    auto folder = presetFolder().getChildFile("Legacy");
    if (!folder.createDirectory())
        return;
    std::vector<float> v((size_t)DR_NPARAM);
    for (int k = 0; k < DR_NLEGACY; k++) {
        dr_legacy_values(k, v.data());
        juce::XmlElement xml("OASEPROGRAM");
        xml.setAttribute("name", juce::String(DR_LEGACY[k].name));
        xml.setAttribute("version", 1);
        swtd::reach::mark(xml);
        for (int i = 0; i < P_INSTRUMENT; i++) xml.setAttribute(dr_param_info(i)->id, (double)v[(size_t)i]);
        auto f = folder.getChildFile(juce::String(k + 1).paddedLeft('0', 3) + " " + juce::File::createLegalFileName(DR_LEGACY[k].name) + ".slova");
        if (!f.existsAsFile())
            xml.writeTo(f);
    }
}

void DrProcessor::loadUserPresets()
{
    userPresets.clear();
    userCategories.clear();
    /* every subfolder is a category (Bass, Pads ...); loose files first, the old bank (Legacy) last */
    auto files = swtd::presets::files(presetFolder(), "*.slova", {"DROMEDAR"});
    std::vector<float> def((size_t)DR_NPARAM);
    dr_preset_values(0, def.data());
    for (auto &f : files)
        if (auto xml = swtd::reach::upgraded(juce::XmlDocument::parse(f), ENV_REACH, isEnvAmount)) {
            if (!xml->hasTagName("OASEPROGRAM")) continue;
            UserPreset u;
            u.name = xml->getStringAttribute("name", f.getFileNameWithoutExtension());
            u.v.resize((size_t)DR_NPARAM);
            /* (by the parameters' ids: a later version's new parameters take INIT's values) */
            for (int i = 0; i < DR_NPARAM; i++)
                u.v[(size_t)i] = juce::jlimit(0.0f, dr_param_max(i), (float)xml->getDoubleAttribute(dr_param_info(i)->id, def[(size_t)i]));
            userPresets.push_back(std::move(u));
            userCategories.push_back(swtd::presets::categoryOf(f, presetFolder()));
        }
}

int DrProcessor::savePreset(const juce::String &name)
{
    auto clean = name.trim().substring(0, 16);
    if (clean.isEmpty()) return -1;
    juce::XmlElement xml("OASEPROGRAM");
    xml.setAttribute("name", clean);
    xml.setAttribute("version", 1);
    swtd::reach::mark(xml);
    for (int i = 0; i < P_INSTRUMENT; i++) xml.setAttribute(dr_param_info(i)->id, (double)value(i));
    auto folder = presetFolder();
    folder.createDirectory();
    if (!xml.writeTo(folder.getChildFile(juce::File::createLegalFileName(clean) + ".slova"))) return -1;
    loadUserPresets();
    for (size_t i = 0; i < userPresets.size(); i++)
        if (userPresets[i].name == clean) {
            program = DR_NPRESETS + (int)i;
            comparing = false;
            snapshotStored();
            updateHostDisplay(ChangeDetails().withProgramChanged(true));
            return program;
        }
    return -1;
}

/* ----------------------------------------------------------------------------------- state --- */
void DrProcessor::getStateInformation(juce::MemoryBlock &dest)
{
    auto state = apvts.copyState();
    mpeSlide.save(state);
    midiLearn.save(state, *this);
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    xml->setAttribute("program", program);
    xml->setAttribute("hostProgram", hostProgram);
    xml->setAttribute("patchName", patchName(program));
    if (uiScale.load() > 0.0f) xml->setAttribute("uiScale", (double)uiScale.load());
    if (uiScaleCompact.load() > 0.0f) xml->setAttribute("uiScaleCompact", (double)uiScaleCompact.load());
    xml->setAttribute("uiLayout", uiLayout.load());
    xml->setAttribute("uiPalette", uiPalette.load());
    xml->setAttribute("uiFinish", uiFinish.load());
    xml->setAttribute("uiLcd", uiLcd.load());
    xml->setAttribute("uiTint", uiTint.load());
    swtd::reach::mark(*xml);
    copyXmlToBinary(*xml, dest);
}

void DrProcessor::setStateInformation(const void *data, int size)
{
    std::unique_ptr<juce::XmlElement> xml(swtd::reach::upgraded(getXmlFromBinary(data, size), ENV_REACH, isEnvAmount));
    if (!xml || !xml->hasTagName(apvts.state.getType())) return;
    program = juce::jlimit(0, numPatches() - 1, xml->getIntAttribute("program", 1));
    hostProgram = juce::jlimit(0, DR_NPRESETS - 1, xml->getIntAttribute("hostProgram", program < DR_NPRESETS ? program : 0));
    if (program < DR_NPRESETS) hostProgram = program;
    /* a user patch: found by its name (the folder may have changed since) */
    auto savedName = xml->getStringAttribute("patchName");
    if (savedName.isNotEmpty() && program >= DR_NPRESETS && patchName(program) != savedName)
        for (int i = DR_NPRESETS; i < numPatches(); i++)
            if (patchName(i) == savedName) { program = i; break; }
    uiScale.store(xml->getDoubleAttribute("uiScale", 0.0) > 0.0 ? (float)juce::jlimit(0.15, 1.0, xml->getDoubleAttribute("uiScale")) : lastScale(false));
    uiScaleCompact.store(xml->getDoubleAttribute("uiScaleCompact", 0.0) > 0.0 ? (float)juce::jlimit(0.15, 1.0, xml->getDoubleAttribute("uiScaleCompact")) : lastScale(true));
    uiLayout.store(1);
    uiPalette.store(juce::jlimit(0, 1, xml->getIntAttribute("uiPalette", lastPalette())));
    uiFinish.store(juce::jlimit(0, 1, xml->getIntAttribute("uiFinish", lastLook("uiFinish", 0))));
    uiLcd.store(juce::jlimit(0, 1, xml->getIntAttribute("uiLcd", lastLook("uiLcd", 0))));
    uiTint.store(juce::jlimit(0, 1, xml->getIntAttribute("uiTint", lastLook("uiTint", 0))));
    auto mlState = juce::ValueTree::fromXml(*xml);
    mpeSlide.load(mlState);
    midiLearn.load(mlState, *this);
    apvts.replaceState(mlState);
    comparing = false;
    std::vector<float> v;
    programValues(program, v);
    stored = v;
}

namespace { struct UiKeep {
    juce::SharedResourcePointer<dr_ui::UiResources> r0;
};

} // namespace

juce::AudioProcessorEditor *DrProcessor::createEditor() {
    /* the drawn panel (knobs, keys, textures) kept while the plugin is loaded, not only while a window is open:
       closing and opening the editor draws nothing again (freed with this instance, on the message thread) */
    if (!uiKeep) uiKeep = std::make_shared<UiKeep>(); return new DrEditor(*this); }

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new DrProcessor(); }
