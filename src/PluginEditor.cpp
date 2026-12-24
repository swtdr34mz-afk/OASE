/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (OASE) */
/* What the panel's parts do: the fonts, the controls (knobs, keys with their LEDs, LED lists, the ribbon), the graphic
 * LCD and its pages, the programs (the list, stepping, STORE, COMPARE), the finishes, the window (its size kept). */
#include "PluginEditor.h"
#include "SwtdGesture.h"
#include "SwtdMidiLearn.h"
#include "SwtdPresets.h"
#include "BinaryData.h"
#include "Art.h"
#include <cmath>

using namespace dr_ui;
using juce::Colour;

namespace {
constexpr float PI = 3.14159265f;
/* the display's letters, after the graphic LCDs of the late nineties: a narrow capital of 4 x 7 dots (its width, then its rows, the
 * left dot the highest of five bits) and a tall one of 6 x 13, two dots thick (its rows, the left dot the highest of six bits) */
struct Small { char c; uint8_t w, r[7]; };
const Small F47[] = {
    { 'A', 4, { 12, 18, 18, 30, 18, 18, 18 } }, { 'B', 4, { 28, 18, 18, 28, 18, 18, 28 } }, { 'C', 4, { 12, 18, 16, 16, 16, 18, 12 } }, { 'D', 4, { 28, 18, 18, 18, 18, 18, 28 } },
    { 'E', 4, { 30, 16, 16, 28, 16, 16, 30 } }, { 'F', 4, { 30, 16, 16, 28, 16, 16, 16 } }, { 'G', 4, { 12, 18, 16, 22, 18, 18, 14 } }, { 'H', 4, { 18, 18, 18, 30, 18, 18, 18 } },
    { 'I', 3, { 28, 8, 8, 8, 8, 8, 28 } }, { 'J', 4, { 6, 2, 2, 2, 2, 18, 12 } }, { 'K', 4, { 18, 18, 20, 24, 20, 18, 18 } }, { 'L', 4, { 16, 16, 16, 16, 16, 16, 30 } },
    { 'M', 5, { 17, 27, 21, 21, 17, 17, 17 } }, { 'N', 4, { 18, 26, 26, 22, 22, 18, 18 } }, { 'O', 4, { 12, 18, 18, 18, 18, 18, 12 } }, { 'P', 4, { 28, 18, 18, 28, 16, 16, 16 } },
    { 'Q', 4, { 12, 18, 18, 18, 18, 20, 10 } }, { 'R', 4, { 28, 18, 18, 28, 20, 18, 18 } }, { 'S', 4, { 14, 16, 16, 12, 2, 2, 28 } }, { 'T', 3, { 28, 8, 8, 8, 8, 8, 8 } },
    { 'U', 4, { 18, 18, 18, 18, 18, 18, 12 } }, { 'V', 5, { 17, 17, 17, 17, 10, 10, 4 } }, { 'W', 5, { 17, 17, 17, 21, 21, 21, 10 } }, { 'X', 4, { 18, 18, 12, 12, 12, 18, 18 } },
    { 'Y', 5, { 17, 17, 10, 4, 4, 4, 4 } }, { 'Z', 4, { 30, 2, 4, 8, 16, 16, 30 } }, { '0', 4, { 12, 18, 22, 26, 18, 18, 12 } }, { '1', 3, { 8, 24, 8, 8, 8, 8, 28 } },
    { '2', 4, { 12, 18, 2, 4, 8, 16, 30 } }, { '3', 4, { 12, 18, 2, 12, 2, 18, 12 } }, { '4', 4, { 4, 12, 20, 20, 30, 4, 4 } }, { '5', 4, { 30, 16, 28, 2, 2, 18, 12 } },
    { '6', 4, { 12, 16, 16, 28, 18, 18, 12 } }, { '7', 4, { 30, 2, 2, 4, 8, 8, 8 } }, { '8', 4, { 12, 18, 18, 12, 18, 18, 12 } }, { '9', 4, { 12, 18, 18, 14, 2, 2, 12 } },
    { '-', 3, { 0, 0, 0, 28, 0, 0, 0 } }, { '+', 3, { 0, 0, 8, 28, 8, 0, 0 } }, { '.', 1, { 0, 0, 0, 0, 0, 16, 16 } }, { ',', 2, { 0, 0, 0, 0, 0, 8, 16 } },
    { ':', 1, { 0, 16, 16, 0, 16, 16, 0 } }, { '/', 4, { 2, 2, 4, 4, 8, 16, 16 } }, { '%', 4, { 18, 2, 4, 4, 8, 16, 18 } }, { '&', 4, { 8, 20, 20, 8, 22, 20, 10 } },
    { '\'', 1, { 16, 16, 0, 0, 0, 0, 0 } }, { '"', 3, { 20, 20, 0, 0, 0, 0, 0 } }, { '(', 2, { 8, 16, 16, 16, 16, 16, 8 } }, { ')', 2, { 16, 8, 8, 8, 8, 8, 16 } },
    { '<', 3, { 0, 4, 8, 16, 8, 4, 0 } }, { '>', 3, { 0, 16, 8, 4, 8, 16, 0 } }, { '*', 3, { 0, 20, 8, 28, 8, 20, 0 } }, { '=', 3, { 0, 0, 28, 0, 28, 0, 0 } },
    { '#', 5, { 10, 10, 31, 10, 31, 10, 10 } }, { '?', 4, { 12, 18, 2, 4, 8, 0, 8 } }, { '!', 1, { 16, 16, 16, 16, 16, 0, 16 } }, { '_', 4, { 0, 0, 0, 0, 0, 0, 30 } },
    { ' ', 2, { 0, 0, 0, 0, 0, 0, 0 } },
};
struct Big { char c; uint8_t r[13]; };
const Big F612[] = {
    { 'A', { 12, 30, 63, 51, 51, 51, 63, 63, 51, 51, 51, 51, 0 } }, { 'B', { 62, 63, 51, 51, 51, 63, 63, 51, 51, 51, 63, 62, 0 } }, { 'C', { 30, 63, 51, 51, 48, 48, 48, 48, 51, 51, 63, 30, 0 } },
    { 'D', { 60, 62, 55, 51, 51, 51, 51, 51, 51, 55, 62, 60, 0 } }, { 'E', { 63, 63, 48, 48, 48, 62, 62, 48, 48, 48, 63, 63, 0 } }, { 'F', { 63, 63, 48, 48, 48, 62, 62, 48, 48, 48, 48, 48, 0 } },
    { 'G', { 30, 63, 51, 51, 48, 48, 63, 63, 51, 51, 63, 30, 0 } }, { 'H', { 51, 51, 51, 51, 51, 63, 63, 51, 51, 51, 51, 51, 0 } }, { 'I', { 30, 30, 12, 12, 12, 12, 12, 12, 12, 12, 30, 30, 0 } },
    { 'J', { 3, 3, 3, 3, 3, 3, 3, 3, 51, 51, 63, 30, 0 } }, { 'K', { 51, 55, 62, 60, 60, 56, 56, 60, 60, 62, 55, 51, 0 } }, { 'L', { 48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 63, 63, 0 } },
    { 'M', { 51, 59, 63, 63, 63, 63, 51, 51, 51, 51, 51, 51, 0 } }, { 'N', { 51, 51, 59, 59, 63, 63, 63, 63, 55, 55, 51, 51, 0 } }, { 'O', { 30, 63, 51, 51, 51, 51, 51, 51, 51, 51, 63, 30, 0 } },
    { 'P', { 62, 63, 51, 51, 51, 63, 62, 48, 48, 48, 48, 48, 0 } }, { 'Q', { 30, 63, 51, 51, 51, 51, 51, 63, 63, 55, 63, 31, 0 } }, { 'R', { 62, 63, 51, 51, 51, 63, 62, 62, 54, 55, 51, 51, 0 } },
    { 'S', { 30, 63, 51, 51, 56, 28, 14, 7, 51, 51, 63, 30, 0 } }, { 'T', { 63, 63, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 0 } }, { 'U', { 51, 51, 51, 51, 51, 51, 51, 51, 51, 51, 63, 30, 0 } },
    { 'V', { 51, 51, 51, 51, 51, 51, 51, 59, 31, 30, 14, 12, 0 } }, { 'W', { 51, 51, 51, 51, 51, 63, 63, 63, 63, 63, 63, 30, 0 } }, { 'X', { 51, 51, 51, 63, 30, 30, 30, 30, 63, 51, 51, 51, 0 } },
    { 'Y', { 51, 51, 51, 51, 63, 30, 12, 12, 12, 12, 12, 12, 0 } }, { 'Z', { 63, 63, 3, 7, 6, 14, 28, 24, 56, 48, 63, 63, 0 } }, { '0', { 30, 63, 51, 55, 55, 63, 63, 63, 59, 51, 63, 30, 0 } },
    { '1', { 12, 28, 60, 60, 12, 12, 12, 12, 12, 12, 63, 63, 0 } }, { '2', { 30, 63, 51, 51, 7, 14, 12, 28, 56, 48, 63, 63, 0 } }, { '3', { 30, 63, 51, 3, 31, 31, 3, 3, 3, 51, 63, 30, 0 } },
    { '4', { 6, 6, 14, 14, 30, 30, 62, 63, 15, 6, 6, 6, 0 } }, { '5', { 63, 63, 48, 48, 62, 63, 3, 3, 3, 51, 63, 30, 0 } }, { '6', { 30, 63, 51, 48, 48, 62, 63, 51, 51, 51, 63, 30, 0 } },
    { '7', { 63, 63, 3, 3, 7, 14, 28, 24, 24, 24, 24, 24, 0 } }, { '8', { 30, 63, 51, 51, 51, 63, 63, 51, 51, 51, 63, 30, 0 } }, { '9', { 30, 63, 51, 51, 51, 63, 31, 3, 3, 51, 63, 30, 0 } },
    { '-', { 0, 0, 0, 0, 0, 30, 30, 0, 0, 0, 0, 0, 0 } }, { '+', { 0, 0, 0, 12, 12, 63, 63, 12, 12, 0, 0, 0, 0 } }, { '.', { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 12, 12, 0 } },
    { ',', { 0, 0, 0, 0, 0, 0, 0, 0, 0, 12, 12, 28, 24 } }, { ':', { 0, 0, 0, 12, 12, 0, 0, 0, 12, 12, 0, 0, 0 } }, { '/', { 3, 3, 7, 6, 14, 12, 12, 28, 24, 56, 48, 48, 0 } },
    { '&', { 28, 28, 60, 60, 28, 28, 60, 63, 55, 55, 63, 31, 0 } }, { '\'', { 12, 12, 12, 12, 0, 0, 0, 0, 0, 0, 0, 0, 0 } }, { '"', { 54, 54, 54, 54, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { '(', { 6, 14, 28, 24, 24, 24, 24, 24, 24, 28, 14, 6, 0 } }, { ')', { 24, 28, 14, 6, 6, 6, 6, 6, 6, 14, 28, 24, 0 } }, { '*', { 0, 0, 51, 63, 30, 63, 63, 30, 63, 51, 0, 0, 0 } },
    { '=', { 0, 0, 0, 63, 63, 0, 0, 63, 63, 0, 0, 0, 0 } }, { '%', { 51, 51, 7, 6, 14, 12, 12, 28, 24, 56, 51, 51, 0 } }, { '#', { 0, 30, 30, 63, 63, 30, 30, 63, 63, 30, 30, 0, 0 } },
    { '?', { 30, 63, 51, 3, 7, 6, 14, 12, 12, 0, 12, 12, 0 } }, { '!', { 12, 12, 12, 12, 12, 12, 12, 12, 12, 0, 12, 12, 0 } },
};
float physScale(juce::Graphics &g) { return juce::jlimit(1.0f, 3.0f, std::ceil(g.getInternalContext().getPhysicalPixelScaleFactor() * 2.0f) / 2.0f); }
const Colour LED_ON(0xff8fe04a);             /* (the keys' LEDs: a warm green) */
} // namespace

/* ------------------------------------------------------------------------------------ fonts --- */
static Fonts *fonts = nullptr;
Fonts &Fonts::get()
{
    if (fonts == nullptr) {
        fonts = new Fonts();
        fonts->label = juce::Typeface::createSystemTypefaceFor(BinaryData::JostSemiBold_ttf, BinaryData::JostSemiBold_ttfSize);
        fonts->title = fonts->label;
        fonts->ui = juce::Typeface::createSystemTypefaceFor(BinaryData::BarlowCondensedSemiBold_ttf, BinaryData::BarlowCondensedSemiBold_ttfSize);
        fonts->mono = juce::Typeface::createSystemTypefaceFor(BinaryData::AnonymousProBold_ttf, BinaryData::AnonymousProBold_ttfSize);
    }
    return *fonts;
}
void Fonts::release() { delete fonts; fonts = nullptr; }
UiResources::~UiResources() { Fonts::release(); dr_art::releaseCaches(); dr_art::releaseMaterialCaches(); releasePanelImages(); }
/* (one factor for all the panel's print: it has to read on a 1080p screen, the long top at about half its size) */
constexpr float PRINT = 1.0f;
juce::Font Fonts::print(float h) const { return juce::Font(juce::FontOptions(title).withHeight(h * PRINT)).withExtraKerningFactor(0.02f); }
juce::Font Fonts::heading(float h) const { return juce::Font(juce::FontOptions(title).withHeight(h)).withExtraKerningFactor(0.04f); }
juce::Font Fonts::text(float h) const { return juce::Font(juce::FontOptions(ui).withHeight(h)).withExtraKerningFactor(0.03f); }

/* ---------------------------------------------------------------------------------- control --- */
Control::Control(Shell &s, std::function<int()> t, juce::String l) : label(std::move(l)), target(std::move(t)), shell(s) {}

float Control::value() const { int i = index(); return i >= 0 ? shell.proc.value(i) : 0.0f; }
float Control::norm() const
{
    int i = index();
    if (i < 0) return 0.0f;
    float m = dr_param_max(i);
    return m > 0 ? value() / m : 0.0f;
}
void Control::setValue(float v)
{
    int i = index();
    if (i < 0) return;
    shell.proc.setValue(i, v);
    shell.touched(i);
}
void Control::setNorm(float f)
{
    int i = index();
    if (i < 0) return;
    f = juce::jlimit(0.0f, 1.0f, f);
    float m = dr_param_max(i);
    auto k = dr_param_info(i)->kind;
    setValue(k == PK_CHOICE || k == PK_SWITCH ? std::round(f * m) : f * m);
}
bool Control::hostMenu(const juce::MouseEvent &e)
{
    menuClick = e.mods.isPopupMenu();
    if (!menuClick) return false;
    shell.showHostMenu(index());
    return true;
}
void Control::begin() { int i = index(); if (i >= 0) { swtd::gestureBegin(shell.proc.param(i)); shell.touched(i); } }
void Control::end() { int i = index(); if (i >= 0) swtd::gestureEnd(shell.proc.param(i)); }
bool Control::changed()
{
    float v = value();
    int i = index();
    if (v == drawn && i == drawnIndex) return false;
    drawn = v; drawnIndex = i;
    return true;
}
void Control::resetToDefault()
{
    int i = index();
    if (i < 0) return;
    auto *p = shell.proc.param(i);
    begin();
    setValue(p->convertFrom0to1(p->getDefaultValue()));
    end();
}

/* ------------------------------------------------------------------------------------- knob --- */
Knob::Knob(Shell &s, std::function<int()> t, juce::String l, float d)
    : Control(s, std::move(t), std::move(l)), diameter(d), seed((juce::uint32)label.hashCode() * 2654435761u) {}

void Knob::paint(juce::Graphics &g)
{
    /* the knob: a photograph of a kind for every way it can stand (its nine flutes repeat after 40 degrees: ten
       pictures turn it), its two white dots painted where it points - on the rim of its top, and on its foot */
    const float R = diameter * 0.5f, cx = (float)getWidth() * 0.5f, cy = (float)getHeight() * 0.5f;
    const bool dead = index() < 0;
    const float deg = -135.0f + 270.0f * (dead ? 0.5f : norm());
    dr_art::knobBody(g, { cx, cy }, R, deg, big, seed, wear);
    if (dead) return;
    const float a = deg * PI / 180.0f, sx = std::sin(a), sy = -std::cos(a);
    const float lift = R * (big ? 0.259f : 0.295f);           /* (its top stands nearer to the eye) */
    auto dot = [&](float x, float y, float r, float al) {
        g.setColour(Colour(0xff000000).withAlpha(0.55f * al)); g.fillEllipse(x - r - 0.3f, y - r - 0.1f, r * 2.0f + 0.9f, r * 2.0f + 0.9f);
        g.setColour(Colour(0xfff4f1e8).withAlpha(al)); g.fillEllipse(x - r, y - r, r * 2.0f, r * 2.0f);
    };
    dot(cx + sx * R * 0.685f, cy + sy * R * 0.685f - lift, juce::jmax(2.4f, R * (big ? 0.068f : 0.092f)), 0.97f - 0.12f * wear);
    if (sy > -0.05f) dot(cx + sx * R * 0.962f, cy + sy * R * 0.962f - R * 0.018f, juce::jmax(1.2f, R * 0.03f), 0.8f);
}
void Knob::mouseDown(const juce::MouseEvent &e)
{
    if (index() < 0) return;
    if (hostMenu(e)) return;
    startV = norm(); begin();
}
void Knob::mouseDrag(const juce::MouseEvent &e)
{
    if (index() < 0 || menuClick) return;
    float range = e.mods.isShiftDown() ? 1400.0f : 300.0f;
    setNorm(startV + (float)(e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY()) / range);
}
void Knob::mouseUp(const juce::MouseEvent &) { if (index() >= 0 && !menuClick) end(); menuClick = false; }
void Knob::mouseDoubleClick(const juce::MouseEvent &e) { if (!e.mods.isPopupMenu()) resetToDefault(); }
void Knob::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    int i = index();
    if (i < 0) return;
    float m = dr_param_max(i);
    auto k = dr_param_info(i)->kind;
    float step = (k == PK_CHOICE || k == PK_SWITCH) ? 1.0f / juce::jmax(1.0f, m) : 1.0f / 127.0f;
    begin(); setNorm(norm() + ((swtd::wheelSteps(this, w) * step)) * (std::abs(w.deltaY) > 0.3f ? 3.0f : 1.0f)); end();
}

/* ----------------------------------------------------------------------------------- button --- */
void Button::paint(juce::Graphics &g)
{
    auto b = getLocalBounds().toFloat();
    float l = lit ? lit() : 0.0f;
    shown = l; shownLatch = latched && latched();
    if (ledAt.x != 0.0f || ledAt.y != 0.0f) dr_art::lamp(g, b.getCentre() + ledAt, l);
    dr_art::keyCap(g, b.getCentre(), R, down || shownLatch, red ? 2 : grey ? 1 : 0, seed, wear);
}
bool Button::refresh()
{
    float l = lit ? lit() : 0.0f;
    if (std::abs(l - shown) < 0.01f && (latched && latched()) == shownLatch) return false;
    repaint();
    return true;
}
void Button::mouseDown(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) {
        if (onRightClick) onRightClick(*this);
        else if (param) if (auto *sh = findParentComponentOfClass<Shell>()) sh->showHostMenu(param());
        return;
    }
    down = true; repaint();
    if (onPress) onPress();
}
void Button::mouseUp(const juce::MouseEvent &) { down = false; repaint(); }

