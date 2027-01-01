// Places in Astro Bot Rescue Mission 1.04 (CUSA12392), as distances from the start of the game's code.
// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <math.h>
#include <stdbool.h>
#include <string.h>
#define ASTRO_HOOKS(X) \
    X(0xcc5970, setup_wait)   /* start: waits until the PSVR window is done */ \
    X(0xcc61a0, headset_check) /* every frame: true = pause, no headset */ \
    X(0xcc62c0, worn)         /* is the headset on and seen */ \
    X(0xc68c70, choose_mode)  /* every frame: picks how the picture is shown */ \
    X(0xebc550, failed_check) /* shows a failed check; the game then stops itself if this returns true */ \
    X(0xcda720, game_log)     /* the game's own log line */ \
    X(0x94c10, silhouette_step) /* setup: next step of the silhouette part, 7 = done */ \
    X(0x3a2cb0, orb_step)     /* setup: next step of the glowing orb part, 13 = done */ \
    X(0xcc30b0, headset)      /* gives the headset object; the game pauses when its "worn" byte is 0 */ \
    X(0xcc8980, head)         /* takes over where the head is and looks, for the picture and for the game */ \
    X(0xc87230, pad)          /* empties the controller's queue into the game's pad object */ \
    X(0xcf66d0, physics)      /* moves everything in one room a step further */ \
    X(0xccb830, camera_on)    /* start: switches the PS Camera on and starts the thread that reads it */ \
    X(0xcccc60, camera_found) /* every frame, after the pad hook: puts the controller where the PS Camera sees it */ \
    X(0xccdf50, camera_picture) /* the silhouette screen: gives the newest picture of the PS Camera, false = none */ \
    X(0x755d70, cart)         /* every frame, a mine cart or boat: moves it along its track */ \
    X(0x5f06f0, controller)   /* every frame in a level: the controller in the picture and the gadget on it */ \
    X(0xb99720, run_step)     /* does one step of the game's whole run, to its end, and gives the next one */ \
    X(0x46f980, chest)        /* every frame, a gadget chest: the scene when Astro opens it */ \
    X(0x393830, block)        /* every frame, a thing that can be broken */ \
    X(0x8a7130, ball)         /* every frame, a soccer robot's ball */ \
    X(0x221a20, cannonball)   /* every frame, a cannon trap's ball */ \
    X(0xf70480, brightness)   /* sets how much the TV output is brightened, 0.1 to 2; recordings are made before that */ \
    X(0xf7e290, draw_scene)   /* draws a scene, on the TV straight into the picture the TV shows next */
