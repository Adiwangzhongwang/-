// spells: the game's additive draws held until our shade is on the world (2026-10-12, the owner: spells darkened in
// caves and in shade).
//
// The sun shadows and the fog judge each pixel by the depth, and a spell writes none: drawn over it, they gave the
// spell the shade and the fog of the wall behind it. Our passes cannot go in before the spells, as the client draws
// the particles in one list with every model that has a blended batch, whole models among them (NOTES.md, *Spells
// dark in caves and in shade*). But an additive draw adds its light to what is there, and a sum does not depend on
// its order: so each additive draw the world makes is held here, and drawn when the world ends, after the sun
// shadows and the fog's shade (comfyatmos.cpp, WorldEnded). The client's Full Screen Glow then blooms them as
// before, and the light in the fog goes on after.
//
// A held draw is its device state and its call. The state is a state block recorded once with every state a draw
// reads (Record), and captured again for each draw: a D3DSBT_ALL block, made and applied for each, cost 26 and 18
// microseconds a draw, 3.6 ms for Stormwind's 83 (2026-10-12). The blocks are kept and reused; they hold references to
// the client's buffers and textures, and a D3DPOOL_DEFAULT object still referenced fails a Reset, so a Reset lets
// them all go (SpellsDrop). A draw from the client's memory (UP) is copied. A draw from a dynamic vertex or index
// buffer has its vertices and indices copied out of the buffers at the hold (PrepareBufferDraw) and is drawn back as
// an UP draw: the client rewrites its dynamic buffers later in the frame (a spell's ground decal lives in one), and
// a held draw that read them was either drawn early, before the shade, its brightness flickering from frame to
// frame, or read vertices already rewritten. The copies are read from the client's mapped memory, slow to read, so
// they are kept in slots reused from frame to frame (no alloc and free per draw) and an indexed draw's vertices are
// copied for the range its indices really reach, not the client's min vertex index count (2026-12-25: copying was
// 3.5 ms a frame and more with a spell cast). A draw from static buffers only keeps reading them, and before the
// client writes to one of those every held draw is drawn (the lock hooks), except for a write with
// D3DLOCK_NOOVERWRITE, by which the client promises to leave alone what it has drawn from. A change of render target
// or depth buffer draws them first too. Drawn early, a spell is shaded again, as before.

#define CINTERFACE
#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <d3d9.h>

#include "common.h"
#include "spells.h"

#include <cstdio>
#include <cstring>
#include <vector>

namespace
{
    SpellCalls g_calls = {};

    enum Kind { kDraw, kIdx, kUP, kIdxUP };

    struct Held
    {
        Kind                  kind = kDraw;
        IDirect3DStateBlock9* sb = nullptr;
        D3DPRIMITIVETYPE      prim = D3DPT_TRIANGLELIST;
        INT                   bvi = 0;
        UINT                  mvi = 0, nv = 0, si = 0, sv = 0, pc = 0, stride = 0;
        D3DFORMAT             fmt = D3DFMT_INDEX16;
        std::vector<BYTE>     verts, idx;     // a UP draw's own copy
        const void*           bufs[5] = {};   // streams 0 to 3 and the indices: compared only, never dereferenced

        // The slots are used again frame to frame: only the scalars are cleared, the copies keep their room, so a
        // held draw costs no allocation once its size has been seen (the owner, 2026-12-25: frames dropped while
        // casting a spell and even in empty places; copying was 3.5 ms a frame, mostly alloc and free).
        void Reset()
        {
            kind = kDraw; sb = nullptr; prim = D3DPT_TRIANGLELIST; bvi = 0;
            mvi = nv = si = sv = pc = stride = 0; fmt = D3DFMT_INDEX16;
            verts.clear(); idx.clear();
            for (const void*& b : bufs) b = nullptr;
        }
    };

    constexpr size_t kMaxHeld = 512;
    std::vector<Held> g_held;   // slots, kept from frame to frame
    size_t g_heldN = 0;         // slots in use this frame
    // The buffers the held reference draws read (a copied draw reads none): a lock on one of them draws them first.
    const void* g_bufRefs[kMaxHeld * 5];
    size_t g_bufRefN = 0;
    // Recorded blocks; the first g_held.size() are in use. Each keeps the vertex shader constants up to the highest
    // register the client had set when it was recorded (g_vsEnd), not all 256: applying all 256 for each draw was most
    // of the cost of drawing them back. A block recorded with fewer than the client now sets is recorded again.
    struct Block
    {
        IDirect3DStateBlock9* sb = nullptr;
        UINT                  vs = 0;
    };
    std::vector<Block> g_pool;
    Block g_save;                                // the device as it was, around a flush
    UINT  g_vsEnd = 0;
    constexpr DWORD kStages = 4;                 // texture stages kept; the terrain uses 5, and is never held

