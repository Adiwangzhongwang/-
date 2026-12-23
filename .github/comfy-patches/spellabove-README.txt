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
single    = 1   ; 1 = at night a blended particle draw is not forwarded to the game's draw: the replay draws
                ; it once over the night layer (rasterised once instead of twice; the AOE frame-rate win).
                ; 0 = drawn twice as before (also visible under the night layer). Models / depth writers stay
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
; 2026-12-23: the DeBUG button beside Spell Light in the settings window (the addon's "DeBUG", drawn like the
; Close button) sends /atmos spellfix to comfyatmos.dll. It copies comfyatmos.log, nampower_debug.log, gx.log,
; comfyatmos.ini and a short state.txt to ComfyAtmosDumps\<date-time>\ in the client folder, then resets the
; spell layer (kept draws, buffers, geometry cache), the spell lights, the spell texture cache and the lamp
; pass's shaders and state block; the answer in chat gives the folder saved. For when a spell stops lighting or
; stops showing over the night darkness in a busy place: the next casts are recognised from scratch.
; 2026-12-23: spelltex.cpp no longer keeps a "not a spell texture" answer (-1) for good when the texture's
; size and format are in the spell table: such an entry is re-hashed after kNegTtlSec (3 s), within the same
; 2 ms/frame lock budget. The client reuses one texture object for another 512x512 DXT5 picture and back;
; the -1 cached while it held the other picture kept Consecration's lavagroundholy (and any track A ground
; field or particle) unrecognised for the rest of the session, so Night Darkness covered it. A recovery logs
; "spelltex: <name> recognised again (a -1 entry re-hashed, object 0x...)". The permanent -1 of a
; size/format no spell texture has stays.
; 2026-12-26 (v19, performance): an AOE (dozens of particle draws a frame) used to stall because every kept
; draw asked the device ~170 values (GetRenderState, GetTextureStageState, GetSamplerState, GetTransform,
; GetLight, GetPixelShaderConstantF, ...) and the replay set ~180 values back for each draw, and each kept
; draw allocated two heap blocks for its constants. Now:
;   * spellabove.cpp keeps a SHADOW of the device state, maintained by comfyatmos.cpp's state hooks (every
;     SetRenderState / SetTexture / SetTextureStageState / SetSamplerState / SetFVF / SetVertexDeclaration /
;     SetPixelShader / SetVertexShader / SetPixelShaderConstantF / SetVertexShaderConstantF / SetTransform /
;     SetLight / LightEnable / SetStreamSource / SetIndices / SetViewport mirrors into it). A capture reads
;     the whole draw state from memory; a state block's Apply, MultiplyTransform and a device Reset call
;     SpellAboveShadowInvalidate, and the next capture re-reads the device once ("shadow resyncs" in the
;     log: about one a frame). grass.cpp's raw wind-shader calls keep the shadow in step by hand.
;   * the replay sets a field only when it differs from the previous kept draw: a field of identical
;     particles costs 1 SetTransform + 1 Draw, not ~180 Set* calls.
;   * the shader constants of each kept draw live in one flat arena for the frame (no per-draw vectors).
;   * single = 1: at night (last frame was darkened) a blended particle draw that writes no depth is NOT
;     forwarded to the game; the replay draws it once, over the night layer. Before, the effect was
;     rasterised twice (once under the darkness, once over it). Models and depth-writing draws are still
;     forwarded. The 3 s summary now ends with "swallowed N, shadow resyncs N"; the capture/replay ms
;     figures show the CPU cost.
;   * spelltex.cpp no longer re-hashes accepted texture entries once a second (kTtlRehash = false): that
;     LockRect on the GPU stalled the frame during heavy casting. A vertex-count mismatch still forces a
;     re-hash (SpellTexRecheck), which is what v15's fix relied on; the 3 s -1 re-hash is unchanged.
; To turn any of this off: single = 0 in [spellabove]; everything else is always on with the mod.
; 2026-12-26 (v20): the v19 log showed capture (not replay) was still the cost: ~1.8 s per 3 s window
; during AOE. v20 cuts what a shadow resync reads (shader constants and lights are now read from the
; device only when a capture with a shader / fixed-function lighting needs them; MultiplyTransform only
; re-reads the transforms instead of dropping the whole shadow) and adds a breakdown to the 3 s summary:
; "capture breakdown resync X ms, geo Y ms, rest Z ms; invalidated apply/mul/reset/other N" (geo = the
; vertex/index buffer read-backs, resync = shadow re-reads, rest = the capture itself) to see where the
; time goes before the next change.
; 2026-12-26 (v21): the v20 log showed geo (the vertex/index buffer read-backs) was 99.8% of capture
; (~1.9 s per 3 s window during AOE, ~0.12 ms per Lock): every kept draw Locked the client's vertex and
; index buffers on its own, and each Lock of a dynamic buffer that the GPU still uses stalls. Now:
;   * a buffer draw does not read its buffers at capture: it keeps the buffer (AddRef) and the byte
;     ranges (vertices, optional second stream, indices) and the geometry is read in FlushGeo, right
;     before the replay, ONE Lock per buffer for every kept draw that shares it (the client draws all
;     the particles of a frame from one or two big dynamic vertex buffers and one index buffer: 2-4
;     Locks a frame instead of dozens). The vertex arena still holds the frame's copy as before; the
;     particle light's centroid is taken after the read.
;   * by day, or when nothing is replayed, the client's buffers are not read at all.
;   * if the client writes (Locks) a buffer some kept draw still holds unread geometry from, the Lock
;     hooks (comfyatmos.cpp) call SpellAboveNoteBufferWrite, which reads the pending draws first, so
;     the replay never reads the new contents. If a whole-range Lock fails, each draw falls back to its
;     own Lock as before (counted as "batch fails").
;   * the 3 s summary now ends with "geo flush N calls M locks K batch fails X ms" (and "capture
;     breakdown ... geo" is now only the range bookkeeping, the read time is in the flush figure).
; Everything else (single, shadow, replay dedupe) is unchanged.
; 2026-12-26 (v22): the v21 log showed the batching never happened: "geo flush 8513 calls ... 1905 ms"
; with calls equal to captured, i.e. the client write-locks the shared buffer between every two particle
; draws and each write flushed ALL pending draws, so every draw still cost its 2 Locks. Now a write only
; flushes the pending draws whose byte range it actually overlaps (the client appends each particle's
; vertices/indices at a new offset in the shared dynamic buffer; a write past them leaves the earlier
; ranges untouched), and only a lock that discards the buffer (D3DLOCK_DISCARD, or size 0) flushes all
; of them. The 3 s summary now ends with "geo flush N calls M locks K batch fails W write locks D discard
; X ms"; the first 8 write locks that hit a held buffer are logged with "geo write lock <ptr> flags
; <hex> offset <n> size <n>, <n> pending" to see the client's pattern.
; 2026-12-26 (v23): the v22 log showed the write locks are D3DLOCK_NOOVERWRITE|NOSYSLOCK (0x1800) at
; increasing offsets, so the range check worked (flushes fell from 8513 to ~350 a 3 s window), but the
; ~3 Locks a frame left each cost ~1.8 ms (they wait for the whole queued world frame on the GPU):
; any read Lock of the client's dynamic buffer is a pipeline stall. So v23 never reads a client buffer
; through the GPU:
;   * comfyatmos.cpp now hooks the buffers' Unlock too (hkLockVB/hkLockIB record the mapped pointer and
;     range of every write Lock; hkUnlockVB/hkUnlockIB copy those bytes into a CPU shadow of the buffer
;     before forwarding the Unlock). The shadow is created the first time a kept draw reads a buffer,
;     seeded with ONE whole-buffer read Lock (per buffer per session, not per draw); from then on the
;     Unlock hook keeps it current and the capture copies the draw's vertices/indices from memory.
;   * a buffer too large to shadow (>16 MB) or whose seed Lock fails falls back to a Lock of the range,
;     as before. Our own replay buffers are never shadowed. The shadow is dropped at Reset.
;   * the 3 s summary ends with "geo shadow bufs N bytes N writes N reads N locks N" (writes = shadow
;     updates from the client's Unlocks, reads = captures served from memory, locks = the seed/fallback
;     Locks; these should be a handful per session).
; The deferred FlushGeo / SpellAboveNoteBufferWrite machinery of v21/v22 is gone.
; 2026-12-26 (v24, plan B - the spell layer): the v23 log showed capture/replay CPU time was tiny
; (capture 2-12 ms / 3 s, replay 9-12 ms / 3 s) yet the whole game ran at ~70-90 fps, login screen
; included: the Unlock hook copied the client's shared dynamic vertex buffers (megabytes a frame, not
; timed) and every ResourceKey lookup called COM GetPrivateData. Any capture/replay of client geometry
; has to read the client's buffers somehow, so v24 drops geometry capture altogether and draws the
; spell effects into an off-screen layer:
;   * at night (last frame's LampGlowDraw darkened the world) a matched additive draw (ALPHABLENDENABLE,
;     BLENDOP_ADD, DESTBLEND_ONE, SRCBLEND_ONE/SRCALPHA, ZWRITE off, depth test on - every spell draw
;     the client makes) is made ONCE into a layer render target created to match the current world
;     target (same size, format, multisample, e.g. 1920x1080 X8R8G8B8 8x MSAA), with the world's depth
;     still bound and the client's own pipeline state, streams, indices and shaders as they are right
;     then, straight through the device's functions (SpellAboveRaw*). Only the render target is switched
;     and switched back: no vertex/index buffer is Locked, copied or shadowed, no state is saved per
;     draw. The original draw is not forwarded ([spellabove] single = 1), so an AOE is rasterised once.
;   * in FireRays (after the night layer, lamps, rays, beacons, saturation, before the UI) the layer is
;     resolved (StretchRect) into a non-MSAA texture of the same format and added over the whole screen
;     with a full-screen quad (ONE/ONE, ztest off), then the device state is restored through the state
;     block. If Night Darkness did not run but draws were swallowed (the dusk edge, one frame) the layer
;     is still composed, as before.
;   * by day, indoors and in debug views nothing is intercepted at all: no shadow read, no texture
;     lookup, the client's draw reaches the screen untouched.
;   * spell orb lights: models still read their vertex shader's first bone (shadow's VS constants);
;     fixed-function particle lights (3 orb particle textures only) read the first 512 vertices with one
;     read Lock, and only for those textures - never for an AOE's particles.
;   * v23's Unlock hooks (hkUnlockVB/hkUnlockIB), the CPU buffer shadow, geometry arenas, per-draw
;     replay, g_bigVB/g_bigIB and the replay depth logic are gone. The v19 state shadow stays (only for
;     classification: texture, VS/PS, render states, stream source).
;   * the 3 s summary is now: "seen N, layer draws N (ff N, model N; vs N, up N), model off N, model miss
;     N, non-additive skipped N, layer fail N, capture X ms; composites N, composite X ms, layer WxH fmt F
;     ms M, resolve fails N; replay calls N dark N empty N; frames N; swallowed N; shadow resyncs N; tex
;     ...; geo kept N vb hashes N vb lock fails N; invalidated ...". A new line "spellabove: spell layer
;     WxH format F multisample M (surface ..., resolve ...)" is logged when the layer is created.
;   * if the layer target or its resolve texture cannot be created (e.g. an unsupported format/AA), the
;     log says so once and the mod falls back to the old behaviour (spell effects stay under the night
;     layer; every draw is forwarded).
; 2026-12-26 (v25, diagnostics): the v24 log showed the layer created (1920x1080 format 22 ms 8), layer
; draws and composites counted every frame, resolve fails 0 - yet the effects were gone. v25 adds:
;   * one line "spellabove: first layer draw: target WxH fmt F ms M, depth WxH fmt F ms M; set layer hr,
;     clear hr, draw hr, restore hr; prim P pc C" (the HRESULTs of the redirect, and the depth surface
;     it was tested against);
;   * a few "spellabove: diag: ... resolved layer sum N nonzero N/5184; back buffer before N after N"
;     lines (a 96x54 read-back of the resolved layer and of the back buffer before/after the composite,
;     at most 10 a session) to see whether the layer is empty or the composite is invisible;
;   * the composite sets the remaining fixed-function states explicitly (clip planes off, wrap 0,
;     multisample mask, shademode gouraud, texture factor, resultarg, indexed blend / point sprite off).
; 2026-12-24 (v26, fix + diagnostics): the v25 log showed the layer created, every redirect call returning
; S_OK (1920x1080 X8R8G8B8 8x MSAA target, the client's multisampled INTZ depth), yet the resolved layer read
; back 0 and the back buffer did not change after the composite. Two unproven things were in v24: the
; composite quad (fixed-function XYZRHW + texture stage; no other pass of the mod uses either) and the
; multisampled off-screen layer itself. v26:
;   * the composite is now a shader quad in clip space (vs_3_0/ps_3_0, D3DFVF_XYZ|TEX1), compiled at run time
;     like every other pass, pixel shader returning float4(tex.rgb, 0) with ONE/ONE additive blending;
;   * the layer is self tested once when it is created: clear to 0x040404, draw a full-screen quad into it
;     with the composite's vertex shader and a flat pixel shader, resolve and read back the whole surface;
;     the log line "spellabove: layer self test: resolve hr=..., read N (clear alone N, with the quad N)" says
;     which stage is empty. If it reads back empty, or only the clear's colour, the layer is made again
;     WITHOUT multisampling ("spell layer WxH format 22 multisample 0 plain"), with its own non-multisampled
;     INTZ depth surface that a depth resolve fills from the world's depth when the frame's first spell draw
;     comes (LayerCopyDepth: EndScene/StretchRect/BeginScene, as depth.cpp does); if that copy is refused the
;     layer's draws go with the depth test off. A new export SpellAboveRawSetDS binds that depth straight
;     through the device;
;   * the diagnostics read back the WHOLE surface (not a 96x54 grid: a small effect could fall between the
;     samples), and on those frames (at most 10 a session) the layer is cleared to a faint 0x030303 instead of
;     black, so the read-back shows whether anything at all reaches the layer and the composite whether it
;     reaches the screen (the marker is 3 of 255, invisible);
;   * "first layer draw" now also logs the viewport and whether the layer is plain.
; 2026-12-24 (v27, the layer's draws): the v26 log settled it: "layer self test: read 341910042" (the layer
; draws and resolves), the composite adds exactly the marker to the back buffer, yet every diag frame reads
; "resolved layer sum 18662400 nonzero 2073600/2073600" = exactly 9 per pixel, the 0x030303 marker alone,
; with 33-37 spell draws swallowed and the back buffer changed only by the marker. So the client's own draws
; made into the layer wrote nothing while the same draws show in the back buffer: the layer's depth test
; against the client's multisampled INTZ depth rejected them. v27:
;   * the layer's draws go with D3DRS_ZENABLE and D3DRS_STENCILENABLE off (saved and put back around each
;     draw, through the hooks); everything else stays the client's. The effects are back; what stands in
;     front of them no longer hides them until the depth is sorted out;
;   * the layer self test now reads three quads: no depth test, depth test at z=0 (passes any depth >= 0)
;     and at z=0.5, logged as "layer self test: read no depth test N, depth test z=0 N, z=0.5 N": z=0 empty
;     means the depth attachment of the layer's pass does not work; z=0 passes and z=0.5 empty means the
;     layer's depth buffer reads as 0 (so the client's depth test rejects everything);
;   * safety net: if a read-back frame still shows the layer untouched (exactly the marker everywhere) with
;     spell draws swallowed, the layer switches itself off ("the layer is off ...") and the draws are
;     forwarded again, so the effects show under the night layer as before v24 rather than vanish.

