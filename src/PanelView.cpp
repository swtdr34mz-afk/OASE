/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (OASE) */
/* The panel: the long top (4000 x 960 units) - or, in two rows, FILTERS, OUTPUT, the envelopes and the VOICE
 * MIX under the left half (2240 x 1890). The metal, the fields printed into it, the print, the knobs' scales, the
 * LCD's window and the ribbon's channel are one picture (made again only when the window grows or the finish changes;
 * under a section zoom the section is made again on its own, sharp); the knobs, keys, LEDs and the LCD are drawn as
 * they change. Our own artwork: the fields flow into each other through a soft waist where two belong together
 * (OSC 1 and OSC 2, FILTER 1 and FILTER 2), the names sit in small rounded frames, the brand rides on two dunes. */
#include "PluginEditor.h"
#include "SwtdGesture.h"
#include "BinaryData.h"
#include "Art.h"
#include <cmath>
#include <algorithm>
#include "../common/SwtdPicture.h"

using namespace dr_ui;
using juce::Colour;

namespace {
constexpr float PI = 3.14159265f;
constexpr float LS = 26.0f;                      /* the print under the knobs (capitals): readable at a glance */
constexpr float KB = 132.0f, KM = 62.0f, KS = 48.0f, KD = 56.0f;   /* the knobs' feet: big, middle, small, the display's */
/* the grid: the top's columns between Y0 and Y1, OSC and FILTER on the same two middles, SOURCES and OUTPUT on the same
   five rows; under it the three envelopes side by side; at the foot the ribbon and the brand */
constexpr float Y0 = 34.0f, Y1 = 1052.0f, YH1 = 262.0f, YH2 = 830.0f, YW = 546.0f;
constexpr float X_CTRL = 30, X_LFO = 436, X_OSC = 660, X_PRE = 1216, X_MID = 1470, X_FILT = 2128, X_POST = 2648;
constexpr float Y_ENV = 1106.0f, Y_FOOT = 1312.0f;
const juce::Point<float> ROW2(0.0f, 0.0f);      /* (one format: everything where it is built) */
juce::Image *coatImg[2][2] = { { nullptr, nullptr }, { nullptr, nullptr } };   /* [compact][finish] */
float coatScale[2][2] = { { 0, 0 }, { 0, 0 } };
const Colour SLAB_LIGHT(0xff222327), SLAB_DARK(0xff131417);
/* the fields' ink: [tint][finish] - cyan or orange, printed on the light or the dark metal */
const Colour FIELD[2][2] = { { Colour(0xff00bcd6), Colour(0xff00a6be) }, { Colour(0xfff0761a), Colour(0xffd96412) } };
/* what a print is printed with */
enum InkRole { INK_BODY, INK_ON_FIELD, INK_TITLE, INK_SLAB, INK_FIELD, INK_KEYLINE, INK_PILL, INK_SPOKE, INK_SLABFILL };
} // namespace

void dr_ui::releasePanelImages()
{
    for (auto &a : coatImg) for (auto *&p : a) { delete p; p = nullptr; }
    for (auto &a : coatScale) for (auto &s : a) s = 0;
}

/* ten years, an hour a week: how much each knob and key was used (the rest: a little) */
static float usageOf(const juce::String &what)
{
    static const std::pair<const char *, float> U[] = {
        { "freq", 1.0f }, { "volume", 0.85f }, { "resonance", 0.8f }, { "semitone", 0.7f }, { "env 2 amount", 0.55f }, { "attack", 0.5f },
        { "decay 1", 0.5f }, { "release 1", 0.45f }, { "sustain", 0.4f }, { "rate", 0.5f }, { "amount", 0.45f }, { "cents", 0.45f },
        { "pulse width", 0.35f }, { "osc 1", 0.35f }, { "osc 2", 0.35f }, { "tempo", 0.4f }, { "f1 low pass", 0.3f }, { "f2 low pass", 0.4f },
        { "time", 0.35f }, { "level", 0.3f }, { "detune", 0.3f }, { "noise", 0.2f }, { "ring mod", 0.25f }, { "feedback", 0.2f },
        { "key track", 0.12f }, { "fine", 0.08f }, { "delay", 0.08f }, { "dynamics", 0.06f }, { "d2 level", 0.1f }, { "r2 level", 0.06f },
        { "pan", 0.05f }, { "spread", 0.08f }, { "tune", 0.04f }, { "pwm", 0.15f }, { "osc 2 fm", 0.3f }, { "env 1 amount", 0.25f },
        { "sub 1", 0.2f }, { "sub 2", 0.1f }, { "soft", 0.45f },
        /* keys */
        { "saw", 0.6f }, { "sqr", 0.45f }, { "tri", 0.25f }, { "sine", 0.2f }, { "sync", 0.3f }, { "global", 0.4f }, { "matrix", 0.35f },
        { "prev", 0.8f }, { "next", 0.9f }, { "store", 0.25f }, { "comp", 0.15f }, { "arp", 0.45f }, { "hold", 0.2f }, { "view", 0.3f },
        { "fx on", 0.2f }, { "reverb", 0.4f }, { "delay fx", 0.35f }, { "chorus", 0.3f }, { "loop", 0.15f }, { "f2 input", 0.3f },
    };
    for (auto &u : U) if (what.equalsIgnoreCase(u.first)) return u.second;
    return 0.1f;
}

PanelView::PanelView(Shell &s) : lcd(s), shell(s)
{
    setSize((int)W, (int)H);
    build();
    tag = swtd::soft(juce::ImageCache::getFromMemory(BinaryData::swtdr34mztag_png, BinaryData::swtdr34mztag_pngSize));
}
PanelView::~PanelView()
{
    abortUpgrade.store(true);
    if (upgrader.joinable()) upgrader.join();
    delete upgraded.exchange(nullptr);
}

Colour PanelView::ink(int k) const
{
    const bool dark = finish == 1;
    switch (k) {
    case INK_BODY: return dark ? Colour(0xffdcd8cd) : Colour(0xff1b1c20);
    case INK_ON_FIELD: return Colour(0xff06171b);
    case INK_SLAB: return Colour(0xffe6e2d7);
    case INK_FIELD: return FIELD[tint][dark ? 1 : 0];
    case INK_KEYLINE: return dark ? Colour(0xffd2f3f7).withAlpha(0.75f) : Colour(0xff1b1c20);
    case INK_PILL: return dark ? Colour(0xff0d0e10) : Colour(0xff1b1c20);
    case INK_SLABFILL: return dark ? SLAB_DARK : SLAB_LIGHT;
    case INK_SPOKE: return Colour(0xb006171b);
    default: return Colour(0xfff3efe4);
    }
}

void PanelView::place(juce::Component *c, juce::Rectangle<int> r)
{
    placed.push_back({ c, { r, r.translated((int)std::lround(off.x), (int)std::lround(off.y)) } });
    c->setBounds(r);
}

Knob *PanelView::knob(std::function<int()> t, const juce::String &label, float x, float y, float d, bool centreDot, int ink, float labelDy)
{
    auto *k = new Knob(shell, std::move(t), label, d);
    owned.emplace_back(k); addAndMakeVisible(k); controls.push_back(k);
    int size = (int)std::ceil(d * 1.5f) + 4;
    place(k, { (int)std::lround(x - (float)size * 0.5f), (int)std::lround(y - (float)size * 0.5f), size, size });
    k->wear = usageOf(label);
    k->big = d >= KB - 1.0f;
    k->reseed((juce::uint32)label.hashCode() * 2654435761u ^ (juce::uint32)(x * 73.0f) * 19349663u ^ (juce::uint32)(y * 31.0f));
    dots.push_back({ { { x, y }, c2(x, y) }, d * 0.5f, centreDot, ink, k->big });
    wearAt.push_back({ { { x, y }, c2(x, y) }, k->wear, d * 0.5f });
    if (label.isNotEmpty()) text(x, y + d * 0.5f + 30.0f + labelDy, label, LS, ink, 1, true, d + 100.0f);
    return k;
}

