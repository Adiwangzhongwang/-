// spelllight: a glowing point light at a spell's orb (captured by spellabove.cpp, drawn by lampglow.cpp).
//
// A missile spell's orb is the glowing mesh of its spell model: for Wrath (Druid, spell 517) the precast
// hand model spells\wrath_precast_hand.m2 while casting and spells\wrath_missile.m2 in flight, both drawing
// their orb with the texture lightningball_green (no other model in the client uses that texture). The
// spell layer (spellabove.cpp) already keeps every world draw of those models; here the draw's texture
// names the orb and the orb's place is taken from the draw's own vertex shader.
//
// The client's M2 shader (vs_2_0) transforms a vertex by its bone's 3x4 matrix, uploaded at
// c(31 + 3*bone)..c(33 + 3*bone) (the shader's c31[a0.w], c32[a0.w], c33[a0.w]), then by c2..c5. For a
// spell model c2..c5 hold the projection alone and the view is folded into the bones, so the first bone's
// translation (c31.w, c32.w, c33.w) is in VIEW space (x right, y up, z forward), not world: the client
// draws camera-relative, and the model's place is (bone * c2..c5) * inverse(camera view-projection). That
// is the same transform shadow.cpp's ShadowDrawPosition applies (its projection-only branch). Fixed-
// function particle draws are placed by the centroid of their vertices: with a non-identity world matrix
// the vertices are camera-relative world already; with the identity world the client leaves them in view
// space (seen in the reference patch: a quad at the caster's feet read as (0 0 33)), turned back with the
// inverse view.
//
// The place becomes a LampLight for lampglow.cpp: it glows in the fog and lights the surfaces near it,
// through the same two passes as every lamp, but with its own colour, reach and gains (it does not follow
// the lamps' sliders) and a softer N.L so the ground under the orb is lit too. Each frame's sightings
// update a small pool of held lights (eased, fading in and out) so a cast or a missile does not pop.
#pragma once

#include <d3d9.h>

#include "lamps.h"

constexpr int kSpellLightMax = 8;   // the most spell lights in one frame

void SpellLightFrameBegin();        // at Present: the next frame's sightings start empty
// A captured spell model draw (track B): its spell texture index (spelltex.cpp), the draw's vertex count
// (the model's own vertex count; tells one spell model from another that shares its texture), the light
// family from the model's geometry fingerprint (spellgeo.cpp: -2 = no geometry identity, look it up by
// texture and vertex count as before; -1 = a generic spell model, no light; 0..5 = kDefs index) and the
// vertex shader's float constants (256 float4, as captured by spellabove.cpp).
void SpellLightNoteModel(int texIndex, unsigned verts, int geoDef, const float* vsConsts, unsigned floats);
// A captured fixed-function spell draw (track A): its vertices, stride and the world matrix now set.
void SpellLightNoteParticle(int texIndex, const void* verts, unsigned count, unsigned stride, const D3DMATRIX& world);
// True when this spell texture is one of the fixed-function particle emitters a spell light is taken from
// (so the vertex buffer is only read for those few draws).
bool SpellLightParticleKey(int texIndex);
// A held additive world draw (spells.cpp), noted while the client's state is still the draw's: the draw's
// first texture, its vertices (from client memory or from stream 0's vertex buffer) and its vertex count.
// spelllight.cpp reads the rest from the device (vertex shader, its constants, the world matrix).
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
    unsigned drawVerts;           // the draw's vertex count for the spell model match (texture + count)
};
void SpellLightNoteHeldDraw(IDirect3DDevice9* dev, const SpellLightDraw& d);
// This frame's spell lights, as LampLight entries (camera-relative position, hue in colour, spell = true).
// cam: the world camera; invCamVP: inverse of the camera view-projection; invView: inverse of the view.
int  SpellLightGather(LampLight* out, int max, const float cam[3], const D3DMATRIX& invCamVP, const D3DMATRIX& invView);
void SpellLightReset();             // before Reset / at detach