/* ---------------------------------------------------------------------------------- LED list --- */
void LedList::paint(juce::Graphics &g)
{
    int sel = (int)std::lround(value());
    auto f = Fonts::get().print(23.0f);                 /* (readable at a glance, as the rest of the print) */
    g.setFont(f);
    for (int i = 0; i < names.size(); i++) {
        int v = map ? map((float)i) : i;
        bool on = v == sel;
        juce::Point<float> c = across ? juce::Point<float>(step * 0.5f + step * (float)i, 12.0f) : juce::Point<float>(12.0f, step * 0.5f + step * (float)i);
        dr_art::lamp(g, c, on ? 1.0f : 0.0f);
        g.setColour(ink.withAlpha(on ? 1.0f : 0.92f));
        if (across) g.drawText(names[i].toUpperCase(), juce::Rectangle<float>(c.x - step * 0.5f, 22.0f, step, 24.0f), juce::Justification::centredTop, false);
        else g.drawText(names[i].toUpperCase(), juce::Rectangle<float>(26.0f, c.y - 12.0f, (float)getWidth() - 26.0f, 24.0f), juce::Justification::centredLeft, false);
    }
}
void LedList::mouseDown(const juce::MouseEvent &e)
{
    if (hostMenu(e)) return;
    int i = across ? (int)((float)e.x / step) : (int)((float)e.y / step);
    if (i < 0 || i >= names.size()) return;
    begin(); setValue((float)(map ? map((float)i) : i)); end();
}