Button *PanelView::button(const juce::String &name, float x, float y, const juce::String &label, std::function<void()> press,
                          std::function<float()> lit, int ink, int labelPos)
{
    auto *b = new Button(name);
    owned.emplace_back(b); addAndMakeVisible(b); buttons.push_back(b);
    place(b, { (int)std::lround(x - 50), (int)std::lround(y - 50), 100, 100 });
    b->onPress = std::move(press);
    b->lit = std::move(lit);
    b->wear = usageOf(name);
    b->seed ^= (juce::uint32)(x * 97.0f) * 2246822519u;
    wearAt.push_back({ { { x, y }, c2(x, y) }, b->wear, 18.0f });
    if (label.isNotEmpty()) {
        /* 0: under it, 1: to its right (past the LED), 2: to its left, 3: over it */
        if (labelPos == 0) text(x, y + 43.0f, label, LS - 2.0f, ink, 1, true, 96.0f);
        else if (labelPos == 1) text(x + 24.0f, y + 9.0f, label, LS - 2.0f, ink, 0);
        else if (labelPos == 2) text(x - 26.0f, y + 7.0f, label, LS - 2.0f, ink, 2);
        else text(x, y - 40.0f, label, LS - 2.0f, ink, 1, true, 96.0f);
    }
    return b;
}

LedList *PanelView::leds(std::function<int()> p, juce::StringArray names, float x, float y, bool across, float step, int ink)
{
    auto *l = new LedList(shell, std::move(p), std::move(names), across, step);
    l->ink = this->ink(ink);
    owned.emplace_back(l); addAndMakeVisible(l); controls.push_back(l);
    float w = across ? step * (float)l->names.size() : 110.0f, h = across ? 48.0f : step * (float)l->names.size();
    place(l, { (int)std::lround(x), (int)std::lround(y), (int)std::lround(w), (int)std::lround(h) });
    return l;
}

/* a name on its dark plate; zoomable: a click on it shows its section (area) large */
void PanelView::tab(float cx, float cy, const juce::String &s, int ink, bool zoomable, juce::Rectangle<float> area)
{
    auto f = Fonts::get().heading(27.0f);
    float w = juce::GlyphArrangement::getStringWidth(f, s.toUpperCase()) + 34.0f, h = 38.0f;
    juce::Rectangle<float> r(cx - w * 0.5f, cy - h * 0.5f, w, h);
    tabs.push_back({ { r, r + off }, s, ink });
    if (zoomable) {
        juce::Rectangle<float> t(r);
        sections.push_back({ { area, area + off }, { t, t + off }, s });
    }
}

std::vector<szoom::Section> PanelView::zoomSections() const
{
    std::vector<szoom::Section> v;
    for (auto &x : sections) v.push_back({ x.r.at(compact), x.title.at(compact) });
    return v;
}

juce::Rectangle<float> PanelView::sectionArea(const juce::String &name) const
{
    for (auto &x : sections) if (x.name.equalsIgnoreCase(name)) return x.r.at(compact);
    return {};
}

void PanelView::setLayout(bool k)
{
    compact = k;
    for (auto &p : placed) p.c->setBounds(p.r.at(k));
    setSize((int)width(), (int)height());
    face = {};
    faceScale = 0;
    repaint();
}

void PanelView::setFinish(int f)
{
    finish = juce::jlimit(0, 1, f);
    for (auto *c : controls) if (auto *l = dynamic_cast<LedList *>(c)) {
        /* (an LED list's names: the ink of where it sits) */
        l->ink = ink(l->getProperties()["ink"].isVoid() ? 1 : (int)l->getProperties()["ink"]);
        l->repaint();
    }
    face = {};
    faceScale = 0;
    repaint();
}

void PanelView::setTint(int t)
{
    t = juce::jlimit(0, 1, t);
    if (t == tint) return;
    tint = t;
    dr_ui::releasePanelImages();                      /* (the metal's pictures made again in the new neon) */
    face = {};
    faceScale = 0;
    repaint();
}

std::vector<PanelView::Box> PanelView::boxes() const
{
    std::vector<Box> v;
    auto &F = Fonts::get();
    for (auto &t : texts) {
        auto font = F.print(t.size);
        float w = juce::GlyphArrangement::getStringWidth(font, t.s.toUpperCase());
        if (t.room > 0 && w > t.room) w = t.room;
        auto at = t.at.at(compact);
        float x = t.just == 1 ? at.x - w * 0.5f : t.just == 2 ? at.x - w : at.x;
        v.push_back({ { x, at.y - t.size * 0.72f, w, t.size * 0.74f }, t.s, 0 });
    }
    for (auto &p : placed) {
        auto r = p.r.at(compact).toFloat();
        if (auto *k = dynamic_cast<Knob *>(p.c))        /* (its top stands higher than its foot) */
            v.push_back({ juce::Rectangle<float>(k->diameter * 0.96f, k->diameter * 1.06f).withCentre(r.getCentre().translated(0.0f, -k->diameter * 0.04f)), "knob " + k->label, 1 });
        else if (dynamic_cast<Button *>(p.c)) v.push_back({ juce::Rectangle<float>(34, 34).withCentre(r.getCentre()), "key " + dynamic_cast<Button *>(p.c)->name, 1 });
        else if (auto *l = dynamic_cast<LedList *>(p.c)) {      /* (every name of a list, as it is drawn) */
            auto f = F.print(23.0f);
            for (int i = 0; i < l->names.size(); i++) {
                const float tw = juce::GlyphArrangement::getStringWidth(f, l->names[i].toUpperCase());
                if (l->across) v.push_back({ { r.getX() + l->step * ((float)i + 0.5f) - tw * 0.5f, r.getY() + 25.0f, tw, 17.0f }, "led " + l->names[i], 0 });
                else v.push_back({ { r.getX() + 4.0f, r.getY() + l->step * ((float)i + 0.5f) - 9.0f, 22.0f + tw, 18.0f }, "led " + l->names[i], 0 });
            }
        }
    }
    for (auto &t : tabs) v.push_back({ t.r.at(compact), "plate " + t.s, 0 });
    return v;
}

