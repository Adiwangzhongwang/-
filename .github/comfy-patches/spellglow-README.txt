ComfyAtmosphere + Spell Light patch (v4: 3D point lights from the spell particle draws)
=====================================================================================

Install:
1. Close the game.
2. Copy comfyatmos.dll and comfyatmos.ini into the client folder (next to WoW.exe), overwriting the old ones.
3. dlls.txt must contain a line: comfyatmos.dll  (remove comfyfog/comfygrass/comfytime if present).
4. Copy the ComfyAtmosphere folder into Interface\AddOns (overwrite the old folder).
5. Start the game with VanillaFixes.exe.

What it does (v4; no screen-space pass, no screen pixel is read):
- The earlier screen-brightness approach was removed: it latched onto white flowers, bright armour and water
  glints and flickered. This build reads the D3D draw calls instead (lamps.cpp SpellParticleDraw).
- 1.12 spell effects (patch-P spells\*.M2 emitters: Consecration, Fireball trails, ...) are drawn as
  indexed additive quads: FVF XYZ|DIFFUSE|TEX1 (0x142), SRCALPHA/ONE blend, no depth write, lighting off,
  vertices in world space. Each such batch (4..400 verts) gives its vertex centre as a 3D world position
  and its texture's average colour; sightings merge into clusters (4 yards) and a pool of up to 16 lights
  (0.35 s fade out, 0.45 tracking).
- lampglow.cpp adds them as kind 2 lights: the existing lamps pass lights the ground, walls and air round
  the spell with the same falloff, normals and tiling as a torch or a lamp. Lights already near a tracked
  lamp (2.5 yards) are skipped.
- Only at night, while Volumetric Light and Lamps draw (as Night Darkness does).

Settings (comfyatmos.ini [spellglow] or chat: /atmos spellglow.<key> <value>):
  enabled    = 1      0 = off
  light      = 1.0    0..4: how strong spell particles are as a point light in the world
  lightReach = 24     4..60: yards the light reaches
  probe      = 0      diagnostic draw log (see below), default off

Tuning:
- Ground/walls round Consecration or Fireball barely brighten: /atmos spellglow.light 2.0, lightReach 32
- Too strong: /atmos spellglow.light 0.5, lightReach 16
- Nothing lights up: /atmos spellglow (enabled=1, light>0), night, Volumetric Light on, Lamps on; check
  Logs\comfyatmos.log for "spelllight" / "lampglow" lines.
- Values set with /atmos last for the session; restart (comfyatmos.ini applies) or edit the ini.

Limits:
- Covers additive unlit particle batches (FVF 0x142). Spells drawn only as shader models/sprites are not
  captured yet (e.g. Mana Shield style sprites are handled by the existing lamp sprite code as before).
- Lights come from the batches drawn on screen this frame (off-screen emitters do not light until seen).
- No shadows; up to 16 held lights near the camera.

Diagnostic probe ([spellglow] probe or /atmos spellglow.probe 1 / 0): logs one "spellprobe:" line per new
world draw signature (frame, kind, nv, FVF, VS/PS, texture size/format, blend, z-write, lighting, alpha
test, fog, world translation) to Logs\comfyatmos.log. Read-only.