/* ------------------------------------------------------------------------------------ ribbon --- */
/* (the strap and its holders lie on the panel, in its picture: here only where a finger presses it) */
void Ribbon::paint(juce::Graphics &g)
{
    if (!touching && norm() <= 0.002f) return;
    const auto r = getLocalBounds().toFloat().reduced(dr_art::RIBBON_END, 0.0f);
    dr_art::ribbonPress(g, { r.getX() + r.getWidth() * norm(), r.getCentreY() }, dr_art::RIBBON_HALF, touching ? 1.0f : 0.75f);
}
void Ribbon::at(const juce::MouseEvent &e)
{
    auto r = getLocalBounds().toFloat().reduced(dr_art::RIBBON_END, 0.0f);
    setNorm(((float)e.x - r.getX()) / r.getWidth());
}
void Ribbon::mouseDown(const juce::MouseEvent &e) { if (hostMenu(e)) return; touching = true; begin(); at(e); }
void Ribbon::mouseDrag(const juce::MouseEvent &e) { if (!menuClick) at(e); }
void Ribbon::mouseUp(const juce::MouseEvent &)
{
    if (menuClick) { menuClick = false; return; }
    touching = false;
    if (!hold) setValue(0.0f);       /* (let go: back to the start, as a finger leaving the strip) */
    end();
    repaint();
}