    // Every render state a draw can read, but the point size: DXVK takes some point sizes as driver requests (RESZ).
    const D3DRENDERSTATETYPE kStates[] = {
        D3DRS_ZENABLE, D3DRS_FILLMODE, D3DRS_SHADEMODE, D3DRS_ZWRITEENABLE, D3DRS_ALPHATESTENABLE, D3DRS_LASTPIXEL,
        D3DRS_SRCBLEND, D3DRS_DESTBLEND, D3DRS_CULLMODE, D3DRS_ZFUNC, D3DRS_ALPHAREF, D3DRS_ALPHAFUNC,
        D3DRS_DITHERENABLE, D3DRS_ALPHABLENDENABLE, D3DRS_FOGENABLE, D3DRS_SPECULARENABLE, D3DRS_FOGCOLOR,
        D3DRS_FOGTABLEMODE, D3DRS_FOGSTART, D3DRS_FOGEND, D3DRS_FOGDENSITY, D3DRS_RANGEFOGENABLE, D3DRS_STENCILENABLE,
        D3DRS_STENCILFAIL, D3DRS_STENCILZFAIL, D3DRS_STENCILPASS, D3DRS_STENCILFUNC, D3DRS_STENCILREF,
        D3DRS_STENCILMASK, D3DRS_STENCILWRITEMASK, D3DRS_TEXTUREFACTOR, D3DRS_WRAP0, D3DRS_WRAP1, D3DRS_WRAP2,
        D3DRS_WRAP3, D3DRS_WRAP4, D3DRS_WRAP5, D3DRS_WRAP6, D3DRS_WRAP7, D3DRS_CLIPPING, D3DRS_LIGHTING, D3DRS_AMBIENT,
        D3DRS_FOGVERTEXMODE, D3DRS_COLORVERTEX, D3DRS_LOCALVIEWER, D3DRS_NORMALIZENORMALS,
        D3DRS_DIFFUSEMATERIALSOURCE, D3DRS_SPECULARMATERIALSOURCE, D3DRS_AMBIENTMATERIALSOURCE,
        D3DRS_EMISSIVEMATERIALSOURCE, D3DRS_VERTEXBLEND, D3DRS_CLIPPLANEENABLE, D3DRS_POINTSIZE_MIN,
        D3DRS_POINTSPRITEENABLE, D3DRS_POINTSCALEENABLE, D3DRS_POINTSCALE_A, D3DRS_POINTSCALE_B, D3DRS_POINTSCALE_C,
        D3DRS_MULTISAMPLEANTIALIAS, D3DRS_MULTISAMPLEMASK, D3DRS_POINTSIZE_MAX, D3DRS_INDEXEDVERTEXBLENDENABLE,
        D3DRS_COLORWRITEENABLE, D3DRS_TWEENFACTOR, D3DRS_BLENDOP, D3DRS_SCISSORTESTENABLE, D3DRS_SLOPESCALEDEPTHBIAS,
        D3DRS_ANTIALIASEDLINEENABLE, D3DRS_TWOSIDEDSTENCILMODE, D3DRS_CCW_STENCILFAIL, D3DRS_CCW_STENCILZFAIL,
        D3DRS_CCW_STENCILPASS, D3DRS_CCW_STENCILFUNC, D3DRS_COLORWRITEENABLE1, D3DRS_COLORWRITEENABLE2,
        D3DRS_COLORWRITEENABLE3, D3DRS_BLENDFACTOR, D3DRS_SRGBWRITEENABLE, D3DRS_DEPTHBIAS,
        D3DRS_SEPARATEALPHABLENDENABLE, D3DRS_SRCBLENDALPHA, D3DRS_DESTBLENDALPHA, D3DRS_BLENDOPALPHA,
    };
    const D3DTEXTURESTAGESTATETYPE kStageStates[] = {
        D3DTSS_COLOROP, D3DTSS_COLORARG1, D3DTSS_COLORARG2, D3DTSS_ALPHAOP, D3DTSS_ALPHAARG1, D3DTSS_ALPHAARG2,
        D3DTSS_BUMPENVMAT00, D3DTSS_BUMPENVMAT01, D3DTSS_BUMPENVMAT10, D3DTSS_BUMPENVMAT11, D3DTSS_TEXCOORDINDEX,
        D3DTSS_BUMPENVLSCALE, D3DTSS_BUMPENVLOFFSET, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTSS_COLORARG0,
        D3DTSS_ALPHAARG0, D3DTSS_RESULTARG, D3DTSS_CONSTANT,
    };
    const D3DSAMPLERSTATETYPE kSamplerStates[] = {
        D3DSAMP_ADDRESSU, D3DSAMP_ADDRESSV, D3DSAMP_ADDRESSW, D3DSAMP_BORDERCOLOR, D3DSAMP_MAGFILTER,
        D3DSAMP_MINFILTER, D3DSAMP_MIPFILTER, D3DSAMP_MIPMAPLODBIAS, D3DSAMP_MAXMIPLEVEL, D3DSAMP_MAXANISOTROPY,
        D3DSAMP_SRGBTEXTURE,
    };
    const D3DTRANSFORMSTATETYPE kTransforms[] = {
        D3DTS_WORLD, D3DTS_VIEW, D3DTS_PROJECTION, D3DTS_TEXTURE0, D3DTS_TEXTURE1, D3DTS_TEXTURE2, D3DTS_TEXTURE3,
    };

