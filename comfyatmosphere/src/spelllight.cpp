// spelllight: a glowing point light at a spell's orb. See spelllight.h.

#define CINTERFACE
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include <windows.h>
#include <d3d9.h>

#include "common.h"
#include "config.h"
#include "lampglow.h"
#include "lamps.h"
#include "spelllight.h"
#include "spellabove.h"
#include "spellgeo.h"
#include "spelltex.h"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace
{
    // One light per spell family: colour (hue, max channel 1), glow in the air and light on the surfaces
    // near it (a lamp's are colour x gain x density x share and colour x sgain x share), reach in yards.
    // Colour is the bright-texel hue of the spell's orb textures (texture.MPQ BLPs, the same hue as the
    // col column of spelltex.cpp); gains and reach follow the Wrath pilot the owner tuned.
    struct LightDef
    {
        float colour[3];
        float glow;
        float surface;
        float reach;
        const char* name;
    };

    enum { kDefWrath = 0, kDefFire, kDefFrost, kDefArcane, kDefShadow, kDefLightning, kDefCount };

    const LightDef kDefs[kDefCount] = {
        // Wrath: lightningball_green (Druid, spell 5176.., precast hand + missile, both 116 vertices).
        { { 0.60f, 1.00f, 0.42f }, 0.16f, 3.60f, 24.0f, "wrath" },
        // Fireball / Pyroblast / Soul Fire: molten rock and red ribbon of the fire missiles.
        { { 1.00f, 0.45f, 0.12f }, 0.16f, 3.60f, 24.0f, "fireball" },
        // Frostbolt: ice3b_b of the missile, snowflake3 of the casting hands.
        { { 0.45f, 0.72f, 1.00f }, 0.16f, 3.60f, 24.0f, "frostbolt" },
        // Arcane Missiles: purple_glow of the missiles, cyan_glow3 of the hands (the owner asked for the
        // missiles' purple on the hands too).
        { { 0.75f, 0.42f, 1.00f }, 0.16f, 3.60f, 24.0f, "arcane" },
        // Shadow Bolt / Death Coil: purple_glow2 of DeathCoil_Missile (the skull bolt).
        { { 0.58f, 0.34f, 1.00f }, 0.16f, 3.60f, 24.0f, "shadow bolt" },
        // Lightning Bolt: lightningball of the missile and both hands.
        { { 0.55f, 0.80f, 1.00f }, 0.16f, 3.60f, 24.0f, "lightning bolt" },
    };

    // A mesh draw (track B, vertex shader): the spell texture and the model's vertex count together name
    // the model. Textures are shared widely (moltenrock 9 models, blue_glow2 26, purple_glow 11), so the
    // count matters. The client loads patch-P's models where it has them (its Fireball_Missile_Low,
    // PyroBlast_Missile and Lightning_PreCast_Low_Hand have fewer vertices than model.MPQ's), so the keys
    // carry the counts the client actually draws: moltenrock 43 (patch-P fire missiles, model.MPQ's are
    // 51), lightningball 108 (patch-P precast hand; model.MPQ's is 116), shockwave10 16 (the mesh quads of
    // Ice_Precast_Low_Hand / Ice_Cast_Low_Hand; their snowflake3, snowflake and genericglow5 are only
    // particle emitters, drawn without a vertex shader). purple_glow at 27/54/81/108 is Arcane_Missile_
    // Lvl1..4 but not the hunter arrows (purple_glow at 7).
    struct ModelKey
    {
        unsigned long long tex;   // spelltex.cpp top-mip hash
        unsigned verts;           // the model's vertex count
        int def;
    };
    const ModelKey kModelKeys[] = {
        { 0x2B8CC51F243AEA7FULL, 116, kDefWrath },      // lightningball_green: wrath_missile, wrath_precast_hand
        { 0xF03E46D99E16F10AULL, 51, kDefFire },        // ribbonne1_red2: model.MPQ Fireball_Missile_Low, PyroBlast_Missile
        { 0xE3A8E814368FE07FULL, 51, kDefFire },        // lavalump2: model.MPQ Fireball_Missile_Low
        { 0x18FE4A72158B7086ULL, 43, kDefFire },        // moltenrock: patch-P Fireball_Missile_Low/High, PyroBlast_Missile
        { 0xE17B5A22AC5F2221ULL, 187, kDefFrost },      // ice3b_b: Frostbolt
        { 0xD10AFB39F6B44C85ULL, 16, kDefFrost },       // shockwave10: Ice_Precast_Low_Hand, Ice_Cast_Low_Hand (mesh geoset)
        { 0x7082FCC9EC8538BAULL, 16, kDefFrost },       // snowflake3: Ice_Precast_Low_Hand, Ice_Cast_Low_Hand
        { 0x83A5F9B1AFDFE236ULL, 27, kDefArcane },      // purple_glow: Arcane_Missile_Lvl1
        { 0x83A5F9B1AFDFE236ULL, 54, kDefArcane },      // purple_glow: Arcane_Missile_Lvl2 (+ Arcane_Missile)
        { 0x83A5F9B1AFDFE236ULL, 81, kDefArcane },      // purple_glow: Arcane_Missile_Lvl3
        { 0x83A5F9B1AFDFE236ULL, 108, kDefArcane },     // purple_glow: Arcane_Missile_Lvl4
        { 0x806B43217DB0D40FULL, 8, kDefArcane },       // cyan_glow3: Magic_PreCast_Hand
        { 0x806B43217DB0D40FULL, 16, kDefArcane },      // cyan_glow3: Magic_Cast_Hand
        { 0xE0893931BE709F74ULL, 98, kDefShadow },      // purple_glow2: DeathCoil_Missile (Shadow Bolt, Death Coil)
        { 0x3BFFC3DDD741E421ULL, 98, kDefShadow },      // skull: DeathCoil_Missile batch (v13: the bolt's other batches)
        { 0x21AA57AD10583F99ULL, 98, kDefShadow },      // gradient64ba: DeathCoil_Missile batch
        { 0x83A5F9B1AFDFE236ULL, 98, kDefShadow },      // purple_glow: DeathCoil_Missile batch (98 only; Arcane Missiles are 27..108)
        { 0x82D25D62B5F9B83EULL, 98, kDefShadow },      // blue_glow2 (ammo): DeathCoil_Missile's remaining batch (v14)
        { 0x12DF6289AA1D43FEULL, 116, kDefLightning },  // lightningball: LightningBolt_Missile, model.MPQ Lightning_PreCast_Low_Hand
        { 0x12DF6289AA1D43FEULL, 108, kDefLightning },  // lightningball: patch-P Lightning_PreCast_Low_Hand
        { 0x12DF6289AA1D43FEULL, 20, kDefLightning },   // lightningball: Lightning_Cast_Hand
    };
    constexpr int kModelKeyCount = static_cast<int>(sizeof(kModelKeys) / sizeof(kModelKeys[0]));

    // A fixed-function particle draw (track A): the casting hands of the fire spells are emitter-only
    // models (0 vertices); their flame particles carry flamelicksmall. Keyed on the texture alone.
    struct ParticleKey
    {
        unsigned long long tex;
        int def;
    };
    const ParticleKey kParticleKeys[] = {
        { 0x8354521E60F27A8CULL, kDefFire },    // flamelicksmall: Fire_Precast_Hand particles
        { 0x74DE62C27EB20917ULL, kDefShadow },  // fire1a2: Shadow_Precast_*_Hand particles (v13; dark texture)
        { 0x21AA57AD10583F99ULL, kDefShadow },  // gradient64ba: DeathCoil_Missile's particle emitter (v14: the bolt's light)
    };
    constexpr int kParticleKeyCount = static_cast<int>(sizeof(kParticleKeys) / sizeof(kParticleKeys[0]));

    // v15: the client reuses a texture object for another picture of the same size and format, so the
    // cached hash can name the wrong texture; the model's vertex-buffer vertex count does not change with
    // the picture. When (hash, verts) is not in kModelKeys, fall back to the vertex count alone: the
    // spell's light then still fires (a wrong colour or a false positive is accepted - the owner asked
    // for lights that never vanish over a strict match). Ambiguous counts default to the family the
    // owner reported losing (lightning bolt 108/116/20, frost 187/16, shadow 98, fire 43/51).
    struct VertsKey
    {
        unsigned verts;
        int def;
    };
    const VertsKey kVertsKeys[] = {
        { 43,  kDefFire },        // patch-P Fireball_Missile_Low/High, PyroBlast_Missile
        { 51,  kDefFire },        // model.MPQ Fireball_Missile_Low, PyroBlast_Missile
        { 187, kDefFrost },       // Frostbolt
        { 16,  kDefFrost },       // Ice_PreCast_Low_Hand, Ice_Cast_Low_Hand geoset
        { 98,  kDefShadow },      // DeathCoil_Missile (Shadow Bolt, Death Coil)
        { 108, kDefLightning },   // patch-P Lightning_PreCast_Low_Hand (also Arcane_Missile_Lvl4: hash decides)
        { 116, kDefLightning },   // LightningBolt_Missile, model.MPQ Lightning_PreCast_Low_Hand (also Wrath: hash decides)
        { 20,  kDefLightning },   // Lightning_Cast_Hand
        { 8,   kDefArcane },      // Magic_PreCast_Hand
        { 27,  kDefArcane },      // Arcane_Missile_Lvl1
        { 54,  kDefArcane },      // Arcane_Missile_Lvl2
        { 81,  kDefArcane },      // Arcane_Missile_Lvl3
    };
    constexpr int kVertsKeyCount = static_cast<int>(sizeof(kVertsKeys) / sizeof(kVertsKeys[0]));

    int FindModelDef(unsigned long long h, unsigned verts)
    {
        if (!verts)
            return -1;
        if (h)
        {
            for (int i = 0; i < kModelKeyCount; ++i)
                if (kModelKeys[i].tex == h && kModelKeys[i].verts == verts)
                    return kModelKeys[i].def;
        }
        for (int i = 0; i < kVertsKeyCount; ++i)
            if (kVertsKeys[i].verts == verts)
                return kVertsKeys[i].def;
        return -1;
    }

    int FindParticleDef(unsigned long long h)
    {
        if (!h)
            return -1;
        for (int i = 0; i < kParticleKeyCount; ++i)
            if (kParticleKeys[i].tex == h)
                return kParticleKeys[i].def;
        return -1;
    }

    // A draw seen this frame, before the camera is known: a model's clip-space origin (b * c2..c5), or a
    // particle centroid already in camera-relative world (viewSpace = false) or still in view space.
    constexpr int kSightMax = 32;
    struct Sight
    {
        int   def;
        bool  clip;        // true: v[4] is clip-space from a model's bone and c2..c5; false: v[3] a position
        bool  viewSpace;   // particle only: position is in view space (identity world matrix)
        float v[4];
    };
    Sight g_sight[kSightMax];
    int   g_nSight = 0;

    // Lights held across frames: eased position, fade in on first seen, fade out when no longer drawn.
    constexpr int   kPoolMax = 16;
    constexpr float kFadeIn  = 0.15f;
    constexpr float kFadeOut = 0.35f;
    constexpr float kFollow2 = 8.0f * 8.0f;   // a sighting within 8 yards of a held light is the same light
    constexpr float kMerge2  = 1.0f * 1.0f;   // sightings of one orb (its geosets) within a yard are one
    struct Held
    {
        bool           used;
        int            def;
        float          pos[3];   // absolute world yards
        double         born;
        double         seen;
    };
    Held   g_pool[kPoolMax] = {};
    double g_lastLog = 0.0;
    bool   g_defLogged[kDefCount] = {};   // v14: the first orb of each spell family is always logged
    double g_lastPoolLog = 0.0;

    bool Finite3(const float p[3])
    {
        return std::isfinite(p[0]) && std::isfinite(p[1]) && std::isfinite(p[2]);
    }

    bool WorldMatrixIdentity(const D3DMATRIX& w)
    {
        for (int r = 0; r < 4; ++r)
            for (int c = 0; c < 4; ++c)
                if (std::fabs(w.m[r][c] - (r == c ? 1.0f : 0.0f)) > 1e-4f)
                    return false;
        return true;
    }

    void AddSight(int def, bool clip, bool viewSpace, float a, float b, float c, float d)
    {
        if (g_nSight >= kSightMax)
            return;
        Sight& s = g_sight[g_nSight++];
        s.def = def;
        s.clip = clip;
        s.viewSpace = viewSpace;
        s.v[0] = a;
        s.v[1] = b;
        s.v[2] = c;
        s.v[3] = d;
    }
}

