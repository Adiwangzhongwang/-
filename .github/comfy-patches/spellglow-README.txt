ComfyAtmosphere + Spell Light patch (v8.5: spell EFFECT models only + fixed-function field/ribbon)
==============================================================================================

Install:
1. Close the game.
2. Copy comfyatmos.dll and comfyatmos.ini into the client folder (next to WoW.exe), overwriting the old ones.
3. dlls.txt must contain a line: comfyatmos.dll  (remove comfyfog/comfygrass/comfytime if present).
4. Copy the ComfyAtmosphere folder into Interface\AddOns (overwrite the old folder).
5. Start the game with VanillaFixes.exe.

What changed in v8.5 (2026-12-21 16:xx):
- Back on the v8 way for the fixed-function field and ribbon: the vertices are read as each draw is seen (no
  burst, no cached footprint): Consecration's tiles merge into one footprint and light the disc with five lights
  (middle + four at 0.52 R, reach 0.62 R + 0.6 yards, capped at lightReach, colour x 2.2); Drain Life's ribbon
  gets three lights along its two farthest vertices. The v8.4 texture guards stay (2 ms/frame lock budget,
  vertex-count and size pre-check, failed LockRect retried after 0.15 s) - the lock budget never binds once the
  textures are cached.
- Fixed v8.4's own bug: spelltex.cpp packed the D3DFORMAT FourCC into the (w,h,format) key where the table has
  the small codes 0/1/7, so every spell texture was rejected (accepted 0, no light at all). Mapped properly now.
  Fireball's missile (43-vertex model; moltenrock, t_vfx_fire_anim02_64, red_glow3, lensflare1) is recognised
  by the same rule as Wrath's missile (116-vertex model; lightningball_green), and its light rides its bones.
- Frame rate: the v8.4 fix stands (the format truncation in the texture cache was the whole v8.1..v8.3 5 fps
  collapse); the 3 s summary line ends with "tex calls/hits/locks/fails/skips ms" and should show locks 0.

What changed in v8.4 (2026-12-21 16:xx):
- THE FRAME RATE COLLAPSE OF v8.1..v8.3 FOUND AND FIXED: not the vertex buffer at all. SpellTexIndex (the
  per-draw spell texture cache) stored the texture format in an unsigned char, but a D3D9 format code is a
  full DWORD (DXT1 = 0x31545844). The cache check compared the truncated byte with the full format, so it
  NEVER matched a DXT texture: from v8.1 on, every DXT draw in the world locked its texture again, every
  frame (LockRect on a texture the GPU is using = the driver copies it back and waits), roughly 400-500 times
  a frame -> 144 fps down to 5.5 from the moment the world loads, casting or not, and it also kept the
  fireball/hand lights from working (the cache never hit). The format is stored whole now (unsigned int) and
  the cache hits.
- Also: a texture whose size/format is not one any spell texture has is never locked; a model draw whose
  vertex count is not one a spell view has is skipped before any texture lookup; LockRect hashing is capped
  to 2 ms per frame (a texture that does not get its turn is looked at next frame); a failed LockRect (busy
  texture) is retried after 0.15 s instead of never being remembered.
- The 3 s summary line now ends with "tex calls N hits N locks N fails N skips N M ms" so the cost is visible:
  after warm-up it should read locks 0, skips 0, ~0 ms.

What changed in v8.3 (2026-12-21 15:xx):
- The frame rate collapse was the vertex-buffer lock itself: Consecration's field is drawn ~4 tiles per frame
  and locking the client's dynamic vertex buffer for them cost tens of milliseconds each (v8.2 still read 0.12 s
  in every 1.5 s -> 14 fps). v8.3 reads the vertices only in the first 0.08 s of a cast, at most 6 reads, and
  never again while that field lasts; the lights are cached. The 3 s summary now prints "field reads N M ms".
- The field's placement was wrong (it sat ~16 yards off the caster: the vertices had been turned by the view
  rotation as if they were view-space quads). v8.3 tries both readings - camera-relative world (A) and view
  space (B) - and takes the one whose middle is nearer the player (the caster of a self-cast ground field); the
  log prints raw, A, B, the pick, the player, the camera and the world matrix's row 0 / row 3.
- Drain Life's ribbon reads at most every 0.35 s, same A/B pick.

What changed in v8.2 (2026-12-21 15:xx):
- Fixed the v8.1 frame rate collapse (144 -> 10 fps) and the scattered field pools: the Consecration ground field
  is drawn fixed-function in several tiles (36 / 288 vertices) from the client's big dynamic vertex buffer, and
  v8.1 locked that buffer for every tile every frame (pipeline stall) and lit every tile separately.
  Now the vertices are read in a 0.12 s burst once every 1.5 s (all tiles of a frame are merged into one
  footprint), and the field is lit as one disc: five lights (middle + four at 0.52 R), reach 0.62 R + 0.6 yards
  (capped at lightReach), colour x 2.2. The lights are cached and re-added each frame from memory - no lock in
  between. Drain Life's ribbon is read at most every 0.2 s (three lights along its farthest vertices).
