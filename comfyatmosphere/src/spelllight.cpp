// spelllight: a glowing point light at a spell's orb. See spelllight.h.
//
// Baseline (2026-12-23, the owner's "eee" build): v17's spelllight with the comfySpellLight* controls
// (cvars.cpp), ported onto the 2026-12-26 573aa2b tree (spells.cpp / spellsOnTop and spellabove.cpp's
// spell layer kept as they are; noted from spellabove.cpp's CaptureDraw). On top of it, 2026-12-30
// (技能 3D 光照), named skills:
//   Shadow Bolt  the casting hand (Shadow_Precast_*_Hand: shockwave10 4-vertex quads drawn with a vertex
//                shader out of a 145-vertex buffer, and fire1a2 particles) and the flying bolt
//                (DeathCoil_Missile, 98 vertices) in 主色 #944DFF with a 核心高光 #D4B8FF light at the
//                same place;
//   Drain Life   the channeled beam (LifeDrain_Missile, 26 vertices; or a fixed-function ribbon) as lights
//                sampled along the segment between its two farthest vertices, in 主色 #5CFF6E.
// Every other spell keeps the v17 behaviour: the six families (wrath, fireball, frostbolt, arcane,
// shadow, lightning bolt) by geometry fingerprint, texture and vertex count.

#define CINTERFACE
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include <windows.h>
#include <d3d9.h>

