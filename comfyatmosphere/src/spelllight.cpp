// spelllight: 3D lights for spell effects (v1: Shadow Bolt, Drain Life).
//
// The client draws a spell effect as ordinary additive world draws: fixed-function particles and ribbons
// (a texture from spelltex.cpp's table), and M2 spell views (a model from spellgeo.cpp's table, drawn with
// a vertex shader). This file watches the world's additive draws in the draw hooks (comfyatmos.cpp,
// SpellLightNoteDraw), recognises the effects of a small table of rules by texture name or model geometry,
// reads a few of the draw's vertices and turns them into world positions (lamps.cpp's LampDrawPoints, the
// same transform the lamp tracker uses), and keeps one live light per spell and part:
//
//   hand      the caster's hand during the cast (the precast hand particles / model): one light, at their centre
//   missile   the flying projectile: one light, following its centre frame by frame
//   beam      a channel beam between caster and target: the two farthest vertices are its ends, and
//             SpellLightGather places several lights along the segment between them
//
// Each light fades in quickly and lingers a moment after its draw stops (so a gap of a frame or two between
// draws does not make it blink). lampglow.cpp gathers them into its light list (LampLight kind 2) with the
// spell's own colours: a glow colour for the air and a surface colour for the ground and bodies near it.
// They are not scaled by the lamp dials or by day: a spell lights the night and the day alike.
//
// The colours are the table the owner approved (hex, main glow / core highlight):
//   Shadow Bolt  #8A3CFF / #D6BCFF   (the hand particles' texture is dark: the colour comes from the table,
//                                     never from the texture)
//   Drain Life   #5CFF6E / #D8FFE0
//
// [spelllight] enabled = 0 leaves the game exactly as without this file.

#define CINTERFACE
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include <windows.h>
#include <d3d9.h>

#include "client.h"
#include "common.h"
#include "config.h"
#include "lamps.h"
#include "spellabove.h"
#include "spellgeo.h"
#include "spelltex.h"
#include "spelllight.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace
{
    enum Role { kHand = 0, kMissile = 1, kBeam = 2 };

    struct SpellDef
    {
        const char* name;
        float       main[3];   // the glow in the air
        float       core[3];   // the hot core highlight
    };
    const SpellDef kSpells[] = {
        // #8A3CFF / #D6BCFF
        { "Shadow Bolt", { 0.541f, 0.235f, 1.000f }, { 0.839f, 0.737f, 1.000f } },
        // #5CFF6E / #D8FFE0
        { "Drain Life",  { 0.361f, 1.000f, 0.431f }, { 0.847f, 1.000f, 0.878f } },
    };
    constexpr int kSpellCount = static_cast<int>(sizeof(kSpells) / sizeof(kSpells[0]));

    // One recognition rule: a spell model by its geometry name (spellgeo.cpp), or a texture name
    // (spelltex.cpp), optionally only at a vertex count (v0, or v0/v1: a draw or its vertex buffer).
    // v0 = 0: any vertex count (fixed-function particle quads).
    struct Rule
    {
        int         spell;
        int         role;
        const char* geo;
        const char* tex;
        unsigned    v0, v1;
        int         geoIdx = -2;   // resolved from the tables on first use: -2 unset, -1 absent
        int         texIdx = -2;
    };
    Rule kRules[] = {
        // Shadow Bolt: the precast hand particles (dark texture fire1a2) and the flying bolt model.
        { 0, kHand,    nullptr, "fire1a2", 0, 0 },
        { 0, kMissile, "deathcoil_missile.m2", nullptr, 0, 0 },
        // Drain Life: the channel beam model, or its fixed-function ribbon (ribbonne1, 26/34 vertices).
        { 1, kBeam,    "lifedrain_missile.m2", nullptr, 0, 0 },
        { 1, kBeam,    nullptr, "ribbonne1", 26, 34 },
    };
    constexpr int kRuleCount = static_cast<int>(sizeof(kRules) / sizeof(kRules[0]));
    bool g_tablesReady = false;
    bool g_ruleLogged[kRuleCount] = {};

    void ResolveTables()
    {
        if (g_tablesReady)
            return;
        g_tablesReady = true;
        const int ng = SpellGeoCount();
        int nt = 0;
        while (nt < 4096 && SpellTexSize(nt, nullptr, nullptr))
            ++nt;
        for (int r = 0; r < kRuleCount; ++r)
        {
            Rule& R = kRules[r];
            if (R.geo)
            {
                R.geoIdx = -1;
                for (int i = 0; i < ng; ++i)
                    if (strcmp(SpellGeoName(i), R.geo) == 0) { R.geoIdx = i; break; }
                if (R.geoIdx < 0)
                    Log("spelllight: geometry %s is not in the spellgeo table", R.geo);
            }
            if (R.tex)
            {
                R.texIdx = -1;
                for (int i = 0; i < nt; ++i)
                    if (strcmp(SpellTexName(i), R.tex) == 0) { R.texIdx = i; break; }
                if (R.texIdx < 0)
                    Log("spelllight: texture %s is not in the spelltex table", R.tex);
            }
        }
    }

    // --- the live lights ----------------------------------------------------------------------------
    constexpr int    kMaxSlots = 16;
    constexpr double kFadeOut  = 0.20;   // seconds a light lingers after its last draw
    constexpr double kFadeIn   = 0.06;   // seconds to come up to full strength
    constexpr int    kMaxPts   = 64;     // vertices read from a matched draw
    constexpr int    kBeamPts  = 8;      // the most lights along one beam
    constexpr float  kBeamStep = 2.8f;   // yards between them

    struct Live
    {
        bool     used  = false;
        int      spell = 0;
        int      role  = kHand;
        bool     beam  = false;
        float    pos[3] = {};            // absolute world (hand, missile)
        float    a[3] = {}, b[3] = {};   // absolute world: the beam's two ends
        double   born = 0.0, seen = 0.0;
    };
    Live g_live[kMaxSlots];

    Live* SlotOf(int spell, int role)
    {
        for (Live& L : g_live)
            if (L.used && L.spell == spell && L.role == role)
                return &L;
        for (Live& L : g_live)
            if (!L.used)
            {
                L = Live();
                L.used = true;
                L.spell = spell;
                L.role = role;
                L.born = Now();
                L.seen = L.born;
                return &L;
            }
        return nullptr;
    }

    float Len3(const float v[3]) { return sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); }
}