bool SpellLightParticleKey(int texIndex)
{
    return FindParticleDef(SpellTexHash(texIndex)) >= 0;
}

void SpellLightNoteHeldDraw(IDirect3DDevice9* dev, const SpellLightDraw& d)
{
    if (!g_cfg.master || !g_cfg.spellabove.enabled || !g_cfg.spellabove.light || !dev || !d.tex)
        return;
    const int ti = SpellTexIndex(d.tex);
    if (ti < 0)
        return;
    auto* dv = dev->lpVtbl;
    IDirect3DVertexShader9* vs = nullptr;
    if (FAILED(dv->GetVertexShader(dev, &vs)))
        vs = nullptr;
    if (vs)
    {
        vs->lpVtbl->Release(vs);
        float f[34 * 4];
        std::memset(f, 0, sizeof(f));
        dv->GetVertexShaderConstantF(dev, 0, f, 34);
        unsigned vbVerts = 0;
        int geo = -1;
        if (!d.up && d.hasVB && d.vb && d.stride >= 12)
        {
            D3DVERTEXBUFFER_DESC vd = {};
            if (SUCCEEDED(d.vb->lpVtbl->GetDesc(d.vb, &vd)))
                vbVerts = vd.Size / d.stride;
            if (vbVerts)
                geo = SpellAboveGeoOfVB(d.vb, vbVerts, d.stride);
        }
        SpellLightNoteModel(ti, vbVerts ? vbVerts : d.drawVerts, geo >= 0 ? SpellGeoDefOf(geo) : -2, f, 34 * 4);
        return;
    }
    // Fixed-function particle draw: only the few spell emitter textures give a light.
    if (!SpellLightParticleKey(ti) || d.stride < 12 || !d.count)
        return;
    IDirect3DPixelShader9* ps = nullptr;
    if (SUCCEEDED(dv->GetPixelShader(dev, &ps)) && ps)
    {
        ps->lpVtbl->Release(ps);
        return;
    }
    D3DMATRIX world = {};
    dv->GetTransform(dev, D3DTS_WORLD, &world);
    if (d.up)
    {
        if (d.verts)
            SpellLightNoteParticle(ti, d.verts, d.count, d.stride, world);
        return;
    }
    if (!d.hasVB || !d.vb || d.count > 4096u)
        return;
    void* p = nullptr;
    const UINT offset = d.vbOff + d.first * d.stride;
    if (SUCCEEDED(d.vb->lpVtbl->Lock(d.vb, offset, d.count * d.stride, &p, D3DLOCK_READONLY | D3DLOCK_NOSYSLOCK)) && p)
    {
        SpellLightNoteParticle(ti, p, d.count, d.stride, world);
        d.vb->lpVtbl->Unlock(d.vb);
    }
}