#include "client.h"
#include "common.h"
#include "config.h"
#include "lampglow.h"
#include "lamps.h"
#include "spelllight.h"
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
    // coreCol / core: 核心高光, a second, tighter light at the same place, paler than the 主色 so the halo's
    // centre is brighter (named skills only; 2026-12-30).
    struct LightDef
    {
        float colour[3];
        float glow;
        float surface;
        float reach;
        const char* name;
        float coreCol[3];
        bool  core;
    };

    enum { kDefWrath = 0, kDefFire, kDefFrost, kDefArcane, kDefShadow, kDefLightning, kDefDrain, kDefCount };

    const LightDef kDefs[kDefCount] = {
        // Wrath: lightningball_green (Druid, spell 5176.., precast hand + missile, both 116 vertices).
        { { 0.60f, 1.00f, 0.42f }, 0.16f, 3.60f, 24.0f, "wrath", { 0.60f, 1.00f, 0.42f }, false },
        // Fireball / Pyroblast / Soul Fire: molten rock and red ribbon of the fire missiles.
        { { 1.00f, 0.45f, 0.12f }, 0.16f, 3.60f, 24.0f, "fireball", { 1.00f, 0.45f, 0.12f }, false },
        // Frostbolt: ice3b_b of the missile, snowflake3 of the casting hands.
        { { 0.45f, 0.72f, 1.00f }, 0.16f, 3.60f, 24.0f, "frostbolt", { 0.45f, 0.72f, 1.00f }, false },
        // Arcane Missiles: purple_glow of the missiles, cyan_glow3 of the hands (the owner asked for the
        // missiles' purple on the hands too).
        { { 0.75f, 0.42f, 1.00f }, 0.16f, 3.60f, 24.0f, "arcane", { 0.75f, 0.42f, 1.00f }, false },
        // Shadow Bolt / Death Coil: 主色 #944DFF (148, 77, 255) 深紫（幽紫）, 核心高光 #D4B8FF (212, 184, 255)
        // 淡紫（浅紫罗兰）. The bolt (DeathCoil_Missile, 98 vertices) and the casting hand (fire1a2
        // particles; shockwave10 4-vertex quads) both use it.
        { { 0.580f, 0.302f, 1.000f }, 0.16f, 3.60f, 24.0f, "shadow bolt", { 0.831f, 0.722f, 1.000f }, true },
        // Lightning Bolt: lightningball of the missile and both hands.
        { { 0.55f, 0.80f, 1.00f }, 0.16f, 3.60f, 24.0f, "lightning bolt", { 0.55f, 0.80f, 1.00f }, false },
        // Drain Life: 主色 #5CFF6E (92, 255, 110) 亮绿（荧光绿）, 核心高光 #D4FFD8 (212, 255, 216)
        // 淡绿（浅薄荷绿）. Channeled beam: sampled along its length (no core light: the samples overlap).
        { { 0.361f, 1.000f, 0.431f }, 0.16f, 3.60f, 24.0f, "drain life", { 0.831f, 1.000f, 0.847f }, false },
    };

    // ---------------------------------------------------------------------------------------------------
    // Named skills (2026-12-30, 技能 3D 光照): only Shadow Bolt and Drain Life are listed; every other
    // draw goes through v17's tables below exactly as before.
    // Client resources (spelltex.cpp indices; see the DBC/M2 survey in 技能3D光照方案.md):
    //   Shadow Bolt hand    Shadow_Precast_*_Hand: a particle-only model whose glow the client draws with a
    //                       VERTEX SHADER: 4-vertex quads of shockwave10 (332) out of a 145-vertex buffer
    //                       (the owner's log: "tex shockwave10 (332), verts 145 (draw 4)"). Its fire1a2
    //                       (182) emitter is drawn fixed-function and lights the hand through v17's
    //                       particle table already.
    //   Shadow Bolt missile DeathCoil_Missile.mdx (98 vertices): purple_glow2 352, skull 95, gradient64ba
    //                       48, purple_glow 203, blue_glow2 200 (the owner's log: 98 vertices, draws 12/82/4).
    //   Drain Life beam     LifeDrain_Missile.mdx (26 vertices): ribbonne1 228, acidsplash1 190, clouds8x8 363.
    constexpr int kShadowHandModelTex = 332;     // shockwave10
    constexpr int kDrainBeamTex[3] = { 190, 228, 363 };   // acidsplash1, ribbonne1, clouds8x8
    constexpr int kShadowMissileTex[5] = { 48, 95, 200, 203, 352 };

    bool IsDrainBeamTex(int ti)
    {
        return ti == kDrainBeamTex[0] || ti == kDrainBeamTex[1] || ti == kDrainBeamTex[2];
    }

    bool IsShadowMissileTex(int ti)
    {
        return ti == kShadowMissileTex[0] || ti == kShadowMissileTex[1] || ti == kShadowMissileTex[2] ||
               ti == kShadowMissileTex[3] || ti == kShadowMissileTex[4];
    }

    // Beams seen this frame (Drain Life), resolved in SpellLightGather into lights along the segment.
    constexpr int   kBeamMax = 8;         // the most beams in one frame
    constexpr int   kBeamSamples = 5;     // the most lights along one beam
    constexpr float kBeamGain = 0.55f;    // each sample's share of an orb's glow and surface light
    constexpr float kBeamMinLen = 1.5f;   // yards: a shorter segment is not a beam
    struct BeamSight
    {
        bool  clip;        // true: endpoints in clip space (a model); false: view space or world (a ribbon)
        bool  viewSpace;   // ribbon only: endpoints are in view space (identity world matrix)
        int   def;
        float a[4], b[4];
    };
    BeamSight g_beams[kBeamMax];
    int   g_nBeam = 0;
    int   g_beamLogs = 0;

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
    constexpr int kSightMax = 48;
    struct Sight
    {
        int   def;
        bool  clip;        // true: v[4] is clip-space from a model's bone and c2..c5; false: v[3] a position
        bool  viewSpace;   // particle/ribbon only: position is in view space (identity world matrix)
        bool  hand;        // Shadow Bolt's casting hand: anchor picked in SpellLightGather
        float gain;        // 1 for an orb, kBeamGain for a beam sample
        float v[4];
        float alt[3];      // hand only: the raw vertex centroid candidate (absolute world yards)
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
        float          gain;
        float          pos[3];   // absolute world yards
        double         born;
        double         seen;
    };
    Held   g_pool[kPoolMax] = {};
    double g_lastLog = 0.0;
    bool   g_defLogged[kDefCount] = {};   // v14: the first orb of each spell family is always logged
    double g_lastPoolLog = 0.0;
    int    g_handLogs = 0;
    int    g_handPosLogs = 0;

    // Log de-duplication: a signature logs once until SpellLightReset.
    constexpr int kSigMax = 192;
    unsigned long long g_sig[kSigMax];
    int g_nSig = 0;
    unsigned long long SigKey(int tag, int ti, unsigned a, unsigned b)
    {
        const unsigned vals[4] = { static_cast<unsigned>(tag), static_cast<unsigned>(ti), a, b };
        unsigned long long h = 0xcbf29ce484222325ULL;
        for (int i = 0; i < 4; ++i)
        {
            h ^= vals[i];
            h *= 0x100000001b3ULL;
        }
        return h;
    }
    bool SigFirst(unsigned long long key)
    {
        for (int i = 0; i < g_nSig; ++i)
            if (g_sig[i] == key)
                return false;
        if (g_nSig < kSigMax)
            g_sig[g_nSig++] = key;
        return true;
    }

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

    void AddSight(int def, bool clip, bool viewSpace, float gain, float a, float b, float c, float d)
    {
        if (g_nSight >= kSightMax)
            return;
        Sight& s = g_sight[g_nSight++];
        s.def = def;
        s.clip = clip;
        s.viewSpace = viewSpace;
        s.hand = false;
        s.gain = gain;
        s.v[0] = a;
        s.v[1] = b;
        s.v[2] = c;
        s.v[3] = d;
        s.alt[0] = s.alt[1] = s.alt[2] = 0.0f;
    }

    // Shadow Bolt's casting hand: the clip-space origin v[4] (through the model's own matrices) plus the raw
    // centroid alt[3] of the draw's vertices. Which one is the hand is decided in SpellLightGather, where
    // the camera and the player's position are known.
    void AddSightHand(int def, const float clip[4], const float alt[3])
    {
        if (g_nSight >= kSightMax)
            return;
        AddSight(def, true, false, 1.0f, clip[0], clip[1], clip[2], clip[3]);
        Sight& s = g_sight[g_nSight - 1];
        s.hand = true;
        s.alt[0] = alt[0];
        s.alt[1] = alt[1];
        s.alt[2] = alt[2];
    }

    // The two ends of a beam segment, kept in clip space (a stretched model) or view/world space (a ribbon)
    // until SpellLightGather knows the camera.
    void AddBeam(bool clip, bool viewSpace, int def, const float a[4], const float b[4])
    {
        if (g_nBeam >= kBeamMax)
            return;
        BeamSight& s = g_beams[g_nBeam++];
        s.clip = clip;
        s.viewSpace = viewSpace;
        s.def = def;
        for (int j = 0; j < 4; ++j)
        {
            s.a[j] = a[j];
            s.b[j] = b[j];
        }
    }

    // Reads up to 'max' vertex positions (x, y, z; stride apart) of a draw's captured vertices. Returns how
    // many were read (0 when there are none).
    int ReadVerts(const void* vdata, unsigned count, unsigned stride, int max, float (*out)[3])
    {
        if (!vdata || !out || max <= 0 || stride < 12 || !count)
            return 0;
        const unsigned n = count > static_cast<unsigned>(max) ? static_cast<unsigned>(max) : count;
        const unsigned char* b = static_cast<const unsigned char*>(vdata);
        for (unsigned i = 0; i < n; ++i)
        {
            const float* v = reinterpret_cast<const float*>(b + static_cast<size_t>(i) * stride);
            out[i][0] = v[0];
            out[i][1] = v[1];
            out[i][2] = v[2];
        }
        return static_cast<int>(n);
    }

    // The model origin in clip space: first bone's translation (c31.w, c32.w, c33.w) through c2..c5.
    // As in shadow.cpp's FromRegisters (m[row][col] = c[col*4+row]), each register holds a COLUMN of the
    // row-vector matrix: oPos.x = dot(c2, r0), so clip[j] = dot(bone, register c(2+j)).
    bool ClipOrigin(const float* vsConsts, float clip[4])
    {
        const float b[4] = { vsConsts[31 * 4 + 3], vsConsts[32 * 4 + 3], vsConsts[33 * 4 + 3], 1.0f };
        for (int j = 0; j < 4; ++j)
        {
            const float* reg = vsConsts + (2 + j) * 4;
            clip[j] = b[0] * reg[0] + b[1] * reg[1] + b[2] * reg[2] + reg[3];
        }
        return std::isfinite(clip[0]) && std::isfinite(clip[1]) && std::isfinite(clip[2]) && std::isfinite(clip[3]);
    }

    // The farthest pair of points in NDC (3D), returned as their clip-space vectors (before the w divide).
    bool BeamEndsClip(const float (*clip)[4], int n, float outA[4], float outB[4])
    {
        float ndc[96][3];
        int map[96];
        int ok = 0;
        for (int i = 0; i < n && ok < 96; ++i)
        {
            if (!(clip[i][3] > 1e-4f))
                continue;
            for (int j = 0; j < 3; ++j)
                ndc[ok][j] = clip[i][j] / clip[i][3];
            map[ok++] = i;
        }
        if (ok < 2)
            return false;
        float best = -1.0f;
        int bi = 0, bj = 1;
        for (int i = 0; i < ok; ++i)
            for (int j = i + 1; j < ok; ++j)
            {
                const float dx = ndc[i][0] - ndc[j][0], dy = ndc[i][1] - ndc[j][1], dz = ndc[i][2] - ndc[j][2];
                const float d2 = dx * dx + dy * dy + dz * dz;
                if (d2 > best)
                {
                    best = d2;
                    bi = i;
                    bj = j;
                }
            }
        for (int j = 0; j < 4; ++j)
        {
            outA[j] = clip[map[bi]][j];
            outB[j] = clip[map[bj]][j];
        }
        return true;
    }

    // A beam drawn as a model (vertex shader): the draw's vertices through bone 0 (c31..c33, the matrix
    // the client stretches along the beam) and c2..c5 give the clip-space ends.
    bool NoteModelBeam(const float* vsConsts, const void* vdata, unsigned vcount, unsigned vstride, int def)
    {
        float p[96][3];
        const int n = ReadVerts(vdata, vcount, vstride, 96, p);
        if (n < 2)
            return false;
        float clip[96][4];
        for (int i = 0; i < n; ++i)
        {
            float q[3];
            for (int j = 0; j < 3; ++j)
                q[j] = p[i][0] * vsConsts[31 * 4 + j] + p[i][1] * vsConsts[32 * 4 + j] +
                       p[i][2] * vsConsts[33 * 4 + j] + vsConsts[(31 + j) * 4 + 3];
            for (int k = 0; k < 4; ++k)
            {
                const float* reg = vsConsts + (2 + k) * 4;
                clip[i][k] = q[0] * reg[0] + q[1] * reg[1] + q[2] * reg[2] + reg[3];
            }
        }
        float a[4], b[4];
        if (!BeamEndsClip(clip, n, a, b))
            return false;
        AddBeam(true, false, def, a, b);
        return true;
    }

    // A beam drawn fixed-function (a ribbon): the farthest pair of its vertices in view space (identity
    // world) or camera-relative world, like v17's particle centroid.
    bool NoteBeamFF(int texIndex, const void* verts, unsigned count, unsigned stride, const D3DMATRIX& world)
    {
        float p[96][3];
        const int n = ReadVerts(verts, count, stride, 96, p);
        if (n < 2)
            return false;
        const bool ident = WorldMatrixIdentity(world);
        float pv[96][3];
        for (int i = 0; i < n; ++i)
        {
            if (ident)
            {
                pv[i][0] = p[i][0];
                pv[i][1] = p[i][1];
                pv[i][2] = p[i][2];
            }
            else
            {
                for (int j = 0; j < 3; ++j)
                    pv[i][j] = p[i][0] * world.m[0][j] + p[i][1] * world.m[1][j] + p[i][2] * world.m[2][j] +
                               world.m[3][j];
            }
        }
        float best = -1.0f;
        int bi = 0, bj = 1;
        for (int i = 0; i < n; ++i)
            for (int j = i + 1; j < n; ++j)
            {
                const float dx = pv[i][0] - pv[j][0], dy = pv[i][1] - pv[j][1], dz = pv[i][2] - pv[j][2];
                const float d2 = dx * dx + dy * dy + dz * dz;
                if (d2 > best)
                {
                    best = d2;
                    bi = i;
                    bj = j;
                }
            }
        if (!(best >= kBeamMinLen * kBeamMinLen))
            return false;
        const float a[4] = { pv[bi][0], pv[bi][1], pv[bi][2], 0.0f };
        const float b[4] = { pv[bj][0], pv[bj][1], pv[bj][2], 0.0f };
        AddBeam(false, ident, kDefDrain, a, b);
        if (g_cfg.spellabove.log && SigFirst(SigKey(9, texIndex, n, 0)))
        {
            Log("spelllight: beam (ff) tex %s (%d), %d verts, %.1f yd, colour (%.2f %.2f %.2f) [Drain Life]",
                SpellTexName(texIndex), texIndex, n, sqrtf(best), kDefs[kDefDrain].colour[0],
                kDefs[kDefDrain].colour[1], kDefs[kDefDrain].colour[2]);
        }
        return true;
    }
}

