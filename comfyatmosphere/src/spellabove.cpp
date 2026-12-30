// spellabove: the spell effects drawn above the mod's night layer.
//
// Night Darkness (lampglow.cpp) multiplies the whole world image, the spell particles the game drew into
// it included, so at night every spell effect turns as dim as the ground. This keeps the spell effect
// draws of the world and draws them once more after the mod's passes, before the UI:
//
//   capture  In the world phase (after the sky, before the world ends), a draw is a spell effect when its
//            first texture is one of the client's spell model textures (spelltex.cpp: FNV-1a of the top
//            mip, baked offline from every Spells\*.m2). Two kinds of draws, two rules and two budgets:
//
//            A  fixed-function particles, ground fields (Consecration, ...) and beam ribbons: no vertex
//               shader, no pixel shader. Taken on the texture alone when [spellabove] ff is on; at most
//               [spellabove] maxDraws in one frame.
//            B  models (the M2 spell views; with M2UsePixelShaders the client's own pixel shader): a
//               vertex shader and/or a pixel shader. Taken when the texture is a spell texture and the
//               draw's vertex count (or its vertex buffer's) is one of the spell views using that
//               texture, when [spellabove] models is on; at most [spellabove] maxModels in one frame,
//               in its own count so models can never take the particles' places. The pixel shader and
//               all its float constants are saved with the draw (the client's M2 pixel shader takes its
//               colour, alpha and texture weights from them; without them a replayed model draws with
//               the wrong colour and alpha and can cover the screen).
//
//            The draw's geometry is copied into the frame's arenas (the client's dynamic vertex buffers
//            are rewritten later in the frame), its textures, shaders, constants, transforms, vertex and
//            pixel state, viewport and render states are saved.
//   replay   After LampGlowDraw (the night's darkness and the lamps), the rays, the beacons and the
//            saturation, on the back buffer that now holds the finished world, while the world's depth is
//            still bound: every kept draw is made again with the state it was made with. Depth testing
//            against the world's depth keeps the effects behind what stood in front of them; additive
//            particles add their full brightness over the darkened scene, an opaque spell model or an
//            alpha blended quad covers the darkened pixels with the game's own colour.
//
// By day, indoors and in debug views Night Darkness does not run (LampGlowNightDarkened is false), the
// world was not darkened, and nothing is replayed. Every draw is kept only for the frame it was seen in.

#define CINTERFACE
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include <windows.h>
#include <d3d9.h>

#include "common.h"
#include "config.h"
#include "depth.h"
#include "spellabove.h"
#include "spelltex.h"
#include "spellgeo.h"
#include "spelllight.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <unordered_map>
#include <utility>
#include <vector>

// The client's own draw calls, straight to the functions the hooks replaced (comfyatmos.cpp).
HRESULT SpellAboveRawDrawPrim(IDirect3DDevice9* dev, D3DPRIMITIVETYPE prim, UINT startVertex, UINT primCount);
HRESULT SpellAboveRawDrawUP(IDirect3DDevice9* dev, D3DPRIMITIVETYPE prim, UINT primCount, const void* verts, UINT stride);
HRESULT SpellAboveRawDrawIdxPrim(IDirect3DDevice9* dev, D3DPRIMITIVETYPE prim, INT baseVertex, UINT minIndex,
                                 UINT numVertices, UINT startIndex, UINT primCount);

namespace
{
    constexpr size_t kMaxDraws      = 256;             // track A: [spellabove] maxDraws clamps to this
    constexpr size_t kMaxModels     = 512;             // track B: [spellabove] maxModels clamps to this
    constexpr size_t kMaxVertArena  = 4u * 1024u * 1024u;
    constexpr size_t kMaxVert1Arena = 2u * 1024u * 1024u;
    constexpr size_t kMaxIdxArena   = 512u * 1024u;    // indices, 4 bytes each
    constexpr size_t kMaxDrawVerts  = 512u * 1024u;    // bytes of one draw's vertices
    constexpr UINT   kMaxStride     = 512;
    constexpr int    kStages        = 4;
    constexpr UINT   kVsConsts      = 256;             // vs_3_0 float4 registers
    constexpr UINT   kMaxPsConsts   = 224;             // ps_3_0 float4 registers (ps_2_0 has 32)

    // The render states that decide how a draw looks: depth, blend, alpha test, cull, fog, stencil, colour
    // writes, lighting, points. Every one is set again from the saved value before a replay draw, so the
    // draw does not inherit the UI's state or the last spell's.
    const D3DRENDERSTATETYPE kRs[] = {
        D3DRS_ZENABLE, D3DRS_ZFUNC, D3DRS_ZWRITEENABLE, D3DRS_SLOPESCALEDEPTHBIAS, D3DRS_DEPTHBIAS,
        D3DRS_ALPHATESTENABLE, D3DRS_ALPHAREF, D3DRS_ALPHAFUNC, D3DRS_ALPHABLENDENABLE,
        D3DRS_SRCBLEND, D3DRS_DESTBLEND, D3DRS_BLENDOP, D3DRS_SRCBLENDALPHA, D3DRS_DESTBLENDALPHA,
        D3DRS_SEPARATEALPHABLENDENABLE, D3DRS_BLENDFACTOR, D3DRS_CULLMODE, D3DRS_FOGENABLE, D3DRS_FOGCOLOR,
        D3DRS_FOGTABLEMODE, D3DRS_FOGVERTEXMODE, D3DRS_FOGSTART, D3DRS_FOGEND, D3DRS_FOGDENSITY,
        D3DRS_RANGEFOGENABLE, D3DRS_STENCILENABLE, D3DRS_STENCILFUNC, D3DRS_STENCILREF, D3DRS_STENCILMASK,
        D3DRS_STENCILWRITEMASK, D3DRS_STENCILFAIL, D3DRS_STENCILZFAIL, D3DRS_STENCILPASS,
        D3DRS_TWOSIDEDSTENCILMODE, D3DRS_CCW_STENCILFUNC, D3DRS_CCW_STENCILFAIL, D3DRS_CCW_STENCILZFAIL,
        D3DRS_CCW_STENCILPASS, D3DRS_SCISSORTESTENABLE, D3DRS_COLORWRITEENABLE, D3DRS_SRGBWRITEENABLE,
        D3DRS_SHADEMODE, D3DRS_LIGHTING, D3DRS_AMBIENT, D3DRS_SPECULARENABLE, D3DRS_COLORVERTEX,
        D3DRS_NORMALIZENORMALS, D3DRS_LOCALVIEWER, D3DRS_TEXTUREFACTOR, D3DRS_DITHERENABLE, D3DRS_POINTSIZE,
        D3DRS_POINTSPRITEENABLE, D3DRS_POINTSCALEENABLE, D3DRS_POINTSCALE_A, D3DRS_POINTSCALE_B,
        D3DRS_POINTSCALE_C, D3DRS_MULTISAMPLEANTIALIAS, D3DRS_MULTISAMPLEMASK, D3DRS_ANTIALIASEDLINEENABLE,
        D3DRS_CLIPPING, D3DRS_LASTPIXEL,
    };
    constexpr int kRsCount = static_cast<int>(sizeof(kRs) / sizeof(kRs[0]));

    const D3DTEXTURESTAGESTATETYPE kTss[] = {
        D3DTSS_COLOROP, D3DTSS_COLORARG0, D3DTSS_COLORARG1, D3DTSS_COLORARG2,
        D3DTSS_ALPHAOP, D3DTSS_ALPHAARG0, D3DTSS_ALPHAARG1, D3DTSS_ALPHAARG2,
        D3DTSS_RESULTARG, D3DTSS_TEXCOORDINDEX, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTSS_CONSTANT,
    };
    constexpr int kTssCount = static_cast<int>(sizeof(kTss) / sizeof(kTss[0]));

    const D3DSAMPLERSTATETYPE kSamp[] = {
        D3DSAMP_ADDRESSU, D3DSAMP_ADDRESSV, D3DSAMP_ADDRESSW, D3DSAMP_BORDERCOLOR, D3DSAMP_MAGFILTER,
        D3DSAMP_MINFILTER, D3DSAMP_MIPFILTER, D3DSAMP_MIPMAPLODBIAS, D3DSAMP_MAXMIPLEVEL,
        D3DSAMP_MAXANISOTROPY, D3DSAMP_SRGBTEXTURE,
    };
    constexpr int kSampCount = static_cast<int>(sizeof(kSamp) / sizeof(kSamp[0]));

    UINT VertsOf(D3DPRIMITIVETYPE prim, UINT primCount)
    {
        switch (prim)
        {
        case D3DPT_POINTLIST:     return primCount;
        case D3DPT_LINELIST:      return primCount * 2;
        case D3DPT_LINESTRIP:     return primCount + 1;
        case D3DPT_TRIANGLELIST:  return primCount * 3;
        case D3DPT_TRIANGLESTRIP:
        case D3DPT_TRIANGLEFAN:   return primCount + 2;
        default:                  return 0;
        }
    }

    template <typename T> void SafeRelease(T*& p)
    {
        if (p) { p->lpVtbl->Release(p); p = nullptr; }
    }

