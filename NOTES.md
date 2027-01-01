# How AstroCouch works: what was found in the game, and every test so far

A work diary, oldest first; later parts correct earlier ones. Numbers like 0x5f06f0 are distances from the start of the game's code (CUSA12392, 1.04).
To check them you need your own copy of the game. Numbers like 0x01c are versions of the mod.

Goal: play it without PSVR, with a camera like the PS5 Astro Bot.

- No PS4 mod for this was found on the web. AstroQuest (https://github.com/bigmak94/AstroQuest, GPL-2.0-or-later) runs
  this exact build in shadPS4 for Quest and PC. It fakes the headset, so it shows what the game calls and accepts.
- Not Unity: Sony's own engine, no names to look up. Physics: PhysicsEffects. The world advances 1/60 s for every frame.
- Known places in 1.04 (from the start of the eboot, AstroQuest `known_title_builds.h`): tracking manager pointer 0x2ed2ae8
  (seat origin at +0x6210, head state at +0x6848), main game object 0x2ecfe38, scene size object 0x2ecfe60, ask for
  recentering 0xccc0b0, frame rate 0x17208b8, size tables 0x1371120 and 0x1371140.
- The size list: 640x360, 1280x720, 1920x1080 (for a TV), then 816x870 to 1440x1536 an eye (PSVR).
- Calls to answer: libSceHmd (open, device information, field of view, eye offset, reprojection), libSceHmdSetupDialog,
  libSceVrTracker (head and pad position), and the PSVR microphone for blowing.
- Picture: the game gives both eyes to sceHmdReprojectionStart. Without a headset something else has to bring one to the TV.
- Gadgets: aimed by the pad's place and tilt; touchpad press, swipe forward and pull back; blowing.

## From the game's own files

- The AstroQuest places above fit it (frame rate, size tables, recenter code compared). Built on The Playroom VR (`asobi2.0`, `PlayRoom`).
- Debug menu values left in the program: `Display/MainDisplay` = Auto 0, Mono 2, SideBySide 4, HmdStereo 0xc, SocialScreen 0x22,
  made at 0xc6587c in the display object (choice at +0x6e8), with MonoModeZoom, MonoModeTilt, MonoModePan. Not known: does Mono still draw.
- `BaseResolution`: Tv_640x360, Tv_1280x720, Tv_1920x1080, Hmd_...; used at 0x26b658.
- Start options read from /app0/args.txt (`-package master -sequence product`): -sequence, -package, -usertest,
  -debugInput (0xc65fc9 on), -level and -camera (0xb82cfb), -viewer, -room (0x5cd).
- TV cameras: classes TvCamera and FollowCamera (0x780b06, 0xa535f8) with offset, target, limits, field of view and blend time.
  Placed by hand in some levels only: of six looked at, follow_camera in forest_castle and world0_0_new_intro_1, tv_camera in world_select,
  none in beanstalk, giant_1, volcano. So the PS5-like camera needs its own code there.
- The player moves along vr_player_locator / vr_player_stopper. Picture calls: sceHmdReprojectionStart, sceVideoOutSubmitFlip,
  sceSocialScreen*SeparateMode (the TV's own picture).

## The flat (Mono) picture works on paper (read from the code, not yet run)

- App object pointer 0x2ecfd58: mode choice +0x6e8 (value at +0x90, setter virtual +0xf0, changed virtual +0x48), wanted mode +0x6e0,
  live mode +0xa80, frame rate +0x728 (value +0x90), draw on +0x9a4, TV picture on +0x9a5.
- 0xc68c70 every frame: choice 0 = Auto: headset part off (0x2f178f0 = 0) -> 2, on but not ready -> 4, ready -> 0xc. A change to 2 sets
  60 Hz and sceVideoOutConfigureOutputMode normal, and sceHmdReprojectionStop when leaving 0xc.
- Mode is bits: 2 = flat draw 0xc6b1d0, 4 = both eyes 0xc6b530, 8 = headset, 0x20 = use the TV camera's scene.
- 0xf7e290(result, scene, 0, renderer, frame, target, ..) draws. Scenes: 0 main, 1 TV camera, 2 TV overlay.
  Renderers: 0 flat, 1 headset, 2 headset shadow, 3 TV, 4 TV shadow, 5 TV overlay. Mode 2 = scene 0, mode 0x22 = scene 1, both full size.
- HmdCamera 0xbad420 has a Mono projection (mode == 2 at 0xbadd50): 1920x1080, zoom +0x700, tilt +0x708, pan +0x710.
- 0x244760 (virtual, 0x167c1c0) sets the choice to Mono itself.
- Start: 0xc67380 calls 0xcc5dd0 (headset part). Headset open 0xcc0b30 calls 0xcc5970, which waits in a loop for the PSVR window
  (state at object 0x2f14340 +0, 2 = done). Every frame 0xcc5a10 pauses / black frame 0xcc4270 / opens the window again.
- With no device the headset object (0x2f0f0a8, current +0x60) uses a built-in stand-in at +0x68, made by 0xcc14f0.

## First test build: `astro-novr.c` (0x001)

Skips the PSVR window (0xcc5970) and the pause check (0xcc61a0), says "worn" (0xcc62c0), forces mode 2 before 0xc68c70, R3 switches 2 / 0x22.
Failed checks (0xebc550) are logged and return false, else the game stops itself with `int 0x41`. Log: `/data/bsastro-novr.log`,
with the game's own log lines (0xcda720). `bsmod.h` has `BS_NATIVE` for games that are not Unity. Needs a `[CUSA12392]` part in plugins.ini.
**Result:** the picture shows on the TV, about 9,900 frames, no crash, no failed check, title passed with a button. R3 to 0x22 and back works, but
what 0x22 looks like was not reported. Stuck at "fit inside the silhouette": that screen needs the camera.

## Setup screens without the camera (0x002, tested on the PS4 2026-12-29: works, silhouette 1 -> 7, orb 1 -> 9 -> 13)

The game's settings object is at pointer 0x2ed2a60 (made by 0x3a9d10, name + 0x90 = value for each setting).
- Silhouette: steps changed by 0x94c10(steps, next). Step callback 0x96ff0 goes straight to 7 (done, sets +0x59, room goes on at 0x92b60) if
  `SkipSilhouetteSequence` (+0x15d0, byte) is set. The mod sets it every frame.
- Glowing orb: steps changed by 0x3a2cb0(steps, next), 13 = done. Only step 9 (0x3a7400) waits for the player: controller nearer to the orb
  than `PadConnectionRange` (+0x4b0, float). The mod writes 1e6, so it counts at once. Used by the orbs in later levels too.
- After that the room waits `FirstCalibrationFinishWaitTime` (+0x2d20) and goes on.
- Tracking result: 0xccd1f0 / 0xcccc60 / 0xcccaf0 write a pose (rotation +0, position +0x10, position valid +0x54, rotation valid +0x55). For the
  controller it sits at pad object +0x180, so valid = +0x1d4. Without the camera nothing writes it: the controller's place and tilt stand still
  in the game. The gadgets (step 3) need the mod to write this from scePadReadState.

## "Headset removed" pause and looking around (0x003, tested on the PS4 2026-12-29: works, a level starts, but button presses get lost)

After the setup the world_select room starts (space, planets, mothership) and at once the pause room (`mup_ui_hmd_removed`), for good:
"stuck in space". Its notice shows in the TV view only (0x22), so it looked like switching the view caused it.
- 0xb95e80 / 0xb9c010 = pause if app+0x95f (PS menu) or headset in use +0x6a == 0. 0xb964c0 / 0xb9c3a0 = may go on if +0x6a != 0.
  The pause room's steps (0x5cd730, 0x5cda00, 0x5ce240, 0x5ce640, 0x5ce9c0) ask the same.
- All of them get the headset from 0xcc30b0. The stand-in is made with +0x6a = 0 and 0xcc1c50, which sets it from the device, is not called
  for it. The mod sets +0x6a in a hook on 0xcc30b0, and "worn last frame" (headset object +0x211), else 0xcc0fb0 may open a login window.
- Head: 0xcc8980(state, newest) copies the pose: rotation +0x10 and +0xe0, position +0x20 and +0xd0. 0xcc8bb0 then makes the view from +0xd0/+0xe0
  and the player's place. Picture and game logic both use it. The mod puts the right stick's direction there.
- L3 + R3 switches the view (was R3).
Not known: does the menu need more than looking (the controller stands still in the game), is the turning direction right.

## Lost button presses (0x004: works; crashed at the start once)

In 0x003 many button presses got lost. Likely cause: the mod called
scePadReadState every frame on the game's own pad handle, and that seems to empty the queue the game reads.
- 0xc87230(result, pad) calls scePadRead(handle, buffer, 64). With 0 new entries it clears "just pressed" and "just released" and sees no touch.
- Pad object: connected +0x4b, handle +0x50, held buttons +0xd0, just pressed +0xdc, right stick +0xe4, left stick +0xf4 (floats -1 to 1, down is +).
- 0x004 hooks 0xc87230 and uses those values. NEVER call scePadRead / scePadReadState in this mod.
- The log now also says how long 300 frames took (5000 ms = full speed), to rule out a slow picture.
- The log of 0x003 reached world0_0_new_intro_1 and Astro jumping there.

## Crash of 0x004 at the start (open, random: 1 of 2 starts)

The log ends right after "frame 0". 0x003 got further there: prompt.xml, physics.xml, then "DS4 connected". The new hook on 0xc87230 is the
suspect, but reading found nothing wrong: moved instructions, stack alignment and offsets are right. The crash dump on the PS4 is encrypted.
Next: record the kernel log (port 3232, each line is given out only once) while the game starts.

## ps-river: the same goal, already done on the shadPS4 emulator (found 2026-12-29)

https://github.com/sormy/ps-river, GPL-2.0-or-later (fits our GPL-3.0, with credit). Emulator on a PC, not a PS4 mod.
Same game, CUSA12392 1.04. Read docs/camera-port.md, docs/rescue-mission.md, patches/shadps4/0004-flat-play.patch.
- Follow camera modelled on the PS5 Astro Bot: src/input/flat_camera.h in the patch, plain C++ without emulator parts.
- Astro's place: *(base+0x2ecfe38) -> +0x10 world -> +0x8 inner (+0x58 units a metre, +0x20 library) -> +0x1a0 count, +0x1a8 bodies of 0xa0 bytes,
  position +0x40, speed +0x60. Bodies 0-2 head, 5 Astro, 7 controller. The world changes as each room is stepped.
- Wall check: the game's sphere cast 0xcada50(result, world, query), only right after a physics step (0xcf66d0).
- World map 0xaf5550 (state +0x3810), rooms 0xa32a50 (paused +0x195c), player settings *(base+0x2ed5dc8).
- Must also be done: hide the player's body model, no blackout when the head touches something, tiny controller collision, gadget chests that come
  at once, touchpad press = blow, D-pad = lean. Values: flat/CUSA12392.mods.
- They say the flat (Mono) picture uses the game's own camera in levels. On our PS4 the right stick does turn it, so check this in a level.

## Camera behind Astro (0x005: works, 60 fps, mine_coaster_04 played twice)

- astro-camera.h: ps-river's flat_camera.h rewritten in C (GPL-2.0-or-later). Test: test/astro-camera.c, a made-up level.
- hk_physics (0xcf66d0) finds Astro and pushes the camera's balls through the level; hk_choose_mode moves the camera; hk_head gives the game the pose.
- The game: view place = seat (+0x80) + turn(seat (+0x70), pose * (+4) * [0x2ecff88]+0x140). astro_pose_for is the way back, so no lag and no guessing.
- L3 + R3: follow camera on / off (was: TV camera view).
- Settings changed every frame: ASTRO_SETTINGS in astro-novr.h.
- The right stick does turn the flat picture in levels, unlike what ps-river says.
Not ported yet: boss rooms (view fixed to the seat's direction), black fade on a deadly fall, lean, SuccessVelocityHmd / SuccessAngleHmd (balls
batted back by the head), LookAtFar. Next: gadgets (controller aims where the camera looks), touchpad press = blow, catapult at the level's end.

## Controller and gadgets (0x006, not tested yet)

- The whole game reads the controller through one copy: 0xc24bc0 (PadControl.cpp) copies pad +0x180 turning, +0x190 place, +0x1d4/+0x1d5 known,
  each frame to its own +0x1a0, +0x1b0, +0x190, +0x191. 0xc23a00 / 0xc23a50 then put it in the level with 0xcc8f70 / 0xcc9120: the same sum
  as the head's, so astro_pose_for works for it too. 0x1e190 is the controller's update in a level.
- place_controller: 0.35 m under the camera and 0.45 m ahead (0.17 m under while L2 is held), pointing at the middle of the picture 4 m away.
  ps-river keeps it at the seat instead. If hook ropes misbehave because their start moves with the camera, try that.
- pad_read / mic_read stand in for the game's scePadRead (slot 0x1710ef8) and sceAudioInInput (slot 0x1711500), swapped at the first pad read.
  R2 = touchpad press, R1 = swipe up, L1 = pull down and hold, any touchpad press = blowing. Tilt speed: pad +0x1b0 (x up, y left, rad/s).
- L1 / R1 are only read by a developer switch for gadgets (0x5f0e30, flag +0x140 of the settings at 0x2eefaf0, off).
- Boss rooms: "boss" in data/multi_platformer/levels/<name>/ from the game's own log. The camera turns to the seat's direction.
Also added in 0x006:
- Black fade: the game's own "head in a wall" darkness. In the player's update (0xa5cd30): (*0x736700())-> 0xc50df0(that, 0) +0x2c4 = max(old, 0 to 1),
  +0x2c8 = 5, anew each frame. Fades out 8 units under the last ground (0.4 s), back in after Astro's return (0.5 s).
- Picture width: height in degrees = 2 atan(1.262872 / zoom), zoom default 1.9 = 67.2. PS5 camera: 60 near to 50 far, now exact (was 58 to 48).
- Rings: bodies of kind 0x20 above the controller while Astro sits in it. The view goes to the seat and the middle of their swing until Astro lands.
- Bat-back by head: SoccerEnemies settings pointer 0x2ee6570, +0x820 speed, +0x980 angle. A second PunchBack (ctor call 0x21dae7) is not changed.
- D-pad up nods 0.4 m forward, to hit bees that hang in front of the head.
Not done: things in the way turning see-through, a closer camera under water (PS5: radius 1, pitch 10), the PS5 wall rule per ray and push-out:
ps-river's notes name them but not how they work, and the PS5 game's own code is not here.

## Tearing (fix in 0x006; it did not work, see 0x019)
Not the Beat Saber cause: Astro Bot already flips with the TV (0xce8980 passes mode 1 = VSYNC, two pictures in turn). Two faults found in the code:
- The flat frame (0xc6b1d0) draws the scene straight into the TV picture (0xf7e290, called at 0xc6b336) and only then puts in the wait until
  the TV no longer shows that picture (0xcee240 at 0xc6b35a -> 0xf31520 = sceGnmInsertWaitFlipDone). Shows when the graphics chip is late.
  Fix: hook 0xf7e290, put the same wait in first, only when called from 0xc6b336. Costs nothing when frames are on time.
- While drawing, the game asks for the newest head place again (0xbae700 -> 0xcc8980 with 1). Our camera could then be a frame further than
  the rest of the picture. Fix: hk_head keeps the first answer. 0xbae700 cannot be switched off: only it gives the renderer the camera (0xf9b380).
Log line every 300 frames: "waits" (should grow by 300) and "kept".
Seen on the PS4 2026-12-29 (level beanstalk): waits +300 per 300 frames, 60 fps, kept stays 0: the second fault does not happen in flat mode.

## PS Camera and the controller in the picture (0x007, not tested yet)
In 0x006 the PS Camera was still on and the controller still in the picture.
- Frame order in 0xc686f0: pads are read (our pad hook) at 0xc687c6, then VrTracker's update 0xccc0c0 at 0xc687cd. Its 0xcccc60 writes what the camera
  sees over pad +0x180/+0x190/+0x1d4. So with a PS Camera our place for the controller was lost, in 0x006 too. Now hooked: does nothing.
- VrTracker::Enable (0xccb830, called once, from 0xcc5f63) starts the camera and the thread that reads it. Now hooked: does nothing. +0x18 stays 0.
- A new gadget lifts the controller into the picture for 2.5 s (shooting ends it after 1 s), then controller and gadget are hidden and move with Astro, 0.15 m ahead of him, pointing where the camera looks
  (+20 degrees up, so level at the camera's normal height). Story views (start, catapult, L3 + R3) show it 0.35 m under the camera.
- 0x5f06f0 (controller, dt) runs every frame in a level, hooked. +0x178 model, table +0x88 = (model, seen). +0x180 gadget, +8 = kind
  (1 hook, 2 water, 3 shuriken, 8 the catapult at a level's end; 4 to 7 the others), table +0x70 = (gadget, solid 0 to 1); empty for kinds 5 and 6,
  so those may stay visible.
  With the makers' switch DebugVisibility (*0x2eefae8 +0x140) at 0 the game hides both each frame, but never shows them again: we do that.
- Hook: gadget +0x28 -> +0x50 is 1 or 2 while the rope is out. Its start then stays where it was shot from, because Astro walks on it.
- find_hero took "controller within 0.1 m of Astro" for the catapult; not while we put it there (g_shared.in_astro).
- Log: "gadget 0 -> 1", "rope out / in", and gadget / hidden in the line every 300 frames. None of this was tried on the PS4 yet.

## Has anyone done this already? (searched 2026-12-29)
Only flat version found: github.com/sormy/ps-river (shadPS4 on a Linux PC, streamed), which our camera comes from. Nothing new for this game since 2026-12-06.
Found nothing for a real PS4. The rest needs a headset: bigmak94/AstroQuest (Quest 3, PC VR), AstroFrame (Steam Frame), theghostonline1/AstroBotVR2 (PS5 + PS VR2).
- All its changes to multi_platformer.xml are in ASTRO_SETTINGS. Missing: LookAtFar 5 for the dandelions in beanstalk and cave_canyons_half2.
- It tried aiming with the controller's tilt and turned it off: the catapult's aim drifted past the rings. We only do it while L2 is held.
- Drill bees: hang dizzy 0.5 m in front of the head for 3 s; a head at 0.3 m/s or Astro's punch knocks them.
- Hook: pull with a slide down (L1), not by moving the controller. AstroQuest issue 45: shuriken in the last fight are hard to aim upward.

## Crash of 0x007 at the title (2026-12-29, cause found, fix in 0x009)
About 20 s after the start, while the title letters flew in: the log ends after "GP01_MultiPlatformer_Small Start end" and "Memoy usage"; good runs go on
with "LoadArchives". That is the title room's first moments. No gadget, nothing hidden, camera at the seat (L3 + R3 had been pressed three times).
Could be the same random crash as 0x004. Checked and fine: the compiled hk_controller, its moved instructions, settings stay inside their memory
blocks, bs_log from several threads. New in 0x007 and still suspects: hk_controller's first call, the PS Camera never started.
0x008 (on the PS4 since 2026-12-29) = 0x007 + a crash catcher: sceKernelInstallExceptionHandler, registers at context + 0x40 (layout from shadPS4's exception.h).
Log: "CRASH signal ...", registers, modules, return addresses from the stack, "end of the crash". The PS4 then crashes as always.
Reports: /user/data/sce_coredumps/CUSA12392_<time>/, with a 15 s video of the end; the dump itself is encrypted.
Found with 0x008: signal 10 (bus) in libc memcpy, called from 0xce80ae <- 0xf94c20 <- 0x94d80, the silhouette screen's update. Each frame it asks 0xccdf50 for
the PS Camera's picture (0x7d000 bytes) and copies it. That says yes once the controller is registered, also when the camera never ran: the address is junk.
0x007 and 0x008 crash like this whenever the title room starts. 0x009 hooks 0xccdf50 (one caller) and answers false: the game leaves the copy out.
No camera plugged in: sceCameraOpen etc. fail through 0xebc550, which we answer with "go on". Not tried on a PS4.
0x004's crash came earlier (right after frame 0), so it is not explained by this. The crash catcher stays in; signals 5, 6, 12 are refused (0x80020016).

## 0x009 on the PS4 (2026-12-29): no crash, beanstalk played with the water gun; 0x00a sent, not tested yet
The controller was too low, and Astro stumbled into it. How it should look:
camera behind Astro, see-through controller centred, its middle at 82% of the picture's height, 35% of its width, front lifted a bit.
- Seen controller now 0.17 m under the camera (was 0.35 in story views, 0.12 for a new gadget), tilt 0.38 rad unless it has to aim.
- Its solid shape is made once per level (0x3df150) from the settings at that moment, so our small size probably came too late.
  Now body 7 itself: +8 what it is (0x2000000), +0xc what it touches (0xd5061d9f), both 0 while Astro is followed (astro_solid), back otherwise.
  Log: "controller touches nothing" / "solid again".
- Astro's place is at his feet (the game's own HeroTargetOffset is 0.1 up): the gadget is now 0.12 up, was 0.03.

## 0x00a on the PS4: look is good, still stumbles in the follow camera; 0x00b built, not sent
The look was good with the seat's camera, but Astro still stumbled in the follow camera. No stumble animation in the log: a real bump.
- 0x00a's switch never ran in the level (no "controller touches nothing" after the level start). 0xa5ada0 (new player size) makes the
  head's bodies (0xa5be70) and the controller's (0x5f2830 -> 0x3e0700 -> 0x3df150) again, so the controller is not body 7 any more.
- Two bodies meet only if each is something the other touches (from ps-river's casts, not seen in the code). Astro: is 0x100, touches
  0xd1041a1f: that has the head (0x200), but not the controller (0x2000000). The head: two solid balls, 0x200, touching 0xf5061d9f and 0xd5061d9f.
  So it may have been the head all along; it sits at the camera.
- 0x00b: bodies found by these numbers (astro_bodies), Astro's and the head's bit for each other off and the controller off while following.
  Log: "body N, head: apart" / "as made", and "near Astro: body N, ..." for each new kind of thing within 0.6 m that he can bump into.

## Aim mode (0x00c, built 2026-12-29, not sent; has 0x00b's collision fix, which was never sent on its own)
Wanted: the controller only shows while aiming and shooting, and the camera glides instead of jumping.
- L2 with a gadget: the camera glides over Astro's right shoulder (0.45 s there, 0.5 s back; AC_AIM_* in astro-camera.h), stick at half speed.
- The controller is seen while L1, R1, R2 or L2 is used and 0.4 s after, 2.5 s with a new gadget, and in story views. Else hidden in Astro.
- It points at the level in the middle of the picture (one more cast, AC_REACH), up to 10 m. Enemies do not count in that cast.
- Hook: when the rope is out, controller hidden, start and direction stay with Astro where it was thrown, camera back behind him.
- Mistake fixed: AC_AIM_UP had the wrong sign, so the hidden gadget pointed 40 degrees down instead of level.
Not done: a dot in the middle of the picture (nothing of ours draws in this game yet).
Plan after this: 2. catapult (R2 launches, rings), flowers (LookAtFar); 3. boss camera, bots found by looking, things in the way, bees by punch.

## Co-op idea (2026-12-29)
- Picture: the game has it. Scene 1 = TV camera, renderer 3 = TV, app +0x9a5 = TV picture on, sceSocialScreenOpenSeparateMode in 0xcc7390.
  In the data only the world map (world_select.xml: TvCamera, TvCameraPos, TvCameraTarget, TvCameraFov) and multi_platformer.xml name a TvCamera.
  Not known: whether scene 1 can be fed in every level, its resolution (Tv_640x360 / 1280x720 / 1920x1080), and if the PS4 keeps 60 fps with three views.
- Controllers: one scePadOpen (0xc86ec2 in 0xc86e80). The mod has to open the second user's pad and mix: Astro's stick and buttons from pad 2,
  place, tilt, touchpad and gadgets from pad 1. Pad 2 needs its own user on the PS4.
- In co-op most of the no-VR changes must be off (head, setup skip, camera off, controller place, sizes); the follow camera feeds the TV camera only.
First test: headset on, TV shows our follow camera, one pad. Then the second pad.

## Step 2: catapult and flowers (0x00d, not tested yet; has 0x00b and 0x00c in it)
- Catapult: R2 pulls back like L1, a tap is stretched to 0.45 s (game: MinTouchDuration 0.25, pull 0.4 to 0.65 of the pad, within 50 degrees
  of the rings). Only while the view is on the rings. Log: "catapult ready: R2" / "catapult done".
- find_hero took body 7 for the controller, wrong once the player was resized: rings might never have been found. Now by what it is (0x2000000).
- Flower (0x501000): a blow counts in a cone from the player's mouth: VoiceValidLength 0.8, Radius 0.1, Angle 20 (flowers settings *0x2ee64c8
  + 0x3940 + 0x40c0 / 0x4220 / 0x42d0). Now 4, 0.3, 45. Without a microphone the game counts looking at it as blowing (0xc47910, length x 0.6).
  LookAtFar (flower + 0x2180) has no reader in the flower's own code, so not changed; ps-river sets it to 5 in the level file.

## 0x00d still bumps (log an16), 0x00e (built 2026-12-29)
- Astro still stumbled, though head and controller were "apart". log_near showed Astro (body 5) still meeting the head without 0x100, and the
  controller's trigger (kind 0x2000000), which his made mask 0xd1041a1f does not have: in a level his kind and mask are something else, probably
  all ones (0x627710 gives a hero body the mask 0xffffffff). Not read directly yet: the log now says "Astro is .., touches ..".
- He also makes direct checks (0x61eccd, 0x623894: mask 0xd1041a1f with the head, own kind -1), which no mask on the head stops.
- 0x00e: all bodies of kind 0x200 and 0x2000000 get kind 0 and mask 0 while following, and are put back after. So in that view the head cannot break
  things or hit bees either. "Astro is stuck at" + what is within 0.5 m is logged when the stick is pushed and he does not move for 0.2 s.
- Seen in the log: Astro followed for 150 s, gadget 2 taken, no crash. Catapult and flower not reached.

## L2 = the real VR view (also in 0x00e, 2026-12-29)
Replaces the view over the shoulder of 0x00c.
- Hold L2, with or without a gadget: 0.6 s glide from behind Astro to the player's seat (`ac_glide`, AC_AIM_IN / AC_AIM_BACK), looking at what was in the
  middle of the picture (at most 4 m away) or at Astro. There it is the normal seat view: head and controller solid, looking counts, stick 125 deg/s.
- The camera behind Astro goes on unseen (`at`, `yaw`); what is shown is `eye`, `eye_yaw`; `behind` = false means the seat is used. Let go: glides back,
  still looking the same way. With the hook's rope out the view stays where it was when it was thrown.
- R2 without L2 still shoots in the PS5-like view.

## 0x00e on the PS4 (log an18) and 0x00f (built 2026-12-29)
- Log: "Astro is 1, touches 7fffffff" in the level, so not his made values: that was the cause of the bumping. 6 bodies apart, no "stuck" line, no crash.
- Headbutts did not work any more. 0x00e had taken the head out of the world, and at the seat the D-pad never moved the head.
- 0x00f: D-pad up (nod 0.4 m) and left/right (lean 0.3 m) also work at the seat while Astro is there; during a nod the head is solid in both views.
  Dizzy bees hang 0.5 m in front of the head, need 0.3 m/s (headbutt_enemies.xml); the head's ball is 0.22 m and sits 0.09 m ahead.

## 0x010: the catapult
- In 0x00f the catapult felt bad. Log: ready/done three times at one goal.
- Causes: a tap launched after 0.45 s; the view was locked on the middle of the swing; a cut to the seat 0.3 s after Astro sat down; "shot is over"
  counted from when he sat down (gone_for), so the view gave up 0.5 s after the launch.
- Game: 0x475c70 holds the pull, launches when the finger goes up if it was down long enough (settings object 0x2edeba8: +0x4a0 MinTouchDuration 0.25,
  +0x550 / +0x600 pull 0.4 / 0.65, +0x1e0 / +0x290 speed 20 / 20, +0xe40 CanShootAngle 50) and 0x4764d0 says it points near enough at the rings.
- Now: find_hero says SEATED when Astro sits in the controller, which glides the view to the seat; it turns to the rings by itself until the right stick
  or L2 is used (0.4 x speed); hold R2 = pull, let go = launch; tap = 0.2 s; controller points at the rings' real distance; back with a glide.

### Crash at the first start of 0x010 (2026-12-29, log an21)
- "Fios.cpp:121 Fios initialization failure" (sceFiosInitialize at 0xcdd7dc) at the very start, so no file could be opened; crash at the title, null
  pointer at game + 0xeccb70. The only one of 17 logged starts. The hooks are the same as in 0x00f and the catapult code had not run yet.
- During that start a script on the phone asked for /mnt/sandbox/ and app0/data every 10 s. Likely the cause, not proven. Copy only once the title is up.
- Second start, nothing asked while loading: fine. Then all 43 board videos copied (data/common/video/prompt/): h264 Main level 4.2, 640x360, 60 fps,
- Most are made of two halves: first the controller (or a head) on dark blue with the button lit orange, then a scene. Only the first half has to change.
  Already right: jump, hover, hover_attack, punch, spin attacks. To change: move (+ right stick), bee / head_butt / bean / soccer (D-pad up), dandelion
  (touchpad), water and machinegun (R2), hook (R1, L1), shuriken and chest (R1), goal_slingshot (R2). To look at: hook_jump (a jolt of the controller, we
  have no button for it), light_switch, throw_ball, lostbot, hero_from_ds4, plugin, grabber, collection, cannon_attack.
- Pictures: multi_platformer/ui/gfx (332 files, mup_ui_holoboard_btn_layout, mup_ui_btn_guide_1/2), texts as pictures per language in text/gfx.

## 0x011 (built 2026-12-29, tests pass, not sent)

- Catapult, cause found in log an22: after a level Astro's body gets kind 0 (body 5, +8) = out of play, and is parked somewhere below; the follow
  camera went after it. L3 + R3 was then pressed, which hid Astro and the seat from the camera code, so R2 no longer pulled (held > 5 s, nothing).
  Now: kind 0 = not there, so the camera glides to the seat; L3 + R3 is only "stay at the seat" (`in.close`), the catapult works in both.
- L3 + R3 glides both ways (0.6 s). A level starts at the seat; 0.5 s after Astro has come out the camera glides behind him (AC_ARRIVE 1.2 s).
- L2 glides to the VR view with every gadget, was so already; while the rope is out the camera stays where it was thrown from.

## 0x012 (built 2026-12-29, tests pass, not sent; holds everything of 0x011)

- Shots at the player went through the camera because its head bodies are out of the world behind Astro. All shots are kind 0x20000 with 0x200 (head) in
  what they touch, so the head comes back only while one is within a metre and Astro is more than half a metre away (astro_shot_near). Goo splat:
  0x6b7890 from 0x6bbc10. Not known yet: whether the splat shows in the flat picture. Log: "head as made, for a shot".
- The player's robot is back (taken out again in 0x013): 0xa2a2f0(robot, dt) builds it from the player's head (0x736700() -> +0x48 -> +8 -> +0xf0 place, +0x100 turning,
  in units, robot +0xcc = units a metre). hk_robot gives it a place of its own for that one call: 0.6 m right of Astro, 0.45 of its size, follows softly,
  and with L2 flies to the seat while the camera goes into its head. Settings (0x2ed5dc8): Scale 0x8620, HeadPos y 0x8830, BasePos y 0x8af0, BaseAngleScale 0x99e0. Cape stays off: its bodies made Astro stumble.
  Names of all these settings: constructor 0x2d16a0. Not known yet: whether the flat picture draws it. Log: "robot beside Astro".

## 0x013: carts and headbutts

- The player's robot is not shown: hk_robot and ac_robot are gone; it is kept tiny and far below through ASTRO_SETTINGS (0x8620, 0x8830, 0x8af0).
- Jumping into a cart switched to the VR view (mine_coaster_04). In a cart Astro's own body is out of play (kind 0), so he was "gone".
  Cart::Update 0x755d70(cart, dt), every frame: +0x178 -> +8 = who sits in it, +0x14c state 0 to 9, +0x210 body, place by 0xca5dd0(body) in metres. The game leaves the body alone in
  states 0, 6, 8, 9 and with +0x69 / +0x6b set; so does hk_cart. ac_cart: 2.2 m behind along the seat's direction (the seat rides behind the cart), tips with the slope, stick looks
  around while held, no balls cast. A crash holds the camera with the seat for up to 3 s. Log: "cart state". Host test covers full speed, curve, crash, up and down, stepping out.
- D-pad up now goes where the player looks, also up, and reaches 0.4 m level to 0.9 m straight up (astro_nod, astro_nod_reach).

### 0x018 (built 2026-12-29, on the PS4 since 2026-12-30, not tested yet)
Reading a plugin back over FTP gives the unpacked ELF, so its hash never matches; compare the segments instead.
- Aiming dot: the game's own test drawing, list 1 (flat, pixels of 1920 x 1080 from the top left; view set every frame at 0xc6a2a3, drawn at 0xc6b39c because app+0x95c is 1). Used like the makers' fps line at 0xc69765:
  begin 0xc70c80(1, 0), turn (+0x98) = identity, image (+0x40) 0, shape (+0x28) 3 = triangles, colour (+0x30) 0xAARRGGBB, points (+0x50), end 0xc70d70. Drawn in hk_pad, after the lists are emptied (0xc68733).
  Seen only at the seat view while a gadget is used, and with the catapult ready; not while the rope is out. Not seen on a TV yet.
- Boss rooms: rest pitch 10 degrees instead of 20 (guess: bosses are tall). The rest of the boss camera (seat's direction, 1 unit further out) was there already. No boss played yet.
- Log: "level <name>" at every new level, also after the first 3000 lines. "Login: " lines (PSN names) are left out.
- Hidden bots: LookAtSensorCameleon in multi_platformer.xml: within 15 degrees of the view, no distance limit. So looking around finds them, nothing to build.
- Fading what is in front of Astro: distanceFade* is in the cloud shaders only, u_ditherValue is one value for the whole scene. Would need changed shaders: 1.1 at the earliest. Solid things already push the camera in.
- Start crash (an21): sceFiosInitialize failed, our own script asked for /mnt/sandbox/ meanwhile; not seen in any other log. No fix made.

### First run of 0x018 (log an27, video 20261230_131656, 2026-12-30) and 0x019 (on the PS4 since 2026-12-30)
- Level cave_canyons_half1, no gadget there (gadget 0 all the time), so no dot: the dot is still untested.
- Tearing: horizontal, at 42 to 55 % of the height, in the PS4's recording too. The two halves are two game frames apart (the bottom of one recorded
  frame is the top of the next), so the picture on show is drawn over; a wrong swap would give one frame.
- Why the fix of 0x006 did nothing: the level is drawn into a list of its own (thread value -0x20, getter 0x1014d90, commands at +0x48; begun at 0xc6b2e3) that is sent by itself
  (0xc6b4d6 -> 0x100e940 -> sceGnmSubmitCommandBuffers) before the main list goes with the swap (0xc6b4e3). Our wait, like the game's, was in the main list.
  0x019 puts it at the start of the level's own list. "waits" in the log never proved that it worked. If a level needs more than 16.6 ms, it now drops to 30 fps instead of tearing.

### First run of 0x019 (log an28, 2026-12-30) and 0x01a (built, never on the PS4, all in 0x01b)
- 0x019: no freeze, 60 fps all the time with the wait in the level's own list. Whether the tearing is gone: not said yet. No gadget again, so the dot is untested.
- The catapult only worked with L1 (mine_coaster_04). "catapult ready" was never logged: the rings were not found at that goal, so R2 was not on; L1 is the pull itself.
  0x01a: R2 works as soon as Astro sits in the catapult, and a pull goes on until R2 is let go. Aiming unchanged. L1 still works.

### First boss (water_boss_final, log an29, 0x019) and 0x01b (never on the PS4, all in 0x01c)
- Wish after the first boss: VR view only, and a better camera there. 60 fps, water gadget (kind 2), L3 + R3 used often.
- In the fight: seat (-0.01, 1.24, 1.15), Astro around (-1.8 to 1.8, 0.13, -0.45), so 35 degrees below the seat.
- 0x01b: rooms with "boss" in their name are played from the seat, L3 + R3 does nothing there. View 76 degrees high instead of 67.2. Left alone for 1 s it turns back to the seat's
  direction (the boss), or stays when a gadget is held, but keeps Astro inside the picture (ac_watch_boss). L2 = 0.4 x speed. The dot is always there with a gadget.
  Not known: whether things at the edge of the wider picture are left out by the game.

### 0x01c (on the PS4 since 2026-12-30): the controller comes up for bots and gadgets
- The hook works (0x019). L1 must not bring the controller up, but a rescued bot or a new gadget should, until its animation is over.
- The game's log brackets these scenes: "Play: mup_controller_anim_touchpad_open*" (also _for_lost_bot, _underwater), then "Finished: mup_controller_anim_touchpad_close".
  Gadget chests seen in an24. A bot rescued inside a level was never logged (log full by then), so that it does the same is a guess; now "touchpad opens/closed" is always logged.
- Not while the hook's rope is out: Astro walks on it, so its start must stay.

### Run of 0x01c (log an31, 4.4 minutes of video, beanstalk, 2026-12-30) and 0x01d
- The tearing is gone: 2 doubtful frames of 1199 (20 s of 60), at other heights, against 32 of 472 with 0x018. 60 fps all the time.
- The gadget chest's scene was not seen: the controller only came up at its end. The chest (0x46f980, state +0x20c8) flies to head + `GoalPosition`
  (settings 0x2ede9c0, the game's own: 0, -0.62, -0.73 m) and then holds the controller itself (0x5f2650 to 0x5f26c0), so moving the controller does nothing.
  Our old settings sent both above and behind the camera, in 0.01 s. 0x01d: hook `chest` writes the place anew each frame, 1.15 m ahead and 0.22 m under the
  middle of the picture, turns the chest to the camera and keeps it there (states 2 to 9); the flight takes the game's 2 s again, the controller goes in within 0.4 s
  (`PadConnectTime`, +0x610) and is shown for the whole scene. "chest state a -> b" is logged. Not run yet; small chests (states 11 to 14) never seen.
- The camera went too close to Astro at walls (0.47 to 0.75 m, in the open 1.9) and jumped there in one frame. 0x01d, no longer as in ps-river:
  a wall first makes the camera rise (18, 36 or 50 degrees, only as far as needed) to look over Astro's head; what is still missing pulls it in with a soft spring (0.16 s),
  never closer than 0.81 m; one of the four balls alone (a corner, a thin thing) does nothing; it waits 0.25 s before it goes back (0.5 s).
  A gadget's direction leaves the rise out. In the made-up level: never under 1.05 m from Astro, at most 0.105 m a frame.

### Run of 0x01d (log an33, 2026-12-30) and 0x01e
- 0x01d crashed at its first start, right after "frame 0" (the old random start crash of 0x004, still open), then ran for 28,000 frames without one.
- The chest's scene works (states 1 2 3 4 5 6 7 8 9 10 16), but the user wants the chest to stay and the controller to come. 0x01e: the chest is put back to
  +0x20d0 / +0x20e0 each frame while the game would move it, the controller flies there in 0.9 s and back in 0.7 s (state 10 gets less time),
  and the camera turns to the chest's front unless the right stick is used. Not run yet.

### Run of 0x01e (log an34, 2026-12-30) and 0x01f
- The chest still jumped to the controller: in the frame in which it takes the controller (state 4 to 5) the game moves it once more, and 0x01e no longer put it back
  there. 0x01f puts it back in every step until it lets go; the controller takes 1.2 s to fly in.
- The start message is "AstroCouch Loaded!" with the logo: `art/icon.png` is part of the plugin, written to /data/bsmods/astrocouch.png, and given to
  sceKernelSendNotificationRequest as /user/data/bsmods/astrocouch.png (as in OSM-Made/PS4-Notify). Not seen on a PS4 yet.

### Run of 0x01f (logs an35, an36, 2026-12-30) and 0x020
- 0x01f: start message with the logo and the controller's flight are good, says the user, but the chest rises. Reason: in state 1 (waking up) the animation really
  moves the chest, and the game saves the place it comes back to (+0x20d0) only after that; the other animations move its bones `locomotion` and `joint_root`.
- 0x020 remembers place, turn and the height of joint_root while the chest sleeps (state 0, or just before the first frame of state 1), and from then to the end puts
  it back there, less what the animation lifts joint_root. Every change of state logs both heights. Not run yet.
- The chest's animations: data/multi_platformer/common/anim/mup_co_gadget_chest_anim_*.anim, Sony Edge format (80AE), bones by FNV-1a of their names.

### Rescued bots (0x021)
- Seen by the user: the bot first flies away, then into the controller. MupLostBot (code 0x724b40 to 0x733000), states with start / every frame: flight 0x730cd0 /
  0x731540 to FlyTargetPosFromVrPlayer (0 0.1 -0.4) counted from the player's seat (player +0x30), then 0x72f4c0 / 0x72f9f0 into the controller.
  Behind Astro the seat is far off. Now that setting is rewritten each frame so that seat + setting = 40 cm in front of the camera. Not run yet.

### VR view in the menu (0x022)
- User: menu in the VR view only, the camera behind Astro only once he jumps into a level. hk_run_step notes the game's step (run +0x2460: 3 and 4 planets, 5 flies there, 6 shows the level,
  7 played, 8 result, 9 back): only 6 and 7 count as a level, 10 and 11 (pause) keep what was. Elsewhere the camera is told that Astro is not seen. Log: "step 7, in a level".

### 1.0 (0x100)
- 0x021 on the PS4: the game had the chest 0.378 above its place and the mod kept it down through the whole scene; 23,400 frames without a crash.
- Random crash right after "frame 0": the one that was logged had the PSVR switched on ("HMD open"). Of 10 logged starts with it 1 crashed, of about 23 without it none
  for that reason. Not proven, but the game now never opens it: sceHmdGetDeviceInformation answers "none there" (status 4), the same way as without a PSVR.
- The log no longer has any line with the PSN name.

## Co-op mod: `astro-coop.c` (0x001 built 2026-12-29, never run)
PSVR player = robot with the controller, TV player = Astro with the PS5-like camera. Its own plugin, not together with astro-novr (either one refuses or stays idle). Shared code moved to `astro-world.h`.
Read in the code, not yet seen running:
- TV picture: object *0x2ed54a8. 0xcc7280(tv, 1) opens Sony's separate mode (60 Hz, else 30; sceSocialScreenOpenSeparateMode), 0 = mirror of the headset; on = +0x434. The game sets it per room: 0xc52d70(room +0x2070), wish written by 0xc4fc60.
  Per frame 0xcc75d0 (in choose_mode) keeps it right. 0xc6b530 draws both eyes and then scene 1 for the TV (renderers 3, 4, 5).
- Cameras (Camera.cpp): +0x10 scene (0 headset, 1 TV, 2 over the TV), +0x20 near 0.1, +0x24 far 1000, +0x30 place, +0x40 up, +0x50 forward (a direction), +0x70 view, +0xb0 lens matrix, +0xf0 debug camera on (then +0x100..0x120 are used),
  lens kind (table 0x16eba58): +0x134 degrees bottom to top (50), +0x13c width / height. 0xbab5f0(camera) makes both matrices: the mod writes the fields right before. 0xbac210 only prints debug text. Active cameras: room +0x19a0, one per scene.
- Players: "GamePlayerEntry" (0x2ecfe68, 0x4420): EmulateMode +0x140 (0 none, 1 HmdPlayer, 2 TvPlayer, 3 TvPlayer2), TvPlayerNum +0x200, from The Playroom VR. 0xc4d710 makes the players of a room: +0x40 headset player, +0x20 list of TV players = every other
  signed-in user whose pad is connected. Nothing found that gives them an Astro, so the mod mixes the pads instead.
- Mixing: in the game's scePadRead call, headset user's pad: left stick, cross, square from the second pad, OPTIONS from both. Stick is turned by (TV yaw - headset yaw), because the game walks as seen from the headset (true in astro-novr, where the head is the camera).
  Second pad: first signed-in user that is not the initial one, scePadGetHandle + scePadReadState only. Not scePadOpen: before the game that would make its own open fail.
- Robot on the TV (0x002): 0x7723d0(out, name, mask) loads a model, mask 1 = headset, 2 = TV, 3 = both. mup_ch_vrplayer 3, mup_ch_vrplayer_hmd 2, mup_ch_vrplayer_snorkel 2, so the game itself shows it on the TV. (0xa27cb0, 0xa29720)
  The follow camera stands in the robot's head (Astro 1.8 m ahead of the seat, camera 1.9 m behind Astro), so coop_view swings it 0.9 m aside and back, over the robot's shoulder; two balls check for walls, left shoulder if the right is blocked.
Open until a run: does the second user's pad get opened by the game (log "the game reads pad"), 60 fps with three views, what the TV shows of the robot, falls (cut, no fade), catapult at a level's end.
First test: headset on, one pad: TV has to show the camera behind Astro, right stick turns it. Second test: second user signed in.

## PS5 (started 2026-12-31)
Tester report 2027-01-01: this build (sha256 6ba2f52d..., released as astrocouch-ps5.prx) works on a PS5. Firmware and loader not known yet; no log seen.
Second report the same day: half an hour, works as expected, no crash. One fault: turning the camera sometimes shows what is behind a wall.
Measured in the made-up level: ours, since the soft camera of 0x01d. At full stick it went up to 0.17 m into a wall, 0.3 to 2.5 s long (narrow corridor).
0x101 (not run yet): two more balls look 0.15 and 0.3 s ahead of the turn and of Astro's walk; what is still too far out goes in at 1 m/s, up to 0.54 m
instead of 0.81 m from him, and it keeps 0.1 m from walls. Left over: a wall Astro walks behind suddenly, 0.17 m for 0.2 s (was 0.25 m).
The PS5 plays the PS4 game; nexHEN loads the same .prx and calls plugin_load before the game's entry. Checked against OrbiSkate's PS5 notes:
- sceKernelMmap with read, write, execute silently drops execute there. bs_hook_at now maps read and write, then sceKernelMprotect. Same path on PS4.
- The headset and PS Camera stay closed in this plugin, so PSVR and the camera adapter should not matter. Whether the PS5 starts the game without them: unknown.
- Unknown too: the DualSense, the picture mode, the crash report's register layout.
- nexHEN issue 193 (open): autoloaded plugins panic the kernel at game start on 14.42.

## Other versions (asked for 2027-01-01, not started)
- Nothing in the mod looks at the title id; `mod_start` only looks for a text at ASTRO_MARK. So the US game (CUSA12431) 1.04 may work as it is, with its own
  section in plugins.ini, if its eboot is the same. Not known: AstroQuest issue 35 says its fixes work there, without the log line that would prove it. If not the same, the mod refuses and changes nothing.
- 1.00 (the disc) and 1.03: every place in astro-novr.h has to be found again, and that needs the decrypted eboot of each. AstroQuest's `known_title_builds.h` (GPL-2.0-or-later)
  has a few for 1.00, such as the main game object 0x2dff9b8 and the tracking manager 0x2e025a8; it says each part moved by an amount of its own.
- Further title ids named by Ghost-VR: CUSA13610, CUSA14802. Versions not known.

## The camera inside rocks (0x102, 2027-01-01, not run on a console yet)

A PS5 tester's two videos (canyon level, 0x100 and 0x101): next to a tall rock the camera stands in or behind it.
- Main cause, ours: with about 0.1 m between Astro and the rock the camera stayed 0.54 m out (0x101; 0.81 before), and did not rise, because the
  little room that rising adds counted less than its price. Now it rises when there is no room, and comes to 0.23 m if that is not enough.
  Made-up rocks, Astro always close to them: in the rock 22 -> 4 % of the time, Astro hidden at most 8.5 -> 0.55 s. Ledges: hidden 15 -> 5 %, 7.8 -> 1.4 s.
- The game's ball cast, read in the code (triangle test 0xe3ce00 also run in qemu): meshes stop a ball only from their outer side, so one that
  starts inside a rock flies out freely; one that starts touching is stopped at 0, whichever way it goes. Starting the balls at Astro instead
  of the trailing point was tried and left out: that point is in or at a rock only 0.05 % of the time.
- Kinds: scenery (art_bg, 0x5ecda0) is 0x10 and answers our balls, unless HitOther is off in the level file (walls out of reach, 74 in forest_castle):
  its mask is then 0 apart from the heroes, and no ball can find it. invisible_collision (0x4e9110) is 0x200000, or 0x10 with HitAll or EnemyFloor.
  0x1000 enemies and moving things, 0x800 breakable, 0x40000 loose things. The camera flies through those.
- Up to 0x109 a log line "walls:" showed all of it once a second. 0x110 is without it.

## L2 + flick up (0x103, 2027-01-01, not run on a console yet)

The PS5 tester did not find the headbutt: the game's video shows the real head, and they tried L2 and shaking the controller up. That now works
(astro_flick): 5 rad/s upwards while L2 is held, 0.5 s out, 0.3 s back. Tilting does not turn the view while it is out. Each flick is logged, with the speed when it was noticed.

## The headbutt hint (0x104, 2027-01-01, not run on a console yet)

A notification at a thing that only the head can break (VrHeroAttackable without TvHeroAttackable, e.g. the headbuttboards), within 2 m of the
seat or the camera: three times at most per start, a minute apart, never again once one was broken (/data/bsmods/astrocouch-headbutt-known, delete
it to see the hint again). MupBreakableObject: table 0x168d5a8, update 0x393830 (object, dt), settings at +0x1e20.
To check on a console: is the block's place in the same metres as the seat? The log line "headbutt hint" has both the place and the distance.

## Balls sent back by the head, and things stuck to the face (0x105, 2027-01-01, not run on a console yet)

The PS5 tester could not finish level 2-2: the soccer robot's ball reached the face and was gone, with D-pad up. Read from the code:
- Player 0xa5f2d0 goes through what the headbutt body (player +0x3e0, kind 0x200, touches 0x104180f, radius 0.22) touches and calls slot +0x300 of the thing,
  for the ball 0x8aa6b0. That needs our SuccessVelocityHmd -1 only, so any call works; the throw-back (0x8a9940) was run in an emulator and lands 0.02 m from the robot.
- So that call does not come. Likely, not proven: the ball comes with 15 m/s, 0.25 m a frame, and touches the rest of the head (+0x3d8) in the same frame.
  The cannonball's own code (0x221a20) waits two frames there, the soccer ball's does not seem to.
- Now: while the head nods, a ball that comes closer than 1.5 m gets that call from us, just before its own update (bat_back). It is sent back along its own way,
  because the game bends it only 5 degrees towards the robot: 10 degrees off already misses by 1 m. Log: "headbutt: ball at".
- Cannon traps (0x222e90) use the same throw-back with SuccessAngleHmd 15; now any touch, as for the soccer robots.
- Shaking off: enemies on the face let go when the head moves faster than 2.4 (bird boss, inflate enemy), 2.0 (rope boss), 1.01 (shark boss), 1.0 (bats).
  Ours moved with 2, now 3 (ASTRO_HEAD_SPEED), so D-pad left, right or up does it.
- Table slots: the object's pointer is 0x10 behind the table's start, so update is +0x40, place +0x58, hit by a head +0x300.
Not checked: the headbutt in the credits' bonus game (0.15 m/s; our D-pad moves the head only in levels), pole enemies (HmdHeadbuttRadius).

## Rocks cut open beside the camera (0x106, 2027-01-01, not run on a console yet)

The tester's third video (beach, Astro standing at a rock) shows 0x102 or later running (the camera comes to about 0.25 m), and still rocks one sees through.
- Cause: the picture's camera draws nothing nearer than 0.09 (camera +0x20, made in 0xbacd20, times the seat's scale; used at 0xbadcda). At the picture's
  corners that is 0.14 m. The camera's ball keeps a wall beside it only 0.045 m away, so the wall was cut open. Fine for a real head, not for this camera.
- Now 0.025 in the level's metres while following, set in the head hook when the picture's camera asks (return places 0xbad45c, 0xbad4e7); 0.09 at the seat.
- Made-up rocks, something cut open: Astro running along them 12.6 -> 3.5 % of the time, standing at them 13.4 -> 1.8 %. The rest is the camera truly in the rock for a moment.
- To watch on a console: flicker on far away things. The depth gets about 3.6 times coarser with the nearer start. If so, raise ASTRO_NEAR, or use it only near walls.

0x107: the start message and the log say the version, "AstroCouch v1.07 loaded!", so a tester sees which build runs.

## The tester's run with 0x107 on a PS5 (2027-01-01) and a popup for balls (0x108, not run yet)

- Works there: the ball in 2-2, with L2 and D-pad up held, with L2 and D-pad up pressed once, and from the seat (L3 + R3) with D-pad up. The start message shows the version.
- The headbutt popup came at a block halfway through 2-2, as made, and nothing at the ball at the end. Now a ball that comes within 1.5 m without a headbutt brings its own popup, same rules
  (three times at most per start, a minute apart, never again after the first ball sent back: /data/bsmods/astrocouch-ball-known). Cannon traps count as balls too.
- The black face with blue eyes at the picture's bottom in his video (at the end) is the game's moving platform with the yellow rollers, not a fault.

## The beans in world 2-3 (0x109, 2027-01-01, not run on a console yet)

The tester: two "flowers" in 2-3, the headbutt works on the first and not on the second; the controller looks too close to it.
- World 2 is beanstalk, sea_whale_split1, giant_1, mine_coaster_04. giant_1 has two beans on a stalk (breakable_object_bean01 / bean02, the game's own video is mup_prompt_head_butt_bean).
- Same stalk, so their places can be compared: bean 1 about 0.1 m right of the middle, bean 2 0.1 to 0.35 m left, both 0.4 to 0.5 m ahead and as high. Not the cause by itself. Cause not found.
- What a head does to a breakable thing (0x396cc0) asks only for VrHeroAttackable: no speed, no angle. So on the second one the touch does not come.
- Now: while the head nods, every thing with VrHeroAttackable within 1 m (ASTRO_NOD_HITS) of it gets that call from us (nod_at). Log: "headbutt: thing at ..", also with "too far" up to 3 m.
- Video of the tester (first bean, replayed; version not shown): at 0:47 and 1:05 the picture goes through the bean and it stays whole. So the head gets there, and the game does not notice the touch. The first bean fails now and then too, not only the second. 0x109 does not need that touch.

## The release build (0x110, 2027-01-01)

- The same as 0x109 without the "walls:" log line.
- The tester on the PS5 (firmware 7.00) with 0x109: both beans in 2-3 break, the rocks no longer cover the picture and Astro stays in view. Their word: "stable enough to call it PS5 ready". Not played to the end yet.
- On a PS4 Slim, firmware 12.02, by another tester (2027-01-02): starts and plays without a headset, aiming, gadgets, headbutt, catapult and the switch of view work, no crash. In some places the
  camera still sees through walls.