; 2026-12-24 (v28, the layer's own depth): v27's result: the first casts showed the effects at full
; brightness and no stutter, but they showed through the objects in front (their surfaces looked
; half-transparent), and after a few more casts the effects went back to the original dim look under the
; night layer and no longer showed through (the v27 safety net had switched the layer off after one empty
; read-back). v28:
;   * the layer is always a PLAIN (non-multisampled) render target, with a plain INTZ depth surface of its
;     own (CreateDepthStencilSurface kINTZ, no multisampling);
;   * when a frame's first spell draw comes, the world's depth (the client's multisampled INTZ) is resolved
;     into the layer's own plain depth (StretchRect between two INTZ depth surfaces, the same depth resolve
;     depth.cpp uses for the world; the scene ends for it and begins again), before the layer is bound;
;   * the layer's draws are made with the client's own state, the layer's own depth bound straight through
;     the device (so the depth substitute does not take it) and the stencil test off: the depth test now
;     hides the effects behind what is in front, and they stay at full brightness;
;   * once for each new layer, right after the first depth copy, the depth self test reads three quads back
;     through the resolve (no depth test, depth test z=0, z=0.5) and logs "layer self test: read no depth
;     test N, depth test z=0 N, z=0.5 N"; only when it shows the depth test does not work in the layer's
;     pass (or the layer takes no draws at all) do the layer's draws go without the depth test (ZENABLE off,
;     as in v27), with a log line saying which;
;   * the safety net now needs two read-back frames in a row with the layer untouched before it turns the
;     layer off (one frame can be a target change in mid-frame), and "first layer draw" logs " (no depth
;     test)" when the depth test is off;
;   * the layer creation log says "multisample 0 plain".