#define ASTRO_RUN_STEP 0x2460      // in the run: 2 title, 3 and 4 planets, 5 flies to a level, 6 shows it, 7 played, 8 result, 9 back to the planets, 10 and 11 pause
#define ASTRO_BLOCK_ASTRO 0x2540   // in a thing that can be broken: Astro can (TvHeroAttackable), bool
#define ASTRO_BLOCK_HEAD 0x25e0    // the player's head can (VrHeroAttackable)
#define ASTRO_BLOCK_BROKEN 0x35c8  // it is broken
#define ASTRO_HIT 0x300            // in the table of a ball or a block: (it, AstroHit) a head hit it: it flies back to a robot, or breaks
#define ASTRO_BALL_SPEED 0xca5fe0  // (body) -> its speed, 4 floats
#define ASTRO_SOCCER_BODY 0x2ae8   // in a soccer ball: -> its body
#define ASTRO_SOCCER_HELD 0x2a60   // not thrown yet, bool
#define ASTRO_SOCCER_STATE 0x2b08  // 0 = thrown, 1 = flies back after a hit
#define ASTRO_CANNON_BODY 0x1e60   // in a cannonball: -> its body
#define ASTRO_CANNON_STATE 0x1e58  // 2 = flies, 3 = flies back after a hit, 4 = done
#define ASTRO_CANNON_SETTINGS 0x1ff0 // -> its settings: +0xef0 SuccessVelocityHmd, +0x1050 SuccessAngleHmd
#define ASTRO_CHEST_STATE 0x20c8   // in a chest: 0 = asleep, 1 wakes up, 2 flies to the player, 3 and 4 wait for the controller, 5 to 9 hold it and give the gadget, 10 let go; 11 to 14: a small chest, 16 = done
#define ASTRO_CHEST_FROM 0x20d0    // where it was when it woke up, 4 floats
#define ASTRO_CHEST_TURN 0x20e0    // how it was turned when it began to fly
#define ASTRO_CHEST_AT 0x70        // in its table: (chest, place)
#define ASTRO_CHEST_TURNED 0x78    // (chest, turn)
#define ASTRO_CHEST_PLACE 0x58     // (chest) -> its place; the same for a block
#define ASTRO_CHEST_TURN_NOW 0x68  // (where to, chest): its turn
#define ASTRO_CHEST_MODEL 8        // in it: -> +0x80: its model
#define ASTRO_BONE 0xbc9260        // (address of the model, 0, 0, name as FNV-1a) -> number of the bone, -1 = none
#define ASTRO_BONE_AT 0xbc9800     // (4 x 4 floats, address of the model, 0, 0, number): where the bone is in the model
#define ASTRO_MODEL_AT 0xbc8700    // (4 x 4 floats, address of the model, 0): where the model is in the level
#define ASTRO_JOINT_ROOT 0xd00c62d0u
#define ASTRO_CART_HERO 0x178      // in a cart: -> +8: who sits in it, 0 = nobody
#define ASTRO_CART_STATE 0x14c     // in it: what it does, 0 to 9
#define ASTRO_CART_OUT 0x341       // the states (as bits) and the two switches below with which the game itself leaves its body alone
#define ASTRO_CART_OFF 0x69
#define ASTRO_CART_GONE 0x6b
#define ASTRO_CART_BODY 0x210      // in it: its body
#define ASTRO_BODY_PLACE 0xca5dd0  // (body) -> its place in metres, 4 floats
#define ASTRO_MODEL 0x178          // in the controller: its model -> table +0x88: (model, seen)
#define ASTRO_GADGET 0x180         // in it: the gadget -> +8: kind, table +0x70: (gadget, how solid 0 to 1); the rope and the water are not part of it
#define ASTRO_ROPE 0x28            // in the hook -> +0x50: 1 or 2 = the rope is out
#define ASTRO_LOOKS 0x2eefae8      // -> +0x140: the makers' own switch DebugVisibility, 0 = controller and gadget are hidden anew each frame
#define ASTRO_FLAT_SCENE 0xc6b33b  // where the flat picture's code goes on after draw_scene
#define ASTRO_LIST 0x1014d90       // () -> the list of commands this thread draws the level into; it is sent before the frame's main list (0xcee7c0)
#define ASTRO_LIST_COMMANDS 0x48   // in it: -> its commands
#define ASTRO_WAIT_SHOWN 0xf31520  // (commands, TV, picture 0 or 1): the graphics chip waits here until the TV no longer shows that picture
#define ASTRO_TV 0x2f10760         // the TV's handle, int
#define ASTRO_PICTURE_COUNT 0x3081064  // pictures shown so far; the lowest bit is the one drawn now
// The makers' own drawing for tests, still drawn over the flat picture each frame (0xc6b39c); their fps line (0xc69765) uses it the same way
#define ASTRO_DRAW_BEGIN 0xc70c80  // (1 = flat, in pixels of 1920 x 1080; 0 = this frame) -> a list; after the frame's lists were emptied (0xc68733)
#define ASTRO_DRAW_END 0xc70d70    // (address of the list's address)
#define ASTRO_DRAW_SHAPE 0x28      // in the list's table: (list, 3 = triangles)
#define ASTRO_DRAW_COLOUR 0x30     // (list, 0xAARRGGBB)
#define ASTRO_DRAW_IMAGE 0x40      // (list, 0 = none)
#define ASTRO_DRAW_POINT 0x50      // (list, u, v, x, y, z)
#define ASTRO_DRAW_TURN 0x98       // (list, 4 x 4 floats)
#define ASTRO_APP 0x2ecfd58        // -> main object of the game
#define ASTRO_HEADSET 0x2f0f0a8    // -> headset object
#define ASTRO_WORN 0x6a            // in the headset in use: worn, bool
#define ASTRO_WAS_WORN 0x211       // in the headset object: worn in the last frame; a change to worn opens a PS4 window
#define ASTRO_SETUP 0x2ed2a60      // -> the game's settings for the setup screens
#define ASTRO_SKIP_SILHOUETTE 0x15d0 // in it: SkipSilhouetteSequence, bool
#define ASTRO_ORB_RANGE 0x4b0      // in it: PadConnectionRange, float: how near the controller must be to the orb
#define ASTRO_PAD_CONNECTED 0x4b   // in a pad object: bool
#define ASTRO_PAD_BUTTONS 0xd0     // held buttons, as in OrbisPadData
#define ASTRO_PAD_RIGHT 0xe4       // right stick, 2 floats, -1 to 1, right and down are +, middle already cut out
#define ASTRO_PAD_LEFT 0xf4        // left stick, the same
#define ASTRO_PAD_TILT 0x180       // the controller's turning and (+0x10) place as the PS camera sees them, in the seat's space like the head's
#define ASTRO_PAD_SPEED 0x1b0      // how fast it is turned, radians a second: x up, y left
#define ASTRO_PAD_SEEN 0x1d4       // place known, and (+1) turning known
#define ASTRO_PAD_READ 0x1710ef8   // where the game keeps the address of scePadRead
#define ASTRO_HMD_INFO 0x17112b0   // where it keeps the address of sceHmdGetDeviceInformation; the first number of the answer: 0 = a headset is there
#define ASTRO_MIC_READ 0x1711500   // where it keeps the address of sceAudioInInput: 256 samples of 16 bits at 16000 Hz, one channel
#define ASTRO_PLAYER_HEAD 0xa5d914 // where the player's own code goes on after the head hook
#define ASTRO_EYE_LATE 0xbad45c    // where the code that makes the picture's camera goes on after the head hook: when drawing,
#define ASTRO_EYE_EARLY 0xbad4e7   // and before. The head is at +0x140 of that camera
#define ASTRO_EYE_NEAR 0x20        // in that camera: nothing nearer than this is drawn; in the seat's metres, 0.09 is the game's own
#define ASTRO_NEAR_VR 0.09f
#define ASTRO_NEAR 0.025f          // in the level's metres, behind Astro: a wall beside the camera must not be cut open, and the camera's ball keeps it 0.045 away
#define ASTRO_SPACE 0x2ecff88      // -> +0x140: the size of the headset's space
// Places below from ps-river (https://github.com/sormy/ps-river, GPL-2.0-or-later), checked in the game's code
#define ASTRO_GAME 0x2ecfe38       // -> +0x10: the room's world -> +8: inside -> +0x58: units a metre, +0x20: library -> +0x1a0: count, +0x1a8: bodies
#define ASTRO_BALL_CAST 0xcada50   // (answer, world, question): pushes a ball through the level; only right after a physics step
#define ASTRO_BODY 0xa0            // size of a body: +1 kind of motion, +0x40 place; bodies 0 to 2 are the player's head, 5 is Astro, 7 the controller
#define ASTRO_IS 8                 // what a body is; Astro: 0 = out of play (not yet in the level, or done with it) and his body is somewhere
#define ASTRO_RINGS 0x20           // what a body is, at +8: the gold rings at a level's end
#define ASTRO_PICTURE 0x736700     // () -> the picture's makers, the first one goes to
#define ASTRO_EFFECTS 0xc50df0     // (maker, eye) -> +0x2c4: how black, 0 to 1 (the game's own "head in a wall"), +0x2c8: 5; asked for anew each frame
#define ASTRO_ZOOM 0x700           // in the main object -> +0x90: how much the flat picture is enlarged, float
// Settings that only make sense with a head and hands: pointer to the settings, place, value
#define ASTRO_SETTINGS(S) \
    S(0x2ed5dc8, 0x40d0, 1e6f)   /* CollisionBlackoutToleranceTime: no black picture when the camera touches something */ \
    S(0x2ed5dc8, 0x8fa0, 0.001f) S(0x2ed5dc8, 0x9100, 0.001f) S(0x2ed5dc8, 0x91b0, 0.001f) \
    S(0x2ed5dc8, 0x9260, 0.001f) S(0x2ed5dc8, 0x97d0, 1) S(0x2ed5dc8, 0x9880, 1000) S(0x2ed5dc8, 0x9930, 1) \
    S(0x2ed5dc8, 0x8620, 0.001f) S(0x2ed5dc8, 0x8830, -5000) S(0x2ed5dc8, 0x8af0, -5000)  /* the player's robot: tiny, and far below the level */ \
    S(0x2ed5dc8, 0x99e0, 1)      /* the player's robot: no cape, Astro bumps into it; its body goes and turns with its head */ \
    S(0x2edb548, 0x140, 0.001f) S(0x2edb548, 0x1f0, 0.001f)  /* the controller: too small for Astro to bump into */ \
    S(0x2ede9c0, 0x400, 0.6f) S(0x2ede9c0, 0x4b0, 0.6f) S(0x2ede9c0, 0x560, 100) S(0x2ede9c0, 0x610, 1.2f)  /* gadget chests: how long they fly, how far away the controller may be, how long it flies to them */ \
    S(0x2ee6570, 0x820, -1) S(0x2ee6570, 0x980, 180)  /* enemies batted back by the head: any touch does it */ \
    S(0x2ee64c8, 0x7a00, 4) S(0x2ee64c8, 0x7b60, 0.3f) S(0x2ee64c8, 0x7c10, 45)  /* flowers: how far away, how thick and how wide a blow counts */ \
    S(0x2edeba8, 0x4a0, 0.05f)   /* the catapult: how long the finger has to be down before it launches */