- The field log line now prints the merged footprint: "spelllight: field lavagroundholy nv N at (..) rel (..)
  span (sx sy) R r reach r nl n player (..) cam (..)".

What changed in v8.1 (2026-12-21 15:xx):
- Spell texture cache fixed (spelltex.cpp SpellTexIndex): a LockRect that failed because the client was updating an
  animated texture (the fire's moltenrock among them) no longer caches a miss for that texture pointer; the hash
  is retried next frame. A cached miss was why the fireball's light could stop for good after a while (it was not
  Ice Armour itself: the armour light was already gone, the fireball texture had been marked "not a spell").
  Entries also remember width/height/format and are re-hashed if the pointer is reused by another texture.
- Consecration's ground field lights only its disc: five lights (middle + four at 0.52 R) each with their own
  reach (0.62 R + 0.6 yards, capped at lightReach) instead of a 3 x 3 grid on the bounding square with the full
  24-yard reach, which lit a ring of ground around the lava.

What changed in v8 (2026-12-21):
- Table rebuilt for spell EFFECTS only: models of persistent unit effects are out (names with state, aura,
  armor, blessing, sealof, innerfire, aspect, totem, besides food/drink/potion/spellobject/tankard/wrench/
  item...): 391 textures, 961 pairs, 378 of 634 effect models. Ice Armour, Inner Fire, Fear, seals, auras no
  longer make a light that burns at the character all the time and crowded the light pool (after Ice Armour
  the fireball's light was dropped while the armour's blue light took its slot).
- A narrow fixed-function path for two spell-effect textures only (lamps.cpp SpellFieldDraw):
  lavagroundholy (Consecration's lava field, a 225-vertex mesh): its whole footprint is lit by a 3 x 3 grid of
  lights; ribbonne1_red2 (Drain Life's beam ribbon): three lights along the two farthest vertices.
  Vertices with an identity world matrix are view-space (turned by the view rotation); otherwise the world
  matrix places them. Every other fixed-function draw (particles: snow, sparks, dust) is still ignored.
- First sight of each field/ribbon logs one line: "spelllight: field <name> nv N at (..) rel (..) span (..)
  player (..) cam (..)" for checking the placement.

What it does (v7):
- Spell lights come from the client's spell MODEL draws only (lamps.cpp SpellParticleDraw): a world draw with a
  vertex shader whose bound texture is one of the client's spell-model textures (spelltex.cpp: FNV-1a of the
  DXT top mip, baked offline from every Spells\*.m2 in all Data\*.mpq, patch-P included) AND whose vertex count
  is one of the spell views using it. Each (texture, vertex count) pair was checked against every non-spell
  M2 model in the client's archives; pairs any non-spell model shares are dropped (471 textures, 1331 pairs).
- The position is the model's bones in the world (ShadowDrawBonePositions): the middle of its bones; when the
  bones stretch out 5..45 yards (a beam such as Drain Life, a chain), three lights are placed along that line
  at 15%, 50% and 85%. The colour is the texture's bright hue (fire orange, holy gold, life-drain green...).
- Fixed-function particle billboards are NOT lights any more: weather snow, torch sparks and dust were being
  taken for spells and their view-space positions put a white light 40 yards ahead of the camera (the white
  blob that flickered and then crowded the pool until real spells stopped lighting).
- A spell light lights SURFACES only: no additive halo is drawn in the air for it (that halo was the white
  ball). Lamps and torches keep their glow, colours and falloff unchanged; only kind 2 (spell) uses the softer
  N.L in the surface shader and no halo.
- Sightings merge into clusters (6 yards) and a pool of 32 held lights (0.22 s fade in, 0.70 s fade out,
  7 yards follow, a full pool evicts the light not seen the longest).
- Only at night, while Volumetric Light and Lamps draw (as Night Darkness does).

Settings (comfyatmos.ini [spellglow] or chat: /atmos spellglow.<key> <value>):
  enabled    = 1      0 = off
  light      = 2.0    0..4: how strong a spell is as a point light in the world
  lightReach = 24     4..60: yards a spell's light reaches

Tuning:
- Too dim: /atmos spellglow.light 3 ; too bright: /atmos spellglow.light 1
- Reaches too far: /atmos spellglow.lightReach 16 ; farther: 32
- Values set with /atmos last for the session; /atmos save writes them to comfyatmos.ini, /atmos reset drops them.

Limits:
- Spell models whose views have 0 vertices (pure particle/ribbon effects such as fire_precast_hand) cannot be
  matched by a vertex count and give no light.
- Only the mesh of a spell model is recognised; decorative particle emitters of the same spell are not.
- No shadows; at most 32 held lights; lights come from what the camera sees this frame.

Diagnostic (Logs\comfyatmos.log, always on, cheap):
- "spelllight: spell <texture> WxH nv N(vb M) bones a/b spread D at (..) rel (..) colour (..)": the first 24
  matched spell draws of a run.
- "spelllight: draws N: off .., no texture .., not a spell .., no vs .., no vb verts .., no position .., sky ..,
  far ..; accepted ..": a summary every 3 s while world draws are seen.
- "lampglow: spell lights: N held, M spanned; ...": what the lamp pass did with the spell lights.
