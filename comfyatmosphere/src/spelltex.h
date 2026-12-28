// spelltex: the textures of the client's spell models, to recognise a spell effect draw by its texture (2026-12-20).
// See spelltex.cpp. The model file itself is never read at run time: the fingerprints are baked in.
#pragma once

#include <d3d9.h>

// Index of the spell texture the texture's top mip hashes to, or -1 (not a spell texture), or -2 (deferred:
// the frame's hash budget is spent or the texture is busy; look again on a later frame).
int  SpellTexIndex(IDirect3DBaseTexture9* tex);
// Async index (spell light): the same answer, but a texture the cache does not know is first copied on the
// GPU into a system-memory copy (UpdateTexture: queued, no wait) and hashed a couple of frames later by a
// CPU read, so the frame never waits on the GPU. -2 until the copy is hashed. hashOut (may be null) gets
// the top-mip FNV hash when known, also for a texture the spelltex table does not hold. If the copy cannot
// be made or read, or its hash disagrees with the synchronous one, the lookup switches to the synchronous
// cached SpellTexIndex for the rest of the session (v20.1: never a dead spell light).
int  SpellTexIndexAsync(IDirect3DDevice9* dev, IDirect3DBaseTexture9* tex, unsigned long long* hashOut);
// The synchronous lookup that also reports the top-mip hash it answered from (the async lookup's fallback).
int  SpellTexIndexHashed(IDirect3DBaseTexture9* tex, unsigned long long* hashOut);
// The client may have put another picture into the same texture object (a model draw's vertex count did
// not match): drop the cached answer so the next SpellTexIndexAsync copies and hashes it afresh (throttled).
void SpellTexForget(IDirect3DBaseTexture9* tex);
// Hash the texture again if the cached entry was not just re-hashed (a mesh draw whose vertex count does not
// match may be looking at a stale entry). Returns the index now, or -3 when no re-check was made.
int  SpellTexRecheck(IDirect3DBaseTexture9* tex);
unsigned long long SpellTexObjectKey(IDirect3DBaseTexture9* tex);   // the texture object's own id (0 if none)
bool SpellTexAnyVerts(unsigned verts);                       // a spell view has this vertex count (cheap pre-check)
void SpellTexFrame();                                         // once a world frame: resets the hash budget
void SpellTexReset();                                         // forget every cached texture (the DeBUG button)
// calls, hits, locks, failed locks, budget skips, forced re-hashes; ms in LockRect
void SpellTexStats(unsigned out[6], double* ms);
bool SpellTexVertsMatch(int index, unsigned verts);   // one of the spell views using that texture has this many vertices
void SpellTexColour(int index, float out[3]);         // light colour (hue of the texture's bright texels, at least 0.1)
const char* SpellTexName(int index);                  // short texture name in the table, for the log
bool SpellTexSize(int index, unsigned short* w, unsigned short* h);
unsigned long long SpellTexHash(int index);         // the texture's top-mip hash (0 if unknown)