    // A state block of every state above, each set to the value it has now. While recording, the device takes the
    // Set calls into the block and leaves its own state alone. The caller has its passes' flag up, so the hooks
    // pass these calls straight on.
    IDirect3DStateBlock9* Record(IDirect3DDevice9* dev, UINT vsEnd)
    {
        auto* d = dev->lpVtbl;
        if (FAILED(d->BeginStateBlock(dev)))
            return nullptr;
        for (D3DRENDERSTATETYPE rs : kStates)
        {
            DWORD v = 0;
            d->GetRenderState(dev, rs, &v);
            d->SetRenderState(dev, rs, v);
        }
        for (DWORD st = 0; st < kStages; ++st)
        {
            for (D3DTEXTURESTAGESTATETYPE ts : kStageStates)
            {
                DWORD v = 0;
                d->GetTextureStageState(dev, st, ts, &v);
                d->SetTextureStageState(dev, st, ts, v);
            }
            for (D3DSAMPLERSTATETYPE ss : kSamplerStates)
            {
                DWORD v = 0;
                d->GetSamplerState(dev, st, ss, &v);
                d->SetSamplerState(dev, st, ss, v);
            }
            IDirect3DBaseTexture9* t = nullptr;
            d->GetTexture(dev, st, &t);
            d->SetTexture(dev, st, t);
            if (t) t->lpVtbl->Release(t);
        }
        IDirect3DVertexShader9* vs = nullptr;
        d->GetVertexShader(dev, &vs);
        d->SetVertexShader(dev, vs);
        if (vs) vs->lpVtbl->Release(vs);
        IDirect3DPixelShader9* ps = nullptr;
        d->GetPixelShader(dev, &ps);
        d->SetPixelShader(dev, ps);
        if (ps) ps->lpVtbl->Release(ps);
        IDirect3DVertexDeclaration9* decl = nullptr;
        d->GetVertexDeclaration(dev, &decl);
        if (decl)
        {
            d->SetVertexDeclaration(dev, decl);
            decl->lpVtbl->Release(decl);
        }
        DWORD fvf = 0;
        d->GetFVF(dev, &fvf);
        d->SetFVF(dev, fvf);
        for (UINT s = 0; s < 4; ++s)
        {
            IDirect3DVertexBuffer9* vb = nullptr;
            UINT off = 0, stride = 0, freq = 1;
            d->GetStreamSource(dev, s, &vb, &off, &stride);
            d->SetStreamSource(dev, s, vb, off, stride);
            if (vb) vb->lpVtbl->Release(vb);
            d->GetStreamSourceFreq(dev, s, &freq);
            d->SetStreamSourceFreq(dev, s, freq);
        }
        IDirect3DIndexBuffer9* ib = nullptr;
        d->GetIndices(dev, &ib);
        d->SetIndices(dev, ib);
        if (ib) ib->lpVtbl->Release(ib);
        static float f[256 * 4];
        static int   n[16 * 4];
        static BOOL  b[16];
        if (vsEnd > 0)
        {
            d->GetVertexShaderConstantF(dev, 0, f, vsEnd);
            d->SetVertexShaderConstantF(dev, 0, f, vsEnd);
        }
        d->GetVertexShaderConstantI(dev, 0, n, 16);
        d->SetVertexShaderConstantI(dev, 0, n, 16);
        d->GetVertexShaderConstantB(dev, 0, b, 16);
        d->SetVertexShaderConstantB(dev, 0, b, 16);
        d->GetPixelShaderConstantF(dev, 0, f, 32);
        d->SetPixelShaderConstantF(dev, 0, f, 32);
        d->GetPixelShaderConstantI(dev, 0, n, 16);
        d->SetPixelShaderConstantI(dev, 0, n, 16);
        d->GetPixelShaderConstantB(dev, 0, b, 16);
        d->SetPixelShaderConstantB(dev, 0, b, 16);
        for (D3DTRANSFORMSTATETYPE tt : kTransforms)
        {
            D3DMATRIX m = {};
            d->GetTransform(dev, tt, &m);
            d->SetTransform(dev, tt, &m);
        }
        D3DVIEWPORT9 vp = {};
        d->GetViewport(dev, &vp);
        d->SetViewport(dev, &vp);
        RECT sc = {};
        d->GetScissorRect(dev, &sc);
        d->SetScissorRect(dev, &sc);
        D3DMATERIAL9 mat = {};
        d->GetMaterial(dev, &mat);
        d->SetMaterial(dev, &mat);
        IDirect3DStateBlock9* sb = nullptr;
        if (FAILED(d->EndStateBlock(dev, &sb)))
            return nullptr;
        return sb;
    }