void SpellLightFrameBegin()
{
    g_nSight = 0;
}

void SpellLightNoteModel(int texIndex, unsigned verts, int geoDef, const float* vsConsts, unsigned floats)
{
    if (!g_cfg.master || !g_cfg.spellabove.enabled || !g_cfg.spellabove.light || !vsConsts)
        return;
    // v16: the model's geometry names the spell family (the client's texture objects can be reused for
    // another picture, so the texture hash alone can name the wrong spell); fall back to the texture
    // tables only when the draw carried no geometry identity.
    int def = -1;
    if (geoDef >= 0 && geoDef < kDefCount)
        def = geoDef;
    else if (geoDef == -2)
        def = FindModelDef(SpellTexHash(texIndex), verts);
    if (def < 0 || floats < 34u * 4u)
        return;
    // First bone's translation: c31.w, c32.w, c33.w. c2..c5 are the next transform (projection, or
    // view-projection), the model origin in clip space is bone * c2..c5, resolved with the camera later.
    // As in shadow.cpp's FromRegisters (m[row][col] = c[col*4+row]), each register holds a COLUMN of the
    // row-vector matrix: oPos.x = dot(c2, r0), so clip[j] = dot(bone, register c(2+j)).
    const float b[4] = { vsConsts[31 * 4 + 3], vsConsts[32 * 4 + 3], vsConsts[33 * 4 + 3], 1.0f };
    float clip[4];
    for (int j = 0; j < 4; ++j)
    {
        const float* reg = vsConsts + (2 + j) * 4;
        clip[j] = b[0] * reg[0] + b[1] * reg[1] + b[2] * reg[2] + reg[3];
    }
    if (!std::isfinite(clip[0]) || !std::isfinite(clip[1]) || !std::isfinite(clip[2]) || !std::isfinite(clip[3]))
        return;
    AddSight(def, true, false, clip[0], clip[1], clip[2], clip[3]);
}

