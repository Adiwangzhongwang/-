ComfyAtmosphere + Spell Glow patch (based on v0.17.1-alpha)
============================================================

Install (same as the official steps; only comfyatmos.dll and comfyatmos.ini are rebuilt):
1. Close the game.
2. Copy comfyatmos.dll and comfyatmos.ini into the client folder (next to WoW.exe), overwriting the old ones.
3. dlls.txt must contain a line: comfyatmos.dll  (remove comfyfog/comfygrass/comfytime if present).
4. Copy the ComfyAtmosphere folder into Interface\AddOns (overwrite the old folder).
5. Start the game with VanillaFixes.exe.

What it does:
- At night, Night Darkness multiplies the whole world image by the night's factor, spell particles
  included, so self-lit spell effects (Paladin Consecration, Mage Fireball, fires, ...) looked dim.
- [spellglow] copies the scene before the darkness. After the darkness and lamps pass it adds back the
  pixels brighter than `threshold` (their own colour x core) and a halo of their colour out to `radius`
  of the screen height. The sky is skipped. Only active at night (while Night Darkness draws).
- It is a screen-space glow: it restores the effects' brightness and gives them a light halo; it does
  not place a 3D light that lights walls in the world.

Settings (comfyatmos.ini section [spellglow], or chat: /atmos spellglow.<key> <value>):
  enabled   = 1      0 = off
  threshold = 0.58   brightness (0..1) of the un-darkened scene where a pixel counts as spell light
  softness  = 0.22   fade-in width under the threshold
  core      = 1.2    brightness kept of glowing pixels (1 = as bright as the game drew them; higher = brighter)
  glow      = 1.2    halo strength (0 = no halo, core only)
  radius    = 0.020  halo radius as a share of the screen height (0.004 .. 0.2)

Tuning tips:
- Night-time stone/snow/water glints glow too much: raise threshold (e.g. 0.58 -> 0.70) or lower softness.
- Fireball / Consecration still not bright enough: /atmos spellglow.core 1.5 and/or /atmos spellglow.glow 1.8
- No halo visible: check /atmos spellglow, raise radius to 0.03.
- Check the values: /atmos spellglow      Reset to defaults: restart the game (comfyatmos.ini applies).
- Values set with /atmos last for the session; use the settings window or edit comfyatmos.ini to persist.