/* ----------------------------------------------------------------------------------- layout --- */
void PanelView::build()
{
    auto &S = shell;
    auto &P = S.proc;
    auto fixed = [](int p) { return std::function<int()>([p] { return p; }); };
    auto onoff = [&P](int p) { return [&P, p] { return P.value(p) > 0.5f ? 1.0f : 0.0f; }; };
    auto toggle = [&S, &P](int p) {
        return [&S, &P, p] {
            auto *par = P.param(p);
            swtd::gestureBegin(par); P.setValue(p, P.value(p) > 0.5f ? 0.0f : 1.0f); swtd::gestureEnd(par);
            S.touched(p);
        };
    };
    auto cycle = [&S, &P](int p) {
        return [&S, &P, p] {
            auto *par = P.param(p);
            int n = (int)dr_param_max(p) + 1, v = ((int)std::lround(P.value(p)) + 1) % n;
            swtd::gestureBegin(par); P.setValue(p, (float)v); swtd::gestureEnd(par);
            S.touched(p);
        };
    };
    auto isPage = [&S](Page pg) { return [&S, pg] { return S.page == pg ? 1.0f : 0.0f; }; };
    auto withParam = [](Button *b, int p) { b->param = [p] { return p; }; return b; };
    auto ledsInk = [this](LedList *l, int k) { l->getProperties().set("ink", k); l->ink = ink(k); return l; };

    using R = juce::Rectangle<float>;
    /* the shapes the fields are printed in: drawn with a compass and a ruler (an oval, a bar), a fine line round them */
    auto shape = [this](juce::Path p, int fill, float edge) { shapes.push_back({ { std::move(p) }, fill, edge }); };
    auto bar = [&](R r, float radius, float edge = 2.2f) { juce::Path p; p.addRoundedRectangle(r, radius); shape(p, INK_FIELD, edge); };
    /* two ovals and the waist between them, one outline */
    auto hourglass = [&](float cx, float rx, float ry) {
        /* (the waist leaves each oval along the oval's own line: no corner where they meet) */
        const float hw = 48.0f, sx = 104.0f, sy = ry * std::sqrt(1.0f - (sx / rx) * (sx / rx));
        const float slope = (ry * ry * sx) / (rx * rx * sy), out = 48.0f;
        juce::Path oval1, oval2, waist;
        oval1.addEllipse(cx - rx, YH1 - ry, rx * 2, ry * 2);
        oval2.addEllipse(cx - rx, YH2 - ry, rx * 2, ry * 2);
        waist.startNewSubPath(cx - sx, YH1 + sy);
        waist.cubicTo(cx - sx + out, YH1 + sy + out * slope, cx - hw, YW - 48.0f, cx - hw, YW);
        waist.cubicTo(cx - hw, YW + 48.0f, cx - sx + out, YH2 - sy - out * slope, cx - sx, YH2 - sy);
        waist.lineTo(cx + sx, YH2 - sy);
        waist.cubicTo(cx + sx - out, YH2 - sy - out * slope, cx + hw, YW + 48.0f, cx + hw, YW);
        waist.cubicTo(cx + hw, YW - 48.0f, cx + sx - out, YH1 + sy + out * slope, cx + sx, YH1 + sy);
        waist.closeSubPath();
        shapes.push_back({ { oval1, oval2, waist }, INK_FIELD, 2.2f });
    };
    auto grey = [](Button *b) { b->grey = true; return b; };      /* (the grey keys open a page of the display) */

    /* ================================================================ CONTROL: the dark slab at the left */
    {
        off = {};
        const float x = X_CTRL, w = 370, h = 1284, c = x + w * 0.5f;
        { juce::Path p; p.addRoundedRectangle(R(x, Y0 - 4, w, h), 14.0f); shape(p, INK_SLABFILL, 0.0f); }
        sections.push_back({ { R(x, Y0 - 4, w, h), R(x, Y0 - 4, w, h) }, { R(x + 20, Y0 + 2, 120, 24), R(x + 20, Y0 + 2, 120, 24) }, "CONTROL" });
        auto rule = [&](float y) { line(x + 22, y, x + w - 22, y, 1.4f, INK_SLAB); };
        /* the plugin's own keys: PHONE, FADERS, FINISH (dark), LCD (blue), ORANGE */
        const float ky = 100.0f, kx = x + 49.0f, ks = 68.0f;
        auto *ph = button("phone", kx, ky, "phone", {}, [&S] { return S.proc.remote.isEnabled() ? 1.0f : 0.0f; }, INK_SLAB);
        ph->onPress = [&S, ph] { S.proc.remote.showPanel(*ph); };
        ph->ledAt = { 0, -29 };
        button("fader", kx + ks, ky, "fader", [&S] { S.setPalette(true); }, [] { return 0.0f; }, INK_SLAB)->ledAt = {};
        button("dark", kx + ks * 2, ky, "dark", [&S] { S.setFinish(S.finish() ? 0 : 1); }, [&S] { return S.finish() ? 1.0f : 0.0f; }, INK_SLAB)->ledAt = { 0, -29 };
        button("lcd", kx + ks * 3, ky, "lcd", [&S, &P] { S.setLcd(P.uiLcd.load() ? 0 : 1); }, [&P] { return P.uiLcd.load() ? 1.0f : 0.0f; }, INK_SLAB)->ledAt = { 0, -29 };
        button("color", kx + ks * 4, ky, "color", [&S, &P] { S.setTint(P.uiTint.load() ? 0 : 1); }, [&P] { return P.uiTint.load() ? 1.0f : 0.0f; }, INK_SLAB)->ledAt = { 0, -29 };
        rule(170);

        /* CLOCK: the tempo, the arpeggiator */
        tab(c, 204, "CLOCK", INK_SLAB);
        knob(fixed(P_ARP_TEMPO), "tempo", c, 308, 88, false, INK_SLAB)->big = true;
        withParam(button("arp", x + 58, 268, "arp", toggle(P_ARP_ON), onoff(P_ARP_ON), INK_SLAB), P_ARP_ON)->ledAt = { 0, -29 };
        withParam(button("hold", x + 58, 368, "hold", toggle(P_ARP_HOLD), onoff(P_ARP_HOLD), INK_SLAB), P_ARP_HOLD)->ledAt = { 0, -29 };
        grey(button("view", x + w - 58, 268, "view", [&S] { S.openPage(PG_ARP); }, isPage(PG_ARP), INK_SLAB))->ledAt = { 0, -29 };
        withParam(button("sync", x + w - 58, 368, "host", toggle(P_ARP_SYNC), onoff(P_ARP_SYNC), INK_SLAB), P_ARP_SYNC)->ledAt = { 0, -29 };
        rule(434);

        /* MASTER */
        tab(c, 468, "MASTER", INK_SLAB);
        knob(fixed(P_VOLUME), "volume", x + 108, 564, 82, false, INK_SLAB);
        knob(fixed(P_TUNE), "tune", x + w - 104, 574, KM, true, INK_SLAB);
        rule(660);

        /* VOICE */
        tab(c, 694, "VOICE", INK_SLAB, true, R(x, 662, w, 218));
        knob(fixed(P_PAN), "pan", x + 72, 792, KM, true, INK_SLAB);
        knob(fixed(P_SPREAD), "spread", c, 792, KM, false, INK_SLAB);
        knob(fixed(P_LEVEL), "level", x + w - 72, 792, KM, false, INK_SLAB);
        rule(880);

        /* KBD MODE, PORTAMENTO */
        tab(c, 914, "KBD MODE", INK_SLAB);
        withParam(button("kbd", x + 58, 1004, "", cycle(P_KBD_MODE), [] { return 0.0f; }, INK_SLAB), P_KBD_MODE)->ledAt = {};
        ledsInk(leds(fixed(P_KBD_MODE), { "poly", "mono", "unison" }, x + 90, 956, false, 32.0f, INK_SLAB), INK_SLAB);
        knob(fixed(P_UNI_DETUNE), "detune", x + w - 82, 1000, KM, false, INK_SLAB);
        rule(1086);
        tab(c, 1120, "PORTAMENTO", INK_SLAB);
        knob(fixed(P_PORTA_TIME), "time", x + 86, 1214, KM, false, INK_SLAB);
        withParam(button("porta", x + 200, 1216, "on", toggle(P_PORTA_ON), onoff(P_PORTA_ON), INK_SLAB, 0), P_PORTA_ON)->ledAt = { 0, -29 };
        withParam(button("legato", x + 304, 1216, "legato", cycle(P_PORTA_MODE), [&P] { return P.value(P_PORTA_MODE) > 0.5f ? 1.0f : 0.0f; }, INK_SLAB, 0), P_PORTA_MODE)->ledAt = { 0, -29 };
    }

    /* ================================================================ LFOs */
    {
        const float x = X_LFO, bx = x + 60, sx = x + 156;
        bar({ x + 6, Y0, 108, Y1 - Y0 }, 24.0f);
        const Page pg[4] = { PG_LFO1, PG_LFO2, PG_LFO3, PG_SH };
        const int rate[4] = { P_L1_RATE, P_L2_RATE, P_L3_RATE, P_SH_RATE }, amt[4] = { P_L1_AMT, P_L2_AMT, P_L3_AMT, P_SH_AMT };
        const char *nm[4] = { "LFO 1", "LFO 2", "LFO 3", "S & H" };
        for (int k = 0; k < 4; k++) {
            const float y = Y0 + 254.0f * (float)k;
            line(bx, y + 128, sx, y + 128, 1.6f, INK_BODY);
            tab(bx, y + 40, nm[k], INK_TITLE, k == 0, R(x, Y0, 214, Y1 - Y0));
            knob(fixed(rate[k]), "rate", bx, y + 128, 66, false, INK_ON_FIELD);
            { auto *a = knob(fixed(amt[k]), "", sx, y + 128, KS, true, INK_BODY); a->label = "amount"; a->wear = usageOf("amount"); }
            text(sx + 2, y + 86, "amount", LS - 3.0f, INK_BODY, 1, true, 98.0f);
            grey(button("view", sx, y + 204, "", [&S, p = pg[k]] { S.openPage(p); },
                   [&S, &P, p = pg[k], k] {
                       if (S.page == p) return 1.0f;
                       float v = P.lfoShown[k].load();     /* (it glows with its wave) */
                       return v > 0.0f ? 0.12f + 0.2f * v : 0.0f;
                   }, INK_BODY, 0))->ledAt = { 30, 0 };
            text(sx, y + 246, "view", LS - 2.0f, INK_BODY);
        }
    }

    /* ================================================================ OSC 1, OSC 2 */
    {
        const float cx = X_OSC + 270.0f, rx = 218.0f, ry = 200.0f;
        hourglass(cx, rx, ry);
        for (int o = 0; o < 2; o++) {
            const float cy = o ? YH2 : YH1;
            const int base = o ? P_O2_SQR : P_O1_SQR;
            for (auto q : { juce::Point<float>(-150, -140), { 150, -140 }, { -150, 140 }, { 150, 140 }, { 214, 0 } }) line(cx, cy, cx + q.x, cy + q.y, 1.6f, INK_SPOKE);
            tab(cx, cy - 152, o ? "OSC 2" : "OSC 1", INK_TITLE, true, R(X_OSC, o ? 600.0f : Y0, 540, 452));
            const char *wn[4] = { "sqr", "saw", "tri", "sine" };
            for (int k = 0; k < 4; k++) {               /* (the waves: along the oval's edge) */
                const float dy = -84.0f + 56.0f * (float)k, dx = -rx * std::sqrt(1.0f - (dy / ry) * (dy / ry));
                withParam(button(wn[k], cx + dx, cy + dy, wn[k], toggle(base + k), onoff(base + k), INK_ON_FIELD, 1), base + k)->ledAt = { -31, 0 };
            }
            knob(fixed(base + 6), "semitone", cx, cy, KB, true, INK_ON_FIELD);
            auto over = [&](std::function<int()> t, const char *name, float dx, float dy, bool mid) {     /* (its name over it, on the metal) */
                auto *k = knob(std::move(t), "", cx + dx, cy + dy, KM - 4.0f, mid, INK_ON_FIELD);
                k->label = name; k->wear = usageOf(name);
                text(cx + dx * 1.13f, cy + dy - 46.0f, name, LS, INK_BODY, 1, true, 190.0f);
            };
            over(fixed(base + 4), "pulse width", -150, -140, false);
            if (o == 0) over(fixed(P_O1_FM), "osc 2 fm", 150, -140, false);
            else {
                { over(fixed(P_O2_ENV1), "env 1 amt", 150, -140, true); controls.back()->label = "env 1 amount"; }
                ledsInk(leds(fixed(P_ENV1_DEST), { "osc 1", "osc 2", "both" }, cx + 192, cy - 178, false, 28.0f, INK_BODY), INK_BODY);
            }
            { auto *k = knob(fixed(base + 5), "", cx + 214, cy, KS, false, INK_ON_FIELD); k->label = "pwm"; k->wear = usageOf("pwm"); }
            text(cx + 134, cy - 11, "pwm", LS, INK_ON_FIELD);
            knob(fixed(base + 7), "cents", cx - 150, cy + 140, KM - 4.0f, true, INK_BODY);
            knob(fixed(base + 8), "fine", cx + 150, cy + 140, KM - 4.0f, true, INK_BODY);
        }
        /* SYNC in the waist: the key steps OFF, HARD, SOFT */
        withParam(button("sync", cx, YW + 14, "", cycle(P_SYNC), [] { return 0.0f; }, INK_ON_FIELD), P_SYNC)->ledAt = {};
        text(cx, YW - 18, "sync", LS, INK_ON_FIELD);
        auto *sl = ledsInk(leds(fixed(P_SYNC), { "hard", "soft" }, cx + 62, YW - 10, true, 66.0f, INK_BODY), INK_BODY);
        sl->map = [](float i) { return (int)i + 1; };
    }

    const float row[5] = { 166.0f, 356.0f, 546.0f, 736.0f, 926.0f };      /* the five rows SOURCES and OUTPUT share */
    /* ================================================================ SOURCES */
    {
        const float x = X_PRE, bx = x + 74, sx = x + 190;
        bar({ x + 10, Y0, 128, Y1 - Y0 }, 24.0f);
        for (int k = 0; k < 2; k++) line(bx, row[k], sx, row[k], 1.6f, INK_BODY);
        tab(bx, Y0 + 40, "SOURCES", INK_TITLE, true, R(x, Y0, 250, Y1 - Y0));
        knob(fixed(P_MX_O1), "osc 1", bx, row[0], 66, false, INK_ON_FIELD);
        knob(fixed(P_MX_SUB1), "sub 1", sx, row[0], KS, false, INK_BODY, 9.0f);
        knob(fixed(P_MX_O2), "osc 2", bx, row[1], 66, false, INK_ON_FIELD);
        knob(fixed(P_MX_SUB2), "sub 2", sx, row[1], KS, false, INK_BODY, 9.0f);
        knob(fixed(P_MX_RING), "ring mod", bx, row[2], 66, false, INK_ON_FIELD);
        knob(fixed(P_MX_NOISE), "noise", bx, row[3], 66, false, INK_ON_FIELD);
        ledsInk(leds(fixed(P_NOISE_COLOR), { "white", "pink", "red" }, x + 146, row[3] - 45, false, 30.0f, INK_BODY), INK_BODY);
        knob(fixed(P_FEEDBACK), "feedback", bx, row[4], 66, false, INK_ON_FIELD);
    }

    /* ================================================================ the middle: EFFECTS, the LCD, its knobs, the programs; the foot: the ribbon, the brand */
    {
        off = {};
        const float x = X_MID, w = 640, c = x + w * 0.5f;
        auto frame = [&](R r) { juce::Path p; p.addRoundedRectangle(r, 20.0f); shape(p, -1, 2.0f); };
        frame({ x, 58, w, 150 });
        tab(c, 58, "EFFECTS", INK_TITLE, true, R(x - 8, Y0, w + 16, Y1 - Y0));
        const char *fx[6] = { "on", "dist", "phaser", "chorus", "delay", "reverb" };
        const Page fp[6] = { PG_GLOBAL, PG_DIST, PG_PHASER, PG_CHORUS, PG_DELAY, PG_REVERB };
        const int mixp[6] = { P_FX_ON, P_DST_MIX, P_PH_MIX, P_CH_MIX, P_DL_MIX, P_RV_MIX };
        const float kstep = 102.0f, k0 = c - 2.5f * kstep;
        for (int k = 0; k < 6; k++) {
            const float bx = k0 + kstep * (float)k, by = 136.0f;
            Button *b;
            if (k == 0) b = withParam(button("fx on", bx, by, fx[k], toggle(P_FX_ON), onoff(P_FX_ON), INK_BODY), P_FX_ON);
            else {   /* the LED: that effect is on (its MIX up, the effects on); the key held down: its page is open */
                b = grey(button(k == 4 ? "delay fx" : fx[k], bx, by, fx[k], [&S, p = fp[k]] { S.openPage(p); },
                           [&P, m = mixp[k]] { return P.value(m) > 0.001f && P.value(P_FX_ON) > 0.5f ? 1.0f : 0.0f; }, INK_BODY));
                b->latched = [&S, p = fp[k]] { return S.page == p; };
            }
            b->ledAt = { 0, -29 };
        }
        /* the LCD in its window, the numbers of the soft knobs, their lines */
        const R win(x, 238, w, 226);
        lcdWin = { win, win };
        addAndMakeVisible(lcd);
        place(&lcd, R(win.getX() + 14.0f, win.getY() + 15.0f, w - 28.0f, 176.0f).toNearestInt());
        const float cw = lcd.active().getWidth() / 8.0f, cx0 = win.getX() + 14.0f + lcd.active().getX();   /* (each knob under its column) */
        for (int k = 0; k < 8; k++) {
            float kx = cx0 + cw * ((float)k + 0.5f), ky = k % 2 ? 652.0f : 566.0f;
            text(kx, win.getBottom() + 29.0f, juce::String(k + 1), LS, INK_BODY);
            line(kx, win.getBottom() + 38.0f, kx, ky, 1.6f, INK_BODY);
            auto *sk = knob([&S, k] { return S.softParam(k); }, "", kx, ky, KD, false, INK_BODY);
            sk->wear = 0.35f;
            softKnobs.push_back(sk);
        }
        /* the display's pages, the programs */
        frame({ x, 742, w, 150 });
        tab(c, 742, "PROGRAM", INK_TITLE);
        const float by = 820;
        grey(button("global", k0, by, "global", [&S] { S.openPage(PG_GLOBAL); }, isPage(PG_GLOBAL), INK_BODY))->ledAt = { 0, -29 };
        grey(button("matrix", k0 + kstep, by, "matrix", [&S] { S.openPage(S.page == PG_MSRC ? PG_MDST : S.page == PG_MDST ? PG_MAMT : PG_MSRC); },
               [&S] { return S.page >= PG_MSRC && S.page <= PG_MAMT ? 1.0f : 0.0f; }, INK_BODY))->ledAt = { 0, -29 };
        button("prev", k0 + kstep * 2, by, "prev", [&S] { S.stepPatch(-1); }, [] { return 0.0f; }, INK_BODY)->ledAt = {};
        button("next", k0 + kstep * 3, by, "next", [&S] { S.stepPatch(1); }, [] { return 0.0f; }, INK_BODY)->ledAt = {};
        button("comp", k0 + kstep * 4, by, "comp", [&S, &P] { P.toggleCompare(); S.lastTouched = -1; }, [&P] { return P.comparing ? 1.0f : 0.0f; }, INK_BODY)->ledAt = { 0, -29 };
        auto *st = button("store", k0 + kstep * 5, by, "store", [&S] { S.startWrite(); }, [] { return 0.0f; }, INK_BODY);
        st->red = true; st->ledAt = {};
        plaque = { { c, 975.0f }, { c, 975.0f } };       /* the maker's tag */

        /* the foot: the ribbon, long, and its HOLD; the brand at the right */
        const R rib(44.0f, Y_FOOT + 118.0f, 1910.0f, 84.0f);
        line(rib.getRight() - 20.0f, rib.getCentreY(), 2042.0f, rib.getCentreY(), 1.6f, INK_BODY);      /* (to its HOLD) */
        ribbonR = { rib, rib };
        auto *rb = new Ribbon(S, P_RIBBON);
        owned.emplace_back(rb); addAndMakeVisible(rb); controls.push_back(rb);
        place(rb, rib.toNearestInt());
        tab(rib.getX() + 61, Y_FOOT + 62, "RIBBON", INK_TITLE);
        button("hold", 2042.0f, rib.getCentreY(), "hold", [rb] { rb->hold = !rb->hold; if (!rb->hold) rb->setValue(0.0f); }, [rb] { return rb->hold ? 1.0f : 0.0f; }, INK_BODY)->ledAt = { 0, -29 };
        brandR = { { 2262.0f, Y_FOOT + 26.0f, 610.0f, 236.0f }, { 2262.0f, Y_FOOT + 26.0f, 610.0f, 236.0f } };
    }

    /* ================================================================ FILTER 1, FILTER 2 */
    {
        const float x = X_FILT, cx = x + 244.0f, rx = 208.0f, ry = 200.0f;
        hourglass(cx, rx, ry);
        const char *nm[2] = { "FILTER 1  12 dB", "FILTER 2  24 dB" };
        for (int f = 0; f < 2; f++) {
            const float cy = f ? YH2 : YH1;
            const int b = f ? P_F2_FREQ : P_F1_FREQ;
            for (auto q : { juce::Point<float>(150, -140), { -150, 140 }, { 150, 140 } }) line(cx, cy, cx + q.x, cy + q.y, 1.6f, INK_SPOKE);
            tab(cx - 92, cy - 176, nm[f], INK_TITLE, true, R(x, f ? 600.0f : Y0, 500, 452));
            knob(fixed(b), "freq", cx, cy, KB, false, INK_ON_FIELD);
            { auto *k = knob(fixed(b + 1), "", cx + 150, cy - 140, KM, false, INK_ON_FIELD); k->label = "resonance"; k->wear = usageOf("resonance"); }
            text(cx + 158, cy - 188, "resonance", LS, INK_BODY);
            { auto *k = knob(fixed(b + 2), "", cx - 150, cy + 140, KM - 4.0f, true, INK_BODY); k->label = "env 2 amount"; k->wear = usageOf("env 2 amount"); }
            text(cx - 164, cy + 199, "env 2 amt", LS, INK_BODY);
            { auto *k = knob(fixed(b + 3), "", cx + 150, cy + 140, KM - 4.0f, false, INK_BODY); k->label = "key track"; k->wear = usageOf("key track"); }
            text(cx + 164, cy + 199, "key track", LS, INK_BODY);
        }
        withParam(button("bypass", cx - 142, YW + 6, "bypass", toggle(P_F_BYPASS), onoff(P_F_BYPASS), INK_BODY, 0), P_F_BYPASS)->ledAt = { -31, 0 };
        /* F2 INPUT in the waist: MIX, NOTCH, BP (none lit: off) */
        withParam(button("f2 input", cx, YW + 14, "", cycle(P_F2_INPUT), [] { return 0.0f; }, INK_ON_FIELD), P_F2_INPUT)->ledAt = {};
        text(cx, YW - 18, "input", LS, INK_ON_FIELD);
        ledsInk(leds(fixed(P_F2_INPUT), { "mix", "notch", "bp" }, cx + 58, YW - 10, true, 64.0f, INK_BODY), INK_BODY);
    }

    /* ================================================================ OUTPUT */
    {
        const float x = X_POST, bx = x + 72, sx = x + 190;
        bar({ x + 8, Y0, 128, Y1 - Y0 }, 24.0f);
        line(bx, row[2], sx, row[2], 1.6f, INK_BODY);
        tab(bx, Y0 + 40, "OUTPUT", INK_TITLE, true, R(x, Y0, 250, Y1 - Y0));
        const int op[5] = { P_PF_F1LP, P_PF_F1HP, P_PF_F1BP, P_PF_F2LP, P_PF_PRE };
        const char *on[5] = { "f1 low", "f1 high", "f1 band", "f2 low", "pre filter" }, *full[5] = { "f1 low pass", "f1 high pass", "f1 band pass", "f2 low pass", "pre filter" };
        for (int k = 0; k < 5; k++) { auto *q = knob(fixed(op[k]), on[k], bx, row[k], 66, false, INK_ON_FIELD); q->label = full[k]; q->wear = usageOf(full[k]); }
        withParam(button("bp invert", sx, row[2], "invert", toggle(P_BP_INVERT), onoff(P_BP_INVERT), INK_BODY, 0), P_BP_INVERT)->ledAt = { 0, -29 };
        ledsInk(leds(fixed(P_PF_SRC), { "sine 1", "sine 2", "ring", "mix" }, x + 144, row[4] - 60, false, 30.0f, INK_BODY), INK_BODY);
    }

    /* ================================================================ ENV 1, 2, 3: side by side, one grid */
    {
        const float w = 796, gap = 30.5f, h = 136;
        const char *nm[3] = { "ENV 1 PITCH", "ENV 2 FILTER", "ENV 3 AMP" };
        for (int e = 0; e < 3; e++) {
            const float x = X_LFO + (w + gap) * (float)e, y = Y_ENV;
            const int b = P_E1_DELAY + DR_ENVP * e;
            bar({ x, y, w, h }, 24.0f);
            const float x0 = x + 72, step = 118.0f, ym = y + h;
            const char *big[6] = { "attack", "decay 1", "decay 2", "sustain", "release 1", "release 2" };
            const int bp[6] = { 1, 2, 4, 5, 6, 8 };
            /* the small ones on the upper edge, each on a line to the knob it belongs to */
            const int sp[4] = { b + 0, b + 3, b + 10, b + 7 };
            const char *sn[4] = { "delay", "d2 level", "dynamics", "r2 level" };
            const float sx[4] = { x + 249, x + 367, x + 485, x + 603 };
            tab(x + 109, y + 2, nm[e], INK_TITLE, true, R(x - 6, y - 40, w + 12, 262));
            for (int q = 0; q < 4; q++) {
                auto *sk = knob(fixed(sp[q]), "", sx[q], y + 4, 44, false, INK_ON_FIELD);
                sk->label = sn[q];
                sk->wear = usageOf(sn[q]);
                text(sx[q], y + 54, sn[q], LS - 2.0f, INK_ON_FIELD, 1, true, 112.0f);
            }
            for (int k = 0; k < 6; k++) knob(fixed(b + bp[k]), big[k], x0 + step * (float)k, ym - 4, 66, false, INK_BODY);
            withParam(button("loop", x + w - 46, y + 62, "loop", toggle(b + 9), onoff(b + 9), INK_ON_FIELD, 0), b + 9)->ledAt = { 0, -29 };
        }
    }
    off = {};
    makePrint();
}