    // This frame's and last frame's counts.
    struct Counts
    {
        unsigned held = 0, notHeld = 0;              // not held: the list full, or no state block
        unsigned copied = 0;                         // held with their vertices and indices copied (dynamic buffers)
        unsigned drawn[kSpellsFlushKinds] = {};      // drawn by each cause
        unsigned flushes[kSpellsFlushKinds] = {};    // times each cause drew the list
        double   holdMs = 0.0, copyMs = 0.0, drawMs = 0.0;   // our CPU: holding (the state blocks), the copies alone,
                                                             // and drawing the list back
        unsigned long long copyBytes = 0;            // vertices and indices copied this frame
        unsigned maxCopyBytes = 0;                   // the largest copy of the frame
    };
    Counts g_now, g_last;

    // The state block only: the draw's call and its buffers are dealt with by PrepareBufferDraw (buffer draws), or
    // were copied already (UP draws).
    bool Begin(IDirect3DDevice9* dev, Held& h)
    {
        const size_t i = g_heldN;
        if (i < g_pool.size() && g_pool[i].vs >= g_vsEnd)
        {
            h.sb = g_pool[i].sb;
            h.sb->lpVtbl->Capture(h.sb);
        }
        else
        {
            IDirect3DStateBlock9* sb = Record(dev, g_vsEnd);   // recorded with the values now: no capture needed
            if (!sb)
                return false;
            if (i < g_pool.size())
            {
                g_pool[i].sb->lpVtbl->Release(g_pool[i].sb);
                g_pool[i] = { sb, g_vsEnd };
            }
            else
                g_pool.push_back({ sb, g_vsEnd });
            h.sb = sb;
        }
        return true;
    }

    // The slot at g_heldN was filled: count it as held and make it the frame's.
    bool Keep(double t0)
    {
        ++g_heldN;
        ++g_now.held;
        g_now.holdMs += 1000.0 * (Now() - t0);
        static bool loggedFirst = false;
        if (!loggedFirst)
        {
            loggedFirst = true;
            Log("spells: first additive draw held (kind %d, %u held so far this frame)",
                static_cast<int>(g_held[g_heldN - 1].kind), g_now.held);
        }
        return true;
    }

    bool Refuse()
    {
        ++g_now.notHeld;
        return false;
    }

    // The next free slot, or null when the frame's list is full. The slot is cleared but keeps its copies' room.
    Held* NextSlot()
    {
        if (g_heldN >= kMaxHeld)
            return nullptr;
        if (g_heldN == g_held.size())
            g_held.emplace_back();
        Held& h = g_held[g_heldN];
        h.Reset();
        return &h;
    }

    UINT IndexCount(D3DPRIMITIVETYPE prim, UINT pc)
    {
        switch (prim)
        {
        case D3DPT_POINTLIST:     return pc;
        case D3DPT_LINELIST:      return pc * 2;
        case D3DPT_LINESTRIP:     return pc + 1;
        case D3DPT_TRIANGLELIST:  return pc * 3;
        case D3DPT_TRIANGLESTRIP:
        case D3DPT_TRIANGLEFAN:   return pc + 2;
        default:                  return 0;
        }
    }
    UINT VertsForPrims(D3DPRIMITIVETYPE prim, UINT pc)
    {
        switch (prim)
        {
        case D3DPT_POINTLIST:     return pc;
        case D3DPT_LINELIST:      return pc * 2;
        case D3DPT_LINESTRIP:     return pc + 1;
        case D3DPT_TRIANGLELIST:  return pc * 3;
        case D3DPT_TRIANGLESTRIP:
        case D3DPT_TRIANGLEFAN:   return pc + 2;
        default:                  return 0;
        }
    }

    // Every buffer the draw reads, kept only as addresses to compare: a write to one of them draws the draw early.
    // The addresses are also listed once (g_bufRefs), so a lock checks that list and not every held draw.
    void NoteBufs(IDirect3DDevice9* dev, Held& h)
    {
        auto* d = dev->lpVtbl;
        for (UINT s = 0; s < 4; ++s)
        {
            IDirect3DVertexBuffer9* b = nullptr;
            UINT o = 0, st = 0;
            if (SUCCEEDED(d->GetStreamSource(dev, s, &b, &o, &st)) && b)
            {
                h.bufs[s] = b;
                b->lpVtbl->Release(b);
            }
        }
        IDirect3DIndexBuffer9* b = nullptr;
        if (SUCCEEDED(d->GetIndices(dev, &b)) && b)
        {
            h.bufs[4] = b;
            b->lpVtbl->Release(b);
        }
        for (const void* p : h.bufs)
            if (p && g_bufRefN < kMaxHeld * 5)
                g_bufRefs[g_bufRefN++] = p;
    }