; 2026-12-24 (v29 diagnostics): v28's log: "layer self test: read no depth test 342144000, depth test z=0
; 342144000, z=0.5 342144000" (the plain layer draws and its depth test works), "first layer draw ... draw
; hr=0x00000000", yet every read-back frame reads "resolved layer sum 18662400" = exactly the marker with 3
; spell draws swallowed, and the safety net turns the layer off. So the client's draws write nothing into
; the layer while the depth test is on (v27 wrote with it off). v29 diagnostics:
;   * the layer's own depth is now a depth TEXTURE (D3DUSAGE_DEPTHSTENCIL INTZ, like depth.cpp's world
;     depth), and once per layer the self test samples it back as colour and logs a histogram: "layer depth
;     probe: min N max N avg N; pixels 0-127 N, 128-229 N, 230-249 N, 250-254 N, 255 N";
;   * "world depth copied into the layer's own (hr=0x...)" logs the copy's result;
;   * on a read-back frame the first swallowed draw is made three ways into the layer, reading the layer
;     back after each: with the client's own depth test, with D3DRS_ZFUNC = ALWAYS (depth test on, every
;     fragment passes) and with no depth at all: "layer bisect: depth test N, zfunc always N, no depth N
;     (untouched N): ..." says whether the depth VALUES reject the draw, whether a depth attachment with
;     the test on takes nothing, or whether no depth takes it either;
;   * if the depth test takes nothing and no depth takes the draws, the layer's draws go without the depth
;     test for the rest of the session ("the layer's draws go without a depth test from now on"), so the
;     effects stay visible meanwhile.