    struct Cap
    {
        // The call as it was made.
        bool           up = false, upIdx = false, indexed = false;
        bool           model = false;       // track B (vertex and/or pixel shader); false = track A
        D3DPRIMITIVETYPE prim = D3DPT_TRIANGLELIST;
        INT            baseVertex = 0;
        UINT           minIndex = 0, numVertices = 0, startIndex = 0, primCount = 0;
        UINT           minVertex = 0;       // indexed UP: MinVertexIndex
        UINT           stride = 0, stride1 = 0;
        // Geometry copied into the frame's arenas.
        size_t         vbOff = 0, vbBytes = 0, vb1Off = 0, vb1Bytes = 0, ibOff = 0, ibCount = 0;
        // Pipeline state.
        DWORD                          fvf = 0;
        IDirect3DVertexDeclaration9*   decl = nullptr;
        IDirect3DVertexShader9*        vs = nullptr;
        std::vector<float>             vsConsts;
        IDirect3DPixelShader9*         ps = nullptr;
        std::vector<float>             psConsts;
        UINT                           psConstCount = 0;
        IDirect3DBaseTexture9*         tex[kStages] = {};
        DWORD                          rs[kRsCount] = {};
        DWORD                          tss[kStages][kTssCount] = {};
        DWORD                          samp[kStages][kSampCount] = {};
        D3DMATRIX                      world = {}, view = {}, proj = {}, texXf[kStages] = {};
        D3DVIEWPORT9                   vp = {};
        bool                           lighting = false;
        D3DLIGHT9                      lights[8] = {};
        BOOL                           lightOn[8] = {};
        int                            ti = -1;   // spell texture index (spelltex.cpp)
    };

    struct DrawCall
    {
        bool           up = false, upIdx = false, indexed = false;
        D3DPRIMITIVETYPE prim = D3DPT_TRIANGLELIST;
        INT            baseVertex = 0;
        UINT           minIndex = 0, numVertices = 0, startIndex = 0, primCount = 0;
        UINT           startVertex = 0, vertexCount = 0;
        const void*    upVerts = nullptr;
        UINT           upStride = 0;
        const void*    upIndices = nullptr;
        D3DFORMAT      upIdxFmt = D3DFMT_INDEX16;
        UINT           upMinVertex = 0;
    };

    std::vector<Cap>              g_caps;
    std::vector<unsigned char>    g_verts, g_verts1;
    std::vector<DWORD>            g_idx;
    size_t                        g_ffCount = 0, g_modelCount = 0;   // per frame, one per track

    IDirect3DVertexBuffer9*       g_bigVB = nullptr;
    IDirect3DVertexBuffer9*       g_bigVB1 = nullptr;
    IDirect3DIndexBuffer9*        g_bigIB = nullptr;
    UINT                          g_bigVBSize = 0, g_bigVB1Size = 0, g_bigIBSize = 0;
    IDirect3DStateBlock9*         g_sb = nullptr;
    bool                          g_failed = false;
    bool                          g_loggedSbFail = false;

    // Per-frame diagnostics.
    unsigned long long g_frameNo = 0;
    unsigned long long g_bbFrame = ~0ull;
    UINT               g_bbW = 0, g_bbH = 0;
    unsigned           g_seen = 0, g_matched = 0, g_ffN = 0, g_modelN = 0, g_vsN = 0, g_upN = 0;
    unsigned           g_skipModel = 0, g_modelMiss = 0, g_failPs = 0;
    unsigned           g_failLock = 0, g_failArena = 0, g_failOther = 0;
    unsigned           g_replayed = 0, g_replayedFf = 0, g_replayedModel = 0, g_replayFail = 0;
    unsigned           g_capHit = 0, g_capHitModel = 0, g_frames = 0;
    unsigned long long g_replayCalls = 0, g_replayDark = 0, g_replayNoCaps = 0;
    double             g_capMs = 0.0, g_replayMs = 0.0;
    unsigned           g_texCount[1024] = {};
    bool               g_texLogged[1024] = {};
    bool               g_missLogged[1024] = {};
    unsigned           g_missWin[1024] = {};      // v14: model misses in this 3 s window, by texture
    unsigned short     g_missWinNv[1024] = {};    // the first miss's draw nv / vb of that window
    unsigned short     g_missWinVb[1024] = {};
    bool               g_geoLogged[1024] = {};     // v16: geometry table entry seen (first hash logged)
    bool               g_geoKeptLogged[1024] = {}; // v16: geometry table entry kept as a model (first draw logged)
    unsigned           g_geoKept = 0, g_vbHashes = 0, g_vbLockFail = 0;
    double             g_lastLog = 0.0;
    bool               g_loggedNoDepth = false;

    // Pixel probe ([spellabove] probe): the back buffer sampled on a grid before and after the replay, to see
    // whether the replayed draws change the picture at all. 1 = log it every few seconds while spell draws are
    // kept; 2 = also draw a plain additive quad after the replay, to tell a state the replay inherits from the
    // place itself. The read-back is a GPU copy: never on by default.
    constexpr int      kProbeCols = 96, kProbeRows = 54, kProbeN = kProbeCols * kProbeRows;
    IDirect3DSurface9* g_probeRT = nullptr;
    IDirect3DSurface9* g_probeSys = nullptr;
    UINT               g_probeW = 0, g_probeH = 0;
    double             g_probeLast = 0.0;
    DWORD              g_probeBefore[kProbeN] = {};
    DWORD              g_probeAfter[kProbeN] = {};

    bool ProbeGrab(IDirect3DDevice9* dev, IDirect3DSurface9* bb, DWORD* pix, unsigned long long& sum)
    {
        sum = 0;
        if (!bb)
            return false;
        D3DSURFACE_DESC d = {};
        if (FAILED(bb->lpVtbl->GetDesc(bb, &d)) || !d.Width || !d.Height)
            return false;
        auto* dv = dev->lpVtbl;
        if (!g_probeRT || !g_probeSys || g_probeW != d.Width || g_probeH != d.Height)
        {
            SafeRelease(g_probeRT);
            SafeRelease(g_probeSys);
            g_probeW = g_probeH = 0;
            if (FAILED(dv->CreateRenderTarget(dev, d.Width, d.Height, D3DFMT_A8R8G8B8, D3DMULTISAMPLE_NONE, 0,
                                              FALSE, &g_probeRT, nullptr)))
            {
                SafeRelease(g_probeRT);
                return false;
            }
            if (FAILED(dv->CreateOffscreenPlainSurface(dev, d.Width, d.Height, D3DFMT_A8R8G8B8, D3DPOOL_SYSTEMMEM,
                                                       &g_probeSys, nullptr)))
            {
                SafeRelease(g_probeSys);
                return false;
            }
            g_probeW = d.Width;
            g_probeH = d.Height;
        }
        if (FAILED(dv->StretchRect(dev, bb, nullptr, g_probeRT, nullptr, D3DTEXF_NONE)))
            return false;
        if (FAILED(dv->GetRenderTargetData(dev, g_probeRT, g_probeSys)))
            return false;
        D3DLOCKED_RECT lr = {};
        if (FAILED(g_probeSys->lpVtbl->LockRect(g_probeSys, &lr, nullptr, D3DLOCK_READONLY)))
            return false;
        const unsigned stepX = g_probeW / kProbeCols, stepY = g_probeH / kProbeRows;
        for (int r = 0; r < kProbeRows; ++r)
        {
            const unsigned y = stepY / 2 + static_cast<unsigned>(r) * stepY;
            const DWORD* row = y < g_probeH
                ? reinterpret_cast<const DWORD*>(static_cast<const char*>(lr.pBits) + y * lr.Pitch) : nullptr;
            for (int c = 0; c < kProbeCols; ++c)
            {
                const unsigned x = stepX / 2 + static_cast<unsigned>(c) * stepX;
                const DWORD p = row && x < g_probeW ? row[x] : 0;
                pix[r * kProbeCols + c] = p;
                sum += ((p >> 16) & 0xFF) + ((p >> 8) & 0xFF) + (p & 0xFF);
            }
        }
        g_probeSys->lpVtbl->UnlockRect(g_probeSys);
        return true;
    }

    // Pixel shader float constants the device keeps: 32 on ps_2_0, 224 on ps_2_x / ps_3_0. Read once.
    UINT PsConstCount(IDirect3DDevice9* dev)
    {
        static UINT n = 0;
        if (!n)
        {
            n = 32;
            D3DCAPS9 caps = {};
            if (SUCCEEDED(dev->lpVtbl->GetDeviceCaps(dev, &caps)) && caps.PixelShaderVersion > D3DPS_VERSION(2, 0))
                n = kMaxPsConsts;
        }
        return n;
    }

    size_t MaxDraws()
    {
        return g_cfg.spellabove.maxDraws < 1 ? 1u
             : g_cfg.spellabove.maxDraws > static_cast<int>(kMaxDraws) ? kMaxDraws
             : static_cast<size_t>(g_cfg.spellabove.maxDraws);
    }

    size_t MaxModels()
    {
        return g_cfg.spellabove.maxModels < 1 ? 1u
             : g_cfg.spellabove.maxModels > static_cast<int>(kMaxModels) ? kMaxModels
             : static_cast<size_t>(g_cfg.spellabove.maxModels);
    }

    void ReleaseCaps()
    {
        for (Cap& c : g_caps)
        {
            SafeRelease(c.decl);
            SafeRelease(c.vs);
            SafeRelease(c.ps);
            for (int i = 0; i < kStages; ++i)
                SafeRelease(c.tex[i]);
        }
        g_caps.clear();
        g_ffCount = 0;
        g_modelCount = 0;
    }

    // v16: model geometry identity. The bound vertex buffer of a model draw holds the model's own vertex
    // array (the client loads it from the M2 and never rewrites it), so its positions identify the model
    // whatever picture the client has put in its texture object (v13/v14: the same texture object is
    // reused for another BLP of the same size and format, which broke every texture-hash match).
    // Fingerprints: spellgeo.cpp (FNV-1a 64 over the first 12 bytes of every vertex, stride from the
    // stream source). One read-only Lock per vertex buffer object, cached on an id stamped into the
    // buffer (SetPrivateData), like the texture cache.
    const GUID kVbIdGuid = { 0x6f1d2c4b, 0x3b57, 0x4e0a, { 0x9c, 0x2d, 0x51, 0xa8, 0x77, 0x34, 0x0e, 0x62 } };
    unsigned long long g_nextVbId = 1;
    struct VbGeo { unsigned long long hash; unsigned verts; int geo; };
    std::unordered_map<unsigned long long, VbGeo> g_vbGeo;

