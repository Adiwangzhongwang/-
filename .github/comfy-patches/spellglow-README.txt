ComfyAtmosphere + Spell Glow / Spell Light patch (based on v0.17.1-alpha)
========================================================================

Install (same as the official steps; only comfyatmos.dll and comfyatmos.ini are rebuilt):
1. Close the game.
2. Copy comfyatmos.dll and comfyatmos.ini into the client folder (next to WoW.exe), overwriting the old ones.
3. dlls.txt must contain a line: comfyatmos.dll  (remove comfyfog/comfygrass/comfytime if present).
4. Copy the ComfyAtmosphere folder into Interface\AddOns (overwrite the old folder).
5. Start the game with VanillaFixes.exe.

What it does (night only, needs Volumetric Light / Night Darkness drawing):
A) Screen glow (spellglow.cpp, [spellglow] threshold/softness/core/glow/radius):
   copies the scene before Night Darkness; after the darkness and lamps pass, pixels brighter than
   threshold get their own colour back (x core) plus a halo of their colour over radius.
B) Point lights in the world (spelllight.cpp, [spellglow] light/lightReach):
   the same bright pixels are read back as a 64x36 grid, rebuilt to camera-relative world positions from
   the depth, merged into lights and fed into the lamps pass as kind 2 lights. They light surfaces round
   them (ground, walls, props) with the lamps' falloff and add glow in the air, like a torch/lamp.

Settings (comfyatmos.ini section [spellglow], or chat: /atmos spellglow.<key> <value>):
  enabled    = 1      0 = off
  threshold  = 0.58   brightness (0..1) of the un-darkened scene where a pixel counts as spell light
  softness   = 0.22   fade-in width under the threshold
  core       = 1.2    screen glow: brightness kept of glowing pixels (1 = as the game drew them)
  glow       = 1.2    screen glow: halo strength
  radius     = 0.020  screen glow: halo radius as a share of the screen height (0.004..0.2)
  light      = 0.8    point light strength share (0..4); 0 = screen glow only, no world lighting
  lightReach = 22     point light reach in yards (4..60)

Tuning tips:
- Lighting on the ground too strong / too wide: /atmos spellglow.light 0.5, /atmos spellglow.lightReach 15
- Walls near Fireball/Consecration barely brighten: /atmos spellglow.light 1.5, lightReach 30
- Moonlit stone or snow glows by itself: raise threshold to 0.65-0.72
- Effects not bright enough: /atmos spellglow.core 1.5, /atmos spellglow.glow 1.8
- Check values: /atmos spellglow ; restart the game to return to comfyatmos.ini values. A value set with
  /atmos lasts the session; edit comfyatmos.ini to persist.

Limits:
- The 3D point lights come from the visible bright pixels only (what the camera sees): at most 12 held
  lights near the camera, positions from the world depth, eased over 0.4 s. An off-screen spell lights
  nothing until it is in view. Needs [lamps] on (the lamps pass draws them) and Night Darkness active.