    // A held draw from the client's buffers. When it reads a dynamic buffer (D3DUSAGE_DYNAMIC: the client rewrites
    // those later in the frame, a spell's ground decal lives in one), its vertices and indices are copied here, out
    // of the buffers, and it is drawn back as an UP draw: it never reads the client's buffer again, so it waits for
    // the world's end (a draw that read them was either drawn early, before the shade, its brightness flickering
    // from frame to frame, or read vertices already rewritten). A draw from static buffers only (the client's
    // models, most glows) is not copied: those are never rewritten in the frame, and a lock on them can cost a wait
    // for the GPU; every buffer it reads is noted (NoteBufs) so a write to one draws it early. Only stream 0 may be
    // bound (the client's models and particles use it alone); with more streams, or a failed lock, the draw is kept
    // as a reference too. h holds the call (kind, prim, bvi/mvi/nv/sv/si/pc) on entry.
    //
    // The copies are read from the client's mapped memory, which is slow to read (the driver's dynamic buffers are
    // made for the GPU to read): the fewer bytes the better. An indexed draw's vertices are copied for the range its
    // indices really reach, not for the client's min vertex index count, which can cover far more of the buffer than
    // the draw reads; the indices are rebased to 0 (min vertex index 0) to match.
    bool PrepareBufferDraw(IDirect3DDevice9* dev, Held& h)
    {
        auto* d = dev->lpVtbl;
        IDirect3DVertexBuffer9* vb = nullptr;
        UINT off = 0, stride = 0;
        if (FAILED(d->GetStreamSource(dev, 0, &vb, &off, &stride)) || !vb || !stride)
        {
            if (vb) vb->lpVtbl->Release(vb);
            NoteBufs(dev, h);
            return false;
        }
        D3DVERTEXBUFFER_DESC vdesc = {};
        const bool vbDynamic = SUCCEEDED(vb->lpVtbl->GetDesc(vb, &vdesc)) && (vdesc.Usage & D3DUSAGE_DYNAMIC);
        IDirect3DIndexBuffer9* ib = nullptr;
        D3DINDEXBUFFER_DESC idesc = {};
        bool haveIb = false, ibDynamic = false;
        if (h.kind == kIdx)
        {
            haveIb = SUCCEEDED(d->GetIndices(dev, &ib)) && ib && SUCCEEDED(ib->lpVtbl->GetDesc(ib, &idesc));
            ibDynamic = haveIb && (idesc.Usage & D3DUSAGE_DYNAMIC);
            if (!haveIb && ib)
            {
                ib->lpVtbl->Release(ib);
                ib = nullptr;
            }
        }
        bool multi = false;
        for (UINT s = 1; s < 4 && !multi; ++s)
        {
            IDirect3DVertexBuffer9* other = nullptr;
            UINT o = 0, st = 0;
            const HRESULT hr = d->GetStreamSource(dev, s, &other, &o, &st);
            if (other) other->lpVtbl->Release(other);
            if (SUCCEEDED(hr) && other)
                multi = true;
        }
        if (multi || (!vbDynamic && !ibDynamic))
        {
            vb->lpVtbl->Release(vb);
            if (ib) ib->lpVtbl->Release(ib);
            NoteBufs(dev, h);
            return false;   // static buffers, or more streams: kept as a reference, drawn before any write to them
        }
        const bool indexed = h.kind == kIdx;
        const UINT clientNv = h.nv;
        Kind newKind = h.kind;
        UINT newMvi = h.mvi, nv = 0, ni = 0, isz = 2;
        unsigned long long first = 0;   // the buffer's vertex index the copy starts at
        if (indexed)
        {
            if (h.bvi < 0)
            {
                vb->lpVtbl->Release(vb);
                if (ib) ib->lpVtbl->Release(ib);
                NoteBufs(dev, h);
                return false;
            }
            ni = IndexCount(h.prim, h.pc);
            isz = idesc.Format == D3DFMT_INDEX32 ? 4u : 2u;
            const unsigned long long ibytes = static_cast<unsigned long long>(ni) * isz;
            void* q = nullptr;
            bool iok = false;
            if (haveIb && ni && (idesc.Format == D3DFMT_INDEX16 || idesc.Format == D3DFMT_INDEX32) &&
                ibytes <= (4ull << 20) && static_cast<unsigned long long>(h.si) * isz <= 0xFFFFFFFFull &&
                SUCCEEDED(ib->lpVtbl->Lock(ib, h.si * isz, static_cast<UINT>(ibytes), &q,
                                           D3DLOCK_READONLY | D3DLOCK_NOSYSLOCK)) && q)
            {
                h.idx.assign(static_cast<const BYTE*>(q), static_cast<const BYTE*>(q) + static_cast<size_t>(ibytes));
                ib->lpVtbl->Unlock(ib);
                iok = true;
            }
            if (ib)
            {
                ib->lpVtbl->Release(ib);
                ib = nullptr;
            }
            if (!iok)
            {
                h.idx.clear();
                vb->lpVtbl->Release(vb);
                NoteBufs(dev, h);
                return false;
            }
            UINT lo = 0xFFFFFFFFu, hi = 0;
            if (isz == 4)
            {
                DWORD* p = reinterpret_cast<DWORD*>(h.idx.data());
                for (UINT k = 0; k < ni; ++k)
                {
                    if (p[k] < lo) lo = p[k];
                    if (p[k] > hi) hi = p[k];
                }
                for (UINT k = 0; k < ni; ++k)
                    p[k] -= lo;
            }
            else
            {
                WORD* p = reinterpret_cast<WORD*>(h.idx.data());
                for (UINT k = 0; k < ni; ++k)
                {
                    if (p[k] < lo) lo = p[k];
                    if (p[k] > hi) hi = p[k];
                }
                for (UINT k = 0; k < ni; ++k)
                    p[k] = static_cast<WORD>(p[k] - lo);
            }
            first = static_cast<unsigned long long>(h.bvi) + lo;
            nv = hi - lo + 1;
            newKind = kIdxUP;
            newMvi = 0;
        }
        else
        {
            first = h.sv;
            nv = VertsForPrims(h.prim, h.pc);
            newKind = kUP;
        }
        const unsigned long long start = static_cast<unsigned long long>(off) + first * stride;
        const unsigned long long bytes = static_cast<unsigned long long>(nv) * stride;
        if (!nv || !bytes || bytes > (4ull << 20) || start + bytes > 0xFFFFFFFFull || start + bytes > vdesc.Size)
        {
            vb->lpVtbl->Release(vb);
            h.idx.clear();
            NoteBufs(dev, h);
            return false;
        }
        void* p = nullptr;
        bool ok = false;
        if (SUCCEEDED(vb->lpVtbl->Lock(vb, static_cast<UINT>(start), static_cast<UINT>(bytes), &p,
                                       D3DLOCK_READONLY | D3DLOCK_NOSYSLOCK)) && p)
        {
            const BYTE* src = static_cast<const BYTE*>(p);
            h.verts.assign(src, src + static_cast<size_t>(bytes));
            vb->lpVtbl->Unlock(vb);
            ok = true;
        }
        vb->lpVtbl->Release(vb);
        if (!ok)
        {
            h.verts.clear();
            h.idx.clear();
            NoteBufs(dev, h);
            return false;
        }
        h.kind = newKind;
        h.mvi = newMvi;
        h.nv = nv;
        h.stride = stride;   // the UP draws read the vertices with this stride (0 reads one vertex for all)
        if (indexed)
            h.fmt = idesc.Format;
        for (const void*& b : h.bufs)
            b = nullptr;   // no longer read: never a reason to draw it early
        const unsigned long long copied = bytes + (indexed ? static_cast<unsigned long long>(ni) * isz : 0ull);
        g_now.copyBytes += copied;
        if (copied > g_now.maxCopyBytes)
            g_now.maxCopyBytes = static_cast<unsigned>(copied);
        static bool loggedSample = false;
        if (!loggedSample)
        {
            loggedSample = true;
            Log("spells: first copied draw: kind %d, prim %d, %u vertices (client asked %u), %u indices, stride %u, "
                "%u bytes copied",
                static_cast<int>(newKind), static_cast<int>(h.prim), nv, indexed ? clientNv : nv, ni, stride,
                static_cast<unsigned>(copied));
        }
        return true;
    }
}