/* everything printed, as outlines (made once, here: the metal is drawn again later on a thread of its own, where no font
 * may be asked for) */
void PanelView::makePrint()
{
    auto &F = Fonts::get();
    auto glyphs = [](const juce::String &s, const juce::Font &f, float x, float y) {
        juce::GlyphArrangement ga;
        ga.addLineOfText(f, s, x, y);
        juce::Path p;
        ga.createPath(p);
        return p;
    };
    for (auto &q : shapes) {
        if (q.edge > 0.0f) {
            for (auto &one : q.p) {
                juce::Path o;
                juce::PathStrokeType(q.edge * 2.0f, juce::PathStrokeType::curved).createStrokedPath(o, one);
                prints.push_back({ o, q.fill >= 0 ? INK_KEYLINE : INK_BODY });
            }
        }
        if (q.fill >= 0) for (auto &one : q.p) prints.push_back({ one, q.fill });
    }
    for (auto &l : lines) { juce::Path p; p.addLineSegment(l.l.n, l.w); prints.push_back({ p, l.ink }); }
    for (auto &t : tabs) {
        auto r = t.r.n;
        const bool slab = t.ink == INK_SLAB;
        juce::Path p; p.addRoundedRectangle(r, 11.0f);
        if (slab) { juce::Path o; juce::PathStrokeType(1.8f).createStrokedPath(o, p); prints.push_back({ o, INK_SLAB }); }
        else prints.push_back({ p, INK_PILL });
        auto f = F.heading(27.0f);
        const auto s = t.s.toUpperCase();
        const float w = juce::GlyphArrangement::getStringWidth(f, s);
        prints.push_back({ glyphs(s, f, r.getCentreX() - w * 0.5f, r.getCentreY() + 27.0f * 0.253f), slab ? INK_SLAB : INK_TITLE });
    }
    for (auto &t : texts) {
        auto f = F.print(t.size);
        const auto s = t.s.toUpperCase();
        float w = juce::GlyphArrangement::getStringWidth(f, s);
        if (t.room > 0.0f && w > t.room) { f = f.withHorizontalScale(juce::jmax(0.78f, t.room / w)); w = juce::GlyphArrangement::getStringWidth(f, s); }
        auto at = t.at.n;
        prints.push_back({ glyphs(s, f, t.just == 1 ? at.x - w * 0.5f : t.just == 2 ? at.x - w : at.x, at.y), t.ink });
    }
    /* the knobs' ends of travel: a small mark at each, one at the top of a knob that has a middle */
    for (auto &d : dots) {
        juce::Path p;
        for (float a : { -0.75f * PI, 0.75f * PI }) {
            const float x = d.c.n.x + std::sin(a) * (d.r + 8.0f), y = d.c.n.y - std::cos(a) * (d.r + 8.0f), rr = d.big ? 3.2f : 2.5f;
            p.addEllipse(x - rr, y - rr, rr * 2, rr * 2);
        }
        if (d.centre && d.big) p.addTriangle(d.c.n.x - 5.0f, d.c.n.y - d.r * 1.17f - 12.0f, d.c.n.x + 5.0f, d.c.n.y - d.r * 1.17f - 12.0f, d.c.n.x, d.c.n.y - d.r * 1.17f - 5.0f);
        prints.push_back({ p, d.ink });
    }
    /* the brand: three strokes and the name across them, two inks, leaning as the nineties did */
    {
        auto r = brandR.n;
        const float lean = 0.42f;
        juce::Path bars;
        const float bw = 74.0f, pitch = 128.0f, total = pitch * 2 + bw + lean * r.getHeight();
        for (int i = 0; i < 3; i++) {
            const float x = r.getCentreX() - total * 0.5f + pitch * (float)i, t = lean * r.getHeight();
            bars.startNewSubPath(x + t, r.getY()); bars.lineTo(x + t + bw, r.getY()); bars.lineTo(x + bw, r.getBottom()); bars.lineTo(x, r.getBottom()); bars.closeSubPath();
        }
        juce::Path name = glyphs("OASE", F.heading(200.0f).withExtraKerningFactor(0.02f), 0, 0);
        name.applyTransform(juce::AffineTransform::scale(1.5f, 1.0f).followedBy(juce::AffineTransform::shear(-lean * 0.62f, 0.0f)));
        name.scaleToFit(r.getX(), r.getCentreY() - 58.0f, r.getWidth(), 116.0f, false);
        brandBars = bars; brandName = name;
        juce::PathStrokeType(6.0f, juce::PathStrokeType::mitered).createStrokedPath(brandFat, name);
        juce::PathStrokeType(26.0f, juce::PathStrokeType::mitered).createStrokedPath(brandGap, name);
    }
}

