// spelllight: 3D lights for spell effects (v2: Shadow Bolt, Drain Life).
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
// v2 (2026-12-31): v1 matched nothing in the owner's test, and said nothing about why. v2:
//   - adds [spelllight] log = 1: every additive draw is fingerprinted once (kind, vertex count, shader or not,
//     texture size/format and spelltex index, vertex buffer size/stride and spellgeo name, blend states) with
//     the reason it did not match, and a 30 s stats line (draws, matches, tex index calls/locks/fails/skips,
//     vertex buffer hashes, live lights, lights gathered).
//   - the additive gate no longer requires ZWRITE off (the client may write depth); it logs what it saw.
//   - geometry is hashed for every vertex buffer draw, shader or fixed-function, with the buffer's vertex
//     count and (when the draw starts at vertex 0) the draw's vertex count.
//   - a matched rule is logged before its vertices and camera are read, and a read failure is logged too.
//   - matched draws of one frame are combined: the hand / missile light sits at the mean centre of all of
//     them, the beam's ends are the farthest pair over the whole frame (so a ribbon drawn in pieces still
//     gives one beam).
//   - fixed-function particles drawn through DrawIndexedPrimitiveUP are read from vertex 0 (v1 offset the
//     vertices by the minimum index).
//
// v4 (2026-12-31): the v3 log showed that this client draws Shadow Bolt and Drain Life with its own HD
// textures and models, none of which is in spelltex/spellgeo (the baked tables come from the files, the live
// vertex data and the patch textures differ). The v3 draw log named them by their top-mip fingerprint:
//   Shadow Bolt  a 98-vertex skinned mesh (skull / purple_glow / blue_glow2 / runefrost), purple_glow2
//                ribbons (4..144 vertices), a 32x32 texture 0xFB45... on a 48-vertex mesh
//   Drain Life   a fixed-function ribbon (6..26 vertices) with a 256x64 texture 0x3AEF..., a 128x128 glow
//                0x20EE... at its ends
// so rules can now name a texture outside the table by its fingerprint hash (SpellTexFingerprint), and a
// rule with kRoleByPlayer is the casting hand while its centre is within kHandRadius yards of the player and
// the flying bolt once it is away (the same model serves both). The table-named rules stay for other clients.
// The 30 s stats line now tallies Shadow Bolt hand / missile and Drain Life beam.
//
// v5 (2026-12-31): the v4 test lit the bolt only at the instant it left the hand, lit a purple orb over a
// Feared target's head, and missed the casting hand and the Drain Life beam. The v4 log showed why:
//   - the client's ribbon renderer draws its vertices in VIEW space with an identity world matrix (the hand
//     swirl came out 80 yards up in the sky, the beam 75 yards past the player); v4 took those numbers for
//     world positions, so the hand light was never at the hand, the beam light was nowhere near the beam, and
//     the missile light (the mean of its draws) was dragged away by the misplaced swirl once the bolt left
//     the 3-yard hand radius. Fixed-function draws with an identity world matrix are now read in view space
//     too (LampViewToCamRel) and the reading whose nearest vertex is nearer to the player is kept.
//   - the 98-vertex skull model (skull / purple_glow / blue_glow2 / runefrost) is Fear's skull over the
//     feared target, not Shadow Bolt's bolt; those rules are gone. Shadow Bolt's bolt is the 48-vertex
//     0xFB45... model (kCore), and the trail puffs (purple_glow2 in world space) no longer move the missile
//     light off the bolt: the kCore draws fix its place when they are there.
//
// v6 (2026-12-31): the v5 test lit the Drain Life beam (too bright), kept the Fear fix, but the Shadow
// Bolt hand still did not glow during the cast and the bolt's light trailed behind the bolt. The v5 log
// and the client's own SpellVisual DBCs (Spell.dbc 686 -> SpellVisual 64 -> precast kit 114: the hand
// model Spells\Shadow_Precast_Low_Hand.m2, whose layers are Fire1A2.blp and Shockwave10.blp) showed why:
//   - the hand's model is drawn as two small fixed-function additive pieces with the shockwave10 texture
//     (4 and 8 vertices) for the whole cast. The shockwave10 rule demanded kAfterFire (a fire1a2 draw in the
//     last 0.5 s), and this client never draws fire1a2 (that layer is not additive), so the hand model
//     never matched. The purple_glow2 4-vertex swirl that did match is drawn only about 0.2 s per cast (the
//     release flash: 27 matches at 143 fps in the v5 log), which is why the hand was dark while casting.
//     kAfterFire is gone; the shockwave10 rule takes 4 and 8 vertices near the player.
//   - the bolt's trail is a purple_glow2 ribbon running from the caster to the bolt, so its mean centre sits
//     halfway down the trail and the missile light (whose kCore bolt draw is not in every frame) trailed
//     behind the bolt. A missile draw that is not the bolt itself now contributes its leading end, the
//     vertex farthest from the player, which is at the bolt.
//   - the Drain Life beam places up to 8 lights along its length and was far too bright: each beam light is
//     now a tenth of the hand / missile light (0.026 / 0.095 of the spell colour).
//
// v7 (2026-12-31): the v6 test lit the casting hand (the shockwave10 hand-model rule works) and the Drain
// Life beam brightness was right, but the hand and bolt lights were far too bright and the bolt's light
// still lagged behind the bolt, flickering at points along its trail. The v6 log showed why: the trail
// ribbons are 108..136 vertices long and only kMaxPts = 64 were read ("64 points read"), so the leading end
// of a trail draw (the vertex farthest from the player) was not the bolt but a point part-way down the
// trail; in frames where the bolt's own kCore draw was not matched the light jumped back to that point.
//   - kMaxPts is now 256: a whole trail ribbon is read, so its leading end is the bolt's own place, and
//     with or without the kCore draw the light sits on the bolt.
//   - the hand / missile light is now the same strength as one Drain Life beam light (0.026 / 0.095 of the
//     spell colour, core highlight 0.018 / 0.055): v6 still used 0.26 / 0.95, ten times too bright.
//   - the throttled match log now also prints where the light was put ("bolt" from the kCore draw, or
//     "trail end") and how many draws of the frame fed it, so the next log shows whether the bolt draw is
//     in every frame.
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
#include <unordered_map>
#include <unordered_set>
#include <vector>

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

    // Rule flags.
    constexpr unsigned kNearPlayer   = 1;   // the draw's centre must be within kHandRadius yards of the player
    constexpr unsigned kRoleByPlayer = 4;   // hand while its centre is near the player, missile once it is away
    constexpr unsigned kCore         = 8;   // the bolt itself: when one is drawn in a frame it fixes the missile light's place
    constexpr float    kHandRadius = 3.0f;

    // One recognition rule: a spell model by its geometry name (spellgeo.cpp), or a texture by its name
    // (spelltex.cpp), or a texture outside that table by its top-mip fingerprint hash (SpellTexFingerprint):
    // the owner's client draws its own HD spell textures, which are not in the table. Optionally only at a
    // vertex count (v0, or v0/v1: a draw or its vertex buffer) and, for a model, only from a vertex buffer of
    // vbv vertices (the client's 98-vertex missile is deathcoil_missile.m2's vertex count, but its vertex
    // data hashes differently from the table's).
    struct Rule
    {
        int          spell;
        int          role;
        const char*  geo;
        const char*  tex;
        unsigned long long hash;
        unsigned     v0, v1;
        unsigned     vbv;
        unsigned     flags;
        int          geoIdx = -2;   // resolved from the tables on first use: -2 unset, -1 absent
        int          texIdx = -2;
    };
    Rule kRules[] = {
        // --- Shadow Bolt ---
        // Other clients: the precast hand particles (dark texture fire1a2); the flying bolt.
        { 0, kHand,    nullptr, "fire1a2", 0ULL, 0, 0, 0, 0 },
        { 0, kMissile, "deathcoil_missile.m2", nullptr, 0ULL, 0, 0, 0, kCore },
        // This client (v5, read off the 2026-12-31 logs): the bolt's trail and the release swirl are
        // purple_glow2 ribbons (4..144 vertices, 2 a step; the swirl is drawn in view space at the player, the
        // trail in view space from the caster to the bolt), and the bolt itself is a 48-vertex model with a
        // 32x32 texture outside the table (fingerprint 0xFB45..., 16 vertices drawn). Near the player they
        // are the hand, away the bolt; the bolt's own draws (kCore) fix the missile light's place when they
        // are there, and a trail draw otherwise contributes its leading end (see below).
        // (The 98-vertex skull model drawn with skull / purple_glow / blue_glow2 / runefrost is NOT Shadow
        // Bolt: v4 matched it and lit a purple orb over a Feared target's head. It is Fear's skull.)
        { 0, kHand,    nullptr, "purple_glow2", 0ULL, 0, 0, 0, kRoleByPlayer },
        { 0, kHand,    nullptr, nullptr, 0xFB4560F306F62CA1ULL, 0, 0, 48, kRoleByPlayer | kCore },
        // This client's casting hand (v6): SpellVisual 64's precast kit attaches Spells\Shadow_Precast_Low_Hand.m2
        // to the caster's hand for the whole cast; the client draws its additive glow layer (Shockwave10.blp)
        // as 4- and 8-vertex fixed-function pieces at the hand. The model's other layer (Fire1A2.blp) is not
        // drawn additively here, so v4's "only after fire1a2" gate kept the hand dark all through the cast.
        { 0, kHand,    nullptr, "shockwave10", 0ULL, 4, 8, 0, kNearPlayer },
        // --- Drain Life ---
        // Other clients: the channel beam model, or its fixed-function ribbon (ribbonne1, any vertex count).
        { 1, kBeam,    "lifedrain_missile.m2", nullptr, 0ULL, 0, 0, 0, 0 },
        { 1, kBeam,    nullptr, "ribbonne1", 0ULL, 0, 0, 0, 0 },
        // This client: the beam is a fixed-function ribbon (2 vertices a step, 6..26 vertices, drawn in view
        // space) with a 256x64 texture outside the table (fingerprint 0x3AEF...), and a 128x128 glow
        // (fingerprint 0x20EE...) at its ends.
        { 1, kBeam,    nullptr, nullptr, 0x3AEF433097B394B8ULL, 0, 0, 0, 0 },
        { 1, kBeam,    nullptr, nullptr, 0x20EE1B0B3E52CB9DULL, 0, 0, 0, 0 },
    };
    constexpr int kRuleCount = static_cast<int>(sizeof(kRules) / sizeof(kRules[0]));
    bool g_tablesReady = false;
    bool g_ruleLogged[kRuleCount] = {};
    std::vector<unsigned> g_geoVerts;   // every vertex count the spellgeo table names, sorted

    bool GeoVertsKnown(unsigned v)
    {
        return v && std::binary_search(g_geoVerts.begin(), g_geoVerts.end(), v);
    }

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
        g_geoVerts.clear();
        for (int i = 0; i < ng; ++i)
            g_geoVerts.push_back(SpellGeoVerts(i));
        std::sort(g_geoVerts.begin(), g_geoVerts.end());
        g_geoVerts.erase(std::unique(g_geoVerts.begin(), g_geoVerts.end()), g_geoVerts.end());
    }

    // --- the live lights ----------------------------------------------------------------------------
    constexpr int    kMaxSlots = 16;
    constexpr double kFadeOut  = 0.20;   // seconds a light lingers after its last draw
    constexpr double kFadeIn   = 0.06;   // seconds to come up to full strength
    constexpr int    kMaxPts   = 256;    // vertices read from a matched draw (a trail ribbon is 108..136 long)
    constexpr int    kBeamPts  = 8;      // the most lights along one beam
    constexpr float  kBeamStep = 2.8f;   // yards between them

    struct Live
    {
        bool     used  = false;
        int      spell = 0;
        int      role  = kHand;
        bool     beam  = false;
        float    pos[3] = {};            // absolute world (hand, missile): this frame's mean centre
        float    a[3] = {}, b[3] = {};   // absolute world: the beam's two ends (this frame's farthest pair)
        double   born = 0.0, seen = 0.0;
        // this frame's accumulation
        unsigned frame = 0;
        float    sx = 0.0f, sy = 0.0f, sz = 0.0f;   // hand / missile: sum of the draws' centres
        int      sn = 0;
        float    csx = 0.0f, csy = 0.0f, csz = 0.0f;   // missile: the kCore draws' centres only
        int      csn = 0;
        float    fa[3] = {}, fb[3] = {};            // beam: the farthest pair so far this frame
        float    fbest = -1.0f;
    };
    Live g_live[kMaxSlots];
    unsigned g_frameNo = 0;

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

    bool NearIdentity(const D3DMATRIX& m)
    {
        for (int r = 0; r < 4; ++r)
            for (int c = 0; c < 4; ++c)
            {
                const float want = r == c ? 1.0f : 0.0f;
                if (fabsf(m.m[r][c] - want) > 1e-4f)
                    return false;
            }
        return true;
    }

    // --- diagnostics (v2) ---------------------------------------------------------------------------
    unsigned g_nAdd = 0;                 // additive draws that passed the gate
    unsigned g_nGate = 0;                // draws seen at all (non-zero vertex count)
    unsigned g_nTexNeg1 = 0, g_nTexNeg2 = 0, g_nNoTex = 0;
    unsigned g_nVbHash = 0, g_nGeoFound = 0;
    unsigned g_nMatched = 0;
    unsigned g_nRole[kSpellCount][3] = {};
    unsigned g_nPtsFail = 0, g_nCamFail = 0, g_nNearFail = 0, g_nNoSlot = 0;
    unsigned g_nGathered = 0;
    unsigned g_diagLogged = 0;
    unsigned g_diagWin = 0;                        // lines written in this 30 s window
    std::unordered_set<unsigned long long> g_diagSeen;   // signatures logged once this session

    // One line per distinct draw signature per session (the texture by its top-mip hash, so the same texture
    // is the same line across sessions), at most 400 lines per 30 s window. A signature the budget turned
    // away is not marked seen and is logged in a later window.
    void DiagDraw(const char* kind, UINT nv, bool vs, bool up, UINT vbVerts, UINT stride, int geo,
                  IDirect3DBaseTexture9* tex, UINT tw, UINT th, unsigned fmt, int ti, DWORD blend, DWORD src,
                  DWORD dst, DWORD zw, const char* verdict)
    {
        if (!g_cfg.spelllight.log || g_diagWin >= 400)
            return;
        const unsigned long long hash = tex ? SpellTexFingerprint(tex) : 0ULL;
        unsigned long long k = 1469598103934665603ULL;
        auto mix = [&](unsigned long long v) { k ^= v; k *= 1099511628211ULL; };
        mix(hash); mix(ti >= 0 ? static_cast<unsigned long long>(ti) : ti == -1 ? 1000001ULL : 1000002ULL);
        mix(nv); mix(vbVerts); mix(static_cast<unsigned long long>(geo + 2));
        mix(vs ? 1 : 0); mix(up ? 1 : 0); mix(tw); mix(th); mix(fmt); mix(blend); mix(src); mix(dst); mix(zw);
        if (!g_diagSeen.insert(k).second)
            return;
        if (g_diagSeen.size() > 12000)
            g_diagSeen.clear();
        ++g_diagLogged;
        ++g_diagWin;
        Log("spelllight: draw %s nv=%u %s%s vb=%u stride=%u geo=%s tex %ux%u fmt=%u hash=0x%016llX spelltex=%d(%s) "
            "blend=%u src=%u dst=%u zw=%u -> %s",
            kind, nv, vs ? "shader" : "fixed", up ? " UP" : "", vbVerts, stride,
            geo >= 0 ? SpellGeoName(geo) : "-", tw, th, fmt, hash, ti,
            ti >= 0 ? SpellTexName(ti) : ti == -1 ? "not in table" : "deferred", blend, src, dst, zw, verdict);
    }
}

