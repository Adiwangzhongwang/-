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
//
// Named skills (2026-12-30, 技能 3D 光照): Shadow Bolt's casting hand and flying bolt take the 主色
// #944DFF with a second, tighter 核心高光 #D4B8FF light at the same place; Drain Life's channeled beam is
// sampled along the segment between its two farthest vertices in #5CFF6E. Every other spell keeps the
// family lights above.
#pragma once

#include <d3d9.h>

#include "lamps.h"

constexpr int kSpellLightMax = 8;   // the most spell lights in one frame

void SpellLightFrameBegin();        // at Present: the next frame's sightings start empty
// A captured spell model draw (track B): its spell texture index (spelltex.cpp), the draw's vertex count
// (the model's own vertex count; tells one spell model from another that shares its texture), the number
// of vertices the draw itself uses (a shared vertex buffer holds more; Shadow Bolt's hand draws 4-vertex
// quads out of a 145-vertex buffer), the light family from the model's geometry fingerprint (spellgeo.cpp:
// -2 = no geometry identity, look it up by texture and vertex count as before; -1 = a generic spell model,
// no light; 0..5 = kDefs index), the vertex shader's float constants (256 float4, as captured by
// spellabove.cpp) and the draw's captured vertices (vdata: vcount vertices, vstride bytes apart; null/0
// when the draw's vertices could not be kept), which the named skills read for a hand's centroid or a
// beam's two ends.
void SpellLightNoteModel(int texIndex, unsigned verts, unsigned drawVerts, int geoDef, const float* vsConsts,
                         unsigned floats, const void* vdata, unsigned vcount, unsigned vstride);
// Does the named-skill code read this draw's vertices (Shadow Bolt's hand, Drain Life's beam)? spellabove.cpp
// reads a draw's vertices only when it does.
bool SpellLightWantsVerts(int texIndex, unsigned verts, unsigned drawVerts, bool model);
// A captured fixed-function spell draw (track A): its vertices, stride and the world matrix now set.
void SpellLightNoteParticle(int texIndex, const void* verts, unsigned count, unsigned stride, const D3DMATRIX& world);
// This frame's spell lights, as LampLight entries (camera-relative position, hue in colour, spell = true).
// cam: the world camera; invCamVP: inverse of the camera view-projection; invView: inverse of the view.
int  SpellLightGather(LampLight* out, int max, const float cam[3], const D3DMATRIX& invCamVP, const D3DMATRIX& invView);
void SpellLightReset();             // before Reset / at detach