/* -------------------------------------------------------------------------------------- LCD --- */
namespace {
/* the display's dots: one byte each (0 off, 1 on) */
struct Dots {
    uint8_t d[Lcd::DH][Lcd::DW] = {};
    void set(int x, int y, bool on = true) { if (x >= 0 && y >= 0 && x < Lcd::DW && y < Lcd::DH) d[y][x] = on ? 1 : 0; }
    void fill(int x, int y, int w, int h, bool on = true) { for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) set(x + i, y + j, on); }
    void frame(int x, int y, int w, int h) { fill(x, y, w, 1); fill(x, y + h - 1, w, 1); fill(x, y, 1, h); fill(x + w - 1, y, 1, h); }
    static const Small &small(juce::juce_wchar ch)
    {
        for (auto &q : F47) if ((juce::juce_wchar)q.c == ch) return q;
        return F47[26 + 10];                          /* (a letter it has not: a dash) */
    }
    static int width(const juce::String &s) { int w = 0; for (int i = 0; i < s.length(); i++) w += small(s[i]).w + 1; return juce::jmax(0, w - 1); }
    /* the narrow capitals; on: lit dots, or cut out of a bar; room: letters that do not fit whole are left out */
    int text(int x, int y, const juce::String &s, bool on = true, int room = 1000)
    {
        const int x0 = x;
        for (int i = 0; i < s.length(); i++) {
            auto &q = small(s[i]);
            if (x + q.w - x0 > room) break;
            for (int r = 0; r < 7; r++) for (int c = 0; c < q.w; c++) if ((q.r[r] >> (4 - c)) & 1) set(x + c, y + r, on);
            x += q.w + 1;
        }
        return x;
    }
    /* a name for a narrow column: too wide, its later vowels go first (ALWAYS: ALWYS) */
    static juce::String fit(juce::String s, int room)
    {
        for (int i = s.length() - 1; i > 0 && width(s) > room; i--)
            if (juce::String("AEIOU").containsChar(s[i])) s = s.substring(0, i) + s.substring(i + 1);
        return s;
    }
    void centred(int x, int w, int y, const juce::String &s, bool on = true) { text(x + (w - width(s)) / 2, y, s, on); }
    /* the tall ones, seven dots apart */
    void tall(int x, int y, const juce::String &s, int most)
    {
        for (int i = 0; i < juce::jmin(most, s.length()); i++, x += 7)
            for (auto &q : F612) if ((juce::juce_wchar)q.c == s[i]) {
                for (int r = 0; r < 13; r++) for (int c = 0; c < 6; c++) if ((q.r[r] >> (5 - c)) & 1) set(x + c, y + r);
                break;
            }
    }
    /* the head: a dark bar, its titles cut out of it, a clear line between two columns */
    void head(const std::vector<std::pair<int, juce::String>> &cols)
    {
        fill(0, 0, Lcd::DW, 9);
        for (size_t i = 0; i < cols.size(); i++) {
            const int x0 = cols[i].first, x1 = i + 1 < cols.size() ? cols[i + 1].first : Lcd::DW;
            if (x0 > 0) fill(x0 - 1, 1, 1, 7, false);
            centred(x0, x1 - x0, 1, cols[i].second, false);
        }
    }
};
/* the pages as tabs along the display's foot */
struct FootTab { const char *name; Page first, last; };
const FootTab FOOT[5] = { { "PROG", PG_GLOBAL, PG_GLOBAL }, { "MATRIX", PG_MSRC, PG_MAMT }, { "ARP", PG_ARP, PG_ARP }, { "LFO", PG_LFO1, PG_SH }, { "FX", PG_DIST, PG_REVERB } };
constexpr int FOOTW = 42, FOOTY = 53;
juce::String squeeze(juce::String s, int n)
{
    s = s.replace(" s", "s").replace(" ms", "ms").replace(" Hz", "Hz").replace(" cent", "c").replace(" %", "%").replace(" BPM", "").replace(" Oct", "oc");
    return s.substring(0, n);
}
}

bool Lcd::refresh()
{
    auto &sh = shell;
    auto &P = sh.proc;
    juce::uint32 now = juce::Time::getMillisecondCounter();
    juce::String k = juce::String((int)sh.page) + "|" + juce::String(P.voices.load()) + "|" + juce::String(P.currentPatch()) + "|" + (P.edited() ? "*" : "") + (P.comparing ? "C" : "")
                   + "|" + juce::String(P.uiLcd.load());
    for (int i = 0; i < 8; i++) { int p = sh.softParam(i); k << "|" << (p >= 0 ? juce::String(P.value(p), 3) : "-"); }
    if (sh.message.isNotEmpty() && now - sh.messageAt < 2000) k << "|m" << sh.message << sh.message2;
    else if (sh.lastTouched >= 0 && now - sh.touchedAt < 2600) k << "|t" << sh.lastTouched << ":" << juce::String(P.value(sh.lastTouched), 4);
    if (k == shownKey) return false;
    shownKey = k;
    repaint();
    return true;
}

juce::Rectangle<float> Lcd::active() const
{
    /* (the dots keep a clear margin on the glass, as a real one's do) */
    const float w = (float)getWidth(), h = (float)getHeight(), p = juce::jmin(w / ((float)DW + 10.0f), h / ((float)DH + 7.0f));
    return juce::Rectangle<float>((float)DW * p, (float)DH * p).withCentre({ w * 0.5f, h * 0.5f });
}