void SpellLightNoteDraw(IDirect3DDevice9* dev, bool indexed, UINT first, UINT nv, const void* up, UINT upStride)
{
    if (!dev || !g_cfg.master || !g_cfg.spelllight.enabled || !nv)
        return;
    auto* d = dev->lpVtbl;

    // Only additive draws that write no depth: every spell effect the client draws.
    DWORD blend = 0, dst = 0, op = D3DBLENDOP_ADD, zw = 1;
    d->GetRenderState(dev, D3DRS_ALPHABLENDENABLE, &blend);
    if (!blend)
        return;
    d->GetRenderState(dev, D3DRS_DESTBLEND, &dst);
    if (dst != D3DBLEND_ONE)
        return;
    d->GetRenderState(dev, D3DRS_BLENDOP, &op);
    if (op != D3DBLENDOP_ADD)
        return;
    d->GetRenderState(dev, D3DRS_ZWRITEENABLE, &zw);
    if (zw)
        return;

    ResolveTables();

    // The draw's texture (spelltex.cpp's table).
    IDirect3DBaseTexture9* tex = nullptr;
    if (FAILED(d->GetTexture(dev, 0, &tex)))
        tex = nullptr;
    const int ti = tex ? SpellTexIndex(tex) : -1;
    if (tex)
        tex->lpVtbl->Release(tex);

    // The draw's vertex shader and, for a model drawn from a vertex buffer, its geometry (spellgeo.cpp's table).
    IDirect3DVertexShader9* vs = nullptr;
    if (FAILED(d->GetVertexShader(dev, &vs)))
        vs = nullptr;
    int geo = -1;
    unsigned vbVerts = 0;
    if (vs && !up)
    {
        IDirect3DVertexBuffer9* vb = nullptr;
        UINT off = 0, stride = 0;
        if (SUCCEEDED(d->GetStreamSource(dev, 0, &vb, &off, &stride)) && vb)
        {
            D3DVERTEXBUFFER_DESC vd = {};
            if (stride && SUCCEEDED(vb->lpVtbl->GetDesc(vb, &vd)))
            {
                vbVerts = vd.Size / stride;
                if (vbVerts)
                    geo = SpellAboveGeoOfVB(vb, vbVerts, stride);
            }
            vb->lpVtbl->Release(vb);
        }
    }

    int rule = -1;
    for (int r = 0; r < kRuleCount && rule < 0; ++r)
    {
        const Rule& R = kRules[r];
        if (R.geoIdx >= 0 && geo == R.geoIdx)
        {
            rule = r;
            break;
        }
        if (R.texIdx >= 0 && ti == R.texIdx)
        {
            if (!R.v0)
            {
                rule = r;
                break;
            }
            auto countOk = [&](unsigned v) { return v && (v == R.v0 || (R.v1 && v == R.v1)); };
            if (countOk(nv) || countOk(vbVerts))
                rule = r;
        }
    }
    if (rule < 0)
    {
        if (vs)
            vs->lpVtbl->Release(vs);
        return;
    }

    // Read the draw's vertices and place them in the world.
    D3DMATRIX world;
    d->GetTransform(dev, D3DTS_WORLD, &world);
    LampDraw ld = {};
    ld.indexed = indexed;
    ld.first = first;
    ld.nv = nv;
    ld.up = up;
    ld.upStride = upStride;
    ld.world = &world;
    ld.vs = vs;
    ld.fogColor = 0;
    float pts[kMaxPts * 3];
    int np = 0;
    const bool ok = LampDrawPoints(dev, ld, pts, kMaxPts, &np);
    const bool hadVs = vs != nullptr;
    if (vs)
        vs->lpVtbl->Release(vs);
    if (!ok || np <= 0)
        return;
    float cam[3];
    if (!ClientCamera(cam))
        return;

    const Rule& R = kRules[rule];
    const SpellDef& S = kSpells[R.spell];
    const double now = Now();
    const char* roleName = R.role == kHand ? "hand" : R.role == kMissile ? "missile" : "beam";

    if (!g_ruleLogged[rule])
    {
        g_ruleLogged[rule] = true;
        Log("spelllight: %s %s matched by %s (geo %s, tex %s): %u verts, %d points read, %s draw",
            S.name, roleName, R.geoIdx >= 0 ? "model" : "texture",
            geo >= 0 ? SpellGeoName(geo) : "-", ti >= 0 ? SpellTexName(ti) : "-", nv, np,
            hadVs ? "shader" : "fixed-function");
    }
    else if (g_cfg.spelllight.log)
    {
        static double lastLog = 0.0;
        if (now - lastLog > 0.5)
        {
            lastLog = now;
            Log("spelllight: %s %s: %u verts, %d points read at camera-relative (%.1f %.1f %.1f)", S.name, roleName,
                nv, np, pts[0], pts[1], pts[2]);
        }
    }

    Live* L = SlotOf(R.spell, R.role);
    if (!L)
        return;
    if (L->seen <= 0.0 || now - L->seen >= kFadeOut)
        L->born = now;   // a new cast after the last one faded
    L->seen = now;

    if (R.role == kBeam)
    {
        // The two farthest vertices are the beam's ends.
        int ia = 0, ib = np > 1 ? 1 : 0;
        float best = -1.0f;
        for (int i = 0; i < np; ++i)
            for (int j = i + 1; j < np; ++j)
            {
                const float dx = pts[i * 3] - pts[j * 3], dy = pts[i * 3 + 1] - pts[j * 3 + 1],
                            dz = pts[i * 3 + 2] - pts[j * 3 + 2];
                const float d2 = dx * dx + dy * dy + dz * dz;
                if (d2 > best) { best = d2; ia = i; ib = j; }
            }
        if (best < 0.25f)
            ib = ia;
        for (int c = 0; c < 3; ++c)
        {
            L->a[c] = pts[ia * 3 + c] + cam[c];
            L->b[c] = pts[ib * 3 + c] + cam[c];
        }
        L->beam = true;
    }
    else
    {
        float cx = 0.0f, cy = 0.0f, cz = 0.0f;
        for (int i = 0; i < np; ++i)
        {
            cx += pts[i * 3];
            cy += pts[i * 3 + 1];
            cz += pts[i * 3 + 2];
        }
        L->pos[0] = cx / static_cast<float>(np) + cam[0];
        L->pos[1] = cy / static_cast<float>(np) + cam[1];
        L->pos[2] = cz / static_cast<float>(np) + cam[2];
        L->beam = false;
    }
}

