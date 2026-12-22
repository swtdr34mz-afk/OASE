/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (OASE) */
/* OASE's materials, traced pixel by pixel and kept as images at the resolution the screen needs:
 *   the face   LIGHT: brushed aluminium, a warm champagne silver - its grain running across, so the lamp's reflection
 *              stretches into soft vertical streaks and shows only where the metal is smoother; the fields printed
 *              into it in night indigo (the brushing still shows through the thin ink).
 *              DARK: black anodised aluminium - a fine bead-blasted satin, its sheen broad and low; the fields a shade
 *              deeper, a breath of blue in them.
 *              Both: fingerprints show in the sheen as oil does, hands polished it round the busy knobs, dust lies on it
 *              (between the parts - the parts are drawn later, over it).
 *   the knobs  a black knurled skirt with a cream cap, as on big analog polysynths: the skirt's ribs catch the lamp
 *              one by one, the cap a soft glossy dome; each knob a shade different, the busy ones polished and nicked,
 *              the cap a little yellowed; the still ones dusty.
 *   the keys   small round black buttons, slightly domed, in a collar. */
#include "Art.h"
#include "BinaryData.h"
#include <cmath>
#include <map>
#include <thread>

using juce::Colour;
using juce::Image;

namespace {
constexpr float PI = 3.14159265f;
inline juce::uint32 hash2(int x, int y, juce::uint32 seed)
{
    juce::uint32 h = (juce::uint32)x * 374761393u + (juce::uint32)y * 668265263u + seed * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}
inline float hf(juce::uint32 h) { return (float)(h & 0xffffff) / 16777216.0f; }
float vnoise(float x, float y, juce::uint32 seed)
{
    int xi = (int)std::floor(x), yi = (int)std::floor(y);
    float fx = x - (float)xi, fy = y - (float)yi;
    fx = fx * fx * (3.0f - 2.0f * fx); fy = fy * fy * (3.0f - 2.0f * fy);
    float a = hf(hash2(xi, yi, seed)), b = hf(hash2(xi + 1, yi, seed)), c = hf(hash2(xi, yi + 1, seed)), d = hf(hash2(xi + 1, yi + 1, seed));
    return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy;
}
inline float smooth(float a, float b, float x) { float t = juce::jlimit(0.0f, 1.0f, (x - a) / (b - a)); return t * t * (3 - 2 * t); }
inline juce::uint8 c8(float v) { return (juce::uint8)juce::jlimit(0, 255, (int)std::lround(v)); }
struct Rng {
    juce::uint32 s;
    explicit Rng(juce::uint32 seed) : s(seed | 1u) {}
    float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float)(s >> 8) / 16777216.0f; }
    float bi() { return next() * 2.0f - 1.0f; }
};
struct V3 { float x, y, z; };
inline V3 norm3(V3 a) { float l = std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z); return { a.x / l, a.y / l, a.z / l }; }
inline float dot3(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
std::map<juce::String, std::vector<Image>> &partCache() { static std::map<juce::String, std::vector<Image>> c; return c; }   /* (let go with the last window) */
std::map<juce::uint64, Image> &cache() { static std::map<juce::uint64, Image> c; return c; }

} // namespace