void Lcd::paint(juce::Graphics &g)
{
    auto &sh = shell;
    auto &P = sh.proc;
    const juce::uint32 now = juce::Time::getMillisecondCounter();
    Dots D;
    const int prog = P.currentPatch();
    const bool matrix = sh.page == PG_MSRC || sh.page == PG_MDST || sh.page == PG_MAMT;
    const bool say = sh.message.isNotEmpty() && now - sh.messageAt < 2000;
    const bool turned = !say && sh.lastTouched >= 0 && now - sh.touchedAt < 2600;
    int cy = 30;                                      /* the columns' first line */
    if (matrix && !turned && !say) {
        /* the matrix: all eight slots, the line the knobs set lit */
        const int on = sh.page - PG_MSRC;
        D.head({ { 0, juce::String("MATRIX ") + (on == 0 ? "SOURCE" : on == 1 ? "DESTINATION" : "AMOUNT") } });
        for (int r = 0; r < 3; r++) {
            const int y = 10 + r * 9;
            if (r == on) D.fill(0, y, DW, 9);
            for (int s = 0; s < DR_NSLOT; s++) {
                const int p = P_M1_SRC + 3 * s + r;
                D.text(1 + s * 30, y + 1, Dots::fit(squeeze(drValueText(p, P.value(p)), 6).toUpperCase(), 27), r != on, 27);
            }
        }
        cy = 41;
    } else {
        /* the big line: a message, what was just turned, or the program */
        if (say) {
            D.head({ { 0, "MESSAGE" } });
            D.tall(4, 11, (sh.message + " " + sh.message2).toUpperCase(), 33);
        } else if (turned) {
            const int p = sh.lastTouched;
            D.head({ { 0, "PARAMETER" }, { 168, "VALUE" } });
            D.tall(4, 11, juce::String(dr_param_info(p)->display).toUpperCase(), 23);
            const auto v = drValueText(p, P.value(p)).toUpperCase();
            const int n = juce::jmin(9, v.length());
            D.tall(DW - 5 - 7 * n, 11, v, n);
        } else if (sh.page == PG_GLOBAL) {
            D.head({ { 0, "PROG" }, { 35, "NAME" }, { 194, "STATUS" } });
            D.tall(4, 11, sh.programNumber(prog), 4);
            D.tall(39, 11, "\"" + P.getProgramName(prog).toUpperCase().substring(0, 20) + "\"", 22);
            const int vn = P.voices.load();
            D.text(197, 10, P.comparing ? "COMPARE" : P.edited() ? "EDITED" : P.arpStep.load() >= 0 ? "ARP" : "STORED", true, 40);
            D.text(197, 18, juce::String(vn) + (vn == 1 ? " VOICE" : " VOICES"), true, 40);
        } else {
            D.head({ { 0, "PAGE" }, { 194, "PROG" } });
            D.tall(4, 11, sh.pageTitle().toUpperCase(), 26);
            D.tall(203, 11, sh.programNumber(prog), 4);
        }
        /* (its frame: a double line under it, one at its sides) */
        D.fill(0, 9, 1, 17); D.fill(DW - 1, 9, 1, 17); D.fill(0, 26, DW, 2);
        cy = 30;
    }
    /* the eight columns, each over its knob: the name, the value, a bar */
    for (int i = 0; i < 8; i++) {
        const int x = i * 30, p = sh.softParam(i);
        const bool full = cy < 40;                    /* (on the matrix the values stand above already) */
        if (p < 0) { D.text(x + 13, cy, "-"); continue; }
        D.text(x + 1, cy, Dots::fit(sh.softName(i).toUpperCase(), 27), true, 27);
        if (!full) continue;
        D.text(x + 1, cy + 8, Dots::fit(squeeze(drValueText(p, P.value(p)), 6).toUpperCase(), 27), true, 27);
        const float m = dr_param_max(p), f = m > 0 ? P.value(p) / m : 0.0f;
        D.frame(x + 1, 46, 27, 4);
        D.fill(x + 2, 47, (int)std::lround(f * 25.0f), 2);
    }
    /* the foot: the pages as tabs, the open one dark */
    D.fill(0, 51, DW, 1);
    for (int i = 0; i < 5; i++) {
        const bool here = sh.page >= FOOT[i].first && sh.page <= FOOT[i].last;
        const int x = i * FOOTW, w = FOOTW - 3;
        if (here) { D.fill(x, 51, w, 11); D.fill(x + 1, 62, w - 2, 1); D.fill(x + 2, 63, w - 4, 1); }
        D.centred(x, w, FOOTY + 1, FOOT[i].name, !here);
    }
    D.text(DW - 2 - Dots::width("LIST"), FOOTY + 1, "LIST");

    /* ---- the glass: lit from behind, evenly, the dots in it */
    const auto r = getLocalBounds().toFloat();
    const auto a = active();
    const bool blue = P.uiLcd.load() == 1;
    const Colour bg0 = blue ? Colour(0xff3a31b4) : Colour(0xffd9df10), bg1 = blue ? Colour(0xff271f8a) : Colour(0xffbfc80a);
    const Colour on = blue ? Colour(0xffeef0ff) : Colour(0xff303a08);
    const float strong = blue ? 0.97f : 0.88f, faint = blue ? 0.045f : 0.035f;     /* (a dot that is off still shows, hardly) */
    juce::ColourGradient back(bg0, r.getCentreX(), r.getCentreY(), bg1, r.getX() - r.getWidth() * 0.12f, r.getY(), true);
    g.setGradientFill(back); g.fillRect(r);
    /* the dots on the screen's own pixels. From about three pixels a dot: whole pixels with the gap between them, so no
       dot is thinner than its neighbour; smaller: every pixel the share of lit dots under it, so no stroke gets lost */
    const float ps = juce::jmax(0.1f, g.getInternalContext().getPhysicalPixelScaleFactor());     /* (below 1 too: a small window has its own pixels) */
    const int iw = juce::jmax(16, (int)std::lround(a.getWidth() * ps)), ih = juce::jmax(8, (int)std::lround(a.getHeight() * ps));
    juce::Image dots(juce::Image::ARGB, iw, ih, true, juce::SoftwareImageType());
    {
        const float cw = (float)iw / (float)DW, chh = (float)ih / (float)DH;
        juce::Image::BitmapData bd(dots, juce::Image::BitmapData::writeOnly);
        const juce::PixelARGB pOn = on.withAlpha(strong).getPixelARGB(), pOff = on.withAlpha(faint).getPixelARGB();
        const float off1 = std::abs(cw - std::round(cw));        /* (dots of uneven width would show as stripes) */
        if (cw < 2.6f || (cw < 3.8f && off1 > 0.12f)) {
            for (int yy = 0; yy < ih; yy++) {
                auto *row = (juce::PixelARGB *)bd.getLinePointer(yy);
                const float a0 = (float)yy / chh, a1 = (float)(yy + 1) / chh;
                for (int xx = 0; xx < iw; xx++) {
                    const float b0 = (float)xx / cw, b1 = (float)(xx + 1) / cw;
                    float sum = 0.0f;
                    for (int dy = (int)a0; dy < DH && (float)dy < a1; dy++)
                        for (int dx = (int)b0; dx < DW && (float)dx < b1; dx++)
                            if (D.d[dy][dx]) sum += (juce::jmin(a1, (float)dy + 1.0f) - juce::jmax(a0, (float)dy)) * (juce::jmin(b1, (float)dx + 1.0f) - juce::jmax(b0, (float)dx));
                    const float f = std::pow(juce::jlimit(0.0f, 1.0f, sum * cw * chh), 0.85f);
                    row[xx] = on.withAlpha(faint + (strong - faint) * f).getPixelARGB();
                }
            }
        } else {
            const int gx = juce::jmax(1, (int)std::lround(cw * 0.17f)), gy = juce::jmax(1, (int)std::lround(chh * 0.17f));
            /* (the gap between two lit dots: the dark creeps in from both, it is never quite clear) */
            const juce::PixelARGB pGap = on.withAlpha(strong * (cw < 4.0f ? 0.62f : 0.45f)).getPixelARGB();
            for (int y = 0; y < DH; y++) {
                const int y0 = (int)std::lround((float)y * chh), y1 = (int)std::lround((float)(y + 1) * chh);
                for (int x = 0; x < DW; x++) {
                    const int x0 = (int)std::lround((float)x * cw), x1 = (int)std::lround((float)(x + 1) * cw);
                    const bool lit = D.d[y][x] != 0, right = lit && x + 1 < DW && D.d[y][x + 1], below = lit && y + 1 < DH && D.d[y + 1][x];
                    for (int yy = y0; yy < y1 && yy < ih; yy++) {
                        auto *row = (juce::PixelARGB *)bd.getLinePointer(yy);
                        for (int xx = x0; xx < x1 && xx < iw; xx++) {
                            const bool ex = xx >= x1 - gx, ey = yy >= y1 - gy;
                            if (!ex && !ey) row[xx] = lit ? pOn : pOff;
                            else if ((ex && !ey && right) || (ey && !ex && below) || (ex && ey && right && below)) row[xx] = pGap;
                        }
                    }
                }
            }
        }
    }
    const float o = a.getWidth() / (float)DW;
    if (blue) {   /* (the lit dots bloom into the glass) */
        g.setOpacity(0.07f);
        for (auto d : { juce::Point<float>(o * 0.8f, 0), { -o * 0.8f, 0 }, { 0, o * 0.8f }, { 0, -o * 0.8f }, { o * 0.6f, o * 0.6f }, { -o * 0.6f, o * 0.6f } }) g.drawImage(dots, a + d, juce::RectanglePlacement::stretchToFit);
    } else {      /* (the dark ones stand a hair above the reflector: each throws a soft shadow on it) */
        g.setOpacity(0.10f);
        for (auto d : { juce::Point<float>(o * 0.45f, o * 0.55f), { o * 0.7f, o * 0.85f } }) g.drawImage(dots, a + d, juce::RectanglePlacement::stretchToFit);
    }
    g.setOpacity(1.0f);
    g.setImageResamplingQuality(juce::Graphics::lowResamplingQuality);   /* (one dot pixel on one screen pixel) */
    g.drawImage(dots, a.withPosition(std::round(a.getX() * ps) / ps, std::round(a.getY() * ps) / ps), juce::RectanglePlacement::stretchToFit);
    /* the glass over it: one wide, soft reflection from the lamp up on the left; the lip's shadow along the top and the
       left; a few specks of dust near the ends */
    {
        juce::Graphics::ScopedSaveState gs(g);
        g.reduceClipRegion(getLocalBounds());
        juce::ColourGradient sheen(juce::Colours::white.withAlpha(blue ? 0.09f : 0.13f), r.getWidth() * 0.06f, r.getHeight() * -0.35f,
                                   juce::Colours::white.withAlpha(0.0f), r.getWidth() * 0.42f, r.getHeight() * 0.9f, true);
        g.setGradientFill(sheen); g.fillRect(r);
        juce::ColourGradient lip(Colour(0x55000000), 0.0f, 0.0f, Colour(0x00000000), 0.0f, r.getHeight() * 0.07f, false);
        g.setGradientFill(lip); g.fillRect(r);
        juce::ColourGradient side(Colour(0x40000000), 0.0f, 0.0f, Colour(0x00000000), r.getHeight() * 0.05f, 0.0f, false);
        g.setGradientFill(side); g.fillRect(r);
        juce::Random rnd(4711);
        for (int i = 0; i < 12; i++) {
            const float x = (rnd.nextBool() ? rnd.nextFloat() * 0.12f : 1.0f - rnd.nextFloat() * 0.12f) * r.getWidth(), y = rnd.nextFloat() * r.getHeight();
            const float s = 0.6f + rnd.nextFloat() * 0.8f;
            g.setColour(juce::Colours::white.withAlpha(0.10f + 0.14f * rnd.nextFloat()));
            g.fillEllipse(x, y, s, s * 0.8f);
        }
    }
}