// FlyTargetPosFromVrPlayer: where a rescued bot flies before it goes into the controller, counted from the seat, not turned with it; 3 floats, 0xb0 apart
#define ASTRO_BOT_SETTINGS 0x2edac80
#define ASTRO_BOT_TARGET 0x8a0
#define ASTRO_MARK 0x1305259       // a text that is only here in 1.04
#define ASTRO_MARK_TEXT "sceHmdSetupDialogOpen"

// Lines of the game's log with the player's PSN name in them: people send us these logs
static inline bool astro_private_line(const char *line) {
    static const char *const with[] = { "Login: ", "for user ", "SaveData for ", "RegisterDevice type", "UnregisterDevice type", "connected for " };
    for (unsigned i = 0; i < sizeof(with) / sizeof(*with); i++) if (strstr(line, with[i])) return true;
    return false;
}

// The camera behind Astro is for levels only, also not for the planets, where he stands around too. A pause changes nothing.
static inline bool astro_in_level(int step, bool was) { return step == 10 || step == 11 ? was : step == 6 || step == 7; }

// While its scene plays, the controller is seen.
static inline bool astro_chest_comes(int state) { return state >= 2 && state <= 14; }
// The game would lift the chest and fly it to the player's head. Here it stays, and the controller flies to it. Not touched: a chest that sleeps,
// and a small one from the moment it lets go. was, state: before and after the frame.
static inline bool astro_chest_stays(int was, int state) { return state >= 1 && !(was >= 12 && was <= 14); }
// Its animations lift it too, inside its model: where to put it so that its root bone keeps the height it had asleep. up: the model's own up, as long as its scale
static inline void astro_chest_down(float out[4], const float rest[4], const float up[3], float lifted) {
    for (int k = 0; k < 3; k++) out[k] = rest[k] - up[k] * lifted;
    out[3] = rest[3];
}