    unsigned long long VbObjectKey(IDirect3DVertexBuffer9* vb)
    {
        unsigned long long id = 0;
        DWORD size = sizeof(id);
        if (SUCCEEDED(vb->lpVtbl->GetPrivateData(vb, kVbIdGuid, &id, &size)) && size == sizeof(id) && id)
            return id;
        id = g_nextVbId++;
        if (FAILED(vb->lpVtbl->SetPrivateData(vb, kVbIdGuid, &id, sizeof(id), 0)))
            return 0x8000000000000000ULL | static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(vb));
        return id;
    }

    int GeoOfVB(IDirect3DVertexBuffer9* vb, unsigned verts, unsigned stride)
    {
        if (!vb || !verts || stride < 12)
            return -1;
        const unsigned long long key = VbObjectKey(vb);
        auto it = g_vbGeo.find(key);
        if (it != g_vbGeo.end() && it->second.verts == verts)
            return it->second.geo;
        void* p = nullptr;
        if (FAILED(vb->lpVtbl->Lock(vb, 0, 0, &p, D3DLOCK_READONLY | D3DLOCK_NOSYSLOCK)) || !p)
        {
            ++g_vbLockFail;
            return -1;
        }
        unsigned long long h = 0xcbf29ce484222325ULL;
        const unsigned char* b = static_cast<const unsigned char*>(p);
        for (unsigned i = 0; i < verts; ++i)
        {
            const unsigned char* q = b + static_cast<size_t>(i) * stride;
            for (int k = 0; k < 12; ++k)
            {
                h ^= q[k];
                h *= 0x100000001b3ULL;
            }
        }
        vb->lpVtbl->Unlock(vb);
        ++g_vbHashes;
        const int geo = SpellGeoFind(h, verts);
        if (g_vbGeo.size() > 8000)
            g_vbGeo.clear();
        g_vbGeo[key] = { h, verts, geo };
        if (geo >= 0 && geo < 1024 && !g_geoLogged[geo])
        {
            g_geoLogged[geo] = true;
            Log("spellabove: geometry %s: vb %u verts, stride %u, hash 0x%016llX, def %d", SpellGeoName(geo), verts,
                stride, h, SpellGeoDefOf(geo));
        }
        return geo;
    }

    void Diag()
    {
        const double now = Now();
        if (g_lastLog <= 0.0)
        {
            g_lastLog = now;
            return;
        }
        if (now - g_lastLog < 3.0)
            return;
        g_lastLog = now;
        if (!g_seen && !g_replayed && !g_failOther)
            return;
        if (!g_cfg.spellabove.log)
        {
            // Counters still restart so the next summary covers a fresh window.
        }
        else
        {
            unsigned ts[6] = {};
            double tms = 0.0;
            SpellTexStats(ts, &tms);
            Log("spellabove: seen %u, captured %u (ff %u, model %u; vs %u, up %u), model off %u, model miss %u, "
                "ps consts failed %u, failed lock %u arena %u other %u; replayed %u (ff %u, model %u), replay "
                "failed %u; tex calls %u hits %u locks %u fails %u skips %u rehashes %u %.1f ms; geo kept %u vb hashes %u "
                "vb lock fails %u; capture %.2f ms, "
                "replay %.2f ms; replay calls %llu dark %llu no caps %llu; cap hit ff %u model %u frames %u", g_seen,
                g_matched, g_ffN, g_modelN, g_vsN, g_upN, g_skipModel, g_modelMiss, g_failPs, g_failLock,
                g_failArena, g_failOther, g_replayed, g_replayedFf, g_replayedModel, g_replayFail, ts[0], ts[1],
                ts[2], ts[3], ts[4], ts[5], tms, g_geoKept, g_vbHashes, g_vbLockFail, g_capMs, g_replayMs,
                g_replayCalls, g_replayDark, g_replayNoCaps,
                g_capHit, g_capHitModel, g_frames);
            char used[480];
            int at = 0;
            for (int i = 0; i < 1024; ++i)
            {
                if (!g_texCount[i])
                    continue;
                if (at > 0 && at < static_cast<int>(sizeof(used)) - 2)
                    used[at++] = ' ';
                if (at < static_cast<int>(sizeof(used)) - 40)
                    at += snprintf(used + at, sizeof(used) - at, "%s x%u", SpellTexName(i), g_texCount[i]);
                g_texCount[i] = 0;
            }
            if (at > 0)
            {
                used[at < static_cast<int>(sizeof(used)) ? at : static_cast<int>(sizeof(used)) - 1] = 0;
                Log("spellabove: spell textures kept: %s", used);
            }
            // v14: which textures were refused as models this window (the first miss line only names each
            // texture once per session; this shows what keeps missing, e.g. a spell model the table lacks).
            char missed[360];
            int mt = 0;
            int shown = 0;
            for (int i = 0; i < 1024 && shown < 10; ++i)
            {
                if (!g_missWin[i])
                    continue;
                if (mt > 0 && mt < static_cast<int>(sizeof(missed)) - 2)
                    missed[mt++] = ' ';
                if (mt < static_cast<int>(sizeof(missed)) - 48)
                    mt += snprintf(missed + mt, sizeof(missed) - mt, "%s x%u (nv %u vb %u)", SpellTexName(i),
                                   g_missWin[i], static_cast<unsigned>(g_missWinNv[i]),
                                   static_cast<unsigned>(g_missWinVb[i]));
                ++shown;
            }
            for (int i = 0; i < 1024; ++i)
            {
                g_missWin[i] = 0;
                g_missWinNv[i] = 0;
                g_missWinVb[i] = 0;
            }
            if (mt > 0)
            {
                missed[mt < static_cast<int>(sizeof(missed)) ? mt : static_cast<int>(sizeof(missed)) - 1] = 0;
                Log("spellabove: model misses this window: %s", missed);
            }
        }
        g_seen = g_matched = g_ffN = g_modelN = g_vsN = g_upN = 0;
        g_skipModel = g_modelMiss = g_failPs = 0;
        g_failLock = g_failArena = g_failOther = g_replayed = g_replayedFf = g_replayedModel = g_replayFail = 0;
        g_geoKept = g_vbHashes = g_vbLockFail = 0;
        g_capHit = g_capHitModel = g_frames = 0;
        g_capMs = g_replayMs = 0.0;
    }

    // The draw's vertices are in the world: the viewport covers at least half the target each way (not the
    // character portrait or a UI panel), and the world has begun.
    bool WorldView(IDirect3DDevice9* dev, D3DVIEWPORT9& vp)
    {
        if (FAILED(dev->lpVtbl->GetViewport(dev, &vp)))
            return false;
        if (g_bbFrame != g_frameNo)
        {
            g_bbFrame = g_frameNo;
            g_bbW = g_bbH = 0;
            IDirect3DSurface9* rt = nullptr;
            if (SUCCEEDED(dev->lpVtbl->GetRenderTarget(dev, 0, &rt)) && rt)
            {
                D3DSURFACE_DESC d = {};
                if (SUCCEEDED(rt->lpVtbl->GetDesc(rt, &d)))
                {
                    g_bbW = d.Width;
                    g_bbH = d.Height;
                }
                rt->lpVtbl->Release(rt);
            }
        }
        if (g_bbW && (vp.Width * 2 < g_bbW || vp.Height * 2 < g_bbH))
            return false;
        return vp.Width > 0 && vp.Height > 0;
    }

    bool CopyVB(IDirect3DVertexBuffer9* vb, UINT offsetBytes, UINT bytes, std::vector<unsigned char>& arena,
                size_t maxArena, size_t& outOff)
    {
        if (!vb || !bytes)
            return false;
        (void)maxArena;
        outOff = arena.size();
        arena.resize(outOff + bytes);
        void* p = nullptr;
        if (FAILED(vb->lpVtbl->Lock(vb, offsetBytes, bytes, &p, D3DLOCK_READONLY | D3DLOCK_NOSYSLOCK)) || !p)
        {
            arena.resize(outOff);
            return false;
        }
        memcpy(arena.data() + outOff, p, bytes);
        vb->lpVtbl->Unlock(vb);
        return true;
    }

    // --- what the table misses ([spellabove] probe != 0) -----------------------------------------------
    // A blended world draw whose texture is not in spelltex (or whose vertex count the spell views reject)
    // is logged once per texture: the hash SpellTexIndex would compute, the texture's average colour and the
    // draw's state. A spell effect the table lacks (a channel beam, say) shows up here by its hash and can
    // be added to the table. Off unless probe is on; at most kUnkMax lines per session.
    struct UnknownTex
    {
        unsigned long long key;   // the texture object's id, not its address (addresses are recycled)
        UINT   w, h;
        DWORD  fmt;
    };
    std::vector<UnknownTex>         g_unkSeen;
    std::vector<unsigned long long> g_unkLogged;
    unsigned                        g_unkLines = 0;
    const unsigned                  kUnkMax = 160;

    unsigned long long HashTopMip(IDirect3DTexture9* t, UINT w, UINT h, DWORD fmt, unsigned& ar, unsigned& ag, unsigned& ab)
    {
        ar = ag = ab = 0;
        D3DLOCKED_RECT lr = {};
        if (FAILED(t->lpVtbl->LockRect(t, 0, &lr, nullptr, D3DLOCK_READONLY)) || !lr.pBits)
            return 0;
        unsigned long long hv = 0xcbf29ce484222325ULL;
        const unsigned fk = fmt == D3DFMT_DXT1 ? 0u : (fmt == D3DFMT_DXT3 ? 1u : (fmt == D3DFMT_DXT5 ? 7u : 0xFFu));
        unsigned long long r = 0, g = 0, b = 0, n = 0;
        if (fk != 0xFFu && (w % 4) == 0 && (h % 4) == 0 && w >= 4 && h >= 4)
        {
            const unsigned blocks = fk == 0 ? 8u : 16u;
            const unsigned rowBytes = (w / 4) * blocks, rows = h / 4;
            for (unsigned y = 0; y < rows; ++y)
            {
                const unsigned char* p = static_cast<const unsigned char*>(lr.pBits) + y * lr.Pitch;
                for (unsigned x = 0; x < rowBytes; ++x)
                {
                    hv ^= p[x];
                    hv *= 0x100000001b3ULL;
                }
                for (unsigned x = 0; x < w / 4; ++x)
                {
                    const unsigned char* blk = p + x * blocks;
                    const unsigned c0 = blk[0] | (blk[1] << 8), c1 = blk[2] | (blk[3] << 8);
                    r += (((c0 >> 11) & 0x1F) + ((c1 >> 11) & 0x1F)) * 8;
                    g += (((c0 >> 5) & 0x3F) + ((c1 >> 5) & 0x3F)) * 4;
                    b += ((c0 & 0x1F) + (c1 & 0x1F)) * 8;
                    n += 2;
                }
            }
        }
        else
        {
            hv = 0;   // not a DXT texture: no table hash, only its average colour
            for (unsigned y = 0; y < h; ++y)
            {
                const unsigned char* p = static_cast<const unsigned char*>(lr.pBits) + y * lr.Pitch;
                for (unsigned x = 0; x < w; ++x)
                {
                    const unsigned char* q = p + x * 4;
                    b += q[0]; g += q[1]; r += q[2];
                }
            }
            n = static_cast<unsigned long long>(w) * h;
        }
        t->lpVtbl->UnlockRect(t, 0);
        if (n) { ar = static_cast<unsigned>(r / n); ag = static_cast<unsigned>(g / n); ab = static_cast<unsigned>(b / n); }
        return hv;
    }

    void NoteUnknown(IDirect3DDevice9* dev, const DrawCall& c, IDirect3DBaseTexture9* tex, IDirect3DVertexShader9* vs,
                     unsigned drawVerts, unsigned vbVerts)
    {
        if (!g_cfg.spellabove.probe || g_unkLines >= kUnkMax || !tex)
            return;
        if (tex->lpVtbl->GetType(tex) != D3DRTYPE_TEXTURE)
            return;
        auto* d = dev->lpVtbl;
        DWORD blend = 0, src = 0, dst = 0, atest = 0, zwrite = 0, fog = 0, zen = 0;
        d->GetRenderState(dev, D3DRS_ALPHABLENDENABLE, &blend);
        if (!blend)
            return;
        const unsigned long long key = SpellTexObjectKey(tex);
        if (!key)
            return;
        for (const UnknownTex& u : g_unkSeen)
            if (u.key == key)
                return;
        auto* t = reinterpret_cast<IDirect3DTexture9*>(tex);
        D3DSURFACE_DESC sd = {};
        if (FAILED(t->lpVtbl->GetLevelDesc(t, 0, &sd)))
            return;
        g_unkSeen.push_back({ key, sd.Width, sd.Height, static_cast<DWORD>(sd.Format) });
        unsigned ar = 0, ag = 0, ab = 0;
        const unsigned long long hv = HashTopMip(t, sd.Width, sd.Height, sd.Format, ar, ag, ab);
        if (hv)
        {
            for (unsigned long long h : g_unkLogged)
                if (h == hv)
                    return;
            g_unkLogged.push_back(hv);
        }
        d->GetRenderState(dev, D3DRS_SRCBLEND, &src);
        d->GetRenderState(dev, D3DRS_DESTBLEND, &dst);
        d->GetRenderState(dev, D3DRS_ALPHATESTENABLE, &atest);
        d->GetRenderState(dev, D3DRS_ZWRITEENABLE, &zwrite);
        d->GetRenderState(dev, D3DRS_FOGENABLE, &fog);
        d->GetRenderState(dev, D3DRS_ZENABLE, &zen);
        IDirect3DPixelShader9* ps = nullptr;
        d->GetPixelShader(dev, &ps);
        DWORD fvf = 0;
        d->GetFVF(dev, &fvf);
        ++g_unkLines;
        Log("spellabove: unknown tex 0x%016llX %ux%u fmt %u avg %u,%u,%u: %s nv %u vb %u prim %d pc %u, fvf 0x%X vs %p ps %p, blend %u/%u atest %u zwrite %u zen %u fog %u",
            hv, sd.Width, sd.Height, static_cast<unsigned>(sd.Format), ar, ag, ab,
            c.up ? (c.upIdx ? "DrawIndexedUP" : "DrawUP") : (c.indexed ? "DrawIndexed" : "Draw"),
            drawVerts, vbVerts, static_cast<int>(c.prim), c.primCount, fvf, vs, ps, src, dst, atest, zwrite, zen, fog);
        if (ps) ps->lpVtbl->Release(ps);
    }

    void CaptureDraw(IDirect3DDevice9* dev, const DrawCall& c)
    {
        const double t0 = g_cfg.spellabove.log ? Now() : 0.0;
        auto* d = dev->lpVtbl;
        ++g_seen;
        if (g_caps.size() >= kMaxDraws + kMaxModels)
            return;
        D3DVIEWPORT9 vp = {};
        if (!WorldView(dev, vp))
            return;

        IDirect3DVertexShader9* vs = nullptr;
        d->GetVertexShader(dev, &vs);

        // Vertex counts of the draw and of its vertex buffer, for the model (shader draw) match; v16: the
        // vertex buffer's geometry fingerprint names a spell model on its own.
        unsigned vbVerts = 0;
        int geo = -1;
        const unsigned drawVerts = c.up ? (c.upIdx ? c.numVertices : c.vertexCount)
                                        : (c.indexed ? c.numVertices : c.vertexCount);
        if (vs && !c.up)
        {
            IDirect3DVertexBuffer9* vb = nullptr;
            UINT off = 0, stride = 0;
            if (SUCCEEDED(d->GetStreamSource(dev, 0, &vb, &off, &stride)) && vb)
            {
                D3DVERTEXBUFFER_DESC vd = {};
                if (SUCCEEDED(vb->lpVtbl->GetDesc(vb, &vd)) && stride)
                    vbVerts = vd.Size / stride;
                if (vbVerts)
                    geo = GeoOfVB(vb, vbVerts, stride);
                vb->lpVtbl->Release(vb);
            }
        }
        IDirect3DBaseTexture9* tex = nullptr;
        d->GetTexture(dev, 0, &tex);
        if (!tex)
        {
            if (vs) vs->lpVtbl->Release(vs);
            return;
        }
        int ti = SpellTexIndex(tex);
        if (ti < 0 && geo < 0)
        {
            if (ti == -1)   // -2: deferred (budget/busy), not a texture the table lacks
                NoteUnknown(dev, c, tex, vs, drawVerts, vbVerts);
            tex->lpVtbl->Release(tex);
            if (vs) vs->lpVtbl->Release(vs);
            return;
        }

        // The pixel shader only matters for draws that already carry a spell texture.
        IDirect3DPixelShader9* ps = nullptr;
        d->GetPixelShader(dev, &ps);
        const bool shaderDraw = (vs != nullptr) || (ps != nullptr);

        bool model = false;
        if (shaderDraw)
        {
            // Track B: a model (M2 view). Its vertex count (or its vertex buffer's) must be one of the
            // spell views that use this texture, as spell light did before it.
            if (!g_cfg.spellabove.models)
            {
                ++g_skipModel;
                tex->lpVtbl->Release(tex);
                if (vs) vs->lpVtbl->Release(vs);
                if (ps) ps->lpVtbl->Release(ps);
                return;
            }
            if (geo >= 0)
            {
                // v16: the vertex buffer's geometry names a spell model: kept on the geometry alone,
                // whatever texture the client has put in the texture object (a stale texture hash, or a
                // texture not in the table at all, no longer takes the model out).
                ++g_geoKept;
            }
            else
            {
                // Fallback (the draw has no vertex buffer we could fingerprint, e.g. a pixel-shader-only
                // draw, or the buffer is not the M2 layout): texture hash + vertex count, as before.
                if (ti < 0)
                {
                    tex->lpVtbl->Release(tex);
                    if (vs) vs->lpVtbl->Release(vs);
                    if (ps) ps->lpVtbl->Release(ps);
                    return;
                }
                bool vbOk = vs && !c.up && SpellTexVertsMatch(ti, vbVerts);
                bool nvOk = drawVerts > 0 && SpellTexVertsMatch(ti, drawVerts);
                if (!vbOk && !nvOk)
                {
                    // v15: the texture object may have been reused for another picture since the cache saw
                    // it (the client rewrites a texture in place). Hash it again; if it now names another
                    // spell texture, take that one. -1: the object holds a texture that is no spell texture.
                    const int ti2 = SpellTexRecheck(tex);
                    if (ti2 == -1)
                    {
                        tex->lpVtbl->Release(tex);
                        if (vs) vs->lpVtbl->Release(vs);
                        if (ps) ps->lpVtbl->Release(ps);
                        return;
                    }
                    if (ti2 >= 0 && ti2 != ti)
                    {
                        ti = ti2;
                        vbOk = vs && !c.up && SpellTexVertsMatch(ti, vbVerts);
                        nvOk = drawVerts > 0 && SpellTexVertsMatch(ti, drawVerts);
                    }
                }
                if (!vbOk && !nvOk)
                {
                    ++g_modelMiss;
                    if (ti < 1024)
                    {
                        if (!g_missWin[ti])
                        {
                            g_missWinNv[ti] = static_cast<unsigned short>(drawVerts > 65535 ? 65535 : drawVerts);
                            g_missWinVb[ti] = static_cast<unsigned short>(vbVerts > 65535 ? 65535 : vbVerts);
                        }
                        ++g_missWin[ti];
                        if (!g_missLogged[ti])
                        {
                            g_missLogged[ti] = true;
                            Log("spellabove: model miss %s: draw nv %u vb %u, prim %d pc %u, vs %p ps %p",
                                SpellTexName(ti), drawVerts, vbVerts, static_cast<int>(c.prim), c.primCount, vs, ps);
                        }
                    }
                    tex->lpVtbl->Release(tex);
                    if (vs) vs->lpVtbl->Release(vs);
                    if (ps) ps->lpVtbl->Release(ps);
                    return;
                }
            }
            if (g_modelCount >= MaxModels())
            {
                ++g_capHitModel;
                tex->lpVtbl->Release(tex);
                if (vs) vs->lpVtbl->Release(vs);
                if (ps) ps->lpVtbl->Release(ps);
                return;
            }
            model = true;
        }
        else
        {
            // Track A: fixed-function particles, ground fields and ribbons, on the texture alone.
            if (!g_cfg.spellabove.ff)
            {
                tex->lpVtbl->Release(tex);
                return;
            }
            if (g_ffCount >= MaxDraws())
            {
                ++g_capHit;
                tex->lpVtbl->Release(tex);
                return;
            }
        }

        Cap cap;
        cap.up = c.up;
        cap.upIdx = c.upIdx;
        cap.indexed = c.indexed;
        cap.model = model;
        cap.prim = c.prim;
        cap.baseVertex = c.baseVertex;
        cap.minIndex = c.minIndex;
        cap.numVertices = c.numVertices;
        cap.startIndex = c.startIndex;
        cap.primCount = c.primCount;
        cap.minVertex = c.upMinVertex;
        cap.ti = ti;
        cap.vs = vs;   // owned reference from GetVertexShader
        cap.ps = ps;   // owned reference from GetPixelShader
        cap.tex[0] = tex;
        cap.vp = vp;
        bool ok = true;
        bool psConstFail = false;

        // The pixel shader's constants: the client's M2 pixel shader takes its colour, alpha and texture
        // weights from them, and they are different for every draw.
        if (cap.ps)
        {
            UINT pn = PsConstCount(dev);
            cap.psConsts.resize(pn * 4, 0.0f);
            if (FAILED(d->GetPixelShaderConstantF(dev, 0, cap.psConsts.data(), pn)))
            {
                pn = 32;
                cap.psConsts.assign(pn * 4, 0.0f);
                if (FAILED(d->GetPixelShaderConstantF(dev, 0, cap.psConsts.data(), pn)))
                {
                    cap.psConsts.clear();
                    psConstFail = true;
                    ok = false;
                }
            }
            if (ok)
                cap.psConstCount = pn;
        }

        if (ok && c.up)
        {
            cap.stride = c.upStride;
            if (!cap.stride || cap.stride > kMaxStride || !c.upVerts)
                ok = false;
            size_t vcount = 0;
            if (ok)
            {
                vcount = c.upIdx ? (static_cast<size_t>(c.upMinVertex) + c.numVertices) : c.vertexCount;
                if (vcount && vcount * cap.stride > kMaxDrawVerts)
                    ok = false;
            }
            if (ok && vcount)
            {
                const size_t bytes = vcount * cap.stride;
                if (g_verts.size() + bytes > kMaxVertArena)
                {
                    ++g_failArena;
                    ok = false;
                }
                else
                {
                    cap.vbOff = g_verts.size();
                    cap.vbBytes = bytes;
                    const unsigned char* src = static_cast<const unsigned char*>(c.upVerts);
                    g_verts.insert(g_verts.end(), src, src + bytes);
                }
            }
            if (ok && c.upIdx)
            {
                const UINT icount = VertsOf(c.prim, c.primCount);
                const UINT isz = c.upIdxFmt == D3DFMT_INDEX32 ? 4u : 2u;
                if (!icount || !c.upIndices || g_idx.size() + icount > kMaxIdxArena)
                {
                    ++g_failArena;
                    ok = false;
                }
                else
                {
                    cap.ibOff = g_idx.size();
                    cap.ibCount = icount;
                    g_idx.resize(g_idx.size() + icount);
                    const unsigned char* ip = static_cast<const unsigned char*>(c.upIndices);
                    for (UINT k = 0; k < icount; ++k)
                        g_idx[cap.ibOff + k] = isz == 4 ? reinterpret_cast<const DWORD*>(ip)[k]
                                                        : reinterpret_cast<const WORD*>(ip)[k];
                }
            }
        }
        else if (ok)
        {
            IDirect3DVertexBuffer9* vb = nullptr;
            UINT off = 0, stride = 0;
            if (FAILED(d->GetStreamSource(dev, 0, &vb, &off, &stride)) || !vb)
                ok = false;
            if (ok && (!stride || stride > kMaxStride))
                ok = false;
            UINT first = 0, count = 0;
            if (ok)
            {
                cap.stride = stride;
                if (c.indexed)
                {
                    const long long f = static_cast<long long>(c.baseVertex) + static_cast<long long>(c.minIndex);
                    if (f < 0 || f > 0x7FFFFFFFll)
                        ok = false;
                    else
                    {
                        first = static_cast<UINT>(f);
                        count = c.numVertices;
                    }
                }
                else
                {
                    first = c.startVertex;
                    count = c.vertexCount;
                }
                if (ok && (!count || static_cast<size_t>(count) * stride > kMaxDrawVerts))
                    ok = false;
            }
            if (ok)
            {
                const size_t bytes = static_cast<size_t>(count) * stride;
                if (g_verts.size() + bytes > kMaxVertArena)
                {
                    ++g_failArena;
                    ok = false;
                }
                else if (!CopyVB(vb, off + first * stride, static_cast<UINT>(bytes), g_verts, kMaxVertArena, cap.vbOff))
                {
                    ++g_failLock;
                    ok = false;
                }
                else
                {
                    cap.vbBytes = bytes;
                }
            }
            // A second stream (rare for a model): copied over the same vertex range.
            if (ok)
            {
                IDirect3DVertexBuffer9* vb1 = nullptr;
                UINT off1 = 0, stride1 = 0;
                d->GetStreamSource(dev, 1, &vb1, &off1, &stride1);
                if (vb1 && stride1 && stride1 <= kMaxStride)
                {
                    const size_t bytes1 = static_cast<size_t>(count) * stride1;
                    if (g_verts1.size() + bytes1 <= kMaxVert1Arena &&
                        CopyVB(vb1, off1 + first * stride1, static_cast<UINT>(bytes1), g_verts1, kMaxVert1Arena,
                               cap.vb1Off))
                    {
                        cap.vb1Bytes = bytes1;
                        cap.stride1 = stride1;
                    }
                }
                if (vb1) vb1->lpVtbl->Release(vb1);
            }
            if (ok && c.indexed)
            {
                IDirect3DIndexBuffer9* ib = nullptr;
                d->GetIndices(dev, &ib);
                const UINT icount = VertsOf(c.prim, c.primCount);
                if (!ib || !icount)
                    ok = false;
                else
                {
                    D3DINDEXBUFFER_DESC id = {};
                    ib->lpVtbl->GetDesc(ib, &id);
                    const UINT isz = id.Format == D3DFMT_INDEX32 ? 4u : 2u;
                    if (g_idx.size() + icount > kMaxIdxArena)
                    {
                        ++g_failArena;
                        ok = false;
                    }
                    else
                    {
                        void* ip = nullptr;
                        if (FAILED(ib->lpVtbl->Lock(ib, c.startIndex * isz, icount * isz, &ip,
                                                    D3DLOCK_READONLY | D3DLOCK_NOSYSLOCK)) || !ip)
                        {
                            ++g_failLock;
                            ok = false;
                        }
                        else
                        {
                            cap.ibOff = g_idx.size();
                            cap.ibCount = icount;
                            g_idx.resize(g_idx.size() + icount);
                            for (UINT k = 0; k < icount; ++k)
                            {
                                const DWORD v = isz == 4 ? reinterpret_cast<const DWORD*>(ip)[k]
                                                         : reinterpret_cast<const WORD*>(ip)[k];
                                const long long rel = static_cast<long long>(v) - static_cast<long long>(c.minIndex);
                                g_idx[cap.ibOff + k] = (rel >= 0 && rel < static_cast<long long>(c.numVertices))
                                                           ? static_cast<DWORD>(rel) : 0u;
                            }
                            ib->lpVtbl->Unlock(ib);
                        }
                    }
                    ib->lpVtbl->Release(ib);
                }
            }
            if (vb) vb->lpVtbl->Release(vb);
        }
        if (!ok)
        {
            if (psConstFail)
                ++g_failPs;
            else
                ++g_failOther;
            SafeRelease(cap.vs);
            SafeRelease(cap.ps);
            SafeRelease(cap.tex[0]);
            return;
        }

        // --- pipeline state --------------------------------------------------------------------------
        d->GetFVF(dev, &cap.fvf);
        d->GetVertexDeclaration(dev, &cap.decl);
        for (int s = 1; s < kStages; ++s)
            d->GetTexture(dev, s, &cap.tex[s]);
        for (int i = 0; i < kRsCount; ++i)
            d->GetRenderState(dev, kRs[i], &cap.rs[i]);
        for (int s = 0; s < kStages; ++s)
        {
            for (int k = 0; k < kTssCount; ++k)
                d->GetTextureStageState(dev, s, kTss[k], &cap.tss[s][k]);
            for (int k = 0; k < kSampCount; ++k)
                d->GetSamplerState(dev, s, kSamp[k], &cap.samp[s][k]);
        }
        if (cap.vs)
        {
            cap.vsConsts.resize(kVsConsts * 4);
            d->GetVertexShaderConstantF(dev, 0, cap.vsConsts.data(), kVsConsts);
        }
        else
        {
            d->GetTransform(dev, D3DTS_WORLD, &cap.world);
            d->GetTransform(dev, D3DTS_VIEW, &cap.view);
            d->GetTransform(dev, D3DTS_PROJECTION, &cap.proj);
            for (int s = 0; s < kStages; ++s)
                d->GetTransform(dev, static_cast<D3DTRANSFORMSTATETYPE>(D3DTS_TEXTURE0 + s), &cap.texXf[s]);
        }
        cap.lighting = false;
        for (int i = 0; i < kRsCount; ++i)
            if (kRs[i] == D3DRS_LIGHTING && cap.rs[i])
                cap.lighting = true;
        if (cap.lighting)
        {
            for (int i = 0; i < 8; ++i)
            {
                d->GetLight(dev, i, &cap.lights[i]);
                d->GetLightEnable(dev, i, &cap.lightOn[i]);
            }
        }

        // A spell orb's light (spelllight.cpp): its model's place from the vertex shader's first bone, or a
        // fixed-function draw's centroid. Cheap: one table lookup on the spell texture's hash. The draw's
        // own vertices are passed too (null when they were not kept): the named skills read them for
        // Shadow Bolt's casting hand and Drain Life's beam.
        if (cap.model && cap.vs && !cap.vsConsts.empty())
            SpellLightNoteModel(ti, vbVerts ? vbVerts : drawVerts, drawVerts, geo >= 0 ? SpellGeoDefOf(geo) : -2,
                                cap.vsConsts.data(), static_cast<unsigned>(cap.vsConsts.size()),
                                cap.vbBytes && cap.stride >= 12 ? g_verts.data() + cap.vbOff : nullptr,
                                cap.stride >= 12 ? static_cast<unsigned>(cap.vbBytes / cap.stride) : 0u, cap.stride);
        else if (!cap.model && !cap.vs && cap.vbBytes && cap.stride >= 12)
            SpellLightNoteParticle(ti, g_verts.data() + cap.vbOff, static_cast<unsigned>(cap.vbBytes / cap.stride),
                                   cap.stride, cap.world);

        // One line the first time each spell model is kept, for tuning the tables and the match.
        if (geo >= 0 && geo < 1024 && !g_geoKeptLogged[geo])
        {
            g_geoKeptLogged[geo] = true;
            Log("spellabove: first model (geometry) %s: %s nv %u (vb %u), tex %s, prim %d pc %u, vs %p ps %p, blend %u/%u",
                SpellGeoName(geo), c.up ? (c.upIdx ? "DrawIndexedUP" : "DrawUP") : (c.indexed ? "DrawIndexed" : "Draw"),
                drawVerts, vbVerts, ti >= 0 ? SpellTexName(ti) : "?", static_cast<int>(c.prim), c.primCount, vs, ps,
                cap.rs[10], cap.rs[11]);
        }
        if (ti >= 0 && ti < 1024 && !g_texLogged[ti])
        {
            g_texLogged[ti] = true;
            Log("spellabove: first %s %s: %s nv %u (vb %u) prim %d pc %u, fvf 0x%X vs %p ps %p decl %p, blend %u %u/%u "
                "ztest %u func %u zwrite %u atest %u fog %u, world (%.1f %.1f %.1f)", cap.model ? "model" : "particle",
                SpellTexName(ti), c.up ? (c.upIdx ? "DrawIndexedUP" : "DrawUP") : (c.indexed ? "DrawIndexed" : "Draw"),
                drawVerts, vbVerts, static_cast<int>(c.prim), c.primCount, cap.fvf, cap.vs, cap.ps, cap.decl,
                cap.rs[9], cap.rs[10], cap.rs[11], cap.rs[0], cap.rs[1], cap.rs[2], cap.rs[6], cap.rs[18],
                cap.world.m[3][0], cap.world.m[3][1], cap.world.m[3][2]);
        }
        if (ti >= 0 && ti < 1024)
            ++g_texCount[ti];
        ++g_matched;
        if (cap.model) ++g_modelN; else ++g_ffN;
        if (cap.vs) ++g_vsN;
        if (cap.up) ++g_upN;
        if (cap.model) ++g_modelCount; else ++g_ffCount;
        g_caps.push_back(std::move(cap));
        if (g_cfg.spellabove.log)
            g_capMs += (Now() - t0) * 1000.0;
    }

    bool EnsureVB(IDirect3DDevice9* dev, IDirect3DVertexBuffer9*& vb, UINT& cap, size_t need)
    {
        if (vb && cap >= need)
            return true;
        SafeRelease(vb);
        cap = static_cast<UINT>((need + 0xFFFFu) & ~static_cast<size_t>(0xFFFFu));
        if (cap < need) cap = static_cast<UINT>(need);
        if (FAILED(dev->lpVtbl->CreateVertexBuffer(dev, cap, D3DUSAGE_DYNAMIC | D3DUSAGE_WRITEONLY, 0,
                                                   D3DPOOL_DEFAULT, &vb, nullptr)))
        {
            vb = nullptr;
            cap = 0;
            return false;
        }
        return true;
    }

    bool EnsureIB(IDirect3DDevice9* dev, IDirect3DIndexBuffer9*& ib, UINT& cap, size_t needBytes)
    {
        if (ib && cap >= needBytes)
            return true;
        SafeRelease(ib);
        cap = static_cast<UINT>((needBytes + 0xFFFFu) & ~static_cast<size_t>(0xFFFFu));
        if (cap < needBytes) cap = static_cast<UINT>(needBytes);
        if (FAILED(dev->lpVtbl->CreateIndexBuffer(dev, cap, D3DUSAGE_DYNAMIC | D3DUSAGE_WRITEONLY,
                                                  D3DFMT_INDEX32, D3DPOOL_DEFAULT, &ib, nullptr)))
        {
            ib = nullptr;
            cap = 0;
            return false;
        }
        return true;
    }

    // The render states the hooks mirror, put back through the vtable before the state block restores the
    // rest, so the client's next frame sees its own values.
    const D3DRENDERSTATETYPE kMirrored[] = {
        D3DRS_FOGENABLE, D3DRS_FOGSTART, D3DRS_FOGEND, D3DRS_FOGDENSITY, D3DRS_FOGCOLOR,
    };
    constexpr int kMirroredCount = static_cast<int>(sizeof(kMirrored) / sizeof(kMirrored[0]));
}

