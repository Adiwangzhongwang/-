ComfyAtmosphere + Spell Light patch (3D point lights only; based on v0.17.1-alpha)
================================================================================

Install (same as the official steps; only comfyatmos.dll and comfyatmos.ini are rebuilt):
1. Close the game.
2. Copy comfyatmos.dll and comfyatmos.ini into the client folder (next to WoW.exe), overwriting the old ones.
3. dlls.txt must contain a line: comfyatmos.dll  (remove comfyfog/comfygrass/comfytime if present).
4. Copy the ComfyAtmosphere folder into Interface\AddOns (overwrite the old folder).
5. Start the game with VanillaFixes.exe.

What it does (3D point lights; the screen-space glow pass is NOT used in this build):
- At night, Night Darkness darkens the whole world image, spell particles included.
- Before that, a 64x36 grid is rendered from the un-darkened scene and the world depth. In each cell the
  brightest emissive sample (over threshold, sky skipped) is rebuilt to a camera-relative world position
  from the depth + inverse camera view-projection, written to float targets and read back.
- Cells are merged into clusters (7 yards), eased into a pool of at most 12 held lights (0.4 s fade in/out).
- lampglow.cpp adds them as kind 2 lights to its lights list; the existing lamps pass then lights the
  ground, walls and props round the spell with the same falloff/normals/tiling as a torch or a lamp, and
  adds glow in the air. No additive screen pass and no halo are drawn over the scene.

Settings (comfyatmos.ini section [spellglow], or chat: /atmos spellglow.<key> <value>):
  enabled    = 1      0 = off
  threshold  = 0.58   brightness (0..1) of the un-darkened scene where a pixel counts as spell light
  softness   = 0.22   fade-in width under the threshold
  light      = 1.0    point light strength share (0..4); higher = brighter light on surroundings and air
  lightReach = 24     point light reach in yards (4..60)

Tuning tips:
- Ground/walls round Fireball or Consecration barely brighten: /atmos spellglow.light 2.0
  and/or /atmos spellglow.lightReach 32
- Too strong or washes out the scene: /atmos spellglow.light 0.6, /atmos spellglow.lightReach 16
- Moonlit stone / snow / water glints become lights by themselves: raise /atmos spellglow.threshold 0.68
- Nothing lights up: check /atmos spellglow (enabled=1, light>0), night time, Volumetric Light on,
  Lamps on, and Logs\comfyatmos.log lines starting with "spelllight:" or "lampglow:".
- Values set with /atmos last for the session; restart the game (comfyatmos.ini applies) or edit the ini.

Limits:
- Lights come only from bright pixels the camera sees; an off-screen spell lights nothing until in view.
- At most 12 held lights near the camera; very large or many simultaneous effects merge/trim.
- Needs [lamps] on (its pass draws the lights) and Night Darkness / Volumetric Light drawing.
- Light positions come from depth: a spell at the ground lights from the ground, Fireball in the air
  lights from the air. No shadows: light may brighten a wall behind the effect's screen position.

Diagnostic probe (in this build; [spellglow] probe, default 0, draws nothing):
  Night, open field, stand still:
    /atmos spellglow.probe 1      start: logs one "spellprobe:" line per new world draw signature
    cast Fireball once, stand 3 s, cast Consecration once, stand 3 s
    /atmos spellglow.probe 0      stop
  Send Logs\comfyatmos.log (the lines starting with "spellprobe:"). Each line: frame, draw kind
  (DP/IDX/UP/UPIDX), nv, stride, FVF, VS/PS pointers, texture pointer + size/format, blend, z-write,
  lighting, alpha test, fog, world translation. New signatures appearing on the cast frames identify the
  spell model draws (patch-P spells\*.M2). Probe is read-only and stops itself after 3600 frames or 400 lines.