namespace dr_art {

void releaseMaterialCaches() { cache().clear(); partCache().clear(); }

Image coat(int w, int h, float scale, int finish, juce::uint32 seed, Light L, const std::vector<juce::Rectangle<float>> &wear,
           const std::vector<Print> &prints, const juce::Image *print, const std::atomic<bool> *abort, juce::Rectangle<float> part)
{
    const float px0 = part.isEmpty() ? 0.0f : part.getX(), py0 = part.isEmpty() ? 0.0f : part.getY();
    const int fullW = w, fullH = h;
    if (!part.isEmpty()) { w = (int)std::ceil(part.getWidth()); h = (int)std::ceil(part.getHeight()); }
    const int W = juce::jmax(1, (int)std::lround((float)w * scale)), H = juce::jmax(1, (int)std::lround((float)h * scale));
    Image img(Image::RGB, W, H, false);
    const bool dark = finish == 1;
    const Colour base = dark ? Colour(0xff26272b) : Colour(0xffcac8c2);
    const float br = base.getFloatRed() * 255, bg = base.getFloatGreen() * 255, bb = base.getFloatBlue() * 255;
    const V3 lampP = { L.lx, L.ly, L.lz }, eyeP = { L.vx, L.vy, L.vz };
    const float lampD0 = L.lz;
    int threads = juce::jlimit(1, 16, (int)std::thread::hardware_concurrency());
    std::vector<std::vector<juce::PixelRGB>> out((size_t)threads);
    std::unique_ptr<juce::Image::BitmapData> ink;
    if (print != nullptr && print->getWidth() >= W && print->getHeight() >= H)
        ink = std::make_unique<juce::Image::BitmapData>(*print, juce::Image::BitmapData::readOnly);
    auto band = [&](int t) {
        int y0 = H * t / threads, y1 = H * (t + 1) / threads;
        auto &px = out[(size_t)t];
        px.resize((size_t)W * (size_t)(y1 - y0));
        const float e = 0.5f / scale;
        for (int y = y0; y < y1; y++) {
            if (abort && abort->load()) return;
            for (int x = 0; x < W; x++) {
                const float fx = px0 + ((float)x + 0.5f) / scale, fy = py0 + ((float)y + 0.5f) / scale;
                /* hands: polished round the busy controls */
                float pol = 0;
                for (auto &r : wear) {
                    if (fx < r.getX() - 40 || fx > r.getRight() + 40 || fy < r.getY() - 40 || fy > r.getBottom() + 40) continue;
                    float dx = std::max({ r.getX() - fx, 0.0f, fx - r.getRight() }), dy = std::max({ r.getY() - fy, 0.0f, fy - r.getBottom() });
                    pol = std::max(pol, 1.0f - smooth(0.0f, 40.0f, std::sqrt(dx * dx + dy * dy)));
                }
                if (pol > 0) pol *= 0.5f * vnoise(fx * 0.05f, fy * 0.05f, seed + 5) + 0.25f * vnoise(fx * 0.2f, fy * 0.2f, seed + 6);
                /* the ink on it (premultiplied: the metal shows where there is none) */
                float ir = 0, ig = 0, ib = 0, ia = 0;
                if (ink != nullptr) {
                    const auto *q = (const juce::PixelARGB *)ink->getPixelPointer(x, y);
                    ir = q->getRed(); ig = q->getGreen(); ib = q->getBlue(); ia = q->getAlpha() / 255.0f;
                }
                /* the metal's surface: brushed (across) or bead-blasted */
                float h0, hx, hy, streak;
                if (!dark) {
                    /* silver paint, finely textured: no clouds, no streaks - a tooth you see only close up */
                    auto tooth = [&](float u, float v) { return 0.55f * vnoise(u * 1.5f, v * 1.5f, seed) + 0.45f * vnoise(u * 3.9f, v * 3.9f, seed + 13); };
                    h0 = tooth(fx, fy);
                    hx = (tooth(fx + e, fy) - h0) / e; hy = (tooth(fx, fy + e) - h0) / e;
                    streak = (h0 - 0.5f) * 0.045f;
                } else {
                    auto blast = [&](float u, float v) {
                        return 0.55f * vnoise(u * 2.1f, v * 2.1f, seed) + 0.45f * vnoise(u * 5.3f, v * 5.3f, seed + 13)
                             + 0.25f * vnoise(u * 0.02f, v * 3.0f, seed + 19);
                    };
                    h0 = blast(fx, fy);
                    hx = (blast(fx + e, fy) - h0) / e; hy = (blast(fx, fy + e) - h0) / e;
                    streak = (vnoise(fx * 0.006f, fy * 0.9f, seed + 31) - 0.5f) * 0.05f;
                }
                const float amp = (dark ? 0.035f : 0.045f) * (1.0f - 0.6f * pol) * (1.0f - 0.55f * ia);
                V3 n = norm3({ -hx * amp, -hy * amp, 1.0f });
                /* where it is smoother (the lamp's reflection shows only there), oil where fingers were */
                float gu = fx * 0.8f + fy * 0.6f, gv = -fx * 0.6f + fy * 0.8f;
                float gloss = 0.5f * vnoise(gu * 0.010f, gv * 0.016f, seed + 21) + 0.3f * vnoise(gu * 0.029f + 7.3f, gv * 0.027f, seed + 22)
                            + 0.2f * vnoise(gu * 0.081f, gv * 0.075f + 3.1f, seed + 23);
                gloss = 0.5f + 0.10f * (gloss - 0.5f) + 0.25f * pol;
                float oil = 0, smudge = 0;
                for (auto &pr : prints) {
                    float dx = fx - pr.at.x, dy = fy - pr.at.y;
                    if (dx * dx + dy * dy > pr.size * pr.size * 2.2f) continue;
                    float ca = std::cos(pr.angle), sa = std::sin(pr.angle);
                    float u = (dx * ca + dy * sa) / pr.size, v = (-dx * sa + dy * ca) / (pr.size * 1.3f);
                    float rr = u * u + v * v;
                    if (rr > 1.2f) continue;
                    float m = (1.0f - smooth(0.55f, 1.15f, rr)) * (0.6f + 0.4f * vnoise(fx * 0.4f, fy * 0.4f, pr.seed));
                    float rad = std::sqrt(u * u + v * v * 0.8f) * pr.size;
                    float ridge = 0.5f + 0.5f * std::sin(rad * 12.0f + 1.2f * vnoise(fx * 0.6f, fy * 0.6f, pr.seed + 1) + std::atan2(v, u) * 0.3f);
                    oil = std::max(oil, m * ridge);
                    smudge = std::max(smudge, m * 0.025f);
                }
                /* the lamp */
                V3 toL = { lampP.x - fx, lampP.y - fy, lampP.z };
                float dist = std::sqrt(dot3(toL, toL));
                V3 l = { toL.x / dist, toL.y / dist, toL.z / dist };
                V3 v = norm3({ eyeP.x - fx, eyeP.y - fy, eyeP.z });
                V3 hv = norm3({ l.x + v.x, l.y + v.y, l.z + v.z });
                float att = (lampD0 * lampD0) / (dist * dist) * 0.34f + 0.66f;      /* (a big softbox: it falls off slowly) */
                float diff = std::max(0.0f, dot3(n, l));
                float hn = std::max(1e-3f, dot3(hv, n));
                float spec;
                if (!dark) {
                    /* a softbox in paint: one wide, even sheen that runs out over the panel */
                    spec = (0.05f + 0.13f * gloss) * std::pow(hn, 16.0f) * att + 0.05f * std::pow(hn, 60.0f) * att;
                } else {
                    /* (satin: a broad, low sheen - the smoother places only a touch brighter, no clouds) */
                    float nh = std::pow(hn, 22.0f + 30.0f * gloss);
                    spec = (0.06f + 0.10f * gloss) * nh * att + 0.025f * std::pow(hn, 4.0f) * att;
                }
                spec += 0.45f * oil * std::pow(hn, 120.0f) * att;
                float slow = (vnoise(fx * 0.005f, fy * 0.005f, seed + 3) - 0.5f) * 0.05f;
                float k = (dark ? 0.64f : 0.60f) + (dark ? 0.45f : 0.46f) * diff * att;
                k *= 1.0f + slow + streak * (1.0f - 0.6f * ia) - smudge;
                float cr = br, cg = bg, cb = bb;
                cr = cr * (1.0f - ia) + ir; cg = cg * (1.0f - ia) + ig; cb = cb * (1.0f - ia) + ib;
                spec *= 1.0f - 0.45f * ia;
                const float s255 = spec * 255.0f;
                auto &q = px[(size_t)(y - y0) * (size_t)W + (size_t)x];
                q.setARGB(255, c8(cr * k + s255), c8(cg * k + s255 * 0.985f), c8(cb * k + s255 * 0.95f));   /* (a warm lamp) */
            }
        }
    };
    std::vector<std::thread> pool;
    for (int t = 1; t < threads; t++) pool.emplace_back(band, t);
    band(0);
    for (auto &th : pool) th.join();
    if (abort && abort->load()) return {};
    {
        juce::Image::BitmapData bd(img, juce::Image::BitmapData::writeOnly);
        for (int t = 0; t < threads; t++) {
            int y0 = H * t / threads, y1 = H * (t + 1) / threads;
            for (int y = y0; y < y1; y++)
                for (int x = 0; x < W; x++) {
                    auto &q = out[(size_t)t][(size_t)(y - y0) * (size_t)W + (size_t)x];
                    bd.setPixelColour(x, y, Colour(q.getRed(), q.getGreen(), q.getBlue()));
                }
        }
    }
    /* dust: specks, lint, a hair; brighter where the lamp catches them (on the dark face it shows more: less of it) */
    {
        juce::Graphics g(img);
        g.addTransform(juce::AffineTransform::translation(-px0, -py0).scaled(scale));
        Rng r(seed * 31u + 7u);
        const float show = dark ? 0.75f : 0.55f;
        int n = fullW * fullH / (dark ? 5200 : 5000);
        for (int k = 0; k < n; k++) {
            float x = r.next() * (float)fullW, y = r.next() * (float)fullH, s = 0.2f + r.next() * r.next() * 1.1f;
            float d2 = (x - L.lx) * (x - L.lx) + (y - L.ly) * (y - L.ly);
            float lit = 0.5f + 0.5f * std::exp(-d2 / (1200.0f * 1200.0f));
            g.setColour((dark ? Colour::greyLevel(0.55f + 0.35f * r.next()) : Colour::greyLevel(0.92f + 0.08f * r.next()))
                            .withAlpha(((0.14f + 0.3f * r.next()) * lit + 0.05f) * show));
            g.fillEllipse(x, y, s, s * (0.7f + 0.5f * r.next()));
            if (!dark && r.next() < 0.35f) {          /* (on the light metal a speck shows by its tiny shadow too) */
                g.setColour(Colour(0x22000000)); g.fillEllipse(x - 0.3f, y + 0.3f, s, s * 0.8f);
            }
        }
        for (int k = 0; k < n / 45; k++) {
            float x = r.next() * (float)fullW, y = r.next() * (float)fullH, a = r.next() * 2 * PI, len = 3.0f + r.next() * 10.0f;
            juce::Path p;
            p.startNewSubPath(x, y);
            p.quadraticTo(x + std::cos(a) * len * 0.5f + r.bi() * 2, y + std::sin(a) * len * 0.5f + r.bi() * 2,
                          x + std::cos(a + r.bi() * 0.6f) * len, y + std::sin(a + r.bi() * 0.6f) * len);
            g.setColour((dark ? Colour::greyLevel(0.7f) : Colour::greyLevel(0.35f)).withAlpha((0.12f + 0.12f * r.next()) * show));
            g.strokePath(p, juce::PathStrokeType(0.18f + 0.15f * r.next()));
        }
    }
    return img;
}

/* ----------------------------------------------------------------------------------- the parts --- */
/* a part's picture and its halves (scaled down in one step its fine edges would flicker): the one nearest above the
 * wanted size */
static const Image &part(const juce::String &name, float pixels)
{
    using namespace juce;
    auto &v = partCache()[name];
    if (v.empty()) {
        int n = 0;
        const char *d = BinaryData::getNamedResource((name + "_png").toRawUTF8(), n);
        Image im = d != nullptr ? ImageFileFormat::loadFrom(d, (size_t)n) : Image();
        if (im.isNull()) im = Image(Image::ARGB, 2, 2, true, SoftwareImageType());
        im = SoftwareImageType().convert(im.convertedToFormat(Image::ARGB));
        v.push_back(im);
        while (v.back().getWidth() > 20) {
            const Image src = v.back();
            const int w = src.getWidth() / 2, h = src.getHeight() / 2;
            Image half(Image::ARGB, w, h, true, SoftwareImageType());
            {
                const Image::BitmapData a(src, Image::BitmapData::readOnly);
                Image::BitmapData o(half, Image::BitmapData::writeOnly);
                for (int y = 0; y < h; y++)
                    for (int x = 0; x < w; x++) {
                        const auto *t = (const PixelARGB *)a.getPixelPointer(x * 2, y * 2), *u = (const PixelARGB *)a.getPixelPointer(x * 2, y * 2 + 1);
                        auto m = [&](auto f) { return (uint8)((f(t[0]) + f(t[1]) + f(u[0]) + f(u[1]) + 2) / 4); };
                        *(PixelARGB *)o.getPixelPointer(x, y) = PixelARGB(m([](const PixelARGB &q) { return (int)q.getAlpha(); }), m([](const PixelARGB &q) { return (int)q.getRed(); }),
                                                                          m([](const PixelARGB &q) { return (int)q.getGreen(); }), m([](const PixelARGB &q) { return (int)q.getBlue(); }));
                    }
            }
            v.push_back(half);
        }
    }
    size_t k = 0;
    while (k + 1 < v.size() && (float)v[k + 1].getWidth() >= pixels * 0.95f) k++;
    return v[k];
}
static void drawPart(juce::Graphics &g, const juce::String &name, juce::Point<float> c, float span, float alpha = 1.0f)
{
    const auto &im = part(name, span * g.getInternalContext().getPhysicalPixelScaleFactor());
    juce::Graphics::ScopedSaveState ss(g);
    g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
    g.setOpacity(alpha);
    g.drawImage(im, juce::Rectangle<float>(span, span).withCentre(c), juce::RectanglePlacement::stretchToFit);
}

void knobBody(juce::Graphics &g, juce::Point<float> c, float r, float degrees, bool big, juce::uint32 seed, float wear)
{
    float q = std::fmod(degrees, 40.0f);
    if (q < 0.0f) q += 40.0f;
    drawPart(g, (big ? "big" : "small") + juce::String((int)std::lround(q / 4.0f) % 10), c, r * 3.0f);
    /* no two alike: the cream cap a little yellower with the years and the hands, a scuff or two, dust in the still ones */
    Rng rn(seed);
    const juce::Point<float> t(c.x, c.y - r * (big ? 0.27f : 0.307f));
    const float rc = r * 0.55f;
    g.setColour(Colour(0xffb08a48).withAlpha(0.03f + 0.09f * wear * rn.next() + 0.04f * rn.next()));
    g.fillEllipse(t.x - rc, t.y - rc, rc * 2.0f, rc * 2.0f);
    for (int k = 0; k < (int)(1.0f + 5.0f * wear); k++) {
        const float a = rn.next() * 2.0f * PI, d = rc * (0.15f + 0.65f * rn.next()), b = rn.next() * PI, l = r * (0.04f + 0.12f * rn.next());
        const float x = t.x + std::cos(a) * d, y = t.y + std::sin(a) * d;
        g.setColour(Colour(0xff3a3020).withAlpha(0.10f + 0.12f * rn.next()));
        g.drawLine(x, y, x + std::cos(b) * l, y + std::sin(b) * l, 0.35f + 0.3f * rn.next());
    }
    for (int k = 0; k < (int)(3.0f + 9.0f * (1.0f - wear)); k++) {
        const float a = rn.next() * 2.0f * PI, d = r * (0.62f + 0.18f * rn.next()), sz = 0.4f + 0.7f * rn.next();
        g.setColour(Colour(0xffd8d2c6).withAlpha(0.14f + 0.22f * rn.next()));
        g.fillEllipse(t.x + std::cos(a) * d, t.y + std::sin(a) * d, sz, sz * 0.8f);
    }
}
void knobShadow(juce::Graphics &g, juce::Point<float> c, float r, bool big, float alpha) { drawPart(g, big ? "shbig" : "shsmall", c, r * (big ? 6.0f : 6.4f), alpha); }
void keyShadow(juce::Graphics &g, juce::Point<float> c, float r, float alpha) { drawPart(g, "shkey", c, r * 84.0f / 15.0f, alpha); }

void keyCap(juce::Graphics &g, juce::Point<float> c, float r, bool down, int colour, juce::uint32 seed, float wear)
{
    Rng rn(seed);
    const float span = r * 46.0f / 15.0f;
    const juce::String n = colour == 2 ? "keyred" : colour == 1 ? "keygrey" : "key";
    drawPart(g, n, { c.x, c.y + (down ? 0.9f : 0.0f) }, span * (down ? 0.985f : 1.0f));
    const float ty = c.y - r * 0.10f;
    if (colour == 0) { g.setColour(Colour(0xff000000).withAlpha(0.30f + 0.06f * rn.next())); g.fillEllipse(c.x - r * 0.99f, c.y - r * 1.10f, r * 1.98f, r * 2.02f); }
    if (down) { g.setColour(Colour(0x66000000)); g.fillEllipse(c.x - r, c.y - r, r * 2.0f, r * 2.0f); }
    /* rubbed smooth in its middle by a finger */
    juce::ColourGradient rub(Colour(0xffffffff).withAlpha((colour == 1 ? 0.05f : 0.035f) * (0.3f + wear) + 0.015f * rn.next()), c.x - r * 0.1f, ty, Colour(0x00ffffff), c.x + r * 0.7f, ty, true);
    g.setGradientFill(rub); g.fillEllipse(c.x - r * 0.8f, ty - r * 0.8f, r * 1.6f, r * 1.6f);
}

void lamp(juce::Graphics &g, juce::Point<float> c, float on)
{
    drawPart(g, "led0", c, 24.0f);
    if (on <= 0.01f) return;
    const float gl = 12.0f;                       /* (its light on the panel: gone before the control's own edge) */
    juce::ColourGradient halo(Colour(0xff9dff3a).withAlpha(0.42f * on), c.x, c.y, Colour(0x009dff3a), c.x + gl, c.y, true);
    halo.addColour(0.55, Colour(0xff8df02a).withAlpha(0.20f * on));
    g.setGradientFill(halo); g.fillEllipse(c.x - gl, c.y - gl, gl * 2.0f, gl * 2.0f);
    drawPart(g, "led1", c, 24.0f, juce::jlimit(0.0f, 1.0f, on));
    juce::ColourGradient core(Colour(0xffffffe6).withAlpha(0.75f * on), c.x, c.y, Colour(0x00f4ffb0), c.x + 4.6f, c.y, true);
    g.setGradientFill(core); g.fillEllipse(c.x - 4.6f, c.y - 4.6f, 9.2f, 9.2f);
}

void ribbon(juce::Graphics &g, juce::Rectangle<float> r, float pos, bool touched)
{
    g.setColour(Colour(0x60000000)); g.fillRoundedRectangle(r.expanded(6.0f, 5.0f).translated(-2.0f, 3.0f), 10.0f);
    juce::ColourGradient ch(Colour(0xff3a3b3e), r.getX(), r.getY() - 5, Colour(0xff0d0d0e), r.getX(), r.getBottom() + 5, false);
    g.setGradientFill(ch); g.fillRoundedRectangle(r.expanded(5.0f, 4.0f), 9.0f);
    juce::ColourGradient rub(Colour(0xff26272a), r.getX(), r.getY(), Colour(0xff0b0b0c), r.getX(), r.getBottom(), false);
    g.setGradientFill(rub); g.fillRoundedRectangle(r, 6.0f);
    /* (its fine texture, a soft band of the lamp along its top) */
    Rng rn(0xB1BBu);
    for (int k = 0; k < (int)(r.getWidth() * 0.6f); k++) {
        float x = r.getX() + rn.next() * r.getWidth(), y = r.getY() + rn.next() * r.getHeight();
        g.setColour(Colour::greyLevel(0.3f + 0.2f * rn.next()).withAlpha(0.18f)); g.fillRect(x, y, 0.6f, 0.6f);
    }
    juce::ColourGradient sheen(Colour(0x22fff6ea), r.getX(), r.getY(), Colour(0x00fff6ea), r.getX(), r.getY() + r.getHeight() * 0.5f, false);
    g.setGradientFill(sheen); g.fillRoundedRectangle(r, 6.0f);
    /* the caps at its ends */
    for (int s = 0; s < 2; s++) {
        auto cap = juce::Rectangle<float>(s ? r.getRight() - 38.0f : r.getX() - 4.0f, r.getY() - 6.0f, 42.0f, r.getHeight() + 12.0f);
        juce::ColourGradient cg(Colour(0xff2d2e31), cap.getX(), cap.getY(), Colour(0xff08080a), cap.getX(), cap.getBottom(), false);
        g.setGradientFill(cg); g.fillRoundedRectangle(cap, 9.0f);
        g.setColour(Colour(0x30ffffff)); g.drawRoundedRectangle(cap.reduced(0.5f), 9.0f, 0.8f);
    }
    if (touched) {
        float x = r.getX() + 40.0f + (r.getWidth() - 80.0f) * pos;
        juce::ColourGradient spot(Colour(0x40e8f0ff), x, r.getCentreY(), Colour(0x00e8f0ff), x + 30.0f, r.getCentreY(), true);
        g.setGradientFill(spot); g.fillEllipse(x - 30.0f, r.getY(), 60.0f, r.getHeight());
    }
}

} // namespace dr_art