/* --------------------------------------------------------------------------------- the face --- */
juce::Image PanelView::makeCoat(bool k, int fin, float s, const std::atomic<bool> *abort, juce::Rectangle<float> part) const
{
    std::vector<juce::Rectangle<float>> wear;
    for (auto &wa : wearAt)
        if (wa.w > 0.4f) wear.push_back(juce::Rectangle<float>(wa.r * 2.0f, wa.r * 2.0f).withCentre(wa.c.at(k)));
    /* fingerprints where hands go (never on a knob): by the filters, the volume, the display's knobs, the ribbon */
    std::vector<dr_art::Print> prints_;
    auto pr = [&](float x, float y, float sz, float a, juce::uint32 sd, bool right) {
        juce::Point<float> p(x, y);
        if (k && right) p += ROW2;
        prints_.push_back({ p, sz, a, sd });
    };
    pr(2470, 392, 8.5f, 0.4f, 11, true); pr(2250, 600, 8.0f, -0.3f, 12, true); pr(120, 640, 8.0f, 1.2f, 13, false);
    pr(1620, 700, 8.5f, 0.1f, 14, false); pr(2020, 905, 9.0f, 0.8f, 15, false); pr(2850, 660, 8.0f, -0.6f, 16, true);
    pr(1090, 545, 8.5f, 0.3f, 17, false); pr(1180, 1330, 8.0f, 0.9f, 18, true);
    /* the print: a picture as large as the metal's (its pixels are read, so a plain software picture on every system) */
    const juce::Rectangle<float> area = part.isEmpty() ? juce::Rectangle<float>(0, 0, W, H) : part;
    const int iw = juce::jmax(1, (int)std::lround(std::ceil(area.getWidth()) * s)) + 1, ih = juce::jmax(1, (int)std::lround(std::ceil(area.getHeight()) * s)) + 1;
    juce::Image print(juce::Image::ARGB, iw, ih, true, juce::SoftwareImageType());
    {
        juce::Graphics g(print);
        g.addTransform(juce::AffineTransform::translation(-area.getX(), -area.getY()).scaled(s));
        for (auto &q : prints) { g.setColour(ink(q.ink)); g.fillPath(q.p); }
        g.setColour(ink(INK_FIELD)); g.fillPath(brandBars);
    }
    wearPrint(print, area, s);
    int w = (int)(k ? WC : W), h = (int)(k ? HC : H);
    return dr_art::coat(w, h, s, fin, 0xD60u, dr_art::LAMP, wear, prints_, &print, abort, part);
}