void SpellsAttach(const SpellCalls& calls)
{
    g_calls = calls;
}

bool SpellsIsAdditive(IDirect3DDevice9* dev)
{
    DWORD blend = 0, zwrite = 0, dst = 0, op = D3DBLENDOP_ADD;
    dev->lpVtbl->GetRenderState(dev, D3DRS_ALPHABLENDENABLE, &blend);
    if (!blend)
        return false;
    dev->lpVtbl->GetRenderState(dev, D3DRS_ZWRITEENABLE, &zwrite);
    dev->lpVtbl->GetRenderState(dev, D3DRS_DESTBLEND, &dst);
    dev->lpVtbl->GetRenderState(dev, D3DRS_BLENDOP, &op);
    return !zwrite && dst == D3DBLEND_ONE && op == D3DBLENDOP_ADD;
}

bool SpellsHoldDraw(IDirect3DDevice9* dev, D3DPRIMITIVETYPE prim, UINT sv, UINT pc)
{
    const double t0 = Now();
    Held* ph = NextSlot();
    if (!ph)
        return Refuse();
    Held& h = *ph;
    if (!Begin(dev, h))
        return Refuse();
    h.kind = kDraw; h.prim = prim; h.sv = sv; h.pc = pc;
    const double tc = Now();
    if (PrepareBufferDraw(dev, h))
        ++g_now.copied;
    g_now.copyMs += 1000.0 * (Now() - tc);
    return Keep(t0);
}

bool SpellsHoldIdx(IDirect3DDevice9* dev, D3DPRIMITIVETYPE prim, INT bvi, UINT mvi, UINT nv, UINT si, UINT pc)
{
    const double t0 = Now();
    Held* ph = NextSlot();
    if (!ph)
        return Refuse();
    Held& h = *ph;
    if (!Begin(dev, h))
        return Refuse();
    h.kind = kIdx; h.prim = prim; h.bvi = bvi; h.mvi = mvi; h.nv = nv; h.si = si; h.pc = pc;
    const double tc = Now();
    if (PrepareBufferDraw(dev, h))
        ++g_now.copied;
    g_now.copyMs += 1000.0 * (Now() - tc);
    return Keep(t0);
}