; 2026-12-24 (v30 diagnostics): v29's log: "world depth copied into the layer's own (hr=0x00000000)"; the
; depth probe (with LINEAR filtering) read "min 236 max 255 avg 237; pixels 230-249 2069453, 250-254 294,
; 255 3853"; the self test passed; the bisect ran on a 2-triangle star particle and read "no depth takes
; them either" (that particle may simply be invisible). v30:
;   * the depth probe samples with POINT filtering (depth is never linear filtered in the mod) and samples
;     the layer's depth and depth.cpp's resolved world depth side by side, logging "layer depth probe: layer
;     depth min N max N avg N, world depth avg N; pixels same N, layer closer N, layer farther N";
;   * a fixed-function white quad (no shaders, no textures, no depth) tests whether fixed-function draws
;     (the client's spell draws are fixed function) reach the plain layer: "layer fixed function test: ...";
;   * a depth write test draws a quad at z=0.25 with ZFUNC ALWAYS and ZWRITE on into the layer's own depth
;     and samples it back ("layer depth write test (z=0.25, expect 64): ..."); the world depth is copied
;     into the layer again afterwards;
;   * the bisect only runs on a draw of 8+ primitives and logs the draw results' hr, so a tiny invisible
;     particle cannot decide it.

; 2026-12-24 (v31): v30's log settled it. "layer depth probe: layer depth min 89 max 255 avg 222, world depth
; avg 222; pixels same 2073600, layer closer 0, layer farther 0": the layer's own depth equals the world depth
; pixel for pixel. The self test passed (no depth 342144000, z=0 342144000, z=0.5 339208083), so the layer
; draws and its depth test works. The bisect on the 22-primitive fire draw read "depth test 18662400, zfunc
; always 18720204, no depth 18720204": the fire was behind the cart, the depth test rejected it correctly,
; and the bisect then switched the layer to no depth test ("from now on"), which made the effects show
; through objects. v31 removes both diagnostic switches:
;   * the v28 safety net (an empty layer on a read-back frame turns the layer off) is gone: an effect behind
;     something the world drew is rejected by the depth test, so an empty layer is not an error;
;   * the v29/v30 bisect (depth test / ZFUNC ALWAYS / no depth, auto-switching to no depth) is gone;
;   * the v30 fixed-function white quad test and depth write test are gone (fixed-function draws made outside
;     the client's state do not reach the layer; the client's real fixed-function particles do);
;   * the layer still copies the world depth every frame and always binds it, with the depth test on; the
;     self test still runs once per layer and only a real failure (no plain depth, copy failed, the self
;     test shows the depth test does not work or the layer takes nothing) turns the depth test off.

; 2026-12-24 (v32, plan 1 rebuilt cleanly): v31's log showed the layer empty on every read-back frame while the
; self test passed and the layer depth equalled the world depth pixel for pixel: the depth test in the
; layer's pass kept the client's own draws out. v32 drops the depth copy, the depth test in the layer's
; pass and every diagnostic, and rebuilds the layer as plan 1 - an independent spell layer, rasterised
; once, with zero CPU read-back:
;   * the layer is a plain (non-multisampled) target the size and format of the world's, cleared to black
;     when the frame's first spell draw comes; it has its own plain INTZ depth texture (the layer's depth
;     record);
;   * each matched additive draw is made into the layer with the client's own state, streams and indices
;     and the original is swallowed ([spellabove] single = 1): rasterised once. In the layer's pass the
;     depth test is off (ZFUNC ALWAYS), the depth write is on and the depth bias cleared, the stencil is
;     off: no depth test can lose an effect, and every fragment writes its own z into the layer's depth
;     texture. No geometry is copied, no buffer is Locked, nothing is read back to the CPU;
;   * in FireRays the layer is resolved and added over the screen with a shader quad (ONE/ONE): s0 the
;     layer's colour, s1 the effects' depth (the layer's depth texture), s2 the world's depth (depth.cpp's
;     DepthWorldTexture). The pixel shader keeps a pixel only where layerDepth <= worldDepth + 0.0002 and
;     adds its colour: what stands in front of an effect hides it, an effect on a surface still shows. If
;     either depth texture is missing the same texture goes into s1 and s2 and nothing is hidden;
;   * gone: the depth copy (LayerCopyDepth and the mid-frame EndScene/StretchRect/BeginScene), the depth
;     self test, the depth probe, the diag read-backs and the marker clear, the probe, the bisect, the
;     safety net, the no-depth switch. The layer never switches itself off; only a missing depth texture
;     makes the draws go without depth (and then the composite hides nothing).

; 2026-12-24 (v33, diagnostic): v32 ran with no errors (the layer was drawn into, composited every frame,
; resolve fails 0, layer fail 0) yet no effect was visible: the only step that can hide every pixel is the
; composite's depth compare. v33 therefore stops applying it and measures it:
;   * the composite adds the layer's colour unconditionally again (as v27 did): effects should show, not
;     hidden by what stands in front, which tells the layer colour path itself works;
;   * on the first two frames with a layer and then once every 5 s (eight in all) the log gets:
;     "diag layer colour: nonzero N of 2073600 px, sum S" (the resolved layer: is there any colour at all),
;     "diag depth: ... layer depth written N, world depth nonzero N; overall ld min/max/avg, wd min/max/avg;
;     vis on N; layer colour nonzero N; at colour pixels vis on N off N, ld min/max/avg, wd min/max/avg" and a
;     few "(x,y ld .. wd .. vis .. col ..)" samples. These come from one full-screen quad into a plain
;     A8R8G8B8 target sampling s0 the layer colour, s1 the layer depth and s2 the world depth: R = layer
;     depth, G = world depth, B = the composite's compare (layerDepth <= worldDepth + 0.0002), A = the layer
;     colour's red, read back once per diag frame; the state block restores everything afterwards;
;   * the first layer draw log also prints the device's own depth states during the layer pass (z, func,
;     zwrite, bias, slope) and the first composite logs its quad's HRESULT and whether the layer and world
;     depth textures exist.