// The headbutt goes where the player looks: up when looking up, and further there, as if standing up; never down into the ground.
static inline float astro_nod_reach(float pitch) { return 0.4f + 0.5f * fmaxf(0, sinf(pitch)); }
static inline void astro_nod(float yaw, float pitch, float much, float by[3]) {
    float up = fmaxf(0, pitch);
    by[0] = -sinf(yaw) * cosf(up) * much; by[1] = sinf(up) * much; by[2] = -cosf(yaw) * cosf(up) * much;
}

// L2 and a quick flick of the controller's front upwards is a headbutt too. left: seconds it still lasts, below 0 the head goes back first.
// shortcut: 5 radians a second (290 degrees) is a guess, change it if calm aiming sets it off or people have to shake hard
static inline float astro_flick(float left, float up, float dt) { return left > -0.3f ? left - dt : up > 5 ? 0.5f : left; }

// How fast the head leans and nods, metres a second. Things stuck to the face let go at 2.4 (MinHeadShakeSpeedForDetach), balls and bees want 0.3.
#define ASTRO_HEAD_SPEED 3
// A nod breaks a thing this near to the head, in metres. The game wants them to touch: 0.3 or so.
#define ASTRO_NOD_HITS 1.0f
// Does a headbutt reach the ball that flies at the head? It comes with 15 metres a second, 0.25 a frame, so it is caught a good way before it is there.
static inline bool astro_bats(const float head[3], const float ball[3], const float speed[3]) {
    float to[3] = { head[0] - ball[0], head[1] - ball[1], head[2] - ball[2] };
    return to[0] * to[0] + to[1] * to[1] + to[2] * to[2] < 1.5f * 1.5f && to[0] * speed[0] + to[1] * speed[1] + to[2] * speed[2] > 0;
}