int Lcd::nameWidth(const juce::String &s) { return Dots::width(s.toUpperCase()); }
/* a place on the glass, as a dot */
juce::Point<float> Lcd::dotAt(juce::Point<int> p) const
{
    const auto a = active();
    return { ((float)p.x - a.getX()) * (float)DW / a.getWidth(), ((float)p.y - a.getY()) * (float)DH / a.getHeight() };
}
/* a tab at the foot (-1: none) */
int Lcd::tabAt(juce::Point<int> p) const
{
    const auto d = dotAt(p);
    if (d.y < 51.0f || d.x < 0.0f || d.x >= (float)(5 * FOOTW)) return -1;
    return juce::jlimit(0, 4, (int)(d.x / (float)FOOTW));
}

int Lcd::cellAt(juce::Point<int> p, int &row) const
{
    auto &sh = shell;
    if (sh.page != PG_MSRC && sh.page != PG_MDST && sh.page != PG_MAMT) return -1;
    const auto d = dotAt(p);
    if (d.y < 10.0f || d.y >= 37.0f) return -1;
    row = juce::jlimit(0, 2, (int)((d.y - 10.0f) / 9.0f));
    return juce::jlimit(0, DR_NSLOT - 1, (int)(d.x / 30.0f));
}
void Lcd::mouseDown(const juce::MouseEvent &e)
{
    amtParam = -1;
    dragged = false;
    if (e.mods.isPopupMenu()) return;
    if (const int tab = tabAt(e.getPosition()); tab >= 0) {       /* (a tab: its page; the open one stays) */
        if (!(shell.page >= FOOT[tab].first && shell.page <= FOOT[tab].last)) shell.openPage(FOOT[tab].first);
        shell.lastTouched = -1;
        repaint();
        return;
    }
    int row = 0, slot = cellAt(e.getPosition(), row);
    if (slot < 0) {
        /* (on the matrix pages only the head line opens the programs: the rest of the glass is the matrix) */
        if (shell.page == PG_MSRC || shell.page == PG_MDST || shell.page == PG_MAMT) {
            const auto d = dotAt(e.getPosition());
            if (d.y < 10.0f || d.y >= 51.0f) shell.choosePatch(this);
            return;
        }
        shell.choosePatch(this);
        return;
    }
    const int p = P_M1_SRC + 3 * slot + row;
    shell.openPage((Page)(PG_MSRC + row));   /* (the row in hand lit, the soft knobs on it) */
    if (row == 2) {                                  /* AMOUNT: a drag sets it */
        amtParam = p;
        amtFrom = shell.proc.value(p);
        dragY = e.getPosition().y;
        swtd::gestureBegin(shell.proc.param(p));
        shell.touched(p);
        return;
    }
    /* SOURCE, DESTINATION: the list, the one set ticked */
    juce::PopupMenu m;
    const int n = (int)dr_param_max(p) + 1, cur = (int)std::lround(shell.proc.value(p));
    for (int i = 0; i < n; i++)
        m.addItem(i + 1, drValueText(p, (float)i), true, i == cur);
    juce::Component::SafePointer<Lcd> self(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withMaximumNumColumns(3), [self, p](int r) {
        if (self == nullptr || r <= 0) return;
        auto *prm = self->shell.proc.param(p);
        swtd::gestureBegin(prm);
        prm->setValueNotifyingHost(prm->convertTo0to1((float)(r - 1)));
        swtd::gestureEnd(prm);
        self->shell.touched(p);
        self->repaint();
    });
}
void Lcd::mouseDrag(const juce::MouseEvent &e)
{
    if (amtParam < 0) return;
    const float span = e.mods.isShiftDown() ? 800.0f : 200.0f;   /* (the whole range: 200 px; shift: fine) */
    const float dy = (float)(dragY - e.getPosition().y);
    if (std::abs(dy) > 2.0f) dragged = true;
    auto *prm = shell.proc.param(amtParam);
    float v = juce::jlimit(0.0f, dr_param_max(amtParam), amtFrom + dy / span * dr_param_max(amtParam));
    prm->setValueNotifyingHost(prm->convertTo0to1(v));
    shell.touched(amtParam);
    repaint();
}
void Lcd::mouseUp(const juce::MouseEvent &)
{
    if (amtParam >= 0) swtd::gestureEnd(shell.proc.param(amtParam));
    amtParam = -1;
}
void Lcd::mouseDoubleClick(const juce::MouseEvent &e)
{
    int row = 0, slot = cellAt(e.getPosition(), row);
    if (slot < 0 || row != 2) return;
    const int p = P_M1_SRC + 3 * slot + 2;          /* AMOUNT: back to none */
    auto *prm = shell.proc.param(p);
    const auto *info = dr_param_info(p);
    swtd::gestureBegin(prm);
    prm->setValueNotifyingHost(prm->convertTo0to1(info && info->kind == PK_BI ? 0.5f * dr_param_max(p) : 0.0f));
    swtd::gestureEnd(prm);
    shell.touched(p);
}
void Lcd::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    if (w.deltaY != 0) shell.stepPatch((-swtd::wheelSteps(this, w)));
}

/* ------------------------------------------------------------------------------------ shell --- */
Shell::Shell(DrProcessor &p) : proc(p), palette(*this), panel(*this)
{
    addChildComponent(palette);
    addAndMakeVisible(panel);
    panel.setFinish(proc.uiFinish.load());
    panel.setTint(proc.uiTint.load());
    panel.setLayout(true);                            /* (one format: the two rows) */
    proc.uiLayout.store(1);
    palette.layout(panel.width(), panel.height());
    palette.setVisible(paletteOpen());
    panel.setVisible(!paletteOpen());
    zoom.setPanelSize(panel.width(), panel.height());
    zoom.setSections(panel.zoomSections());
    setSize(layoutW(), layoutH());
    zoom.resized();
    startTimerHz(30);
}

void Shell::setLayout(bool compact)
{
    zoom.zoomTo(-1);
    compact = true;                                  /* (one format: the two rows) */
    panel.setLayout(compact);
    palette.layout(panel.width(), panel.height());
    proc.uiLayout.store(compact ? 1 : 0);
    zoom.setPanelSize(panel.width(), panel.height());
    zoom.setSections(panel.zoomSections());
    setSize(layoutW(), layoutH());
    zoom.resized();
    if (onLayout) onLayout();
}

void Shell::setPalette(bool open)
{
    zoom.zoomTo(-1);
    proc.uiPalette.store(open ? 1 : 0);
    palette.setVisible(open);
    panel.setVisible(!open);
    setSize(layoutW(), layoutH());
    resized();
    zoom.resized();
    if (onLayout) onLayout();
}

void Shell::setTint(int t)
{
    proc.uiTint.store(t);
    panel.setTint(t);
    DrProcessor::rememberTint(t);
    say(t ? "Colour: neon orange" : "Colour: neon cyan", "");
}
void Shell::setFinish(int f)
{
    proc.uiFinish.store(f);
    panel.setFinish(f);
    palette.repaint();
    DrProcessor::rememberLook(proc.uiFinish.load(), proc.uiLcd.load());
    say(f ? "Finish: dark" : "Finish: light", "");
}
void Shell::setLcd(int c)
{
    proc.uiLcd.store(c);
    DrProcessor::rememberLook(proc.uiFinish.load(), proc.uiLcd.load());
    panel.lcd.repaint(); palette.lcd.repaint();
}