void SpellLightFrameBegin()
{
    g_nSight = 0;
    g_nBeam = 0;
}

bool SpellLightWantsVerts(int texIndex, unsigned verts, unsigned drawVerts, bool model)
{
    if (!model)
        return texIndex == kDrainBeamTex[0] || texIndex == kDrainBeamTex[1];
    if (IsDrainBeamTex(texIndex) && (verts == 26 || drawVerts == 26))
        return true;
    if (texIndex == kShadowHandModelTex && (verts == 145 || (drawVerts == 4 && verts != 4)))
        return true;
    return false;
}

void SpellLightNoteModel(int texIndex, unsigned verts, unsigned drawVerts, int geoDef, const float* vsConsts,
                         unsigned floats, const void* vdata, unsigned vcount, unsigned vstride)
{
    if (!g_cfg.master || !g_cfg.spellabove.enabled || !g_cfg.spellabove.light || !vsConsts)
        return;

    // --- Named skills first (2026-12-30, 技能 3D 光照) ------------------------------------------------
    // Drain Life's channel beam: lights sampled along the segment between the draw's farthest vertices. If
    // its vertices cannot be read, one orb at the model's bone origin keeps the skill glowing.
    if (IsDrainBeamTex(texIndex) && (verts == 26 || drawVerts == 26))
    {
        const bool beam = floats >= 34u * 4u && NoteModelBeam(vsConsts, vdata, vcount, vstride, kDefDrain);
        if (g_cfg.spellabove.log && SigFirst(SigKey(6, texIndex, verts, drawVerts)))
        {
            const LightDef& d = kDefs[kDefDrain];
            Log("spelllight: beam (model) tex %s (%d), %u verts (draw %u), %u read, colour (%.2f %.2f %.2f), %s"
                " [Drain Life]", SpellTexName(texIndex), texIndex, verts, drawVerts, beam ? vcount : 0u, d.colour[0],
                d.colour[1], d.colour[2], beam ? "sampled along it" : "one orb at its origin");
        }
        if (beam)
            return;
        if (floats >= 34u * 4u)
        {
            float clip[4];
            if (ClipOrigin(vsConsts, clip))
                AddSight(kDefDrain, true, false, 1.0f, clip[0], clip[1], clip[2], clip[3]);
        }
        return;
    }
    // Shadow Bolt's casting hand: the 4-vertex shockwave10 quads drawn with a vertex shader out of a shared
    // 145-vertex buffer (a 4-vertex buffer of its own is another model, not the hand). The draw's own
    // origin can come out far from the caster, so the vertex centroid and the player's own position are
    // passed on as candidates; the gather picks the plausible one.
    if (texIndex == kShadowHandModelTex && (verts == 145 || (drawVerts == 4 && verts != 4)))
    {
        if (floats < 34u * 4u)
            return;
        float clip[4];
        if (!ClipOrigin(vsConsts, clip))
            return;
        float alt[3] = { 0.0f, 0.0f, 0.0f };
        float p[32][3];
        const int nv = ReadVerts(vdata, vcount, vstride, 32, p);
        if (nv > 0)
        {
            for (int i = 0; i < nv; ++i)
                for (int j = 0; j < 3; ++j)
                    alt[j] += p[i][j];
            for (int j = 0; j < 3; ++j)
                alt[j] /= static_cast<float>(nv);
        }
        if (g_cfg.spellabove.log && g_handLogs < 6)
        {
            ++g_handLogs;
            Log("spelllight: draw skill: tex %s (%d), verts %u (draw %u), %d verts read, centroid (%.2f %.2f %.2f)"
                " [Shadow Bolt hand]", SpellTexName(texIndex), texIndex, verts, drawVerts, nv, alt[0], alt[1], alt[2]);
        }
        AddSightHand(kDefShadow, clip, alt);
        return;
    }
    // Shadow Bolt's flying bolt (DeathCoil_Missile): 98 vertices, its batches named by the bolt's textures.
    if (IsShadowMissileTex(texIndex) && (verts == 98 || drawVerts == 98))
    {
        if (floats < 34u * 4u)
            return;
        float clip[4];
        if (!ClipOrigin(vsConsts, clip))
            return;
        if (g_cfg.spellabove.log && SigFirst(SigKey(2, texIndex, verts, drawVerts)))
            Log("spelllight: draw skill: tex %s (%d), verts %u (draw %u) [Shadow Bolt missile]", SpellTexName(texIndex),
                texIndex, verts, drawVerts);
        AddSight(kDefShadow, true, false, 1.0f, clip[0], clip[1], clip[2], clip[3]);
        return;
    }

    // --- v17 behaviour ---------------------------------------------------------------------------------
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
    float clip[4];
    if (!ClipOrigin(vsConsts, clip))
        return;
    AddSight(def, true, false, 1.0f, clip[0], clip[1], clip[2], clip[3]);
}