void SpellAboveFrameBegin()
{
    // The settings once, as the owner's 2026-12-23 "eee" build logged them: what the spell lights run with.
    static bool g_settingsLogged = false;
    if (!g_settingsLogged && g_cfg.spellabove.log)
    {
        g_settingsLogged = true;
        const SpellAboveSettings& sa = g_cfg.spellabove;
        Log("spellabove: enabled %d, ff %d, models %d, light %d, lightGlow %.0f, lightSurface %.0f, lightReach %.0f, "
            "lightDayFull %.0f", sa.enabled ? 1 : 0, sa.ff ? 1 : 0, sa.models ? 1 : 0, sa.light ? 1 : 0,
            sa.lightGlow, sa.lightSurface, sa.lightReach, sa.lightDayFull);
    }
    ReleaseCaps();
    SpellLightFrameBegin();
    g_verts.clear();
    g_verts1.clear();
    g_idx.clear();
    ++g_frameNo;
    ++g_frames;
    SpellTexFrame();
}

void SpellAboveReset()
{
    ReleaseCaps();
    SpellLightReset();
    g_verts.clear();
    g_verts1.clear();
    g_idx.clear();
    SafeRelease(g_bigVB);
    SafeRelease(g_bigVB1);
    SafeRelease(g_bigIB);
    SafeRelease(g_sb);
    SafeRelease(g_probeRT);
    SafeRelease(g_probeSys);
    g_probeW = g_probeH = 0;
    g_probeLast = 0.0;
    g_bigVBSize = g_bigVB1Size = g_bigIBSize = 0;
    g_failed = false;
    g_loggedSbFail = false;
    g_loggedNoDepth = false;
    g_lastLog = 0.0;
    std::memset(g_texLogged, 0, sizeof(g_texLogged));
    std::memset(g_missLogged, 0, sizeof(g_missLogged));
    std::memset(g_missWin, 0, sizeof(g_missWin));
    std::memset(g_missWinNv, 0, sizeof(g_missWinNv));
    std::memset(g_missWinVb, 0, sizeof(g_missWinVb));
    std::memset(g_geoLogged, 0, sizeof(g_geoLogged));
    std::memset(g_geoKeptLogged, 0, sizeof(g_geoKeptLogged));
    g_vbGeo.clear();
    std::memset(g_texCount, 0, sizeof(g_texCount));
    g_unkSeen.clear();
}