/* the brand's strokes cut free round the name, the name printed in the gap; then the years: the ink flaked off in small
 * hard-edged chips, mostly low on the brand where hands and cables rub */
void PanelView::wearPrint(juce::Image &print, juce::Rectangle<float> area, float s) const
{
    const auto b = brandR.n.expanded(24.0f).getIntersection(area);
    if (b.isEmpty()) return;
    const juce::Rectangle<int> px = juce::Rectangle<float>((b.getX() - area.getX()) * s, (b.getY() - area.getY()) * s, b.getWidth() * s, b.getHeight() * s)
                                        .getSmallestIntegerContainer().getIntersection(print.getBounds());
    if (px.isEmpty()) return;
    juce::Image gap(juce::Image::SingleChannel, px.getWidth(), px.getHeight(), true, juce::SoftwareImageType());
    {
        juce::Graphics g(gap);
        g.addTransform(juce::AffineTransform::translation(-area.getX(), -area.getY()).scaled(s).translated((float)-px.getX(), (float)-px.getY()));
        g.setColour(juce::Colours::white); g.fillPath(brandGap); g.fillPath(brandName);
    }
    auto hash = [](int x, int y, juce::uint32 q) { juce::uint32 h = (juce::uint32)x * 374761393u + (juce::uint32)y * 668265263u + q * 2246822519u; h = (h ^ (h >> 13)) * 1274126177u; return (float)((h ^ (h >> 16)) & 0xffff) / 65535.0f; };
    auto noise = [&](float x, float y, juce::uint32 q) {
        const int X = (int)std::floor(x), Y = (int)std::floor(y);
        float u = x - (float)X, v = y - (float)Y; u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v);
        return (hash(X, Y, q) * (1 - u) + hash(X + 1, Y, q) * u) * (1 - v) + (hash(X, Y + 1, q) * (1 - u) + hash(X + 1, Y + 1, q) * u) * v;
    };
    auto scaleBy = [&](auto amount) {
        juce::Image::BitmapData bd(print, juce::Image::BitmapData::readWrite);
        for (int y = 0; y < px.getHeight(); y++) {
            auto *q = (juce::PixelARGB *)bd.getPixelPointer(px.getX(), px.getY() + y);
            for (int x = 0; x < px.getWidth(); x++) {
                const float a = amount(x, y);
                if (a < 0.999f) q[x].multiplyAlpha(juce::jlimit(0.0f, 1.0f, a));
            }
        }
    };
    {
        const juce::Image::BitmapData gd(gap, juce::Image::BitmapData::readOnly);
        scaleBy([&](int x, int y) { return 1.0f - (float)*gd.getPixelPointer(x, y) / 255.0f; });
    }
    {
        juce::Graphics g(print);
        g.addTransform(juce::AffineTransform::translation(-area.getX(), -area.getY()).scaled(s));
        g.setColour(ink(INK_BODY)); g.fillPath(brandFat); g.fillPath(brandName);
    }
    scaleBy([&](int x, int y) {
        const float fx = ((float)(x + px.getX()) + 0.5f) / s + area.getX(), fy = ((float)(y + px.getY()) + 0.5f) / s + area.getY();
        const float low = juce::jlimit(0.0f, 1.0f, (fy - brandR.n.getY()) / brandR.n.getHeight());
        const float patch = noise(fx * 0.018f, fy * 0.03f, 1u), fine = 0.55f * noise(fx * 0.22f, fy * 0.30f, 2u) + 0.45f * noise(fx * 0.6f, fy * 0.8f, 3u);
        const float hold = 0.985f - 0.30f * juce::jmax(0.0f, patch - 0.52f) * (0.5f + low);
        return juce::jlimit(0.0f, 1.0f, (hold - 0.13f - fine * 0.92f) * 9.0f + 0.5f);
    });
}

