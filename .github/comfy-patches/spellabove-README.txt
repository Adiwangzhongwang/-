; Spell Above (2026-12-21): spell effects drawn above the night layer (spellabove.cpp, spelltex.cpp).
;
; Night Darkness (lampglow.cpp) multiplies the whole world image, the spell effects the game drew into it
; included, so at night every spell looks as dim as the ground. This keeps the spell effect draws of the
; world as the game makes them and draws them once more after the night's darkness, the lamps, the rays,
; the beacons and the saturation, just before the UI, against the world's depth. Two tracks:
;
;   ff      fixed-function particles, ground fields (Consecration, ...) and ribbons: no shader, the first
;           texture is one of the client's spell textures; kept up to maxDraws a frame
;   models  models (the M2 spell views, with M2UsePixelShaders the client's own pixel shader): the vertex
;           shader, the pixel shader and all the pixel shader's float constants are kept with the geometry
;           and bound again for the replay; the texture must be a spell texture and the vertex count one
;           of the spell views using it; kept up to maxModels a frame, counted apart so models never take
;           the particles' places
;
; Additive particles add their full brightness over the darkened scene; models and blended quads cover the
; darkened pixels with the game's own colour. By day, indoors and in debug views Night Darkness does not
; draw and nothing is replayed. Needs Volumetric Light on (as Night Darkness does).
; The replay depth-tests against the world's OWN depth (the surface the world's draws used, depth.cpp
; DepthWorldSurface), not against whatever depth the client has bound by the UI: with anti-aliasing off the
; world is drawn into an off-screen target and the back buffer's own (empty) depth can be bound by then,
; which rejected every replayed draw. Without a world depth the test is turned off (no depth bound).
; Spell orb lights (spelllight.cpp): a glowing 3D point light at a spell's orb while it is cast (in the
; hand) and in flight, drawn through lampglow.cpp's fog glow and surface light passes (so it also lights
; the ground, walls and models near it). Spells: Wrath; Fireball, Pyroblast, Frostbolt, Arcane Missiles;
; Shadow Bolt, Soul Fire, Death Coil; Lightning Bolt (each in its own orb colour, from the bright texels
; of the orb's textures). A mesh draw is named by its spell texture AND its model vertex count together
; (textures are shared by many models): e.g. moltenrock at 43 vertices is the client's patch-P Fireball /
; Pyroblast missile (model.MPQ's are 51), lightningball at 108 vertices is patch-P's Lightning
; PreCast Low Hand, shockwave10 at 16 vertices is the mesh quads of Ice_Precast_Low_Hand / Ice_Cast_Low_Hand
; (their snowflake3, snowflake and genericglow5 are particle emitters only); purple_glow at 27/54/81/108
; vertices is Arcane_Missile_Lvl1..4 but not the hunter arrows. Fireball's casting hand is an emitter-only
; model: its flamelicksmall particles light the hand. Shadow Bolt's hand is the emitter-only
; Shadow_Precast_*_Hand: its fire1a2 particles (a dark texture, no bright texel) light the hand in the
; shadow colour; DeathCoil_Missile is drawn in several batches, each with its own texture (purple_glow2,
; skull, gradient64ba, purple_glow) at 98 vertices, and any of them lights the flying bolt. v13: the
; texture cache is keyed on an id stamped into each texture object (SetPrivateData), not on its address:
; the client unloads a spell's model between casts and DXVK reuses the freed address for the next texture,
; so a fireball missile texture that landed on an address once seen as "not a spell" stayed unrecognised
; (the bolt went dark after frost spells until a relog). v14 tried to watch
; texture writes by swapping DXVK's COM vtables for copies; that crashed the client on load (DXVK's
; vtables carry type information before and after the interface's slots, so a copy is truncated). v15
; drops the hooks and fixes the stale cache without them: (A) a mesh draw whose vertex count does not
; match the cached texture forces a re-hash of that object at once (SpellTexRecheck: one read-only
; LockRect, at most every 0.25 s per object, bounded by the same lock budget) and the draw is kept if the
; new hash names a spell texture that fits it; (B) every accepted cache entry is re-hashed once a second
; when it is looked up (kTtlSec), so a picture replaced in an object without any mismatch being seen -
; e.g. particle textures, which have no vertex count to check - is corrected within a second. The strict
; vertex-count gate stays. The spell light also falls back to the model's vertex-buffer vertex count
; when (hash, verts) is unknown (108/116/20 lightning bolt, 187/16 frostbolt, 98 shadow bolt, 43/51
; fireball, 27/54/81/8 arcane) as a second safety net. DeathCoil_Missile's remaining batch (ammo
; blue_glow2 at 98 vertices) and its gradient64ba particle emitter are registered as shadow lights too.
; The 3 s summary ends with "rehashes N" and "model misses this window" (name x count, nv, vb). The orb's place is the model origin in clip space (first bone c31..c33.w
; times c2..c5) through inverse(camera view-projection): spell models carry the view in their bones and
; only the projection in c2..c5, so the bone translation is view space, not world. Tuned by light,
; lightGlow (%), lightSurface (%) and lightReach (yards) in [spellabove] (defaults 1/20/15/10); more
; spells are added by texture hash + vertex count in spelllight.cpp's tables. A held light eases and
; fades in/out, and lights the surfaces with a soft N.L (gCol.a) so the ground under the orb lights too.
; probe = 1 reads the back buffer back every 3 s before and after the replay and logs how many samples it
; changed, and logs every blended world draw whose texture is not in the spell table once ("unknown tex":
; hash, size, average colour, draw state); 2 also draws a plain additive test quad after the replay.
; enabled = 0 leaves the game exactly as without this patch.
[spellabove]
enabled   = 1   ; 0 = off (stock mod), 1 = spell effects over the night layer (Spell Above)
ff        = 1   ; 1 = fixed-function particles, ground fields and ribbons (track A)
models    = 1   ; 1 = models with a vertex and/or pixel shader (track B)
log       = 1   ; a summary line in comfyatmos.log every few seconds: seen, captured, replayed, texture names
maxDraws  = 256 ; 1..256: most fixed-function draws kept in one frame
maxModels = 256 ; 1..512: most model draws kept in one frame
probe     = 0   ; 0 = off; 1 = back buffer read-back and log unknown textures; 2 = + test quad
light     = 1   ; 1 = spell orb lights
lightGlow = 20 ; % brightness of their glow in the air (0..400)
lightSurface = 15 ; % brightness of their light on surfaces near them (0..400)
lightReach = 10 ; yards a spell light reaches (0 = each spell's own, 1..60)
