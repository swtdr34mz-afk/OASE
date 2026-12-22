/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (OASE) */
/* The panel's materials, drawn once and kept as images at the resolution the screen needs: the lacquer (lime, with
 * metallic flake in it; its fine orange peel lit pixel by pixel by a desk lamp over the top right - its reflection
 * shows only where the coat is smoother, fingerprints show in it as oil does, dust lies on it), the black knobs
 * (each a shade different), the rubber buttons with the red lamp under them, the VFD's glass, the rack ears' slots
 * and screws, the jacks. */
#pragma once
#include <juce_graphics/juce_graphics.h>
#include <vector>
#include <atomic>

namespace dr_art {

struct Print { juce::Point<float> at; float size, angle; juce::uint32 seed; };     /* a fingerprint */
struct Light { float lx, ly, lz, vx, vy, vz; };          /* the lamp and the eye, in panel units (z: above it) */
extern const Light LAMP;

/* the lacquer (with its dust, under every control); flake: how much metal is in it */
juce::Image paint(int w, int h, float scale, juce::Colour base, juce::uint32 seed, Light light,
                  const std::vector<juce::Rectangle<float>> &wear, const std::vector<Print> &prints,
                  const std::atomic<bool> *abort = nullptr, float grain = 1.0f, float flake = 0.0f,
                  juce::Rectangle<float> part = {});
void releaseCaches();

/* ---------------------------------------------------------------------- OASE (Material.cpp) --- */
/* the face: finish 0 light (brushed aluminium), 1 dark (graphite); print: the ink on it (the fields, lines, names),
   a picture of the same size - it lies in the metal's own light and grain */
juce::Image coat(int w, int h, float scale, int finish, juce::uint32 seed, Light light, const std::vector<juce::Rectangle<float>> &wear,
                 const std::vector<Print> &prints, const juce::Image *print, const std::atomic<bool> *abort = nullptr,
                 juce::Rectangle<float> part = {});
/* the parts, modelled and rendered (tools/parts/render_parts.py): drawn round the middle of their foot */
void knobBody(juce::Graphics &g, juce::Point<float> c, float r, float degrees, bool big, juce::uint32 seed, float wear);
void knobShadow(juce::Graphics &g, juce::Point<float> c, float r, bool big, float alpha);
void keyCap(juce::Graphics &g, juce::Point<float> c, float r, bool down, int colour, juce::uint32 seed, float wear);   /* 0 black, 1 grey, 2 red */
void keyShadow(juce::Graphics &g, juce::Point<float> c, float r, float alpha);
void lamp(juce::Graphics &g, juce::Point<float> c, float on);                                      /* a key's LED */
/* the ribbon: a woven strap between two holders, with its shadow (r: from holder to holder); a finger's press on it */
void ribbon(juce::Graphics &g, juce::Rectangle<float> r);
void ribbonPress(juce::Graphics &g, juce::Point<float> c, float half, float strength);
constexpr float RIBBON_END = 158.0f, RIBBON_HALF = 29.0f;      /* a holder's length; half the strap's width */
void releaseMaterialCaches();

void screw(juce::Graphics &g, juce::Point<float> c, float r, juce::uint32 seed, bool black = true);
void recess(juce::Graphics &g, juce::Rectangle<float> r, float corner, float depth);
void jack(juce::Graphics &g, juce::Point<float> c, float r);
void led(juce::Graphics &g, juce::Point<float> c, float r, juce::Colour col, float on);
/* a scratch: through the coat to the metal (bright, its edges dark); from a, its way and length; deep 0..1 */
void scratch(juce::Graphics &g, juce::Point<float> a, float angle, float length, float bend, float deep, juce::uint32 seed);
/* a chipped corner: the paint gone, the aluminium under it (corner: 0 TL 1 TR 2 BL 3 BR) */
void chip(juce::Graphics &g, juce::Rectangle<float> r, int corner, juce::uint32 seed);
/* a scratch in glass: only where it catches the light */
void glassScratch(juce::Graphics &g, juce::Point<float> a, juce::Point<float> b, float bend, juce::uint32 seed);
juce::Image knob(float diameter, juce::uint32 seed, float scale);       /* a black knob (its line drawn as it turns) */
void powerButton(juce::Graphics &g, juce::Rectangle<float> r);
void rubberButton(juce::Graphics &g, juce::Point<float> c, float r, float lit, bool down, juce::uint32 seed);
void vfdGlass(juce::Graphics &g, juce::Rectangle<float> r);
void rackSlot(juce::Graphics &g, juce::Rectangle<float> r);
void rackScrew(juce::Graphics &g, juce::Point<float> c, float r, juce::uint32 seed);

/* the fader palette (as on SCHULTZ and JD-NEIN): a slider cap lit by the lamp (52 x 44 units, its centre at 26, 20;
   cx, cy: where it stands), its slot, a section's printed band */
juce::Image cap(juce::uint32 seed, float scale, float cx, float cy);
constexpr float CAP_W = 52, CAP_H = 44, CAP_CX = 26, CAP_CY = 20;
void sliderSlot(juce::Graphics &g, juce::Rectangle<float> r);
void stripe(juce::Graphics &g, juce::Rectangle<float> r, juce::Colour c, juce::uint32 seed);

} // namespace dr_art