void PanelView::composeFace(float s)
{
    faceScale = s;
    faceCompact = compact;
    faceFinish = finish;
    face = swtd::picture(juce::Image::ARGB, (int)std::lround(width() * s), (int)std::lround(height() * s), true);
    juce::Graphics fg(face);
    fg.addTransform(juce::AffineTransform::scale(s));
    paintFace(fg, *coatImg[compact ? 1 : 0][finish], { 0, 0, width(), height() });
}

void PanelView::renderFaceNow(float s)
{
    int k = compact ? 1 : 0;
    auto *&img = coatImg[k][finish];
    if (img == nullptr || coatScale[k][finish] < s - 0.01f) { delete img; img = new juce::Image(makeCoat(compact, finish, s, nullptr)); coatScale[k][finish] = s; }
    composeFace(s);
}

void PanelView::startUpgrade(float s)
{
    if (upgrader.joinable()) upgrader.join();
    delete upgraded.exchange(nullptr);
    upgrading = true;
    upgradedScale = s; upgradedCompact = compact; upgradedFinish = finish;
    bool k = compact; int f = finish;
    upgrader = std::thread([this, s, k, f] {
        auto *im = new juce::Image(makeCoat(k, f, s, &abortUpgrade));
        if (abortUpgrade.load() || !im->isValid()) { delete im; return; }
        delete upgraded.exchange(im);
    });
}