void SpellLightNoteParticle(int texIndex, const void* verts, unsigned count, unsigned stride, const D3DMATRIX& world)
{
    if (!g_cfg.master || !g_cfg.spellabove.enabled || !g_cfg.spellabove.light || !verts || !count || stride < 12)
        return;
    const int def = FindParticleDef(SpellTexHash(texIndex));
    if (def < 0)
        return;
    const unsigned char* b = static_cast<const unsigned char*>(verts);
    const unsigned n = count > 512 ? 512u : count;
    double sx = 0.0, sy = 0.0, sz = 0.0;
    for (unsigned i = 0; i < n; ++i)
    {
        const float* v = reinterpret_cast<const float*>(b + static_cast<size_t>(i) * stride);
        sx += v[0];
        sy += v[1];
        sz += v[2];
    }
    const float x = static_cast<float>(sx / n), y = static_cast<float>(sy / n), z = static_cast<float>(sz / n);
    const bool ident = WorldMatrixIdentity(world);
    float p[3];
    if (ident)
    {
        p[0] = x; p[1] = y; p[2] = z;
    }
    else
    {
        for (int j = 0; j < 3; ++j)
            p[j] = x * world.m[0][j] + y * world.m[1][j] + z * world.m[2][j] + world.m[3][j];
    }
    AddSight(def, false, ident, p[0], p[1], p[2], 0.0f);
}