void SpellAboveNoteDrawVB(IDirect3DDevice9* dev, bool indexed, D3DPRIMITIVETYPE prim, INT baseVertex, UINT minIndex,
                          UINT numVertices, UINT startIndex, UINT primCount, UINT startVertex, UINT vertexCount)
{
    if (!g_cfg.master || !g_cfg.spellabove.enabled || g_failed)
        return;
    Diag();
    DrawCall c;
    c.indexed = indexed;
    c.prim = prim;
    c.baseVertex = baseVertex;
    c.minIndex = minIndex;
    c.numVertices = numVertices;
    c.startIndex = startIndex;
    c.primCount = primCount;
    c.startVertex = startVertex;
    c.vertexCount = vertexCount;
    CaptureDraw(dev, c);
}

void SpellAboveNoteDrawUP(IDirect3DDevice9* dev, D3DPRIMITIVETYPE prim, UINT primCount, const void* verts, UINT stride)
{
    if (!g_cfg.master || !g_cfg.spellabove.enabled || g_failed)
        return;
    Diag();
    DrawCall c;
    c.up = true;
    c.prim = prim;
    c.primCount = primCount;
    c.vertexCount = VertsOf(prim, primCount);
    c.upVerts = verts;
    c.upStride = stride;
    CaptureDraw(dev, c);
}