void SpellLightNoteParticle(int texIndex, const void* verts, unsigned count, unsigned stride, const D3DMATRIX& world)
{
    if (!g_cfg.master || !g_cfg.spellabove.enabled || !g_cfg.spellabove.light || !verts || !count || stride < 12)
        return;
    // Drain Life's beam drawn fixed-function (a ribbon): its longest vertex span is the segment. Only the
    // ribbon textures (ribbonne1, acidsplash1); clouds8x8 is shared by many spells' cloud particles.
    if (texIndex == kDrainBeamTex[0] || texIndex == kDrainBeamTex[1])
    {
        if (NoteBeamFF(texIndex, verts, count, stride, world))
            return;
    }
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
    AddSight(def, false, ident, 1.0f, p[0], p[1], p[2], 0.0f);
}

int SpellLightGather(LampLight* out, int max, const float cam[3], const D3DMATRIX& invCamVP, const D3DMATRIX& invView)
{
    // Resolve this frame's sightings to absolute world positions, whatever the camera did.
    float resolved[kSightMax][3];
    int   resolvedDef[kSightMax];
    float resolvedGain[kSightMax];
    int   nr = 0;
    // The local player's chest: the anchor of last resort for Shadow Bolt's casting hand (the hand is at
    // the caster, and the caster of a player's spell is the player).
    float pp[3] = { 0.0f, 0.0f, 0.0f };
    const bool havePlayer = ClientPlayer(pp);
    if (havePlayer)
        pp[2] += 1.2f;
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
            float abs[3] = { rel[0] + cam[0], rel[1] + cam[1], rel[2] + cam[2] };
            if (!Finite3(abs))
                continue;
            // Shadow Bolt's casting hand: three candidates — the raw vertex centroid (right when the
            // client's quads are already in world yards), the draw's own matrix origin (right when the
            // shader's constants are the model's), and the player's chest. The centroid wins when it sits
            // at the player (within 5 yards); else the own origin when it is near the player (within 25
            // yards); else the player.
            if (s.hand && havePlayer)
            {
                auto dist = [](const float a[3], const float b[3]) {
                    const float x = a[0] - b[0], y = a[1] - b[1], z = a[2] - b[2];
                    return sqrtf(x * x + y * y + z * z);
                };
                const float dOwn = dist(abs, pp);
                const float dAlt = Finite3(s.alt) ? dist(s.alt, pp) : 1e9f;
                const char* chosen = "player";
                if (dAlt < 5.0f)
                {
                    abs[0] = s.alt[0]; abs[1] = s.alt[1]; abs[2] = s.alt[2];
                    chosen = "vertex centroid";
                }
                else if (dOwn < 25.0f)
                    chosen = "own origin";
                else
                {
                    abs[0] = pp[0]; abs[1] = pp[1]; abs[2] = pp[2];
                }
                if (g_cfg.spellabove.log && g_handPosLogs < 8)
                {
                    ++g_handPosLogs;
                    Log("spelllight: hand light at (%.2f %.2f %.2f) from %s (own origin %.1f yd, centroid %.1f yd "
                        "from the player)", abs[0], abs[1], abs[2], chosen, dOwn, dAlt < 1e8f ? dAlt : -1.0f);
                }
            }
            // One orb can be drawn as several geosets in the same frame: merge those of one spell.
            bool dup = false;
            for (int k = 0; k < nr && !dup; ++k)
            {
                if (resolvedDef[k] != s.def || std::fabs(resolvedGain[k] - s.gain) > 1e-4f)
                    continue;
                const float dx = resolved[k][0] - abs[0], dy = resolved[k][1] - abs[1], dz = resolved[k][2] - abs[2];
                if (dx * dx + dy * dy + dz * dz < kMerge2)
                    dup = true;
            }
            if (dup)
                continue;
            for (int j = 0; j < 3; ++j)
                resolved[nr][j] = abs[j];
            resolvedDef[nr] = s.def;
            resolvedGain[nr] = s.gain;
            ++nr;
        }
        // Beams (Drain Life): the two ends resolved to absolute world yards, then lights sampled along the
        // segment (2 to kBeamSamples, at least ~2.5 yards apart). The samples are sights of their own, with
        // a share of an orb's gain, and go through the same merge and pool as the orbs.
        for (int bi = 0; bi < g_nBeam && nr < kSightMax; ++bi)
        {
            const BeamSight& bs = g_beams[bi];
            float ea[3] = {}, eb[3] = {};
            bool ok = true;
            for (int e = 0; e < 2 && ok; ++e)
            {
                const float* v = e == 0 ? bs.a : bs.b;
                float rel[3];
                if (bs.clip)
                {
                    const float w = v[0] * invCamVP.m[0][3] + v[1] * invCamVP.m[1][3] + v[2] * invCamVP.m[2][3] +
                                    v[3] * invCamVP.m[3][3];
                    if (std::fabs(w) < 1e-6f)
                    {
                        ok = false;
                        break;
                    }
                    for (int j = 0; j < 3; ++j)
                        rel[j] = (v[0] * invCamVP.m[0][j] + v[1] * invCamVP.m[1][j] + v[2] * invCamVP.m[2][j] +
                                  v[3] * invCamVP.m[3][j]) / w;
                }
                else if (bs.viewSpace)
                {
                    for (int j = 0; j < 3; ++j)
                        rel[j] = v[0] * invView.m[0][j] + v[1] * invView.m[1][j] + v[2] * invView.m[2][j] +
                                 invView.m[3][j];
                }
                else
                {
                    rel[0] = v[0]; rel[1] = v[1]; rel[2] = v[2];
                }
                if (!Finite3(rel))
                {
                    ok = false;
                    break;
                }
                float* dst = e == 0 ? ea : eb;
                for (int j = 0; j < 3; ++j)
                    dst[j] = rel[j] + cam[j];
                if (!Finite3(dst))
                    ok = false;
            }
            if (!ok)
                continue;
            const float dx = eb[0] - ea[0], dy = eb[1] - ea[1], dz = eb[2] - ea[2];
            const float len = sqrtf(dx * dx + dy * dy + dz * dz);
            if (!(len >= kBeamMinLen) || len > 200.0f)
            {
                // The ends came out too close (the client did not stretch the model along the beam, or its
                // vertices could not be read): one orb light at the middle, so the skill still glows.
                const float mid[3] = { 0.5f * (ea[0] + eb[0]), 0.5f * (ea[1] + eb[1]), 0.5f * (ea[2] + eb[2]) };
                const float rel[3] = { mid[0] - cam[0], mid[1] - cam[1], mid[2] - cam[2] };
                const float d2 = rel[0] * rel[0] + rel[1] * rel[1] + rel[2] * rel[2];
                if (d2 >= 0.0025f && d2 <= 400.0f * 400.0f && nr < kSightMax)
                {
                    for (int j = 0; j < 3; ++j)
                        resolved[nr][j] = mid[j];
                    resolvedDef[nr] = bs.def;
                    resolvedGain[nr++] = 1.0f;
                    if (g_cfg.spellabove.log && g_beamLogs < 12)
                    {
                        ++g_beamLogs;
                        Log("spelllight: beam too short (%.2f yd): one orb at its middle instead [Drain Life]", len);
                    }
                }
                continue;
            }
            int samples = static_cast<int>(len / 2.5f) + 1;
            if (samples < 2) samples = 2;
            if (samples > kBeamSamples) samples = kBeamSamples;
            for (int si = 0; si < samples && nr < kSightMax; ++si)
            {
                const float t = static_cast<float>(si) / static_cast<float>(samples - 1);
                float abs[3], rel[3];
                for (int j = 0; j < 3; ++j)
                {
                    abs[j] = ea[j] + (eb[j] - ea[j]) * t;
                    rel[j] = abs[j] - cam[j];
                }
                const float d2 = rel[0] * rel[0] + rel[1] * rel[1] + rel[2] * rel[2];
                if (d2 < 0.0025f || d2 > 400.0f * 400.0f)
                    continue;
                bool dup = false;
                for (int k = 0; k < nr && !dup; ++k)
                {
                    if (resolvedDef[k] != bs.def || std::fabs(resolvedGain[k] - kBeamGain) > 1e-4f)
                        continue;
                    const float ddx = resolved[k][0] - abs[0], ddy = resolved[k][1] - abs[1], ddz = resolved[k][2] - abs[2];
                    if (ddx * ddx + ddy * ddy + ddz * ddz < kMerge2)
                        dup = true;
                }
                if (dup)
                    continue;
                for (int j = 0; j < 3; ++j)
                    resolved[nr][j] = abs[j];
                resolvedDef[nr] = bs.def;
                resolvedGain[nr++] = kBeamGain;
            }
        }
    }
    g_nSight = 0;
    g_nBeam = 0;

    const double now = Now();
    bool taken[kPoolMax] = {};
    for (int k = 0; k < nr; ++k)
    {
        int best = -1;
        float bd = kFollow2;
        for (int i = 0; i < kPoolMax; ++i)
        {
            if (!g_pool[i].used || taken[i] || g_pool[i].def != resolvedDef[k] ||
                std::fabs(g_pool[i].gain - resolvedGain[k]) > 1e-4f)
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
            h.gain = resolvedGain[k];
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
                h.gain = resolvedGain[k];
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
        const float fade = fadeIn * fadeOut * h.gain;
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
        // 核心高光 (named skills): a second, tighter light at the same place in the paler core colour, so the
        // halo's centre is brighter than its rim.
        if (d.core && n < max)
        {
            LampLight& C = out[n++];
            C = LampLight{};
            for (int j = 0; j < 3; ++j)
            {
                C.pos[j] = L.pos[j];
                C.colour[j] = d.coreCol[j];
            }
            C.reach = reach * 0.45f;
            if (C.reach < 0.25f) C.reach = 0.25f;
            C.dist = L.dist;
            C.kind = 0;
            C.fire = false;
            C.fill = false;
            C.spell = true;
            C.glowGain = d.glow * 0.55f * glowMul * fade;
            C.shineGain = d.surface * 0.35f * surfMul * fade;
        }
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
    std::memset(g_beams, 0, sizeof(g_beams));
    g_nBeam = 0;
    std::memset(g_pool, 0, sizeof(g_pool));
    g_lastLog = 0.0;
    std::memset(g_defLogged, 0, sizeof(g_defLogged));
    g_lastPoolLog = 0.0;
    g_handLogs = 0;
    g_handPosLogs = 0;
    g_beamLogs = 0;
    g_nSig = 0;
}