// Tells the player about the headbutt at a block that only the head can break: three times at most, not twice in a minute, and never again
// once one was broken. far: metres to it; now: microseconds.
typedef struct { const void *block; int told; uint64_t next; bool known; } AstroHint;
static inline bool astro_hint(AstroHint *h, const void *block, bool broken, float far, uint64_t now) {
    if (broken && h->block == block) h->known = true;
    if (broken || h->known || far > 2) return false;
    h->block = block;
    if (h->told == 3 || now < h->next) return false;
    h->told++;
    h->next = now + 60000000;
    return true;
}

// Turning by yaw (left) and pitch (up), in radians, as x y z w. Forward is -z.
static inline void astro_look(float yaw, float pitch, float q[4]) {
    float sy = sinf(yaw / 2), cy = cosf(yaw / 2), sp = sinf(pitch / 2), cp = cosf(pitch / 2);
    q[0] = cy * sp; q[1] = sy * cp; q[2] = -sy * sp; q[3] = cy * cp;
}

enum { ASTRO_NO_GADGET, ASTRO_HOOK, ASTRO_WATER, ASTRO_SHURIKEN, ASTRO_LAST_GADGET = 7 };  // 8 is the catapult at a level's end

// How far below the camera the controller should be, in metres: seen (its middle at 82% of the
// picture's height), at the picture's edge, out of the picture, and where it rests. Seen, its front is lifted by the tilt, in radians.
#define ASTRO_LOW_SEEN 0.17f
#define ASTRO_LOW_EDGE 0.35f
#define ASTRO_LOW_GONE 0.6f
#define ASTRO_LOW_AWAY 1.2f
#define ASTRO_SEEN_TILT 0.38f

// One frame on the way there: fast at first, then slower. It starts to come up from the edge of the picture.
static inline float astro_low(float low, bool seen, float dt) {
    if (seen && low > ASTRO_LOW_EDGE) low = ASTRO_LOW_EDGE;
    return low + ((seen ? ASTRO_LOW_SEEN : ASTRO_LOW_AWAY) - low) * (1 - expf(-dt * (seen ? 6 : 2)));
}

