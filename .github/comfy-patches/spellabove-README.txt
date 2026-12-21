; Spell Above (2026-12-21): spell effects drawn above the night layer (spellabove.cpp, spelltex.cpp).
;
; Night Darkness (lampglow.cpp) multiplies the whole world image, the spell effects the game drew into it
; included, so at night every spell looks as dim as the ground. This keeps the spell effect draws of the
; world (an M2 model whose texture and vertex count match a spell model in spelltex.cpp, or a fixed-function
; particle, ground field such as Consecration, or ribbon with a spell texture) as the game makes them, and
; draws them once more after the night's darkness, the lamps, the rays, the beacons and the saturation, just
; before the UI, against the world's depth. Additive particles add their full brightness over the darkened
; scene; models and blended quads cover the darkened pixels with the game's own colour. By day, indoors and
; in debug views Night Darkness does not draw and nothing is replayed. Needs Volumetric Light on (as Night
; Darkness does).
[spellabove]
enabled  = 1   ; 0 = off: spell effects stay under the night layer (Spell Above)
ff       = 1   ; 1 = also the fixed-function particles, ground fields (Consecration, ...) and ribbons; 0 = models only
log      = 1   ; a summary line in comfyatmos.log every few seconds: seen, captured, replayed, texture names
maxDraws = 256 ; 1..256: most spell draws kept and replayed in one frame