int SpellLightGather(LampLight* out, int max, const float cam[3], const D3DMATRIX& invCamVP, const D3DMATRIX& invView)
{
    // Resolve this frame's sightings to absolute world positions, whatever the camera did.
    float resolved[kSightMax][3];
    int   resolvedDef[kSightMax];
    int   nr = 0;
    if (g_cfg.master && g_cfg.spellabove.enabled && g_cfg.spellabove.light)
    {
        for (int i = 0; i < g_nSight; ++i)
        {
            const Sight& s = g_sight[i];
            float rel[3];
            if (s.clip)
            {
                const float w = s.v[0] * invCamVP.m[0][3] + s.v[1] * invCamVP.m[1][3] + s.v[2] * invCamVP.m[2][3] +
                                s.v[3] * invCamVP.m[3][3];
                if (std::fabs(w) < 1e-6f)
                    continue;
                for (int j = 0; j < 3; ++j)
                    rel[j] = (s.v[0] * invCamVP.m[0][j] + s.v[1] * invCamVP.m[1][j] + s.v[2] * invCamVP.m[2][j] +
                              s.v[3] * invCamVP.m[3][j]) / w;
            }
            else if (s.viewSpace)
            {
                for (int j = 0; j < 3; ++j)
                    rel[j] = s.v[0] * invView.m[0][j] + s.v[1] * invView.m[1][j] + s.v[2] * invView.m[2][j] +
                             invView.m[3][j];
            }
            else
            {
                rel[0] = s.v[0]; rel[1] = s.v[1]; rel[2] = s.v[2];
            }
            if (!Finite3(rel))
                continue;
            const float d2 = rel[0] * rel[0] + rel[1] * rel[1] + rel[2] * rel[2];
            if (d2 < 0.0025f || d2 > 400.0f * 400.0f)
                continue;
            const float abs[3] = { rel[0] + cam[0], rel[1] + cam[1], rel[2] + cam[2] };
            if (!Finite3(abs))
                continue;
            // One orb can be drawn as several geosets in the same frame: merge those of one spell.
            bool dup = false;
            for (int k = 0; k < nr && !dup; ++k)
            {
                if (resolvedDef[k] != s.def)
                    continue;
                const float dx = resolved[k][0] - abs[0], dy = resolved[k][1] - abs[1], dz = resolved[k][2] - abs[2];
                if (dx * dx + dy * dy + dz * dz < kMerge2)
                    dup = true;
            }
            if (dup)
                continue;
            for (int j = 0; j < 3; ++j)
                resolved[nr][j] = abs[j];
            resolvedDef[nr++] = s.def;
        }
    }
    g_nSight = 0;

    const double now = Now();
    bool taken[kPoolMax] = {};
    for (int k = 0; k < nr; ++k)
    {
        int best = -1;
        float bd = kFollow2;
        for (int i = 0; i < kPoolMax; ++i)
        {
            if (!g_pool[i].used || taken[i] || g_pool[i].def != resolvedDef[k])
                continue;
            const float dx = g_pool[i].pos[0] - resolved[k][0], dy = g_pool[i].pos[1] - resolved[k][1],
                        dz = g_pool[i].pos[2] - resolved[k][2];
            const float d2 = dx * dx + dy * dy + dz * dz;
            if (d2 < bd) { bd = d2; best = i; }
        }
        if (best >= 0)
        {
            Held& h = g_pool[best];
            for (int j = 0; j < 3; ++j)
                h.pos[j] += (resolved[k][j] - h.pos[j]) * 0.5f;
            h.seen = now;
            taken[best] = true;
            continue;
        }
        bool placed = false;
        for (int i = 0; i < kPoolMax; ++i)
        {
            if (g_pool[i].used && !(now - g_pool[i].seen > kFadeOut))
                continue;
            Held& h = g_pool[i];
            h.used = true;
            h.def = resolvedDef[k];
            for (int j = 0; j < 3; ++j)
                h.pos[j] = resolved[k][j];
            h.born = now;
            h.seen = now;
            taken[i] = true;
            placed = true;
            break;
        }
        // Every slot held: drop the one seen longest ago rather than the new sight (a busy scene's ambient
        // lights must not crowd out the player's own spell).
        if (!placed)
        {
            int oldest = -1;
            for (int i = 0; i < kPoolMax; ++i)
                if (!taken[i] && (oldest < 0 || g_pool[i].seen < g_pool[oldest].seen))
                    oldest = i;
            if (oldest >= 0)
            {
                Held& h = g_pool[oldest];
                h.used = true;
                h.def = resolvedDef[k];
                for (int j = 0; j < 3; ++j)
                    h.pos[j] = resolved[k][j];
                h.born = now;
                h.seen = now;
                taken[oldest] = true;
            }
        }
    }

    if (g_cfg.spellabove.log && nr > 0)
    {
        const int d0 = resolvedDef[0];
        const bool first = !g_defLogged[d0];
        if (first || g_lastLog <= 0.0 || now - g_lastLog >= 0.5)
        {
            g_defLogged[d0] = true;
            g_lastLog = now;
            const LightDef& d = kDefs[d0];
            const float rx = resolved[0][0] - cam[0], ry = resolved[0][1] - cam[1], rz = resolved[0][2] - cam[2];
            Log("spelllight: %s orb at camera-relative (%.2f %.2f %.2f), %.1f yd, %d this frame%s", d.name,
                rx, ry, rz, sqrtf(rx * rx + ry * ry + rz * rz), nr, first ? " (first this session)" : "");
        }
    }

    if (!out || max <= 0)
        return 0;
    const SpellAboveSettings& s = g_cfg.spellabove;
    // The daytime share of a spell's light (2026-12-22, the owner): the lamps' DayScale against lightDayFull,
    // the [lamps] day value ("Lamps by Day") that counts as full strength. By day the glow, the light on
    // surfaces and the reach all follow it in proportion (0 puts the light out); at night, and indoors as
    // [lamps] indoors says, they are never more than full.
    const float dayFull = s.lightDayFull > 0.0f ? s.lightDayFull * 0.01f : 0.29f;
    float dayF = LampGlowDayScale() / dayFull;
    if (dayF < 0.0f) dayF = 0.0f;
    if (dayF > 1.0f) dayF = 1.0f;
    if (dayF <= 0.0f)
        return 0;
    const float glowMul = s.lightGlow * 0.01f * dayF;
    const float surfMul = s.lightSurface * 0.01f * dayF;
    int n = 0;
    for (int i = 0; i < kPoolMax && n < max; ++i)
    {
        Held& h = g_pool[i];
        if (!h.used)
            continue;
        const double age = now - h.seen;
        if (age > kFadeOut)
        {
            h.used = false;
            continue;
        }
        const float fadeOut = static_cast<float>(age < 0.0 ? 1.0 : 1.0 - age / kFadeOut);
        float fadeIn = static_cast<float>((now - h.born) / kFadeIn);
        if (fadeIn < 0.0f) fadeIn = 0.0f;
        if (fadeIn > 1.0f) fadeIn = 1.0f;
        fadeIn = fadeIn * fadeIn * (3.0f - 2.0f * fadeIn);
        const float fade = fadeIn * fadeOut;
        const LightDef& d = kDefs[h.def];
        float reach = s.lightReach > 0.0f ? s.lightReach : d.reach;
        reach *= dayF;
        if (reach < 0.25f) reach = 0.25f;
        if (reach > 60.0f) reach = 60.0f;
        LampLight& L = out[n++];
        L = LampLight{};
        for (int j = 0; j < 3; ++j)
        {
            L.pos[j] = h.pos[j] - cam[j];
            L.colour[j] = d.colour[j];
        }
        L.reach = reach;
        L.dist = sqrtf(L.pos[0] * L.pos[0] + L.pos[1] * L.pos[1] + L.pos[2] * L.pos[2]);
        L.kind = 0;
        L.fire = false;
        L.fill = false;
        L.spell = true;
        L.glowGain = d.glow * glowMul * fade;
        L.shineGain = d.surface * surfMul * fade;
    }
    if (g_cfg.spellabove.log && n > 0)
    {
        if (g_lastPoolLog <= 0.0 || now - g_lastPoolLog >= 2.0)
        {
            g_lastPoolLog = now;
            char byDef[200];
            int at = 0;
            for (int d = 0; d < kDefCount; ++d)
            {
                int c = 0;
                for (int i = 0; i < kPoolMax; ++i)
                    if (g_pool[i].used && g_pool[i].def == d && now - g_pool[i].seen <= kFadeOut)
                        ++c;
                if (!c)
                    continue;
                if (at > 0 && at < static_cast<int>(sizeof(byDef)) - 2)
                    byDef[at++] = ' ';
                if (at < static_cast<int>(sizeof(byDef)) - 24)
                    at += snprintf(byDef + at, sizeof(byDef) - at, "%s %d", kDefs[d].name, c);
            }
            byDef[at < static_cast<int>(sizeof(byDef)) ? at : static_cast<int>(sizeof(byDef)) - 1] = 0;
            Log("spelllight: gathered %d spell light(s) into the lamp pass (%s; day %.0f%%)", n, byDef, dayF * 100.0f);
        }
    }
    return n;
}

void SpellLightReset()
{
    std::memset(g_sight, 0, sizeof(g_sight));
    g_nSight = 0;
    std::memset(g_pool, 0, sizeof(g_pool));
    g_lastLog = 0.0;
    std::memset(g_defLogged, 0, sizeof(g_defLogged));
    g_lastPoolLog = 0.0;
}
