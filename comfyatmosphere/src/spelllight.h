// spelllight: a glowing point light at a spell's orb (held additive draws noted by spells.cpp, drawn by
// lampglow.cpp).
//
// Every spell the client draws is a model (M2 spell view) or, for some casting hands, a fixed-function
// particle emitter. The orb's place is the model's origin in clip space (first bone c31..c33.w times
// c2..c5, through inverse(camera view-projection): spell models carry the view in their bones and only the
// projection in c2..c5), or the centroid of a particle draw's vertices. The place becomes a LampLight for
// lampglow.cpp: it glows in the air and lights the surfaces near it, with its own colour, reach and gains
// (not the lamps' sliders) and a softer N.L so the ground under the orb is lit too.
//
// Which draws give a light:
//   models      a spell model identified by its geometry (spellgeo.cpp: 465 Spells\*.m2 fingerprints, by
//               vertex buffer hash or by the vertices of a Draw*UP draw) - every spell model, so every
//               skill's casting hand and missile lights, except the persistent unit effects (states, auras,
//               armour, blessings, seals, aspects, totems) and held items, which would burn all the time
//               on every buffed unit;
//   fallback    a draw without a geometry match whose spell texture and vertex count are one of the known
//               orb textures (kModelKeys); no vertex-count-only guess (that lit unrelated models in the
//               purple of arcane and shadow spells);
//   particles   the casting-hand emitter textures (flamelicksmall for fire, fire1a2 for shadow,
//               gradient64ba for Death Coil).
// The colour is the spell's school (holy, fire, frost, arcane, shadow, nature, lightning, moon), read from
// the model's (or texture's) name, or the texture's own bright-texel hue for an unnamed effect.
//
// The lights are a night effect: their strength and reach follow NightWeight (0 by day, 1 at night, eased
// over [night] fade hours). One dial, [spellabove] lightStrength (0..100, the addon's "技能光照强度"),
// scales the glow in the air and the light on surfaces together; [spellabove] light is the checkbox.
//
// Named skills (2026-12-30, 技能 3D 光照): a small table gives a skill its own palette colour (主色 + a
// tighter 核心高光 light at the same spot) and, for channeled beams (Drain Life), lights sampled along the
// beam instead of one orb at its model's origin. The beam's ends come from the draw's own vertices: a
// stretched spell model (bone 0, c31..c33, then c2..c5) or a fixed-function ribbon (view-space vertices).
// Every other spell keeps its school colour and its single orb light, exactly as before.
#pragma once

#include <d3d9.h>

#include "lamps.h"

constexpr int kSpellLightMax = 12;  // the most spell lights in one frame (a beam takes up to 5 of them)

void SpellLightFrameBegin();        // at Present: the next frame's sightings start empty
// A held additive world draw (spells.cpp), noted while the client's state is still the draw's: the draw's
// first texture, its vertices (from client memory or from stream 0's vertex buffer) and its vertex count.
struct SpellLightDraw
{
    IDirect3DBaseTexture9* tex;   // the draw's first texture (borrowed)
    bool  up;                     // true: vertices from client memory (verts, stride, count)
    const void* verts;            // up: the vertices
    bool  hasVB;                  // false: no vertex buffer on stream 0
    IDirect3DVertexBuffer9* vb;   // stream 0's vertex buffer (borrowed)
    UINT  vbOff;                  // stream 0's offset in bytes
    UINT  stride;                 // vertex stride in bytes
    UINT  count;                  // up: number of vertices; vb: how many from 'first'
    UINT  first;                  // vb draws: first vertex read (startVertex, or baseVertex + minIndex)
    unsigned drawVerts;           // the draw's vertex count for the fallback match (texture + count)
    DWORD diffuse;                // particle draws: the first vertex's diffuse colour (D3DCOLOR), 0 if none
};
void SpellLightNoteHeldDraw(IDirect3DDevice9* dev, const SpellLightDraw& d);
// This frame's spell lights, as LampLight entries (camera-relative position, hue in colour, spell = true).
// cam: the world camera; invCamVP: inverse of the camera view-projection; invView: inverse of the view.
int  SpellLightGather(LampLight* out, int max, const float cam[3], const D3DMATRIX& invCamVP, const D3DMATRIX& invView);
void SpellLightReset();             // before Reset / at detach