void SpellAboveNoteDrawIdxUP(IDirect3DDevice9* dev, D3DPRIMITIVETYPE prim, UINT minVertex, UINT numVertices,
                             UINT primCount, const void* indices, D3DFORMAT indexFmt, const void* verts, UINT stride)
{
    if (!g_cfg.master || !g_cfg.spellabove.enabled || g_failed)
        return;
    Diag();
    DrawCall c;
    c.up = true;
    c.upIdx = true;
    c.indexed = true;
    c.prim = prim;
    c.upMinVertex = minVertex;
    c.numVertices = numVertices;
    c.primCount = primCount;
    c.upIndices = indices;
    c.upIdxFmt = indexFmt;
    c.upVerts = verts;
    c.upStride = stride;
    CaptureDraw(dev, c);
}

void SpellAboveReplay(IDirect3DDevice9* dev, bool nightDarkened)
{
    ++g_replayCalls;
    if (nightDarkened) ++g_replayDark;
    if (g_caps.empty()) ++g_replayNoCaps;
    Diag();
    const size_t n = g_caps.size();
    if (!n || !g_cfg.master || !g_cfg.spellabove.enabled || g_failed || !nightDarkened)
        return;
    const double t0 = g_cfg.spellabove.log ? Now() : 0.0;
    auto* d = dev->lpVtbl;
    if (!g_sb && FAILED(d->CreateStateBlock(dev, D3DSBT_ALL, &g_sb)))
    {
        g_sb = nullptr;
        if (!g_loggedSbFail)
        {
            g_loggedSbFail = true;
            Log("spellabove: could not create a state block: spell effects stay under the night layer");
        }
        return;
    }

    // --- upload the frame's copies into our own buffers -------------------------------------------------
    bool haveVB = false, haveVB1 = false, haveIB = false;
    if (!g_verts.empty())
    {
        if (!EnsureVB(dev, g_bigVB, g_bigVBSize, g_verts.size()))
        {
            ++g_replayFail;
            return;
        }
        void* p = nullptr;
        if (FAILED(g_bigVB->lpVtbl->Lock(g_bigVB, 0, 0, &p, D3DLOCK_DISCARD)) || !p)
        {
            ++g_replayFail;
            return;
        }
        memcpy(p, g_verts.data(), g_verts.size());
        g_bigVB->lpVtbl->Unlock(g_bigVB);
        haveVB = true;
    }
    if (!g_verts1.empty())
    {
        if (!EnsureVB(dev, g_bigVB1, g_bigVB1Size, g_verts1.size()))
        {
            ++g_replayFail;
            return;
        }
        void* p = nullptr;
        if (FAILED(g_bigVB1->lpVtbl->Lock(g_bigVB1, 0, 0, &p, D3DLOCK_DISCARD)) || !p)
        {
            ++g_replayFail;
            return;
        }
        memcpy(p, g_verts1.data(), g_verts1.size());
        g_bigVB1->lpVtbl->Unlock(g_bigVB1);
        haveVB1 = true;
    }
    if (!g_idx.empty())
    {
        if (!EnsureIB(dev, g_bigIB, g_bigIBSize, g_idx.size() * sizeof(DWORD)))
        {
            ++g_replayFail;
            return;
        }
        void* p = nullptr;
        if (FAILED(g_bigIB->lpVtbl->Lock(g_bigIB, 0, 0, &p, D3DLOCK_DISCARD)) || !p)
        {
            ++g_replayFail;
            return;
        }
        memcpy(p, g_idx.data(), g_idx.size() * sizeof(DWORD));
        g_bigIB->lpVtbl->Unlock(g_bigIB);
        haveIB = true;
    }

    // --- save ----------------------------------------------------------------------------------------
    IDirect3DSurface9* oldRT = nullptr;
    IDirect3DSurface9* oldDS = nullptr;
    d->GetRenderTarget(dev, 0, &oldRT);
    d->GetDepthStencilSurface(dev, &oldDS);
    D3DSURFACE_DESC rtD = {}, dsD = {};
    if (oldRT) oldRT->lpVtbl->GetDesc(oldRT, &rtD);
    const bool haveDS = oldDS && SUCCEEDED(oldDS->lpVtbl->GetDesc(oldDS, &dsD));
    if (!haveDS && !g_loggedNoDepth)
    {
        g_loggedNoDepth = true;
        Log("spellabove: no depth buffer bound at replay (depth test off for the replayed effects)");
    }
    g_sb->lpVtbl->Capture(g_sb);
    DWORD savedMirror[kMirroredCount] = {};
    for (int i = 0; i < kMirroredCount; ++i)
        d->GetRenderState(dev, kMirrored[i], &savedMirror[i]);
    IDirect3DBaseTexture9* oldTex[kStages] = {};
    for (int s = 0; s < kStages; ++s)
        d->GetTexture(dev, s, &oldTex[s]);
    IDirect3DVertexShader9* oldVS = nullptr;
    IDirect3DPixelShader9* oldPS = nullptr;
    d->GetVertexShader(dev, &oldVS);
    d->GetPixelShader(dev, &oldPS);
    DWORD oldFVF = 0;
    d->GetFVF(dev, &oldFVF);
    IDirect3DVertexDeclaration9* oldDecl = nullptr;
    d->GetVertexDeclaration(dev, &oldDecl);
    D3DVIEWPORT9 oldVp = {};
    d->GetViewport(dev, &oldVp);
    static float savedVS[kVsConsts * 4];
    static float savedPS[kMaxPsConsts * 4];
    UINT psSave = PsConstCount(dev);
    if (FAILED(d->GetPixelShaderConstantF(dev, 0, savedPS, psSave)))
    {
        psSave = 32;
        if (FAILED(d->GetPixelShaderConstantF(dev, 0, savedPS, psSave)))
            psSave = 0;
    }
    d->GetVertexShaderConstantF(dev, 0, savedVS, kVsConsts);

    // --- the depth the replay tests against -----------------------------------------------------------
    // The world's own depth: the depth-stencil surface the world's draws used (depth.cpp). With Full Screen
    // Glow the world is drawn into an off-screen target with a depth buffer of its own; by the time the
    // replay runs the client may have bound the back buffer's depth again, which holds nothing of the
    // world, and every replayed draw failed the depth test: the counters said replayed, the screen showed
    // nothing. Without a world depth no depth is bound, so the test is off rather than left on an unknown
    // buffer.
    IDirect3DSurface9* worldDS = DepthWorldSurface();
    IDirect3DSurface9* bb = nullptr;
    d->GetBackBuffer(dev, 0, 0, D3DBACKBUFFER_TYPE_MONO, &bb);
    {
        static double lastTargetLog = 0.0;
        const double now = Now();
        if (g_cfg.spellabove.log && (lastTargetLog <= 0.0 || now - lastTargetLog >= 3.0))
        {
            lastTargetLog = now;
            D3DSURFACE_DESC dsd = {}, wsd = {};
            if (oldDS) oldDS->lpVtbl->GetDesc(oldDS, &dsd);
            if (worldDS) worldDS->lpVtbl->GetDesc(worldDS, &wsd);
            Log("spellabove: replay target %p (%ux%u fmt %u), back buffer %p%s; depth bound %p (%ux%u fmt %u ms %d), "
                "world depth %p (%ux%u fmt %u ms %d) -> %s", oldRT, rtD.Width, rtD.Height,
                static_cast<unsigned>(rtD.Format), bb, bb == oldRT ? " (same)" : " (DIFFERENT)",
                oldDS, dsd.Width, dsd.Height, static_cast<unsigned>(dsd.Format),
                static_cast<int>(dsd.MultiSampleType), worldDS, wsd.Width, wsd.Height,
                static_cast<unsigned>(wsd.Format), static_cast<int>(wsd.MultiSampleType),
                worldDS == oldDS ? "already bound" : worldDS ? "world depth bound for the replay"
                                                             : "no world depth, depth test off");
        }
    }
    if (worldDS != oldDS)
        d->SetDepthStencilSurface(dev, worldDS);

    // Pixel probe, only with [spellabove] probe: the back buffer before and after the replay.
    bool probeNow = false;
    if (g_cfg.spellabove.probe > 0)
    {
        const double now = Now();
        if (g_probeLast <= 0.0)
            g_probeLast = now;
        else if (now - g_probeLast >= 3.0)
        {
            g_probeLast = now;
            probeNow = true;
        }
    }
    unsigned long long probeBefore = 0, probeAfter = 0;
    const bool haveProbe = probeNow && ProbeGrab(dev, bb, g_probeBefore, probeBefore);

    // --- draw ----------------------------------------------------------------------------------------
    D3DVIEWPORT9 full = { 0, 0, rtD.Width ? rtD.Width : g_bbW, rtD.Height ? rtD.Height : g_bbH, 0.0f, 1.0f };
    if (!full.Width || !full.Height)
        full = oldVp;
    d->SetViewport(dev, &full);
    unsigned done = 0, doneFf = 0, doneModel = 0;
    for (const Cap& cap : g_caps)
    {
        for (int i = 0; i < kRsCount; ++i)
            d->SetRenderState(dev, kRs[i], cap.rs[i]);
        for (int s = 0; s < kStages; ++s)
        {
            d->SetTexture(dev, s, cap.tex[s]);
            for (int k = 0; k < kTssCount; ++k)
                d->SetTextureStageState(dev, s, kTss[k], cap.tss[s][k]);
            for (int k = 0; k < kSampCount; ++k)
                d->SetSamplerState(dev, s, kSamp[k], cap.samp[s][k]);
        }
        if (cap.lighting)
        {
            for (int i = 0; i < 8; ++i)
            {
                if (cap.lightOn[i])
                {
                    d->SetLight(dev, i, &cap.lights[i]);
                    d->LightEnable(dev, i, TRUE);
                }
                else
                    d->LightEnable(dev, i, FALSE);
            }
        }
        if (cap.ps)
        {
            d->SetPixelShader(dev, cap.ps);
            if (!cap.psConsts.empty())
                d->SetPixelShaderConstantF(dev, 0, cap.psConsts.data(), cap.psConstCount);
        }
        else
        {
            d->SetPixelShader(dev, nullptr);
        }
        if (cap.vs)
        {
            d->SetVertexShader(dev, cap.vs);
            d->SetVertexShaderConstantF(dev, 0, cap.vsConsts.data(), kVsConsts);
        }
        else
        {
            d->SetVertexShader(dev, nullptr);
            d->SetTransform(dev, D3DTS_WORLD, &cap.world);
            d->SetTransform(dev, D3DTS_VIEW, &cap.view);
            d->SetTransform(dev, D3DTS_PROJECTION, &cap.proj);
            for (int s = 0; s < kStages; ++s)
                d->SetTransform(dev, static_cast<D3DTRANSFORMSTATETYPE>(D3DTS_TEXTURE0 + s), &cap.texXf[s]);
        }
        if (cap.decl)
            d->SetVertexDeclaration(dev, cap.decl);
        else
            d->SetFVF(dev, cap.fvf);
        d->SetViewport(dev, &cap.vp);

        bool drew = false;
        if (cap.up)
        {
            if (cap.vbBytes && haveVB)
            {
                const void* vp = g_verts.data() + cap.vbOff;
                if (cap.upIdx)
                {
                    if (haveIB && cap.ibCount)
                    {
                        d->DrawIndexedPrimitiveUP(dev, cap.prim, cap.minVertex, cap.numVertices, cap.primCount,
                                                  g_idx.data() + cap.ibOff, D3DFMT_INDEX32, vp, cap.stride);
                        drew = true;
                    }
                }
                else
                {
                    d->DrawPrimitiveUP(dev, cap.prim, cap.primCount, vp, cap.stride);
                    drew = true;
                }
            }
        }
        else if (haveVB)
        {
            d->SetStreamSource(dev, 0, g_bigVB, static_cast<UINT>(cap.vbOff), cap.stride);
            if (cap.vb1Bytes && haveVB1)
                d->SetStreamSource(dev, 1, g_bigVB1, static_cast<UINT>(cap.vb1Off), cap.stride1);
            else
                d->SetStreamSource(dev, 1, nullptr, 0, 0);
            if (cap.indexed)
            {
                if (haveIB)
                {
                    d->SetIndices(dev, g_bigIB);
                    SpellAboveRawDrawIdxPrim(dev, cap.prim, 0, 0, cap.numVertices, static_cast<UINT>(cap.ibOff),
                                             cap.primCount);
                    drew = true;
                }
            }
            else
            {
                SpellAboveRawDrawPrim(dev, cap.prim, 0, cap.primCount);
                drew = true;
            }
        }
        if (drew)
        {
            ++done;
            if (cap.model) ++doneModel; else ++doneFf;
        }
        else
        {
            ++g_replayFail;
        }
    }
    g_replayed += done;
    g_replayedFf += doneFf;
    g_replayedModel += doneModel;

    // --- probe: did the replay change the picture? ---------------------------------------------------
    if (haveProbe && ProbeGrab(dev, bb, g_probeAfter, probeAfter))
    {
        unsigned changed = 0, maxDelta = 0;
        long long sumDelta = 0;
        for (int i = 0; i < kProbeN; ++i)
        {
            const DWORD a = g_probeBefore[i], b = g_probeAfter[i];
            const int dr = static_cast<int>((b >> 16) & 0xFF) - static_cast<int>((a >> 16) & 0xFF);
            const int dg = static_cast<int>((b >> 8) & 0xFF) - static_cast<int>((a >> 8) & 0xFF);
            const int db = static_cast<int>(b & 0xFF) - static_cast<int>(a & 0xFF);
            const int ar = dr < 0 ? -dr : dr, ag = dg < 0 ? -dg : dg, ab = db < 0 ? -db : db;
            const int m = ar > ag ? (ar > ab ? ar : ab) : (ag > ab ? ag : ab);
            if (m > 2) ++changed;
            if (static_cast<unsigned>(m) > maxDelta) maxDelta = static_cast<unsigned>(m);
            sumDelta += dr + dg + db;
        }
        Log("spellabove: probe: replay of %u draws changed %u of %d samples, max delta %u, sum delta %lld "
            "(before %llu, after %llu)", done, changed, kProbeN, maxDelta, sumDelta, probeBefore, probeAfter);
        if (g_cfg.spellabove.probe > 1)
        {
            // A plain additive quad over the whole screen, after the replay: if this changes nothing either,
            // the draws do not reach the picture at all, whatever state the replay gave them.
            d->SetPixelShader(dev, nullptr);
            d->SetVertexShader(dev, nullptr);
            for (int s = 0; s < kStages; ++s)
                d->SetTexture(dev, s, nullptr);
            d->SetRenderState(dev, D3DRS_ZENABLE, D3DZB_FALSE);
            d->SetRenderState(dev, D3DRS_ZWRITEENABLE, FALSE);
            d->SetRenderState(dev, D3DRS_ALPHATESTENABLE, FALSE);
            d->SetRenderState(dev, D3DRS_ALPHABLENDENABLE, TRUE);
            d->SetRenderState(dev, D3DRS_SRCBLEND, D3DBLEND_ONE);
            d->SetRenderState(dev, D3DRS_DESTBLEND, D3DBLEND_ONE);
            d->SetRenderState(dev, D3DRS_BLENDOP, D3DBLENDOP_ADD);
            d->SetRenderState(dev, D3DRS_CULLMODE, D3DCULL_NONE);
            d->SetRenderState(dev, D3DRS_FOGENABLE, FALSE);
            d->SetRenderState(dev, D3DRS_STENCILENABLE, FALSE);
            d->SetRenderState(dev, D3DRS_SCISSORTESTENABLE, FALSE);
            d->SetRenderState(dev, D3DRS_COLORWRITEENABLE, 0xF);
            d->SetRenderState(dev, D3DRS_LIGHTING, FALSE);
            d->SetFVF(dev, D3DFVF_XYZRHW | D3DFVF_DIFFUSE);
            struct QuadVert { float x, y, z, rhw; DWORD c; };
            const float w = static_cast<float>(full.Width), h = static_cast<float>(full.Height);
            const QuadVert q[4] = {
                { -0.5f, -0.5f, 0.0f, 1.0f, 0x40FF00FF }, { w - 0.5f, -0.5f, 0.0f, 1.0f, 0x40FF00FF },
                { -0.5f, h - 0.5f, 0.0f, 1.0f, 0x40FF00FF }, { w - 0.5f, h - 0.5f, 0.0f, 1.0f, 0x40FF00FF },
            };
            SpellAboveRawDrawUP(dev, D3DPT_TRIANGLESTRIP, 2, q, sizeof(QuadVert));
            unsigned long long probeQuad = 0;
            if (ProbeGrab(dev, bb, g_probeAfter, probeQuad))
                Log("spellabove: probe: the test quad: before %llu, after %llu (%s)", probeBefore, probeQuad,
                    probeQuad != probeBefore ? "changed" : "NO CHANGE");
        }
    }

    // --- restore -------------------------------------------------------------------------------------
    for (int i = 0; i < kMirroredCount; ++i)
        d->SetRenderState(dev, kMirrored[i], savedMirror[i]);
    for (int s = 0; s < kStages; ++s)
        d->SetTexture(dev, s, oldTex[s]);
    d->SetVertexShader(dev, oldVS);
    d->SetPixelShader(dev, oldPS);
    d->SetFVF(dev, oldFVF);
    if (oldDecl)
        d->SetVertexDeclaration(dev, oldDecl);
    d->SetViewport(dev, &oldVp);
    if (worldDS != oldDS)
        d->SetDepthStencilSurface(dev, oldDS);
    g_sb->lpVtbl->Apply(g_sb);
    d->SetVertexShaderConstantF(dev, 0, savedVS, kVsConsts);
    if (psSave)
        d->SetPixelShaderConstantF(dev, 0, savedPS, psSave);

    SafeRelease(worldDS);
    SafeRelease(bb);
    SafeRelease(oldRT);
    SafeRelease(oldDS);
    for (int s = 0; s < kStages; ++s)
        SafeRelease(oldTex[s]);
    SafeRelease(oldVS);
    SafeRelease(oldPS);
    SafeRelease(oldDecl);
    if (g_cfg.spellabove.log)
        g_replayMs += (Now() - t0) * 1000.0;
}