void SpellLightNoteDraw(IDirect3DDevice9* dev, bool indexed, UINT first, UINT nv, const void* up, UINT upStride)
{
    if (!dev || !g_cfg.master || !g_cfg.spelllight.enabled || !nv)
        return;
    ++g_nGate;
    auto* d = dev->lpVtbl;

    // Additive draws: blend on, ADD, destination ONE. Depth writes are allowed (logged, not filtered):
    // v1 dropped every draw that wrote depth.
    DWORD blend = 0, dst = 0, op = D3DBLENDOP_ADD, zw = 1, src = 0;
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
    d->GetRenderState(dev, D3DRS_SRCBLEND, &src);
    ++g_nAdd;

    ResolveTables();
    const double now = Now();

    // Fixed-function UP draws start at vertex 0 of the array the client handed us (v1 offset them by the
    // minimum index, which is an index into that array, not a vertex offset).
    if (up)
        first = 0;

    // The draw's texture (spelltex.cpp's table).
    IDirect3DBaseTexture9* tex = nullptr;
    if (FAILED(d->GetTexture(dev, 0, &tex)))
        tex = nullptr;
    const int ti = tex ? SpellTexIndex(tex) : -1;
    UINT tw = 0, th = 0;
    unsigned fmt = 0;
    if (tex)
    {
        if (tex->lpVtbl->GetType(tex) == D3DRTYPE_TEXTURE)
        {
            D3DSURFACE_DESC td = {};
            auto* t2 = reinterpret_cast<IDirect3DTexture9*>(tex);
            if (SUCCEEDED(t2->lpVtbl->GetLevelDesc(t2, 0, &td)))
                tw = td.Width, th = td.Height, fmt = static_cast<unsigned>(td.Format);
        }
        else
            ++g_nNoTex;
    }
    if (!tex)
        ++g_nNoTex;
    else if (ti == -1)
        ++g_nTexNeg1;
    else if (ti == -2)
        ++g_nTexNeg2;

    // The draw's vertex shader and, for a draw from a vertex buffer, its geometry (spellgeo.cpp's table).
    IDirect3DVertexShader9* vs = nullptr;
    if (FAILED(d->GetVertexShader(dev, &vs)))
        vs = nullptr;
    int geo = -1;
    unsigned vbVerts = 0, vbStride = 0;
    // Geometry (spellgeo.cpp's table) is only a model's own vertex array: shader draws from a vertex buffer,
    // and only when the vertex count is one the table names (a Lock of the buffer is a GPU readback, and the
    // login scene's fixed-function glows and models share buffers with every count there is: v2 locked them
    // every draw and ran at 1-2 fps).
    if (vs && !up)
    {
        IDirect3DVertexBuffer9* vb = nullptr;
        UINT off = 0, stride = 0;
        if (SUCCEEDED(d->GetStreamSource(dev, 0, &vb, &off, &stride)) && vb)
        {
            D3DVERTEXBUFFER_DESC vd = {};
            if (stride >= 12 && SUCCEEDED(vb->lpVtbl->GetDesc(vb, &vd)))
            {
                vbVerts = vd.Size / stride;
                vbStride = stride;
                if (GeoVertsKnown(vbVerts))
                {
                    geo = SpellAboveGeoOfVB(vb, vbVerts, stride);
                    ++g_nVbHash;
                }
                // A buffer larger than the model: the draw's own vertices, when it starts at vertex 0.
                if (geo < 0 && first == 0 && nv != vbVerts && nv < vbVerts && GeoVertsKnown(nv))
                {
                    geo = SpellAboveGeoOfVB(vb, nv, stride);
                    ++g_nVbHash;
                }
            }
            vb->lpVtbl->Release(vb);
        }
    }
    if (geo >= 0)
        ++g_nGeoFound;

    // Which rules fit this draw. A texture outside the spelltex table is identified by its top-mip
    // fingerprint (SpellTexIndex has just read it, so the fingerprint is already cached).
    const unsigned long long fp = (tex && ti < 0) ? SpellTexFingerprint(tex) : 0ULL;
    int cand[kRuleCount];
    int nc = 0;
    for (int r = 0; r < kRuleCount; ++r)
    {
        const Rule& R = kRules[r];
        bool hit = false;
        if (R.geoIdx >= 0 && geo == R.geoIdx)
            hit = true;
        if (!hit && R.hash && fp == R.hash)
            hit = true;
        if (!hit && R.texIdx >= 0 && ti == R.texIdx)
        {
            if (!R.v0)
                hit = true;
            else
            {
                auto countOk = [&](unsigned v) { return v && (v == R.v0 || (R.v1 && v == R.v1)); };
                hit = countOk(nv) || countOk(vbVerts);
            }
        }
        if (hit && R.vbv && vbVerts != R.vbv)
            hit = false;
        if (!hit)
            continue;
        cand[nc++] = r;
    }
    if (nc == 0)
    {
        DiagDraw(indexed ? (up ? "DrawIndexedUP" : "DrawIndexed") : (up ? "DrawUP" : "Draw"), nv, vs != nullptr,
                 up != nullptr, vbVerts, vbStride, geo, tex, tw, th, fmt, ti, blend, src, dst, zw, "no rule");
        if (tex)
            tex->lpVtbl->Release(tex);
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
    if (!ok || np <= 0)
    {
        ++g_nPtsFail;
        DiagDraw(indexed ? (up ? "DrawIndexedUP" : "DrawIndexed") : (up ? "DrawUP" : "Draw"), nv, hadVs,
                 up != nullptr, vbVerts, vbStride, geo, tex, tw, th, fmt, ti, blend, src, dst, zw,
                 "MATCH but LampDrawPoints read no vertex");
        if (vs)
            vs->lpVtbl->Release(vs);
        if (tex)
            tex->lpVtbl->Release(tex);
        return;
    }

    // The camera and the player: needed to place fixed-function draws and to pick their role.
    float cam[3];
    const bool haveCam = ClientCamera(cam);
    float player[3];
    const bool havePlayer = ClientPlayer(player, nullptr);

    // Fixed-function draws with an identity world matrix may be in view space: the client's ribbon renderer
    // builds its vertices in camera space (the Shadow Bolt hand swirl, the Drain Life beam), while its
    // particle quads are in camera-relative world space. Try the view-space reading and keep it when its
    // nearest vertex is nearer to the player than the world-space reading's (a spell effect starts at its
    // caster). v4 took the view-space numbers for world positions: the hand swirl landed 80 yards up in the
    // sky, the beam 75 yards past the player, and the missile light (their mean) vanished after launch.
    bool viewSpace = false;
    if (!hadVs && NearIdentity(world) && haveCam && havePlayer)
    {
        float vp[kMaxPts * 3];
        bool okv = true;
        for (int i = 0; i < np && okv; ++i)
        {
            float o[3];
            okv = LampViewToCamRel(&pts[i * 3], o);
            if (okv)
            {
                vp[i * 3] = o[0];
                vp[i * 3 + 1] = o[1];
                vp[i * 3 + 2] = o[2];
            }
        }
        if (okv)
        {
            auto nearest = [&](const float* p) -> float
            {
                float best = 1e30f;
                for (int i = 0; i < np; ++i)
                {
                    const float dx = p[i * 3] + cam[0] - player[0], dy = p[i * 3 + 1] + cam[1] - player[1],
                                dz = p[i * 3 + 2] + cam[2] - player[2];
                    const float d2 = dx * dx + dy * dy + dz * dz;
                    if (d2 < best)
                        best = d2;
                }
                return best;
            };
            if (nearest(vp) < nearest(pts))
            {
                memcpy(pts, vp, sizeof(float) * 3 * np);
                viewSpace = true;
            }
        }
    }

    // The draw's own centre (camera-relative).
    float cx = 0.0f, cy = 0.0f, cz = 0.0f;
    for (int i = 0; i < np; ++i)
    {
        cx += pts[i * 3];
        cy += pts[i * 3 + 1];
        cz += pts[i * 3 + 2];
    }
    cx /= static_cast<float>(np);
    cy /= static_cast<float>(np);
    cz /= static_cast<float>(np);

    float distPlayer = -1.0f;
    if (haveCam && havePlayer)
    {
        const float dx = cx + cam[0] - player[0], dy = cy + cam[1] - player[1], dz = cz + cam[2] - player[2];
        distPlayer = sqrtf(dx * dx + dy * dy + dz * dz);
    }
    const bool nearby = distPlayer >= 0.0f && distPlayer <= kHandRadius;

    // Pick the first candidate whose flags pass.
    int rule = -1;
    for (int i = 0; i < nc; ++i)
    {
        const Rule& R = kRules[cand[i]];
        if (R.flags & kNearPlayer)
        {
            if (!nearby)
            {
                if (distPlayer >= 0.0f)
                    ++g_nNearFail;
                continue;
            }
        }
        rule = cand[i];
        break;
    }
    if (rule < 0)
    {
        DiagDraw(indexed ? (up ? "DrawIndexedUP" : "DrawIndexed") : (up ? "DrawUP" : "Draw"), nv, hadVs,
                 up != nullptr, vbVerts, vbStride, geo, tex, tw, th, fmt, ti, blend, src, dst, zw,
                 "rule candidate rejected by its flags (not near the player)");
        if (vs)
            vs->lpVtbl->Release(vs);
        if (tex)
            tex->lpVtbl->Release(tex);
        return;
    }
    if (vs)
        vs->lpVtbl->Release(vs);
    if (tex)
        tex->lpVtbl->Release(tex);

    const Rule& R = kRules[rule];
    const int role = ((R.flags & kRoleByPlayer) && !nearby) ? kMissile : R.role;
    const SpellDef& S = kSpells[R.spell];
    const char* roleName = role == kHand ? "hand" : role == kMissile ? "missile" : "beam";
    ++g_nMatched;
    ++g_nRole[R.spell][role];
    if (!g_ruleLogged[rule])
    {
        g_ruleLogged[rule] = true;
        Log("spelllight: %s %s matched by %s (geo %s, tex %s, hash 0x%016llX): %u verts, %d points read, %s draw%s, "
            "%.1f yd from the player",
            S.name, roleName, R.geoIdx >= 0 && geo == R.geoIdx ? "model" : R.hash ? "texture fingerprint" : "texture",
            geo >= 0 ? SpellGeoName(geo) : "-", ti >= 0 ? SpellTexName(ti) : "-", fp, nv, np,
            hadVs ? "shader" : "fixed-function", viewSpace ? " (view space)" : "", distPlayer);
    }
    else if (g_cfg.spelllight.log)
    {
        static double lastLog = 0.0;
        if (now - lastLog > 0.5)
        {
            lastLog = now;
            Log("spelllight: %s %s: %u verts, %d points read, centre camera-relative (%.1f %.1f %.1f), %.1f yd from the player%s",
                S.name, roleName, nv, np, cx, cy, cz, distPlayer, viewSpace ? " (view space)" : "");
        }
    }
    if (!haveCam)
    {
        ++g_nCamFail;
        Log("spelllight: %s %s matched, but the camera could not be read: no light placed", S.name, roleName);
        return;
    }

    Live* L = SlotOf(R.spell, role);
    if (!L)
    {
        ++g_nNoSlot;
        return;
    }
    if (L->seen <= 0.0 || now - L->seen >= kFadeOut)
        L->born = now;   // a new cast after the last one faded
    L->seen = now;
    if (L->frame != g_frameNo)
    {
        L->frame = g_frameNo;
        L->sx = L->sy = L->sz = 0.0f;
        L->sn = 0;
        L->csx = L->csy = L->csz = 0.0f;
        L->csn = 0;
        L->fbest = -1.0f;
    }

    if (role == kBeam)
    {
        // This draw's two farthest vertices; the beam is the farthest pair over the whole frame.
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
        if (best > L->fbest)
        {
            L->fbest = best;
            for (int c = 0; c < 3; ++c)
            {
                L->fa[c] = pts[ia * 3 + c] + cam[c];
                L->fb[c] = pts[ib * 3 + c] + cam[c];
            }
        }
        for (int c = 0; c < 3; ++c)
        {
            L->a[c] = L->fa[c];
            L->b[c] = L->fb[c];
        }
        L->beam = true;
    }
    else
    {
        // The draw's place in the world. A hand is many small pieces: the mean centre of every matched draw
        // of the frame. A missile's trail ribbon runs from the caster to the bolt, so its mean centre sits
        // halfway down the trail: v5 put the light there and it trailed behind the bolt. A missile draw that
        // is not the bolt itself (no kCore) therefore contributes its leading end, the vertex farthest from
        // the player, which is at the bolt. The bolt's own draws (kCore) win over the trail when there are
        // any.
        float wx = cx + cam[0], wy = cy + cam[1], wz = cz + cam[2];
        if (role == kMissile && !(R.flags & kCore) && havePlayer)
        {
            int lead = 0;
            float best = -1.0f;
            for (int i = 0; i < np; ++i)
            {
                const float dx = pts[i * 3] + cam[0] - player[0], dy = pts[i * 3 + 1] + cam[1] - player[1],
                            dz = pts[i * 3 + 2] + cam[2] - player[2];
                const float d2 = dx * dx + dy * dy + dz * dz;
                if (d2 > best) { best = d2; lead = i; }
            }
            wx = pts[lead * 3] + cam[0];
            wy = pts[lead * 3 + 1] + cam[1];
            wz = pts[lead * 3 + 2] + cam[2];
        }
        L->sx += wx;
        L->sy += wy;
        L->sz += wz;
        ++L->sn;
        if (R.flags & kCore)
        {
            L->csx += cx + cam[0];
            L->csy += cy + cam[1];
            L->csz += cz + cam[2];
            ++L->csn;
        }
        const float* px = L->csn > 0 ? &L->csx : &L->sx;
        const float* py = L->csn > 0 ? &L->csy : &L->sy;
        const float* pz = L->csn > 0 ? &L->csz : &L->sz;
        const float pn = static_cast<float>(L->csn > 0 ? L->csn : L->sn);
        L->pos[0] = *px / pn;
        L->pos[1] = *py / pn;
        L->pos[2] = *pz / pn;
        L->beam = false;
        if (g_cfg.spelllight.log)
        {
            static double lastPosLog = 0.0;
            if (now - lastPosLog > 0.5)
            {
                lastPosLog = now;
                float dp = -1.0f;
                if (havePlayer)
                {
                    const float dx = L->pos[0] - player[0], dy = L->pos[1] - player[1], dz = L->pos[2] - player[2];
                    dp = sqrtf(dx * dx + dy * dy + dz * dz);
                }
                Log("spelllight: %s %s light placed by %s: %d draws this frame (%d core), %.1f yd from the player",
                    S.name, roleName, L->csn > 0 ? "the bolt draw" : "the trail's leading end", L->sn, L->csn, dp);
            }
        }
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
                // A tenth of the hand / missile light: a beam places up to kBeamPts lights along its length
                // and their glows add up (v5 test: the beam was far too bright).
                col[c] = S.main[c] * 0.026f * f;
                scol[c] = S.main[c] * 0.095f * surf * f;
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
            // The hand / missile light is the same strength as one Drain Life beam light: 0.026 / 0.095 of the
            // spell colour (v6 used 0.26 / 0.95 and the owner's v6 test found it ten times too bright).
            float col[3], scol[3];
            for (int c = 0; c < 3; ++c)
            {
                col[c] = S.main[c] * 0.026f * f;
                scol[c] = S.main[c] * 0.095f * surf * f;
            }
            const float baseReach = L.role == kHand ? 3.0f : 3.4f;
            if (!add(L.pos, col, scol, baseReach))
                continue;
            for (int c = 0; c < 3; ++c)
            {
                col[c] = S.core[c] * 0.018f * f;
                scol[c] = S.core[c] * 0.055f * surf * f;
            }
            add(L.pos, col, scol, 1.3f);
        }
    }
    g_nGathered += static_cast<unsigned>(n);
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
    ++g_frameNo;
    const double now = Now();
    for (Live& L : g_live)
        if (L.used && now - L.seen >= kFadeOut + 0.3)
            L.used = false;

    // Every 30 s: what the last 30 s saw. Counters are then cleared.
    static double lastStats = 0.0;
    if (lastStats <= 0.0)
        lastStats = now;
    if (now - lastStats >= 30.0)
    {
        lastStats = now;
        unsigned ts[6] = {};
        double tms = 0.0;
        SpellTexStats(ts, &tms);
        int live = 0;
        for (const Live& L : g_live)
            if (L.used && now - L.seen < kFadeOut)
                ++live;
        if (g_nGate || g_nAdd || g_nMatched || g_nGathered)
        {
            Log("spelllight: 30 s: %u draws, %u additive; tex calls %u hits %u locks %u fails %u skips %u (%.2f ms); "
                "vb %u geo hits %u; tex none %u not-spell %u deferred %u; matched %u (%s hand %u missile %u, "
                "%s beam %u), read fails %u, flag rejects %u, camera fails %u, no slot %u; live lights %d, gathered %u",
                g_nGate, g_nAdd, ts[0], ts[1], ts[2], ts[3], ts[4], tms, g_nVbHash, g_nGeoFound, g_nNoTex,
                g_nTexNeg1, g_nTexNeg2, g_nMatched, kSpells[0].name, g_nRole[0][kHand], g_nRole[0][kMissile],
                kSpells[1].name, g_nRole[1][kBeam], g_nPtsFail, g_nNearFail, g_nCamFail, g_nNoSlot, live,
                g_nGathered);
        }
        g_nGate = g_nAdd = g_nTexNeg1 = g_nTexNeg2 = g_nNoTex = g_nVbHash = g_nGeoFound = 0;
        g_nMatched = g_nPtsFail = g_nCamFail = g_nNearFail = g_nNoSlot = g_nGathered = 0;
        for (auto& row : g_nRole)
            for (unsigned& r : row)
                r = 0;
        g_diagWin = 0;
    }
}

void SpellLightReset()
{
    for (Live& L : g_live)
        L = Live();
    for (bool& b : g_ruleLogged)
        b = false;
    g_tablesReady = false;
    g_diagSeen.clear();
    g_diagLogged = 0;
    g_diagWin = 0;
    g_nGate = g_nAdd = g_nTexNeg1 = g_nTexNeg2 = g_nNoTex = g_nVbHash = g_nGeoFound = 0;
    g_nMatched = g_nPtsFail = g_nCamFail = g_nNearFail = g_nNoSlot = g_nGathered = 0;
    for (auto& row : g_nRole)
        for (unsigned& r : row)
            r = 0;
}