void Shell::resized()
{
    panel.setBounds(panel.getBounds().withSize((int)panel.width(), (int)panel.height()));
    palette.setBounds(0, 0, (int)panel.width(), (int)panel.height());
    zoom.resized();
}
Shell::~Shell() { stopTimer(); }

/* the pages: what each soft knob sets, its short name */
namespace {
struct Soft { int p; const char *n; };
const Soft PAGES[NPAGE][8] = {
    /* GLOBAL */ { { P_VOICES, "Voice" }, { P_BEND, "Bend" }, { P_UNI_VOICES, "Uni" }, { P_PORTA_MODE, "Porta" },
                   { P_NOISE_COLOR, "Noise" }, { P_ENV1_DEST, "E1 to" }, { P_MPE, "MPE" }, { P_MPE_RANGE, "M Rng" } },
    /* MSRC */ { { P_M1_SRC, "1" }, { P_M2_SRC, "2" }, { P_M3_SRC, "3" }, { P_M4_SRC, "4" }, { P_M5_SRC, "5" }, { P_M6_SRC, "6" }, { P_M7_SRC, "7" }, { P_M8_SRC, "8" } },
    /* MDST */ { { P_M1_DST, "1" }, { P_M2_DST, "2" }, { P_M3_DST, "3" }, { P_M4_DST, "4" }, { P_M5_DST, "5" }, { P_M6_DST, "6" }, { P_M7_DST, "7" }, { P_M8_DST, "8" } },
    /* MAMT */ { { P_M1_AMT, "1" }, { P_M2_AMT, "2" }, { P_M3_AMT, "3" }, { P_M4_AMT, "4" }, { P_M5_AMT, "5" }, { P_M6_AMT, "6" }, { P_M7_AMT, "7" }, { P_M8_AMT, "8" } },
    /* ARP */ { { P_ARP_MODE, "Mode" }, { P_ARP_RANGE, "Range" }, { P_ARP_PATTERN, "Patt" }, { P_ARP_DIV, "Div" }, { P_ARP_GATE, "Gate" },
                { P_ARP_TEMPO, "Tempo" }, { P_ARP_SYNC, "Host" }, { P_ARP_HOLD, "Hold" } },
    /* LFO 1..3 */ { { P_L1_SHAPE, "Shape" }, { P_L1_RATE, "Rate" }, { P_L1_SYNC, "Sync" }, { P_L1_MODE, "Trig" }, { P_L1_AMT, "Amt" }, { P_L1_DST, "Dest" }, { P_L1_DELAY, "Delay" }, { -1, "" } },
    { { P_L2_SHAPE, "Shape" }, { P_L2_RATE, "Rate" }, { P_L2_SYNC, "Sync" }, { P_L2_MODE, "Trig" }, { P_L2_AMT, "Amt" }, { P_L2_DST, "Dest" }, { P_O1_PWM, "PWM 1" }, { P_O2_PWM, "PWM 2" } },
    { { P_L3_SHAPE, "Shape" }, { P_L3_RATE, "Rate" }, { P_L3_SYNC, "Sync" }, { P_L3_MODE, "Trig" }, { P_L3_AMT, "Amt" }, { P_L3_DST, "Dest" }, { -1, "" }, { -1, "" } },
    /* S&H */ { { P_SH_RATE, "Rate" }, { P_SH_SYNC, "Sync" }, { P_SH_SMOOTH, "Slew" }, { P_SH_AMT, "Amt" }, { P_SH_DST, "Dest" }, { -1, "" }, { -1, "" }, { -1, "" } },
    /* DIST */ { { P_DST_TYPE, "Type" }, { P_DST_DRIVE, "Drive" }, { P_DST_TONE, "Tone" }, { P_DST_MIX, "Mix" }, { P_DST_LEVEL, "Level" }, { -1, "" }, { -1, "" }, { P_FX_ON, "FX" } },
    /* PHASER */ { { P_PH_RATE, "Rate" }, { P_PH_DEPTH, "Depth" }, { P_PH_FB, "Fdbk" }, { P_PH_MIX, "Mix" }, { -1, "" }, { -1, "" }, { -1, "" }, { P_FX_ON, "FX" } },
    /* CHORUS */ { { P_CH_MODE, "Mode" }, { P_CH_RATE, "Rate" }, { P_CH_DEPTH, "Depth" }, { P_CH_FB, "Fdbk" }, { P_CH_MIX, "Mix" }, { -1, "" }, { -1, "" }, { P_FX_ON, "FX" } },
    /* DELAY */ { { P_DL_TIME, "Time" }, { P_DL_SYNC, "Sync" }, { P_DL_FB, "Fdbk" }, { P_DL_PING, "Mode" }, { P_DL_MIX, "Mix" }, { P_DL_RTIME, "R Time" }, { P_DL_MONO, "Mono" }, { P_FX_ON, "FX" } },
    /* REVERB */ { { P_RV_SIZE, "Size" }, { P_RV_PRE, "Pre" }, { P_RV_DARK, "Dark" }, { P_RV_DAMP, "Damp" }, { P_RV_MIX, "Mix" }, { -1, "" }, { -1, "" }, { P_FX_ON, "FX" } },
};
const char *const TITLES[NPAGE] = { "Global", "Matrix source", "Matrix destination", "Matrix amount", "Arpeggiator", "LFO 1", "LFO 2",
                                    "LFO 3", "Sample & hold", "Analog distortion", "Phaser", "Chorus / flanger", "Delay", "Reverb" };
}
int Shell::softParam(int k) const { return k >= 0 && k < 8 ? PAGES[page][k].p : -1; }
juce::String Shell::softName(int k) const
{
    if (k < 0 || k >= 8) return {};
    if (page >= PG_MSRC && page <= PG_MAMT) return "Mod " + juce::String(k + 1);
    return PAGES[page][k].n;
}
juce::String Shell::pageTitle() const { return TITLES[page]; }
void Shell::openPage(Page p)
{
    message.clear();
    page = (page == p && p != PG_GLOBAL) ? PG_GLOBAL : p;
    panel.lcd.repaint();
}

void Shell::touched(int i)
{
    lastTouched = i; touchedAt = juce::Time::getMillisecondCounter();
    message.clear();
}

void Shell::showHostMenu(int i)
{
    if (i < 0) return;
    swtd::MidiLearn::showMenuFor(*this, proc.param(i));   /* MIDI Learn / Forget MIDI, then the host's menu */
}

juce::String Shell::programNumber(int prog) const
{
    if (prog < DR_NPRESETS) return "P" + juce::String(prog).paddedLeft('0', 3);
    return "U" + juce::String(prog - DR_NPRESETS + 1).paddedLeft('0', 3);
}