int SpellLightGather(const float cam[3], LampLight* out, int max)
{
    if (!g_cfg.master || !g_cfg.spelllight.enabled || !cam || !out || max <= 0)
        return 0;
    const SpellLightSettings& sc = g_cfg.spelllight;
    const double now = Now();
    const float inten = sc.intensity * 0.01f;
    const float surf = sc.surface * 0.01f;
    const float reachScale = sc.reach * 0.01f;
    int n = 0;

    auto add = [&](const float p[3], const float col[3], const float scol[3], float reach) -> bool
    {
        if (n >= max)
            return false;
        LampLight& L = out[n++];
        L = LampLight();
        for (int c = 0; c < 3; ++c)
        {
            L.pos[c] = p[c] - cam[c];
            L.colour[c] = col[c];
            L.scolour[c] = scol[c];
        }
        L.dist = Len3(L.pos);
        L.reach = reach * reachScale;
        if (L.reach < 0.25f)
            L.reach = 0.25f;
        L.kind = 2;
        L.fire = false;
        L.fill = false;
        return true;
    };

    for (const Live& L : g_live)
    {
        if (!L.used || L.spell < 0 || L.spell >= kSpellCount)
            continue;
        const double age = now - L.seen;
        if (age >= kFadeOut)
            continue;
        const SpellDef& S = kSpells[L.spell];
        float fade = static_cast<float>(1.0 - age / kFadeOut);
        const float fin = static_cast<float>(std::min(1.0, std::max(0.0, (now - L.born) / kFadeIn)));
        fade *= fin * inten;
        const float share = L.role == kHand ? sc.hand : L.role == kMissile ? sc.missile : sc.beam;
        const float f = fade * share * 0.01f;
        if (f <= 0.0f)
            continue;

        if (L.beam)
        {
            const float dv[3] = { L.b[0] - L.a[0], L.b[1] - L.a[1], L.b[2] - L.a[2] };
            const float len = Len3(dv);
            int pts = 1 + static_cast<int>(len / kBeamStep);
            if (pts > kBeamPts)
                pts = kBeamPts;
            float col[3], scol[3];
            for (int c = 0; c < 3; ++c)
            {
                col[c] = S.main[c] * 0.20f * f;
                scol[c] = S.main[c] * 0.85f * surf * f;
            }
            for (int i = 0; i < pts; ++i)
            {
                const float t = pts == 1 ? 0.5f : static_cast<float>(i) / static_cast<float>(pts - 1);
                const float p[3] = { L.a[0] + dv[0] * t, L.a[1] + dv[1] * t, L.a[2] + dv[2] * t };
                if (!add(p, col, scol, 2.8f))
                    break;
            }
        }
        else
        {
            float col[3], scol[3];
            for (int c = 0; c < 3; ++c)
            {
                col[c] = S.main[c] * 0.26f * f;
                scol[c] = S.main[c] * 0.95f * surf * f;
            }
            const float baseReach = L.role == kHand ? 3.0f : 3.4f;
            if (!add(L.pos, col, scol, baseReach))
                continue;
            for (int c = 0; c < 3; ++c)
            {
                col[c] = S.core[c] * 0.18f * f;
                scol[c] = S.core[c] * 0.55f * surf * f;
            }
            add(L.pos, col, scol, 1.3f);
        }
    }
    return n;
}

bool SpellLightActive()
{
    if (!g_cfg.master || !g_cfg.spelllight.enabled)
        return false;
    const double now = Now();
    for (const Live& L : g_live)
        if (L.used && now - L.seen < kFadeOut)
            return true;
    return false;
}

void SpellLightFrameBegin()
{
    const double now = Now();
    for (Live& L : g_live)
        if (L.used && now - L.seen >= kFadeOut + 0.3)
            L.used = false;
}

void SpellLightReset()
{
    for (Live& L : g_live)
        L = Live();
    for (bool& b : g_ruleLogged)
        b = false;
    g_tablesReady = false;
}