bool SpellsHoldUP(IDirect3DDevice9* dev, D3DPRIMITIVETYPE prim, UINT pc, UINT nv, const void* data, UINT stride)
{
    if (!data || !stride || !nv)
        return false;
    const double t0 = Now();
    Held* ph = NextSlot();
    if (!ph)
        return Refuse();
    Held& h = *ph;
    if (!Begin(dev, h))
        return Refuse();
    h.kind = kUP; h.prim = prim; h.pc = pc; h.stride = stride;
    h.verts.assign(static_cast<const BYTE*>(data), static_cast<const BYTE*>(data) + static_cast<size_t>(nv) * stride);
    const unsigned long long bytes = static_cast<unsigned long long>(nv) * stride;
    g_now.copyBytes += bytes;
    if (bytes > g_now.maxCopyBytes)
        g_now.maxCopyBytes = static_cast<unsigned>(bytes);
    return Keep(t0);
}

bool SpellsHoldIdxUP(IDirect3DDevice9* dev, D3DPRIMITIVETYPE prim, UINT mvi, UINT nv, UINT pc, const void* idx,
                     D3DFORMAT fmt, const void* data, UINT stride)
{
    const UINT ni = IndexCount(prim, pc);
    if (!data || !idx || !stride || !ni)
        return false;
    const double t0 = Now();
    Held* ph = NextSlot();
    if (!ph)
        return Refuse();
    Held& h = *ph;
    if (!Begin(dev, h))
        return Refuse();
    h.kind = kIdxUP; h.prim = prim; h.mvi = mvi; h.nv = nv; h.pc = pc; h.fmt = fmt; h.stride = stride;
    h.verts.assign(static_cast<const BYTE*>(data),
                   static_cast<const BYTE*>(data) + static_cast<size_t>(mvi + nv) * stride);
    const size_t isz = static_cast<size_t>(ni) * (fmt == D3DFMT_INDEX32 ? 4 : 2);
    h.idx.assign(static_cast<const BYTE*>(idx), static_cast<const BYTE*>(idx) + isz);
    const unsigned long long bytes = static_cast<unsigned long long>(mvi + nv) * stride + isz;
    g_now.copyBytes += bytes;
    if (bytes > g_now.maxCopyBytes)
        g_now.maxCopyBytes = static_cast<unsigned>(bytes);
    return Keep(t0);
}

void SpellsFlush(IDirect3DDevice9* dev, SpellFlush why)
{
    if (!g_heldN)
        return;
    const double t0 = Now();
    static bool loggedFlush = false;
    if (!loggedFlush)
    {
        loggedFlush = true;
        Log("spells: first flush: %u held draws drawn, cause %d", static_cast<unsigned>(g_heldN),
            static_cast<int>(why));
    }
    static bool loggedEarly = false;
    if (!loggedEarly && why != kSpellsAtWorldEnd)
    {
        loggedEarly = true;
        Log("spells: first early flush: %u held draws drawn, cause %d (not at the world's end)",
            static_cast<unsigned>(g_heldN), static_cast<int>(why));
    }
    // The device as it is now, put back after: each held draw sets its own state, but not the render target or the
    // depth buffer, which are the world's whenever they are drawn (a change of either draws them first).
    if (g_save.sb && g_save.vs >= g_vsEnd)
        g_save.sb->lpVtbl->Capture(g_save.sb);
    else
    {
        if (g_save.sb)
            g_save.sb->lpVtbl->Release(g_save.sb);
        g_save = { Record(dev, g_vsEnd), g_vsEnd };
    }
    for (size_t i = 0; i < g_heldN; ++i)
    {
        Held& h = g_held[i];
        h.sb->lpVtbl->Apply(h.sb);
        switch (h.kind)
        {
        case kDraw:  g_calls.drawPrim(dev, h.prim, h.sv, h.pc); break;
        case kIdx:   g_calls.drawIdxPrim(dev, h.prim, h.bvi, h.mvi, h.nv, h.si, h.pc); break;
        case kUP:    g_calls.drawPrimUP(dev, h.prim, h.pc, h.verts.data(), h.stride); break;
        case kIdxUP: g_calls.drawIdxPrimUP(dev, h.prim, h.mvi, h.nv, h.pc, h.idx.data(), h.fmt, h.verts.data(),
                                           h.stride); break;
        }
    }
    g_now.drawn[why] += static_cast<unsigned>(g_heldN);
    ++g_now.flushes[why];
    g_heldN = 0;
    g_bufRefN = 0;
    if (g_save.sb)
        g_save.sb->lpVtbl->Apply(g_save.sb);
    g_now.drawMs += 1000.0 * (Now() - t0);
}

bool SpellsPending()
{
    return g_heldN != 0;
}

bool SpellsPendingUses(const void* buffer)
{
    for (size_t i = 0; i < g_bufRefN; ++i)
        if (g_bufRefs[i] == buffer)
            return true;
    return false;
}