void Shell::choosePatch(juce::Component *near)
{
    juce::PopupMenu m;
    juce::StringArray cats;
    for (int i = 0; i < DR_NPRESETS; i++) cats.addIfNotAlreadyThere(DR_PRESETS[i].category);
    int cur = proc.currentPatch();
    for (auto &c : cats) {
        juce::PopupMenu sub;
        for (int i = 0; i < DR_NPRESETS; i++)
            if (c == DR_PRESETS[i].category) sub.addItem(i + 1, programNumber(i) + "  " + DR_PRESETS[i].name, true, i == cur);
        m.addSubMenu(c, sub, true, nullptr, cur < DR_NPRESETS && c == DR_PRESETS[cur].category);
    }
    if (!proc.userPresets.empty()) {
        juce::PopupMenu sub;
        swtd::presets::addGrouped(sub, proc.userCategories, cur - DR_NPRESETS, [&](juce::PopupMenu &t, int i) {
            t.addItem(DR_NPRESETS + i + 1, programNumber(DR_NPRESETS + i) + "  " + proc.userPresets[(size_t)i].name, true, DR_NPRESETS + i == cur);
        });
        m.addSubMenu("USER", sub, true, nullptr, cur >= DR_NPRESETS);
    }
    m.addSeparator();
    m.addItem(10001, "Open the programs folder");
    juce::Component::SafePointer<Shell> self(this);
    {   /* VCM: each voice its own small, fixed character, as on an instrument built from voice cards */
        juce::PopupMenu vm;
        const float vcur = proc.apvts.getRawParameterValue("vcm")->load();
        for (int k = 0; k <= 4; k++)
            vm.addItem(900100 + k, k == 0 ? juce::String("OFF") : juce::String(k * 25) + " %", true, std::abs(vcur - (float)(k * 25)) < 12.5f);
        m.addSubMenu("VCM (each voice its own character)", vm);
    }
    proc.mpeSlide.addTo(m, 900200, true);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(near), [self](int r) {
        if (self == nullptr || r <= 0) return;
        if (self->proc.mpeSlide.handle(r, 900200)) return;
        if (r >= 900100 && r <= 900104) {
            if (auto *vp = self->proc.apvts.getParameter("vcm")) vp->setValueNotifyingHost(vp->convertTo0to1((float)((r - 900100) * 25)));
            return;
        }
        if (r == 10001) { DrProcessor::presetFolder().createDirectory(); DrProcessor::presetFolder().startAsProcess(); return; }
        self->proc.loadPatch(r - 1);
        self->lastTouched = -1;
    });
}

void Shell::stepPatch(int d)
{
    int n = proc.numPatches();
    proc.loadPatch(((proc.currentPatch() + d) % n + n) % n);
    lastTouched = -1;
}

void Shell::startWrite()
{
    if (!nameEntry) {
        nameEntry = std::make_unique<juce::TextEditor>();
        nameEntry->setFont(Fonts::get().text(44.0f));
        nameEntry->setColour(juce::TextEditor::backgroundColourId, Colour(0xf010131f));
        nameEntry->setColour(juce::TextEditor::outlineColourId, Colour(0xff3a3f55));
        nameEntry->setColour(juce::TextEditor::focusedOutlineColourId, Colour(0xffd8b77a));
        nameEntry->setColour(juce::TextEditor::textColourId, Colour(0xfff0ead8));
        nameEntry->setInputRestrictions(20);
        nameEntry->setTextToShowWhenEmpty("program name  (enter: store)", Colour(0xff8a8270));
        nameEntry->setJustification(juce::Justification::centredLeft);
        addChildComponent(*nameEntry);
        nameEntry->onReturnKey = [this] {
            auto name = nameEntry->getText();
            nameEntry->setVisible(false);
            int r = proc.savePreset(name);
            say(r >= 0 ? "Program stored" : "Not stored", r >= 0 ? name.trim() + "  " + programNumber(r) : juce::String());
        };
        nameEntry->onEscapeKey = [this] { nameEntry->setVisible(false); };
        nameEntry->onFocusLost = [this] { nameEntry->setVisible(false); };
    }
    auto b = getLocalArea(&panel.lcd, panel.lcd.getLocalBounds());
    nameEntry->setBounds(juce::Rectangle<int>(b.getX(), b.getBottom() + 14, b.getWidth(), 76).constrainedWithin(getLocalBounds()));
    juce::String nm = proc.getProgramName(proc.currentPatch());
    nameEntry->setText(nm == "INIT PROGRAM" ? "" : nm, false);
    nameEntry->setVisible(true);
    nameEntry->toFront(true);
    nameEntry->grabKeyboardFocus();
    nameEntry->selectAll();
}

void Shell::timerCallback() { if (int p = watch.poll(proc); p >= 0 && p < DR_NPARAM) touched(p); if (palette.isVisible()) palette.tick(); else panel.tick(); }

/* ----------------------------------------------------------------------------------- editor --- */
DrEditor::DrEditor(DrProcessor &p) : AudioProcessorEditor(&p), proc(p), shell(p)
{
    addAndMakeVisible(shell);
    setResizable(true, true);
    shell.onLayout = [this] { fitLayout(); };
    fitLayout();
    help.withManual(kManual, juce::String::fromUTF8("OASE"));
    addAndMakeVisible(help);
    help.place(0.738f, 0.8976f, 0.011f);
    tips.setFinder([this](juce::Component &c, juce::Point<int> pt) -> swtd::Found {
        juce::ignoreUnused(pt);
        swtd::Found f;
        if (auto *k = dynamic_cast<dr_ui::Control *>(&c)) {
            int i = k->index();
            if (i >= 0 && i < (int)proc.getParameters().size()) f.param = proc.param(i);
            f.label = k->label;
        } else if (auto *b = dynamic_cast<dr_ui::Button *>(&c)) {
            f.label = b->name.toUpperCase();
            if (b->param) { int i = b->param(); if (i >= 0) f.param = proc.param(i); }
        }
        return f;
    });
    if (welcome::pending("OASE")) {
        welcome::Card::Info wi;
        wi.plugin = "OASE";
        wi.title = "OASE";
        wi.glow = LED_ON;
        for (int i = 1; i < DR_NPRESETS && i <= 3; i++)
            { juce::String n(DR_PRESETS[i].name); wi.signature.add(n.startsWith("SIG ") ? n.substring(4) : n); }
        welcomeCard = std::make_unique<welcome::Card>(wi);
        welcomeCard->onClose = [sp = juce::Component::SafePointer<DrEditor>(this)] {
            if (sp != nullptr)
                sp->welcomeCard.reset();
        };
        addAndMakeVisible(*welcomeCard);
        welcomeCard->setBounds(getLocalBounds());
    }
    swtd::fitToScreen(*this);   /* never larger than the screen it opens on, HiDPI included */
}

/* the window's shape for the layout (the long top, or compact), at the scale kept for it */
void DrEditor::fitLayout()
{
    const bool compact = true;                         /* (one format: the two rows) */
    const float W = (float)shell.layoutW(), H = (float)shell.layoutH();
    const float kept = compact ? proc.uiScaleCompact.load() : proc.uiScale.load();
    const bool first = kept <= 0.0f;                   /* (never set: 70 % of the screen at most, a DAW puts its own frame round it) */
    float s = first ? 1.0f : juce::jlimit(0.2f, 1.0f, kept);
    /* (never bigger than the screen: 90 % of its width, 85 % of its height) */
    if (auto *d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
        s = juce::jmin(s, (float)d->userArea.getHeight() * (first ? 0.7f : 0.85f) / H, (float)d->userArea.getWidth() * (first ? 0.7f : 0.9f) / W);
    s = juce::jmax(0.2f, s);
    ready = false;
    getConstrainer()->setFixedAspectRatio((double)W / H);
    setResizeLimits((int)(W * 0.2f), (int)(H * 0.2f), (int)W, (int)H);
    ready = true;
    setSize((int)std::lround(W * s), (int)std::lround(H * s));
    resized();
}

DrEditor::~DrEditor() { DrProcessor::rememberUi(proc.uiScale.load(), proc.uiScaleCompact.load(), proc.uiLayout.load(), proc.uiPalette.load()); }

void DrEditor::resized()
{
    if (welcomeCard != nullptr)
        welcomeCard->setBounds(getLocalBounds());
    /* the help key: over the panel's top middle; on the fader page left of PANEL, clear of the display */
    if (shell.paletteOpen()) help.place(0.925f, 0.038f, 0.011f);
    else help.place(0.738f, 0.8976f, 0.011f);
    float s = (float)getWidth() / (float)shell.layoutW();
    shell.setTransform(juce::AffineTransform::scale(s));
    if (ready) proc.uiScaleCompact.store(s);
}