void PanelView::takeUpgrade()
{
    auto *im = upgraded.exchange(nullptr);
    if (im == nullptr) return;
    if (upgrader.joinable()) upgrader.join();
    const int i = upgradedCompact ? 1 : 0, f = upgradedFinish;
    const float s = upgradedScale;
    if (s > coatScale[i][f]) { delete coatImg[i][f]; coatImg[i][f] = new juce::Image(*im); coatScale[i][f] = s; }
    delete im;
    upgrading = false;
    if (compact == upgradedCompact && finish == f) composeFace(coatScale[i][f]);
    repaint();
}

void PanelView::paintFace(juce::Graphics &g, const juce::Image &coat, juce::Rectangle<float> coatArea)
{
    const bool k = compact, dark = finish == 1;
    const float Wd = width(), Hd = height();
    g.fillAll(Colour(0xff0a0a0b));
    juce::Path shape;
    shape.addRoundedRectangle(2.0f, 2.0f, Wd - 4.0f, Hd - 6.0f, 9.0f);
    {
        juce::Graphics::ScopedSaveState ss(g);
        g.reduceClipRegion(shape);
        g.drawImage(coat, coatArea, juce::RectanglePlacement::stretchToFit);
    }
    /* the panel's edge: a chamfer catching the light along the top, dark under */
    g.setColour(dark ? Colour(0x40fffff0) : Colour(0x80fffff8)); g.drawLine(12, 3.4f, Wd - 12, 3.4f, 1.3f);
    g.setColour(Colour(0x90000000)); g.strokePath(shape, juce::PathStrokeType(1.6f));
    g.setColour(Colour(0x45000000)); g.drawLine(12, Hd - 5.0f, Wd - 12, Hd - 5.0f, 2.0f);
    /* the shadows the parts throw: the softbox stands up on the left (on the slab they hardly show) */
    for (auto &d : dots) dr_art::knobShadow(g, d.c.n, d.r, d.big, d.ink == INK_SLAB || dark ? 0.75f : 0.62f);
    for (auto &p : placed) if (dynamic_cast<Button *>(p.c) != nullptr) dr_art::keyShadow(g, p.r.n.toFloat().getCentre(), Button::R, 0.55f);
    /* the LCD's window: black acrylic let into the panel, its lower and right edge catching the light */
    {
        auto r = lcdWin.at(k);
        for (int i = 0; i < 8; i++) { g.setColour(Colour(0xff000000).withAlpha(0.05f)); g.drawRoundedRectangle(r.expanded((float)i * 0.9f).translated((float)i * 0.25f, (float)i * 0.45f), 8.0f + (float)i, 1.8f); }
        g.setColour(Colour(0xff060607)); g.fillRoundedRectangle(r, 8.0f);
        juce::ColourGradient bz(Colour(0xff25262a), r.getX(), r.getY(), Colour(0xff0a0a0c), r.getX() + r.getWidth() * 0.45f, r.getBottom(), false);
        g.setGradientFill(bz); g.fillRoundedRectangle(r.reduced(1.6f), 7.0f);
        g.setColour(Colour(0x2effffff)); g.drawRoundedRectangle(r.reduced(1.6f), 7.0f, 0.8f);
        g.setColour(Colour(0xff020203)); g.fillRect(lcd.getBounds().toFloat().expanded(3.0f));
        /* (the light that spills from the glass onto the black round it; the marks that lead down to the knobs) */
        juce::Graphics::ScopedSaveState ss(g);
        juce::Path in; in.addRoundedRectangle(r.reduced(1.6f), 7.0f); g.reduceClipRegion(in);
        const auto glass = lcd.getBounds().toFloat();
        for (int i = 1; i <= 9; i++) { g.setColour(Colour(0xffa8b0b8).withAlpha(0.010f)); g.fillRoundedRectangle(glass.expanded(2.0f + (float)i * 1.4f), 3.0f + (float)i); }
        g.setColour(Colour(0xff020203)); g.fillRect(glass.expanded(1.6f));
        const auto a = lcd.active() + glass.getPosition();
        g.setColour(Colour(0xffb9b9b4).withAlpha(0.8f));
        for (int i = 0; i < 8; i++) g.fillRect(a.getX() + a.getWidth() * ((float)i + 0.5f) / 8.0f - 0.8f, glass.getBottom() + 11.0f, 1.6f, r.getBottom() - glass.getBottom() - 13.0f);
    }
    /* the ribbon: a woven strap between its two holders, lying on the panel */
    dr_art::ribbon(g, ribbonR.at(k));
    /* the maker's mark: printed straight on the metal in the panel's ink (black on the light one) */
    if (tag.isValid()) {
        float pw = 330.0f, ph = pw * (float)tag.getHeight() / (float)juce::jmax(1, tag.getWidth());
        auto r = juce::Rectangle<float>(pw, ph).withCentre(plaque.at(k));
        g.setColour(finish == 1 ? ink(INK_BODY).withAlpha(0.85f) : juce::Colour(0xf0101112));
        g.drawImage(tag, r, juce::RectanglePlacement::stretchToFit, true);
    }
    /* use, honestly: a few scratches through the finish, a chipped corner, screws at the ends */
    dr_art::scratch(g, { 1130, 1318 }, 0.05f, 34, 0.1f, 0.35f, 0x51u);
    dr_art::scratch(g, { 2120, 1330 }, -0.15f, 26, -0.2f, 0.3f, 0x52u);
    for (float sx : { 14.0f, Wd - 14.0f })
        for (float sy : { 18.0f, Hd - 22.0f }) dr_art::screw(g, { sx, sy }, 6.5f, (juce::uint32)(sx * 7 + sy), !dark ? false : true);
}

void PanelView::paint(juce::Graphics &g)
{
    const float density = g.getInternalContext().getPhysicalPixelScaleFactor();
    const float full = sharp.fullCapped(density, width(), height(), 24.0f);
    const float need = juce::jlimit(0.5f, 2.5f, std::ceil(full * 4.0f) / 4.0f);
    const int k = compact ? 1 : 0;
    if (!face.isValid() || faceCompact != compact || faceFinish != finish) {
        float s0 = juce::jmin(need, 0.75f);
        auto *&img = coatImg[k][finish];
        if (img == nullptr || coatScale[k][finish] < s0 - 0.01f) { delete img; img = new juce::Image(makeCoat(compact, finish, s0, nullptr)); coatScale[k][finish] = s0; }
        composeFace(coatScale[k][finish]);
    }
    if (need > faceScale + 0.01f && !upgrading && !sharp.moving) {
        if (coatScale[k][finish] >= need - 0.01f) composeFace(coatScale[k][finish]);
        else startUpgrade(need);
    }
    g.drawImage(face, juce::Rectangle<float>(0, 0, width(), height()), juce::RectanglePlacement::stretchToFit);
    sharp.draw(g, density, faceScale, [this](juce::Graphics &zg, float zd) {
        auto part = sharp.r.expanded(4.0f).getIntersection({ 0, 0, width(), height() });
        auto coat = makeCoat(compact, finish, juce::jmin(zd, 3.5f), nullptr, part);
        paintFace(zg, coat, part);
    });
}

void PanelView::tick()
{
    takeUpgrade();
    for (auto *c : controls) if (c->changed()) c->repaint();
    for (auto *b : buttons) b->refresh();
    lcd.refresh();
}
