========== What changed in v18 (2026-12-22): settings for the spell light and independent water colours ==========

Spell Light (Lamps tab, after Lamps by Day):
  * "Skill Light" checkbox  comfySpellLight          -> [spellabove] light        (1/0; off = no spell lights)
  * slider 0..29            comfySpellLightDayFull   -> [spellabove] lightDayFull (default 29; 0 = default 29%)
  * slider 0..10 yards      comfySpellLightReach     -> [spellabove] lightReach   (default 10; 0 = each spell's own)
  * slider 0..400 %         comfySpellLightGlow      -> [spellabove] lightGlow    (default 20)
  * slider 0..400 %         comfySpellLightSurface   -> [spellabove] lightSurface (default 15)
  All four sliders are greyed out while the checkbox is off (dependency). The DLL logic is unchanged; only the
  CVars (cvars.cpp), the ini parsing (lightDayFull now accepts 0, meaning the default 29%) and the addon were
  wired up. /atmos refuses these keys, as it does every control of the settings window.

Independent water colours (Water tab, under Water Effects):
  * checkbox "独立水域颜色"  comfyWaterSplit   -> [water] splitColour (default 0 = off; rendering as before)
  * "海水颜色：" heading + 海水 R/G/B sliders   comfyWaterSeaR/G/B  (0..255, default 90/154/216 = 0x5A9AD8)
  * "湖泊颜色：" heading + 湖泊 R/G/B sliders   comfyWaterLakeR/G/B (0..255, default 70/140/110 = 0x468C6E)
  All six sliders and the two headings are greyed out while the checkbox is off. The heading rows are drawn
  by the Atmosphere window (option type "heading"); the stock options page leaves them out and shows the
  sliders as 海水 R/G/B, 湖泊 R/G/B. A blank row (14 px, spaceAfter on the 湖泊 B slider) separates the lake
  block from the options after it.
  Shipped comfyatmos.ini: [spellabove] enabled = 1 (the spell light rides on the Spell Above capture; the
  owner keeps it on).
  Implementation (water.cpp): the vertex shader already knows each chunk point's sea factor (SeaPoints c252,
  seaP); it is passed to the pixel shader as TEXCOORD5. FrameConstants turns each RGB into a deep colour at
  the luminance of Water Saturation's baseline (Water Saturation is not applied to it; Water Brightness and
  the night still are) and computes the matching absorption; the sea's go in the existing c163/c164, the
  lake's in new c112 (rgb + w=1 when on) and c113 (absorption). The pixel shader mixes them by the sea factor.
  The two new pixel registers sit below the water's own c120..c223 and above the mod's other passes (c71).
  The values are stored in comfyatmos.ini as [water] splitColour / seaColour / lakeColour (0xRRGGBB).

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
; (the bolt went dark after frost spells until a relog). v15 replaced the
; v14 vtable hooks with a forced re-hash on a vertex-count mismatch plus a one-second re-hash of accepted
; texture entries. v16 identifies spell models by their GEOMETRY instead of their texture: the bound
; vertex buffer holds the model's own vertex array (never rewritten), so spellgeo.cpp bakes an FNV-1a 64
; hash of the positions of every Spells\*.m2 in the client's MPQs (highest patch wins; 48-byte M2
; vertices, position first; 465 models), and spellabove.cpp hashes the first 12 bytes of each vertex of
; the bound buffer (one read-only Lock per vertex buffer object, cached on an id stamped with
; SetPrivateData) and looks it up. A geometry match keeps the model draw above the night layer whatever
; the texture object holds, and the fingerprint's family (wrath, fire, frost, arcane, shadow, lightning)
; lights the orb - the light no longer depends on the texture hash at all. Texture hash + vertex count
; (and the vertex-count fallback in spelllight.cpp) remain only as a fallback for draws without a
; geometry identity. DeathCoil_Missile's remaining batch (ammo blue_glow2 at 98 vertices) and its
; gradient64ba particle emitter are registered as shadow lights too. Logs: "spellabove: geometry <name>:
; vb N verts, stride S, hash 0x..." once per model, "first model (geometry) ..." once per kept model,
; and the 3 s summary adds "geo kept N vb hashes N vb lock fails N". The orb's place is the model origin in clip space (first bone c31..c33.w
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
lightDayFull = 29 ; % of [lamps] day ("Lamps by Day") that is a spell light's full strength and reach. Below
                  ; it, by day, both dim and shrink in proportion (0 = out); above it they stay at full.
                  ; At night (and indoors, per [lamps] indoors) they are never more than full
; 2026-12-22: the spell lights' brightness (glow and surface) and reach follow the lamps' daytime strength
; ([lamps] day, the addon's "Lamps by Day"), through lampglow.cpp's DayScale() as lampglow.h's
; LampGlowDayScale(). lightDayFull is the value of that dial at which a spell's light is at full strength
; (lightGlow / lightSurface / lightReach): below it both scale in proportion, 0 puts the light out, above
; it they are clamped to full; at night 100%, indoors per [lamps] indoors. The gathered log line now ends
; with "; day NN%".