void SpellsDrop()
{
    g_held.clear();
    g_heldN = 0;
    g_bufRefN = 0;
    for (Block& b : g_pool)
        b.sb->lpVtbl->Release(b.sb);
    g_pool.clear();
    if (g_save.sb)
        g_save.sb->lpVtbl->Release(g_save.sb);
    g_save = Block();
}

void SpellsNoteConstants(UINT end)
{
    if (end > g_vsEnd)
        g_vsEnd = end > 256 ? 256 : end;
}

void SpellsFrameText(char* out, size_t size)
{
    const Counts& c = g_last;
    snprintf(out, size, "spells: last frame %u additive draws held (%u not: the list full or no state block), %u "
             "with vertices and indices copied; drawn "
             "%u at the world's end, %u before a write to their buffer (%u times), %u before a change of target (%u "
             "times), %u otherwise (%u times); our CPU %.3f ms to hold (%.3f copying), %.3f ms to draw; %u vertex "
             "shader constants kept",
             c.held, c.notHeld, c.copied, c.drawn[kSpellsAtWorldEnd], c.drawn[kSpellsBufferWrite],
             c.flushes[kSpellsBufferWrite], c.drawn[kSpellsTarget], c.flushes[kSpellsTarget], c.drawn[kSpellsOther],
             c.flushes[kSpellsOther], c.holdMs, c.copyMs, c.drawMs, g_vsEnd);
}

void SpellsFrameEnd()
{
    g_last = g_now;
    g_now = Counts();
    // Every 30 s a line: the frame rate and the frames over 25 ms beside the hold's counts and its CPU, so a test
    // log shows where frames drop (a fountain's spray, a swimmer's wake) and how much of it is ours.
    static double   nextLog = 0.0, lastFrame = 0.0;
    static unsigned withHeld = 0, held = 0, notHeld = 0, copied = 0, atEnd = 0, early = 0, maxHeld = 0;
    static unsigned frames = 0, slow = 0;
    static double   sumMs = 0.0, worstMs = 0.0, sumHold = 0.0, maxHold = 0.0, sumCopy = 0.0, maxCopy = 0.0;
    static double   sumDraw = 0.0, maxDraw = 0.0;
    static unsigned long long sumBytes = 0, maxBytes = 0;
    const double now = Now();
    const double frameMs = lastFrame > 0.0 ? (now - lastFrame) * 1000.0 : 0.0;
    lastFrame = now;
    if (frameMs > 0.0 && frameMs < 1000.0)   // 1 s or more: a load or an alt-tab, not a frame
    {
        ++frames;
        sumMs += frameMs;
        if (frameMs > worstMs) worstMs = frameMs;
        if (frameMs > 25.0) ++slow;
    }
    if (g_last.held || g_last.drawn[kSpellsAtWorldEnd] || g_last.drawn[kSpellsBufferWrite] ||
        g_last.drawn[kSpellsTarget] || g_last.drawn[kSpellsOther])
        ++withHeld;
    if (g_last.held > maxHeld) maxHeld = g_last.held;
    held += g_last.held;
    notHeld += g_last.notHeld;
    copied += g_last.copied;
    atEnd += g_last.drawn[kSpellsAtWorldEnd];
    early += g_last.drawn[kSpellsBufferWrite] + g_last.drawn[kSpellsTarget] + g_last.drawn[kSpellsOther];
    sumHold += g_last.holdMs;
    sumCopy += g_last.copyMs;
    sumDraw += g_last.drawMs;
    if (g_last.holdMs > maxHold) maxHold = g_last.holdMs;
    if (g_last.copyMs > maxCopy) maxCopy = g_last.copyMs;
    if (g_last.drawMs > maxDraw) maxDraw = g_last.drawMs;
    sumBytes += g_last.copyBytes;
    if (g_last.maxCopyBytes > maxBytes) maxBytes = g_last.maxCopyBytes;
    if (nextLog == 0.0)
        nextLog = now + 30.0;
    if (now >= nextLog)
    {
        nextLog = now + 30.0;
        if (withHeld || slow)
            Log("spells: 30 s: %u frames, %.1f fps on average, %u over 25 ms (the worst %.0f ms); %u with held draws "
                "(at most %u a frame), %u held (%u not held), %u with vertices and indices copied (%llu KB, at most "
                "%llu KB a draw), %u drawn at the world's end, %u drawn early; our CPU a frame %.2f ms to hold (at "
                "most %.2f; copying %.2f, at most %.2f), %.2f ms to draw (at most %.2f)",
                frames, sumMs > 0.0 ? 1000.0 * frames / sumMs : 0.0, slow, worstMs, withHeld, maxHeld, held, notHeld,
                copied, sumBytes >> 10, maxBytes >> 10, atEnd, early, frames ? sumHold / frames : 0.0, maxHold,
                frames ? sumCopy / frames : 0.0, maxCopy, frames ? sumDraw / frames : 0.0, maxDraw);
        withHeld = held = notHeld = copied = atEnd = early = maxHeld = frames = slow = 0;
        sumMs = worstMs = sumHold = maxHold = sumCopy = maxCopy = sumDraw = maxDraw = 0.0;
        sumBytes = maxBytes = 0;
    }
}