// +8 of a body is what it is, +0xc what it touches. Two bodies only meet if each is something the other touches. The game makes them anew when the player's size changes, so they have no fixed number.
enum { ASTRO_HEAD = 0x200, ASTRO_HAND = 0x2000000, ASTRO_SHOT = 0x20000 };  // kinds: the player's bodies, and what flies at them
// Takes a body of the player out of the world, or puts it back. was: what it was before, one for each body. True if that changed something.
// Kind and mask both 0: in a level Astro's body meets every kind, and he also looks for the head (0x200) with checks that say they are every kind.
static inline bool astro_keep_apart(char *body, unsigned was[2], bool apart) {
    static const unsigned none[2];
    unsigned kind;
    memcpy(&kind, body + 8, 4);
    if (apart && (kind == ASTRO_HEAD || kind == ASTRO_HAND)) { memcpy(was, body + 8, 8); memcpy(body + 8, none, 8); return true; }
    if (apart || !was[0]) return false;
    bool ours = !memcmp(body + 8, none, 8);  // else the game made another body there since
    if (ours) memcpy(body + 8, was, 8);
    was[0] = 0;
    return ours;
}

// Is a shot about to hit the head (or the camera, which is the head behind Astro)? Then the head has to be there for it: goo splats on the picture.
// Not while Astro is so near that he would bump into it. near: a metre in the game's units.
static inline bool astro_shot_near(const char *bodies, unsigned count, const float head[3], const float hero[3], float metre) {
    #define FAR(p) sqrtf(((p)[0] - head[0]) * ((p)[0] - head[0]) + ((p)[1] - head[1]) * ((p)[1] - head[1]) + ((p)[2] - head[2]) * ((p)[2] - head[2]))
    if (FAR(hero) < 0.5f * metre) return false;
    for (unsigned i = 0; i < count; i++) {
        const char *q = bodies + i * ASTRO_BODY;
        unsigned is[2];
        float at[3];
        memcpy(is, q + ASTRO_IS, 8);
        if (is[0] != ASTRO_SHOT || !(is[1] & ASTRO_HEAD)) continue;
        memcpy(at, q + 0x40, 12);
        if (FAR(at) < metre) return true;
    }
    #undef FAR
    return false;
}

static inline bool astro_meet(const char *a, const char *b) {
    unsigned p[2], q[2];
    memcpy(p, a + 8, 8);
    memcpy(q, b + 8, 8);
    return (p[0] & q[1]) && (q[0] & p[1]);
}

// A line of the game's log: a gadget comes out of its chest
static inline bool astro_chest_line(const char *line) { return strstr(line, "Play: ") && strstr(line, "_chest_appear.anim"); }

// The same log: the controller opens its touchpad for a rescued bot or a gadget chest (1), and has closed it again (-1). The game plays both around the whole scene.
static inline int astro_touchpad_line(const char *line) {
    if (strstr(line, "Play: ") && strstr(line, "mup_controller_anim_touchpad_open")) return 1;
    return strstr(line, "Finished: ") && strstr(line, "mup_controller_anim_touchpad_close") ? -1 : 0;
}

static inline bool astro_is_turn(const float q[4]) {
    return fabsf(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3] - 1) < 0.01f;
}

static inline void astro_mul(const float a[4], const float b[4], float q[4]) {
    float x = a[3] * b[0] + b[3] * a[0] + a[1] * b[2] - a[2] * b[1], y = a[3] * b[1] + b[3] * a[1] + a[2] * b[0] - a[0] * b[2];
    float z = a[3] * b[2] + b[3] * a[2] + a[0] * b[1] - a[1] * b[0], w = a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2];
    q[0] = x; q[1] = y; q[2] = z; q[3] = w;
}

