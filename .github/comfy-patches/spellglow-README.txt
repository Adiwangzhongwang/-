ComfyAtmosphere + Spell Light patch (v7: 3D point lights from spell MODEL draws; surfaces only)
==============================================================================================

Install:
1. Close the game.
2. Copy comfyatmos.dll and comfyatmos.ini into the client folder (next to WoW.exe), overwriting the old ones.
3. dlls.txt must contain a line: comfyatmos.dll  (remove comfyfog/comfygrass/comfytime if present).
4. Copy the ComfyAtmosphere folder into Interface\AddOns (overwrite the old folder).
5. Start the game with VanillaFixes.exe.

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
