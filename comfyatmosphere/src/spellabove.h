// spellabove: the spell effects drawn above the mod's night layer (spellabove.cpp).
//
// Night Darkness (lampglow.cpp) multiplies the whole world image, the spell effects the game drew into it
// included, so at night every spell looks as dim as the ground. This keeps the spell effect draws of the
// world and draws them once more after the mod's passes, before the UI, in two tracks:
//
//   A  fixed-function particles, ground fields (Consecration, ...) and ribbons: no vertex shader, no
//      pixel shader, first texture from the spell table (spelltex.cpp). Budget [spellabove] maxDraws.
//   B  models (the M2 spell views, with M2UsePixelShaders the client's own pixel shader): a vertex
//      shader and/or a pixel shader, first texture from the spell table and a vertex count of a spell
//      view using that texture. The pixel shader and all its float constants are kept with the draw.
//      Budget [spellabove] maxModels, counted apart so models never take the particles' places.
//
// Each draw's geometry, textures, shaders, constants, transforms, vertex and pixel state, viewport and
// render states are kept for the frame and replayed in FireRays, after the lamps and the night's darkness,
// the rays, the beacons and the saturation, before the UI, while the world's depth is still bound. Only
// when Night Darkness drew this frame; by day nothing is replayed, since the world was not darkened.
//
// [spellabove] enabled = 0 leaves the game exactly as without this file: every entry point returns at once.
#pragma once

#include <d3d9.h>

// A world draw about to be forwarded (comfyatmos.cpp's draw hooks). Cheap for the rest of the world: one
// shader pair read and one texture lookup in a table.
void SpellAboveNoteDrawVB(IDirect3DDevice9* dev, bool indexed, D3DPRIMITIVETYPE prim, INT baseVertex, UINT minIndex,
                          UINT numVertices, UINT startIndex, UINT primCount, UINT startVertex, UINT vertexCount);
void SpellAboveNoteDrawUP(IDirect3DDevice9* dev, D3DPRIMITIVETYPE prim, UINT primCount, const void* verts, UINT stride);
void SpellAboveNoteDrawIdxUP(IDirect3DDevice9* dev, D3DPRIMITIVETYPE prim, UINT minVertex, UINT numVertices,
                             UINT primCount, const void* indices, D3DFORMAT indexFmt, const void* verts, UINT stride);

// Draw the frame's kept spell effects again over the back buffer. nightDarkened: LampGlowDraw drew Night
// Darkness this frame (LampGlowNightDarkened); by day nothing is replayed, since the world was not darkened.
void SpellAboveReplay(IDirect3DDevice9* dev, bool nightDarkened);
void SpellAboveFrameBegin();   // at Present: the next frame's kept draws start empty
void SpellAboveReset();        // before Reset / at detach: release the device's buffers