static inline void astro_turn(const float q[4], const float v[3], float out[3]) {
    float t[4] = { v[0], v[1], v[2], 0 }, back[4] = { -q[0], -q[1], -q[2], q[3] }, half[4], r[4];
    astro_mul(q, t, half);
    astro_mul(half, back, r);
    memcpy(out, r, 12);
}

// The game's own target is 40 cm in front of the head. The same in front of an eye somewhere else, counted from the seat.
static inline void astro_bot_target(float out[3], const float seat[3], const float eye[3], const float turn[4]) {
    const float ahead[3] = { 0, 0.1f, -0.4f };
    astro_turn(turn, ahead, out);
    for (int i = 0; i < 3; i++) out[i] += eye[i] - seat[i];
}
// The game makes a view from the head's pose: place = seat + turn(seat's turning, pose * scale), turning = seat's * pose's.
// This is the way back: which pose gives the wanted view.
static inline void astro_pose_for(const float seat_turn[4], const float seat[3], float scale, const float at[3], const float turn[4], float pose_at[3], float pose_turn[4]) {
    float back[4] = { -seat_turn[0], -seat_turn[1], -seat_turn[2], seat_turn[3] };
    float d[3] = { (at[0] - seat[0]) / scale, (at[1] - seat[1]) / scale, (at[2] - seat[2]) / scale };
    astro_turn(back, d, pose_at);
    astro_mul(back, turn, pose_turn);
}

// The gadgets are made for swipes over the touchpad; these buttons do the same. Works on what scePadRead gave, before the game sees it.
// R2 = press the touchpad, R1 = swipe up (throw the hook), L1 = pull down and hold (pull the rope, stretch the catapult).
#define ASTRO_ENTRY 0x78  // size of one scePadRead entry: buttons +0, number of fingers +0x34, first finger +0x3c: x, y, number
enum { ASTRO_L1 = 0x400, ASTRO_R1 = 0x800, ASTRO_R2 = 0x200, ASTRO_TOUCH = 0x100000 };
typedef struct { unsigned was; int way; float done, held; bool pulls; } AstroSwipe;  // way: 0 none, 1 up, -1 down

// catapult: R2 pulls it back like L1, and a tap is enough: it is stretched until the pull is done. Astro flies when the finger goes up.
static inline void astro_buttons(AstroSwipe *s, unsigned char *entries, int n, float dt, bool catapult) {
    if (n <= 0) return;
    unsigned held, press;
    memcpy(&held, entries + (n - 1) * ASTRO_ENTRY, 4);
    catapult = s->pulls = catapult || (s->pulls && held & ASTRO_R2);  // a pull goes on until R2 is let go, also when Astro is lost from sight
    if (catapult && held & ASTRO_R2) held |= ASTRO_L1;
    s->held += dt;
    if (catapult && s->way < 0 && s->held < 0.2f) held |= ASTRO_L1;
    press = held & ~s->was;
    s->was = held;
    if (press & (ASTRO_R1 | ASTRO_L1)) s->way = press & ASTRO_R1 ? 1 : -1, s->done = s->held = 0;
    else if (s->done >= 1 && !(held & (s->way > 0 ? ASTRO_R1 : ASTRO_L1))) s->way = 0;  // at the end the finger stays for as long as the button is held
    else s->done += dt / 0.15f;
    if (s->done > 1) s->done = 1;
    for (int i = 0; i < n; i++) {
        unsigned char *e = entries + i * ASTRO_ENTRY;
        unsigned b;
        memcpy(&b, e, 4);
        bool shoot = b & ASTRO_R2 && !catapult;
        if (shoot) { b |= ASTRO_TOUCH; memcpy(e, &b, 4); }
        if (e[0x34] || (!shoot && !s->way)) continue;  // a real finger goes first
        float y = !s->way ? 0.5f : s->way > 0 ? 0.75f - 0.55f * s->done : 0.2f + 0.55f * s->done;
        unsigned short at[2] = { 960, (unsigned short)(y * 942) };
        e[0x34] = 1;
        memcpy(e + 0x3c, at, 4);
        e[0x40] = 100;
    }
}
