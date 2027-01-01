// Astro Bot Rescue Mission without PSVR, so far: the game's own flat picture on the TV, no setup screens that need the camera,
// no "headset removed" pause, and a camera that follows Astro in the levels. The right stick turns it, and looks around in the menus.
// L3 + R3 glides between that camera and the player's seat; a level starts at the seat until Astro comes out. The gadget points where the camera looks: L2 = aim, also by tilting the
// controller, and the camera glides to the VR view and back, R2 = shoot or launch the catapult, R1 = throw the hook, L1 = pull back, touchpad = also blows. Left and right on the D-pad lean, up nods, and so does L2 with a flick of the controller.
// SPDX-License-Identifier: GPL-3.0-only
#define BS_NATIVE
#define BS_LOADED() say_loaded()
static void say_loaded(void);
#include "bsmod.h"
#include "astro-novr.h"
#include "astro-camera.h"
#include "astro-world.h"
#include <orbis/AudioIn.h>
#include <orbis/Pad.h>

BSMOD("astro-novr", "Play Astro Bot Rescue Mission on the TV", "HyperNfs", 0x110);

// The logo comes along in the plugin; the PS4's menu, which shows the notification, reads it from the disk.
__asm__(".section .rodata\nastro_icon: .incbin \"art/icon.png\"\nastro_icon_end:\n.previous");
extern const char astro_icon[] __attribute__((visibility("hidden"))), astro_icon_end[] __attribute__((visibility("hidden")));
static void say_loaded(void) {
    size_t size = astro_icon_end - astro_icon;
    int fd = bs_create("/data/bsmods/astrocouch.png");
    bool there = fd >= 0 && (size_t)sceKernelWrite(fd, astro_icon, size) == size;
    if (fd >= 0) sceKernelClose(fd);
    if (!there) bs_log("logo not written: %#x", fd);
    char text[40];
    snprintf(text, sizeof(text), "AstroCouch v%x.%02x loaded!", g_pluginVersion >> 8, g_pluginVersion & 0xff);  // 0x107 is v1.07
    bs_log("%s", text);
    bs_send(text, there ? "/user/data/bsmods/astrocouch.png" : NULL);  // the same place, as the menu sees it
}

enum { FLAT = 2 };
typedef float Four __attribute__((vector_size(16)));
#define AC_AIM_UP AC_PITCH_REST  // from behind Astro a gadget points level when the camera has its normal height
static int g_lines;
static bool g_in_level, g_arena, g_blowing, g_hidden, g_rope_out, g_catapult;
static int g_gadget;            // what Astro has now
static uint64_t g_shown_at;     // when a gadget last came to the controller, 0 = never
static uint64_t g_chest_at;     // when a gadget chest was last on its way or open
static float g_chest_yaw;       // looking that way, its front is seen
static uint64_t g_opened_at;    // when its touchpad opened for a bot or a gadget, 0 = it is closed
static unsigned g_waits, g_kept;  // for the log: waits for the TV, and pictures that kept their camera

#define X(rva, name) static void *o_##name;
ASTRO_HOOKS(X)
#undef X

// The game never opens the PSVR, also when it is switched on: then everybody plays the way that is tested most. The one start
// that crashed for no known reason had it open.
static int no_headset(int *info) { info[0] = 4; return 0; }
static void hk_setup_wait(int *window) {  // the game asks for the headset right after this
    window[0] = 2;  // done
    bs_log("PSVR window skipped");
    replace_call(ASTRO_HMD_INFO, no_headset, "PSVR stays off");
}
static void hk_camera_on(void *tracker) { (void)tracker; bs_log("PS Camera stays off"); }
static bool hk_camera_found(void *tracker, void *device) { (void)tracker; (void)device; return false; }  // place_controller does it
static bool hk_camera_picture(void *tracker, void *picture) { (void)tracker; (void)picture; return false; }  // the camera is off: the game would copy from nowhere
static bool hk_headset_check(void) { return false; }
static bool hk_worn(int what) { (void)what; return true; }

static int hk_run_step(char *run, void *caller) {
    int step = BS_FIELD(int, run, ASTRO_RUN_STEP);
    g_in_level = astro_in_level(step, g_in_level);
    bs_log("step %d, %s", step, g_in_level ? "in a level" : "menu");
    return ((int (*)(char *, void *))o_run_step)(run, caller);
}

static void game_line(const char *kind, const char *fmt, va_list ap) {
    char text[400];
    vsnprintf(text, sizeof(text), fmt, ap);
    char *level = strstr(text, "data/multi_platformer/levels/");
    if (level) {
        char *end = strchr(level += 29, '/');
        if (end) {
            static char last[48];
            *end = 0;
            g_arena = strstr(level, "boss") != NULL;  // the files of all twelve boss rooms have it in their name
            if (strncmp(last, level, sizeof(last) - 1)) { snprintf(last, sizeof(last), "%s", level); bs_log("level %s", last); }
            *end = '/';
        }
    }
    if (astro_chest_line(text)) g_shown_at = sceKernelGetProcessTime();
    int touchpad = astro_touchpad_line(text);
    if (touchpad) {
        g_opened_at = touchpad > 0 ? sceKernelGetProcessTime() : 0;
        bs_log("touchpad %s", touchpad > 0 ? "opens" : "closed");
    }
    static const char *const noise[] = {"[Resource:LoadData]", "File Open", "File Close", "js::fx", "Load streamed texture",
                                       "Create GameObject", "Load table"};
    if (astro_private_line(text)) return;
    for (unsigned i = 0; i < sizeof(noise) / sizeof(*noise); i++) if (strstr(text, noise[i])) return;
    if (__atomic_fetch_add(&g_lines, 1, __ATOMIC_RELAXED) >= 3000) return;  // shortcut: only the first 3000 lines, more if a late problem needs them
    text[strcspn(text, "\r\n")] = 0;
    bs_log("%s: %s", kind, text);
}

static void hk_game_log(int level, const char *fmt, ...) {
    (void)level;
    va_list ap;
    va_start(ap, fmt); game_line("game", fmt, ap); va_end(ap);
}

static bool hk_failed_check(const char *file, int line, bool stop, const char *tag, const char *fmt, ...) {
    (void)stop; (void)tag;
    const char *name = file ? strrchr(file, '\\') : NULL;
    bs_log("CHECK FAILED %s:%d", name ? name + 1 : file ? file : "?", line);
    va_list ap;
    va_start(ap, fmt); game_line("  why", fmt, ap); va_end(ap);
    return false;
}

static void hk_silhouette_step(int *now, int next) {
    bs_log("silhouette step %d -> %d", *now, next);
    ((void (*)(int *, int))o_silhouette_step)(now, next);
}

static void hk_orb_step(int *now, int next) {
    bs_log("orb step %d -> %d", *now, next);
    ((void (*)(int *, int))o_orb_step)(now, next);
}

// The setup screens wait until the camera sees the player and the controller. The game can skip the first; the second is done
// when the controller is near the orb, so anywhere is near.
static void skip_setup(void) {
    char *setup = *(char **)(g_bs_text + ASTRO_SETUP);
    if (!setup) return;
    BS_FIELD(uint8_t, setup, ASTRO_SKIP_SILHOUETTE) = 1;
    BS_FIELD(float, setup, ASTRO_ORB_RANGE) = 1e6f;
}

// Without a headset the game uses a stand-in that is never worn, so it pauses and waits for the headset forever.
static char *hk_headset(void) {
    char *used = ((char *(*)(void))o_headset)(), *all = *(char **)(g_bs_text + ASTRO_HEADSET);
    if (used) BS_FIELD(uint8_t, used, ASTRO_WORN) = 1;
    if (all) BS_FIELD(uint8_t, all, ASTRO_WAS_WORN) = 1;
    return used;
}

// What the game's threads tell each other: physics finds Astro and pushes the camera's balls, the frame moves the camera, the head hook uses it.
static struct {
    uint64_t seen_at;              // when Astro was last found, 0 = never
    AcV hero;
    uint64_t cart_at;               // when Astro last sat in a mine cart, 0 = never: then the place is the cart's
    uint64_t seated_at;             // when Astro was last seen in the catapult
    uint64_t rings_at; AcV rings;   // the same for its rings
    float dark;                     // how black the picture has to be
    int sent; AcCast cast[AC_CASTS];  // to push
    int hits; float hit[AC_CASTS]; AcCast pushed[AC_CASTS];  // pushed
    bool following;
    float at[3], turn[4], look[4];  // the camera's place and turning in the level; the view from the seat
    float seat[3], seat_turn[4];    // where the game puts the player
    uint64_t player_at;             // when the game last placed the player, 0 = never
    float scale, head_at[3], head_turn[4];  // the head as the game was told, for the controller to go with it
    float reach;                    // metres to what the controller has to point at
    float low, tilt;                // how far below the camera the controller is, in metres, and its front lifted, in radians
    bool in_astro; float from[3], aim[4];  // the gadget is with Astro, hidden: where in the level, and where it points
    bool nodding;       // the head hits things in front of it now, also in the view behind Astro
    float nod[3];       // at the seat: how far the head leans and nods, along its own directions, in metres
} g_shared = { .low = 0.35f, .reach = 4, .look = {0, 0, 0, 1}, .seat_turn = {0, 0, 0, 1} };
static char g_locked;
static void lock(void) { while (__atomic_test_and_set(&g_locked, __ATOMIC_ACQUIRE)) sceKernelUsleep(20); }
static void unlock(void) { __atomic_clear(&g_locked, __ATOMIC_RELEASE); }

// As the game itself does when the player's head is in a wall, and in the same place: its player's update.
static void darken(float dark) {
    char *maker = ((char **(*)(void))(g_bs_text + ASTRO_PICTURE))()[0];
    char *effects = maker ? ((char *(*)(char *, unsigned))(g_bs_text + ASTRO_EFFECTS))(maker, 0) : NULL;
    if (!effects) return;
    BS_FIELD(float, effects, 0x2c4) = fmaxf(BS_FIELD(float, effects, 0x2c4), dark);
    BS_FIELD(float, effects, 0x2c8) = 5;
}

// The game waits until the TV is done with a picture only after it has drawn the level into it, which shows as tearing. So wait first,
// in the level's own list: the main list, where the game's wait is, runs after it.
static void *hk_draw_scene(void *answer, int view, int a, int b, int frame, char *picture, int flag) {
    if ((uint64_t)__builtin_return_address(0) == g_bs_text + ASTRO_FLAT_SCENE && picture) {
        char *list = ((char *(*)(void))(g_bs_text + ASTRO_LIST))();
        if (list) {
            ((void (*)(char *, int, int))(g_bs_text + ASTRO_WAIT_SHOWN))(BS_FIELD(char *, list, ASTRO_LIST_COMMANDS), *(int *)(g_bs_text + ASTRO_TV), *(int *)(g_bs_text + ASTRO_PICTURE_COUNT) & 1);
            g_waits++;
        }
    }
    return ((void *(*)(void *, int, int, int, int, char *, int))o_draw_scene)(answer, view, a, b, frame, picture, flag);
}

static bool hk_head(char *head, bool newest) {
    uint64_t back = (uint64_t)__builtin_return_address(0) - g_bs_text;
    if (back == ASTRO_EYE_LATE || back == ASTRO_EYE_EARLY) {
        char *space = *(char **)(g_bs_text + ASTRO_SPACE);
        float scale = space ? BS_FIELD(float, head, 4) * BS_FIELD(float, space, 0x140) : 0;
        BS_FIELD(float, head, ASTRO_EYE_NEAR - 0x140) = g_shared.following && scale > 0 ? fminf(ASTRO_NEAR / scale, ASTRO_NEAR_VR) : ASTRO_NEAR_VR;
    }
    // Asked again while the picture is already being drawn, good for a real head. Here the camera may have moved on to the next picture.
    float at_first[2][4], used[2][4];
    memcpy(at_first, head + 0x10, 32);
    memcpy(used, head + 0xd0, 32);
    if (newest && astro_is_turn(at_first[0]) && astro_is_turn(used[1])) {
        bool seen = ((bool (*)(char *, bool))o_head)(head, newest);
        memcpy(head + 0x10, at_first, 32);
        memcpy(head + 0xd0, used, 32);
        g_kept++;
        return seen;
    }
    bool seen = ((bool (*)(char *, bool))o_head)(head, newest), player = (uint64_t)__builtin_return_address(0) == g_bs_text + ASTRO_PLAYER_HEAD;
    char *space = *(char **)(g_bs_text + ASTRO_SPACE);
    float scale = space ? BS_FIELD(float, head, 4) * BS_FIELD(float, space, 0x140) : 0, at[3] = {0, 0, 0}, turn[4];
    lock();
    if (player) {
        memcpy(g_shared.seat_turn, head + 0x70, 16);
        memcpy(g_shared.seat, head + 0x80, 12);
        g_shared.player_at = sceKernelGetProcessTime();
        g_shared.scale = scale;
    }
    bool follow = g_shared.following && scale > 0;
    memcpy(turn, g_shared.look, sizeof(turn));
    bool nod = !follow && scale > 0 && (g_shared.nod[0] != 0 || g_shared.nod[2] != 0);
    if (follow) astro_pose_for((float *)(head + 0x70), (float *)(head + 0x80), scale, g_shared.at, g_shared.turn, at, turn);
    if (nod) {
        astro_turn(turn, g_shared.nod, at);
        for (int i = 0; i < 3; i++) at[i] /= scale;
    }
    if (player) {
        memcpy(g_shared.head_at, at, sizeof(at));
        memcpy(g_shared.head_turn, turn, sizeof(turn));
    }
    float dark = player ? g_shared.dark : 0;
    unlock();
    if (dark > 0) darken(dark);
    memcpy(head + 0x10, turn, 16);  // as the tracker gave it
    memcpy(head + 0xe0, turn, 16);  // what the game goes on with
    if (follow || nod) {
        memcpy(head + 0x20, at, 12);
        memcpy(head + 0xd0, at, 12);
    }
    return seen;
}

static float g_move[2];  // the left stick
static int hk_brightness(void *screen, float much) {
    static float was = -1;
    if (much != was) bs_log("TV output brightness %.3f", (double)much);
    was = much;
    return ((int (*)(void *, float))o_brightness)(screen, much);
}

// In a mine cart Astro's own body is out of play, so the cart says where he is.
static void hk_cart(char *cart, float dt) {
    static int was = -1;
    ((void (*)(char *, float))o_cart)(cart, dt);
    char *hero = BS_FIELD(char *, cart, ASTRO_CART_HERO), *body = BS_FIELD(char *, cart, ASTRO_CART_BODY);
    if (!hero || !BS_FIELD(char *, hero, 8)) return;
    unsigned state = BS_FIELD(unsigned, cart, ASTRO_CART_STATE);
    bool out = state > 9 || ASTRO_CART_OUT >> state & 1 || cart[ASTRO_CART_OFF] || cart[ASTRO_CART_GONE] || !body;
    Four at = {0};
    if (!out) at = ((Four (*)(char *))(g_bs_text + ASTRO_BODY_PLACE))(body);
    if ((int)state != was) bs_log("cart state %d -> %u, %s, at %.2f %.2f %.2f", was, state, out ? "out" : "rides", (double)at[0], (double)at[1], (double)at[2]);
    was = state;
    if (out) return;
    lock();
    g_shared.hero = (AcV){ at[0], at[1], at[2] };
    g_shared.seen_at = g_shared.cart_at = sceKernelGetProcessTime();
    unlock();
}

static void hk_controller(char *controller, float dt) {
    static char *hidden;
    char *looks = *(char **)(g_bs_text + ASTRO_LOOKS);
    bool hide = g_hidden && looks;
    if (looks) BS_FIELD(uint8_t, looks, 0x140) = !hide;
    ((void (*)(char *, float))o_controller)(controller, dt);
    char *model = BS_FIELD(char *, controller, ASTRO_MODEL), *gadget = BS_FIELD(char *, controller, ASTRO_GADGET);
    if (hidden == controller && !hide) {  // the game only hides
        if (model) ((void (*)(char *, bool))BS_FIELD(void *, BS_FIELD(char *, model, 0), 0x88))(model, true);
        if (gadget) ((void (*)(char *, float))BS_FIELD(void *, BS_FIELD(char *, gadget, 0), 0x70))(gadget, 1);
    }
    hidden = hide ? controller : NULL;
    int kind = gadget ? BS_FIELD(int, gadget, 8) : ASTRO_NO_GADGET;
    if (kind > ASTRO_LAST_GADGET) kind = ASTRO_NO_GADGET;
    if (kind != g_gadget) {
        bs_log("gadget %d -> %d", g_gadget, kind);
        if (kind) g_shown_at = sceKernelGetProcessTime();
    }
    g_gadget = kind;
    char *rope = kind == ASTRO_HOOK ? BS_FIELD(char *, gadget, ASTRO_ROPE) : NULL;
    bool out = rope && (unsigned)(BS_FIELD(int, rope, 0x50) - 1) < 2;
    if (out != g_rope_out) bs_log("rope %s", out ? "out" : "in");
    g_rope_out = out;
}

// Where a chest is, how it is turned, and how high its root bone is in its model.
typedef struct { float at[4], turn[4], root; } __attribute__((aligned(16))) Chest;
static float chest_root(char *chest, float up[3]) {
    void *model = BS_FIELD(void *, BS_FIELD(char *, chest, ASTRO_CHEST_MODEL), 0x80);
    float m[16] __attribute__((aligned(32)));
    ((void *(*)(float *, void **, unsigned))(g_bs_text + ASTRO_MODEL_AT))(m, &model, 0);
    memcpy(up, m + 4, 3 * sizeof(float));
    int bone = ((int (*)(void **, unsigned, unsigned, uint64_t))(g_bs_text + ASTRO_BONE))(&model, 0, 0, ASTRO_JOINT_ROOT);
    if (bone < 0) return 0;
    ((void *(*)(float *, void **, unsigned, unsigned, unsigned))(g_bs_text + ASTRO_BONE_AT))(m, &model, 0, 0, bone);
    return m[13];
}

// The game's own videos show a real head, so say which button that is here. An empty file remembers that the player knows.
typedef struct { const char *knows, *text; AstroHint hint; bool asked; } Tip;
static void give_tip(Tip *tip, const void *thing, bool done, float far) {
    if (!g_in_level || tip->hint.known) return;
    if (!tip->asked) {
        tip->asked = true;
        int fd = sceKernelOpen(tip->knows, 0, 0);
        if (fd >= 0) { sceKernelClose(fd); tip->hint.known = true; return; }
    }
    if (astro_hint(&tip->hint, thing, done, far, sceKernelGetProcessTime())) {
        bs_log("tip %d, %.2f m away: %s", tip->hint.told, far, tip->text);
        bs_send(tip->text, "/user/data/bsmods/astrocouch.png");
    }
    if (tip->hint.known) {
        bs_log("the player knows: %s", tip->text);
        int fd = bs_create(tip->knows);
        if (fd >= 0) sceKernelClose(fd);
    }
}

// What the game does to a thing that the head touches, as of a player who headbutts it. way: where it flies, length 1.
typedef struct { void *body, *pad; Four at, way, speed; float strength; } AstroHit;
static void head_hits(char *thing, Four at, Four way) {
    way[3] = 0;
    AstroHit hit = { .at = at, .way = way, .speed = way * ASTRO_HEAD_SPEED, .strength = 1 };
    ((void (*)(char *, AstroHit *))BS_FIELD(void *, BS_FIELD(char *, thing, 0), ASTRO_HIT))(thing, &hit);
}
static bool head_at(Four *at) {
    char *player = BS_FIELD(char *, ((char *(*)(void))(g_bs_text + ASTRO_PICTURE))(), 0x48), *in = player ? BS_FIELD(char *, player, 8) : NULL;
    if (in) *at = *(Four *)(in + 0xf0);
    return in;
}

// Boards, and the beans in world 2-3: a nod breaks them from a little further away too. The head of someone who sits in front of a TV is not led to them by the eyes.
static void nod_at(char *block, Four at) {
    static uint64_t next;
    Four head;
    if (!g_shared.nodding || BS_FIELD(bool, block, ASTRO_BLOCK_BROKEN) || !head_at(&head)) return;
    Four way = at - head;
    float far = ac_len(way[0], way[1], way[2]);
    bool hits = far < ASTRO_NOD_HITS;
    uint64_t now = sceKernelGetProcessTime();
    if (hits || (far < 3 && now > next)) {
        next = now + 500000;
        bs_log("headbutt: thing at %.2f %.2f %.2f, head at %.2f %.2f %.2f, %.2f m, %s, camera %s", at[0], at[1], at[2], head[0], head[1], head[2], far, hits ? "hit" : "too far", g_shared.following ? "behind Astro" : "at the seat");
    }
    if (hits) head_hits(block, at, far > 0.01f ? way / far : (Four){ 0, 1 });
}

static void hk_block(char *block, float dt) {
    static Tip tip = { "/data/bsmods/astrocouch-headbutt-known", "Headbutt! Look at the block and press D-pad up, or hold L2 and flick the controller up." };
    ((void (*)(char *, float))o_block)(block, dt);
    if (!g_in_level || !BS_FIELD(bool, block, ASTRO_BLOCK_HEAD)) return;
    Four at = ((Four (*)(char *))BS_FIELD(void *, BS_FIELD(char *, block, 0), ASTRO_CHEST_PLACE))(block);
    nod_at(block, at);
    if (tip.hint.known || BS_FIELD(bool, block, ASTRO_BLOCK_ASTRO)) return;
    lock();
    const float *seat = g_shared.seat, *eye = g_shared.at;
    float far = ac_len(at[0] - seat[0], at[1] - seat[1], at[2] - seat[2]);
    if (g_shared.following) far = fminf(far, ac_len(at[0] - eye[0], at[1] - eye[1], at[2] - eye[2]));
    unlock();
    give_tip(&tip, block, BS_FIELD(bool, block, ASTRO_BLOCK_BROKEN), far);
}

// A headbutt sends the ball back. The game does that itself when the two touch, but the ball may touch the rest of the head in the same frame and burst.
static void bat_back(char *ball, char *body) {
    static Tip tip = { "/data/bsmods/astrocouch-ball-known", "Headbutt the ball! Hold D-pad up while it flies at you.", { .block = &tip } };
    if (!body || !BS_FIELD(uint16_t, body, 0x30) || BS_FIELD(int, body, 8) == -1) return;
    Four head;
    if (!head_at(&head)) return;
    void **table = BS_FIELD(void **, ball, 0);
    Four at = ((Four (*)(char *))table[ASTRO_CHEST_PLACE / 8])(ball), speed = ((Four (*)(char *))(g_bs_text + ASTRO_BALL_SPEED))(body);
    if (!astro_bats((float *)&head, (float *)&at, (float *)&speed)) return;
    give_tip(&tip, &tip, g_shared.nodding, 0);  // a ball that gets here without a headbutt: the next one comes soon
    if (!g_shared.nodding) return;
    head_hits(ball, at, -speed / ac_len(speed[0], speed[1], speed[2]));  // back where it came from: the game bends it only a few degrees towards the robot
    bs_log("headbutt: ball at %.2f %.2f %.2f, head at %.2f %.2f %.2f, camera %s", at[0], at[1], at[2], head[0], head[1], head[2], g_shared.following ? "behind Astro" : "at the seat");
}
static void hk_ball(char *ball, float dt) {
    if (!BS_FIELD(bool, ball, ASTRO_SOCCER_HELD) && BS_FIELD(int, ball, ASTRO_SOCCER_STATE) == 0) bat_back(ball, BS_FIELD(char *, ball, ASTRO_SOCCER_BODY));
    ((void (*)(char *, float))o_ball)(ball, dt);
}
static void hk_cannonball(char *ball, float dt) {
    char *settings = BS_FIELD(char *, ball, ASTRO_CANNON_SETTINGS);
    if (settings) BS_FIELD(float, settings, 0xef0) = -1, BS_FIELD(float, settings, 0x1050) = 180;  // as for soccer balls: any touch does it
    if (BS_FIELD(int, ball, ASTRO_CANNON_STATE) == 2) bat_back(ball, BS_FIELD(char *, ball, ASTRO_CANNON_BODY));
    ((void (*)(char *, float))o_cannonball)(ball, dt);
}

// The chest stays where it slept, and the controller flies to it and back.
static void hk_chest(char *chest, float dt) {
    static char *held;
    static Chest rest;
    char *table = BS_FIELD(char *, chest, 0);
    int was = BS_FIELD(int, chest, ASTRO_CHEST_STATE);
    Chest now;
    float up[3];
    if (was == 0 && held == chest) held = NULL;  // a new one at the same address
    if (was <= 1 && held != chest) {  // Astro wakes it between two frames: this is still how it slept
        Four at = ((Four (*)(char *))BS_FIELD(void *, table, ASTRO_CHEST_PLACE))(chest);
        memcpy(now.at, &at, sizeof(at));
        ((void (*)(float *, char *))BS_FIELD(void *, table, ASTRO_CHEST_TURN_NOW))(now.turn, chest);
        now.root = chest_root(chest, up);
    }
    ((void (*)(char *, float))o_chest)(chest, was == 10 ? dt * 0.15f : dt);  // 10: the way back, 0.1 s in the game, because there it is a hand's width
    int state = BS_FIELD(int, chest, ASTRO_CHEST_STATE);
    if (was <= 1 && state >= 1 && held != chest) { held = chest; rest = now; }
    if (astro_chest_comes(state)) {
        const float *turn = held == chest ? rest.turn : (const float *)(chest + ASTRO_CHEST_TURN);
        g_chest_yaw = 2 * atan2f(turn[1], turn[3]);
        g_chest_at = sceKernelGetProcessTime();
    }
    if (held != chest) return;
    if (!astro_chest_stays(was, state)) { held = NULL; return; }
    Four at = ((Four (*)(char *))BS_FIELD(void *, table, ASTRO_CHEST_PLACE))(chest);
    float lifted = chest_root(chest, up) - rest.root;
    if (state != was) bs_log("chest state %d -> %d: the game has it %.3f above its place, its animation %.3f", was, state, at[1] - rest.at[1], up[1] * lifted);
    astro_chest_down(now.at, rest.at, up, lifted);
    ((void (*)(char *, const float *))BS_FIELD(void *, table, ASTRO_CHEST_AT))(chest, now.at);
    ((void (*)(char *, const float *))BS_FIELD(void *, table, ASTRO_CHEST_TURNED))(chest, rest.turn);
    memcpy(chest + ASTRO_CHEST_FROM, rest.at, sizeof(rest.at));  // the game brings it back to here
    memcpy(chest + ASTRO_CHEST_TURN, rest.turn, sizeof(rest.turn));
}

// Every new kind of thing that Astro can bump into and that comes close to him, apart from the level itself.
static void log_near(const char *library, float scale) {
    static unsigned seen[24][2], n;
    const char *b = BS_FIELD(char *, library, 0x1a8), *astro = b + 5 * ASTRO_BODY;
    unsigned count = BS_FIELD(unsigned, library, 0x1a0);
    for (unsigned i = 0; i < count && n < 24; i++) {
        const char *q = b + i * ASTRO_BODY;
        if (i == 5 || BS_FIELD(unsigned, q, 8) == 0x10 || !astro_meet(astro, q)) continue;
        float far = body_apart(b, i, 5) / scale;
        if (far > 0.6f) continue;
        unsigned k = 0;
        while (k < n && memcmp(seen[k], q + 8, 8)) k++;
        if (k < n) continue;
        memcpy(seen[n++], q + 8, 8);
        bs_log("near Astro: body %u, motion %d, is %x, touches %x, %.2f m", i, q[1], BS_FIELD(unsigned, q, 8), BS_FIELD(unsigned, q, 0xc), far);
    }
}

// The stick is pushed and Astro does not get on: what is around him? Also his own kind and mask, which the game changes.
static void log_stuck(const char *library, float scale, AcV hero) {
    static AcV before;
    static unsigned own[2];
    static int still, told;
    const char *b = BS_FIELD(char *, library, 0x1a8);
    if (memcmp(own, b + 5 * ASTRO_BODY + 8, 8)) { memcpy(own, b + 5 * ASTRO_BODY + 8, 8); bs_log("Astro is %x, touches %x", own[0], own[1]); }
    bool stuck = ac_len(g_move[0], g_move[1], 0) > 0.6f && ac_len(hero.x - before.x, 0, hero.z - before.z) < 0.0015f;
    before = hero;
    still = stuck ? still + 1 : 0;
    if (still != 12 || told == 40) return;
    told++;
    bs_log("Astro is stuck at %.2f %.2f %.2f", hero.x, hero.y, hero.z);
    unsigned count = BS_FIELD(unsigned, library, 0x1a0);
    for (unsigned i = 0; i < count; i++) {
        float far = body_apart(b, i, 5) / scale;
        if (i != 5 && far < 0.5f) bs_log("  body %u, motion %d, is %x, touches %x, %.2f m", i, b[i * ASTRO_BODY + 1], BS_FIELD(unsigned, b, i * ASTRO_BODY + 8), BS_FIELD(unsigned, b, i * ASTRO_BODY + 0xc), far);
    }
}

static void *hk_physics(char *library) {
    // While Astro is followed the head is the camera, and the controller is under it or inside him: he must not bump into them.
    char *game = *(char **)(g_bs_text + ASTRO_GAME), *world = game ? BS_FIELD(char *, game, 0x10) : NULL;
    char *inside = world ? BS_FIELD(char *, world, 8) : NULL;
    if (!inside || BS_FIELD(char *, inside, 0x20) != library) return ((void *(*)(char *))o_physics)(library);  // not the level
    char *bodies = BS_FIELD(char *, library, 0x1a8);
    unsigned count = bodies ? BS_FIELD(unsigned, library, 0x1a0) : 0, hand = 0, switched = 0;
    bool apart = g_shared.following, shot = apart && count > 7 && astro_shot_near(bodies, count, (const float *)(bodies + 2 * ASTRO_BODY + 0x40), (const float *)(bodies + 5 * ASTRO_BODY + 0x40), BS_FIELD(float, inside, 0x58));
    for (unsigned i = 0; i < count; i++) {
        static unsigned was[64][2];  // the player's bodies are the first ones made (seen: 2, 3, 4, 7, 8)
        if (i >= 64) break;
        bool head = was[i][0] == ASTRO_HEAD || BS_FIELD(unsigned, bodies, i * ASTRO_BODY + 8) == ASTRO_HEAD;
        switched += astro_keep_apart(bodies + i * ASTRO_BODY, was[i], apart && !(head && (g_shared.nodding || shot)));  // a nod hits bees, and shots hit the picture
        if (was[i][0] == ASTRO_HAND || BS_FIELD(unsigned, bodies, i * ASTRO_BODY + 8) == ASTRO_HAND) hand = i;  // one of its two, both in the same place
    }
    if (switched) bs_log("%u bodies of the player: %s", switched, !apart ? "as made" : g_shared.nodding ? "head as made, for a nod" : shot ? "head as made, for a shot" : "apart");
    void *r = ((void *(*)(char *))o_physics)(library);
    float scale = BS_FIELD(float, inside, 0x58);
    AcV hero;
    int found = scale > 0 ? find_hero(library, hand, g_shared.in_astro, scale, &hero) : NOBODY;
    if (found >= SEATED) {
        lock();
        g_shared.seated_at = sceKernelGetProcessTime();
        unlock();
    }
    if (found == RINGS) {
        lock();
        g_shared.rings = hero;
        g_shared.rings_at = sceKernelGetProcessTime();
        unlock();
    }
    lock();
    bool rides = g_shared.cart_at && sceKernelGetProcessTime() - g_shared.cart_at < 100000;
    unlock();
    if (found != ASTRO || rides) return r;
    if (apart) log_near(library, scale), log_stuck(library, scale, hero);
    AcCast cast[AC_CASTS];
    float hit[AC_CASTS];
    lock();
    g_shared.hero = hero;
    g_shared.seen_at = sceKernelGetProcessTime();
    int n = g_shared.sent;
    memcpy(cast, g_shared.cast, sizeof(cast));
    g_shared.sent = 0;
    unlock();
    if (!n) return r;
    push_balls(world, cast, n, hit);
    lock();
    memcpy(g_shared.hit, hit, sizeof(hit));
    memcpy(g_shared.pushed, cast, sizeof(cast));
    g_shared.hits = n;
    unlock();
    return r;
}

static void settings_without_a_head(void) {
#define S(object, at, value) { char *o = *(char **)(g_bs_text + object); if (o) BS_FIELD(float, o, at) = value; }
    ASTRO_SETTINGS(S)
#undef S
}

// In place of the game's own scePadRead call. Never call it anywhere else: the game reads a queue, and a second reader takes its button presses.
static int pad_read(int handle, uint8_t *entries, int most) {
    static AstroSwipe swipe;
    static uint64_t before;
    int n = ((int (*)(int, void *, int))scePadRead)(handle, entries, most);
    uint64_t now = sceKernelGetProcessTime();
    if (n > 0) {
        astro_buttons(&swipe, entries, n, before ? (now - before) / 1e6f : 0, g_catapult);
        unsigned buttons;
        memcpy(&buttons, entries + (n - 1) * ASTRO_ENTRY, 4);
        g_blowing = buttons & ASTRO_TOUCH;
        before = now;
    }
    return n;
}

// The same for the microphone: pressing the touchpad sounds like blowing as hard as can be (0.36 of full loudness).
static int mic_read(int handle, int16_t *sound) {
    static unsigned noise = 1;
    int n = ((int (*)(int, void *))(void *)sceAudioInInput)(handle, sound);
    if (g_blowing) for (int i = 0; i < n && i < 256; i++) {
        noise = noise * 1103515245 + 12345;
        sound[i] = (int16_t)(((int)(noise >> 16 & 0x7fff) - 0x4000) * 1.25f);
    }
    return n;
}

// The PS camera would see where the controller is. Without it: under the camera, pointing at what is in the middle of the picture.
static void place_controller(char *pad) {
    lock();
    bool level = g_shared.player_at && sceKernelGetProcessTime() - g_shared.player_at < 500000 && g_shared.scale > 0;
    float at[3], turn[4], up[4], place[3], hold[3] = { 0, -g_shared.low, -0.45f };
    memcpy(turn, g_shared.head_turn, sizeof(turn));
    astro_turn(turn, hold, place);
    for (int i = 0; i < 3; i++) at[i] = g_shared.head_at[i] + (level ? place[i] / g_shared.scale : 0);
    astro_look(0, atan2f(g_shared.low, g_shared.reach - 0.45f) + g_shared.tilt, up);  // meets the middle of the picture there
    bool in_astro = level && g_shared.in_astro;
    if (in_astro) astro_pose_for(g_shared.seat_turn, g_shared.seat, g_shared.scale, g_shared.from, g_shared.aim, at, turn);
    unlock();
    BS_FIELD(uint8_t, pad, ASTRO_PAD_SEEN) = BS_FIELD(uint8_t, pad, ASTRO_PAD_SEEN + 1) = level;
    if (!level) return;
    if (!in_astro) astro_mul(turn, up, turn);
    memcpy(pad + ASTRO_PAD_TILT, turn, sizeof(turn));
    memcpy(pad + ASTRO_PAD_TILT + 0x10, at, sizeof(at));
}

// shortcut: with two controllers the one read last counts, choose by user if somebody plays with two
static float g_stick[2], g_speed[2];
static unsigned g_buttons;
static float g_dot;  // how much the aiming dot is seen in this frame, 0 to 1

static void disc(char *list, float radius, unsigned colour) {
    char *table = BS_FIELD(char *, list, 0);
    ((void (*)(char *, unsigned))BS_FIELD(void *, table, ASTRO_DRAW_COLOUR))(list, colour);
    void (*point)(char *, int, int, float, float, float) = (void (*)(char *, int, int, float, float, float))BS_FIELD(void *, table, ASTRO_DRAW_POINT);
    for (int i = 0; i < 16; i++) {
        float a = i * (float)M_PI / 8, b = (i + 1) * (float)M_PI / 8;
        point(list, 0, 0, 960, 540, 0);
        point(list, 0, 0, 960 + radius * cosf(a), 540 + radius * sinf(a), 0);
        point(list, 0, 0, 960 + radius * cosf(b), 540 + radius * sinf(b), 0);
    }
}

// The aiming dot, in the middle of the picture: the controller is made to point there.
static void draw_dot(void) {
    float much = g_dot;
    g_dot = 0;  // once a frame, however many pads there are
    if (much < 0.02f) return;
    char *list = ((char *(*)(int, int))(g_bs_text + ASTRO_DRAW_BEGIN))(1, 0);
    char *table = BS_FIELD(char *, list, 0);
    static const float straight[16] __attribute__((aligned(16))) = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
    ((void (*)(char *, const float *))BS_FIELD(void *, table, ASTRO_DRAW_TURN))(list, straight);
    ((void (*)(char *, int))BS_FIELD(void *, table, ASTRO_DRAW_IMAGE))(list, 0);
    ((void (*)(char *, int))BS_FIELD(void *, table, ASTRO_DRAW_SHAPE))(list, 3);
    disc(list, 8, (unsigned)(much * 140) << 24);  // a dark edge, so it is seen on snow too
    disc(list, 5, (unsigned)(much * 255) << 24 | 0xffffff);
    ((void (*)(char **))(g_bs_text + ASTRO_DRAW_END))(&list);
}

static void *hk_pad(void *result, char *pad) {
    static bool ours;
    if (!ours) {
        ours = true;
        replace_call(ASTRO_PAD_READ, pad_read, "gadget buttons");
        replace_call(ASTRO_MIC_READ, mic_read, "blowing");
    }
    void *r = ((void *(*)(void *, char *))o_pad)(result, pad);
    draw_dot();
    if (BS_FIELD(uint8_t, pad, ASTRO_PAD_CONNECTED)) {
        memcpy(g_stick, pad + ASTRO_PAD_RIGHT, sizeof(g_stick));
        memcpy(g_move, pad + ASTRO_PAD_LEFT, sizeof(g_move));
        memcpy(g_speed, pad + ASTRO_PAD_SPEED, sizeof(g_speed));
        g_buttons = BS_FIELD(unsigned, pad, ASTRO_PAD_BUTTONS);
        place_controller(pad);
    }
    return r;
}

static AstroCam g_cam = { .zoom = 1 };
static unsigned g_answers;

static void move_camera(char *app, uint64_t now) {
    static bool was, off;
    static float yaw, pitch, zoom_at_one, lean, nod, flick = -1, low = ASTRO_LOW_SEEN, tilt, reach = 4;
    static uint64_t before, used_at;
    const unsigned both = ORBIS_PAD_BUTTON_L3 | ORBIS_PAD_BUTTON_R3;
    bool pressed = (g_buttons & both) == both, followed = g_cam.behind;
    if (pressed && !was && !g_arena) {
        off = !off;
        bs_log("L3 + R3: follow camera %s", off ? "off" : "on");
    }
    was = pressed;
    AcIn in = { .dt = before ? fminf((now - before) / 1e6f, 0.1f) : 0, .look_x = g_stick[0], .look_y = -g_stick[1], .move_x = g_move[0], .move_y = -g_move[1] };
    before = now;
    in.arena = g_arena;
    in.aiming = g_buttons & ORBIS_PAD_BUTTON_L2;
    float flicked = flick;
    flick = astro_flick(flick, in.aiming ? g_speed[0] : 0, in.dt);
    if (flick > 0 && flicked <= 0) bs_log("headbutt by a flick, %.1f rad/s", g_speed[0]);
    if (in.aiming && flick <= 0) {  // the flick itself must not turn the view away from what is to be hit
        in.tilt_x = g_speed[1] * in.dt;
        in.tilt_y = g_speed[0] * in.dt;
    }
    lock();
    in.seen = g_in_level && g_shared.seen_at && now - g_shared.seen_at < 100000;
    in.hero = g_shared.hero;
    in.cart = g_shared.cart_at && now - g_shared.cart_at < 100000;
    in.seated = !in.cart && g_shared.seated_at && now - g_shared.seated_at < 100000;
    in.rings_seen = g_shared.rings_at && now - g_shared.rings_at < 100000;
    in.rings = g_shared.rings;
    in.seat = (AcV){ g_shared.seat[0], g_shared.seat[1], g_shared.seat[2] };
    const float ahead[3] = {0, 0, -1};
    float f[3];
    astro_turn(g_shared.seat_turn, ahead, f);
    in.seat_yaw = atan2f(-f[0], -f[2]);
    in.view_yaw = ac_wrap(yaw + in.seat_yaw);
    in.view_pitch = pitch;
    if (g_shared.hits) { ac_answer(&g_cam, g_shared.pushed, g_shared.hit, g_shared.hits); g_answers++; }
    g_shared.hits = 0;
    unlock();
    // The controller is only seen while it is used, and while a rescued bot or a new gadget goes into it. L2 glides to
    // the VR view, where it is always seen. Otherwise both are hidden and move with Astro, also while the rope is out: he walks on it.
    bool rope = g_gadget == ASTRO_HOOK && g_rope_out;
    static bool threw;
    bool throws = g_gadget == ASTRO_HOOK && g_buttons & ORBIS_PAD_BUTTON_R1;
    if (throws && !threw) bs_log("R1 with the hook");  // "rope out" has to follow
    threw = throws;
    if (g_gadget && g_buttons & (ORBIS_PAD_BUTTON_R1 | ORBIS_PAD_BUTTON_R2 | ORBIS_PAD_BUTTON_L2)) used_at = now;
    static bool close;
    if (!rope) close = in.aiming;  // the rope hangs on the controller: stay where it was thrown from
    in.close = close || off || in.arena;  // a boss is always fought from the VR view
    bool used = g_gadget && !rope && ((used_at && now - used_at < 400000) || in.arena), story = !g_cam.behind || g_cam.shot || in.seated;
    // shortcut: 15 s at most, for when the level ends before the touchpad closes; longer if a scene is cut short
    bool scene = !rope && ((g_chest_at && now - g_chest_at < 200000) || (g_shown_at && now - g_shown_at < 2500000) || (g_opened_at && now - g_opened_at < 15000000)), shown = used || scene;
    low = astro_low(low, shown || story, in.dt);
    g_hidden = !shown && !story && (rope || low > ASTRO_LOW_GONE);
    bool pointing = g_cam.loaded || g_cam.shot || used;  // then it has to point at the middle of the picture, or level from behind Astro
    float tilt_to = !pointing && (shown || story) ? ASTRO_SEEN_TILT : pointing && g_cam.behind ? (AC_AIM_UP + g_cam.lift) * (1 - g_cam.aim) : 0;
    tilt += (tilt_to - tilt) * (1 - expf(-(pointing ? 15 : 6) * in.dt));
    // shortcut: only the level counts, not enemies in front of it, so it points up to a few degrees low on those; cast at them too if shots miss
    reach += ((in.rings_seen ? fmaxf(ac_dist(in.rings, in.seat), 1) : g_cam.behind ? g_cam.reach : 4) - reach) * (1 - expf(-10 * in.dt));
    float lean_to = g_buttons & ORBIS_PAD_BUTTON_RIGHT ? 0.3f : g_buttons & ORBIS_PAD_BUTTON_LEFT ? -0.3f : 0;
    lean += ac_clamp(lean_to - lean, -ASTRO_HEAD_SPEED * in.dt, ASTRO_HEAD_SPEED * in.dt);
    nod += ac_clamp((g_buttons & ORBIS_PAD_BUTTON_UP || flick > 0 ? astro_nod_reach(g_cam.behind ? g_cam.eye_pitch : pitch) : 0) - nod, -ASTRO_HEAD_SPEED * in.dt, ASTRO_HEAD_SPEED * in.dt);  // hits what hangs in front of the head
    if (g_chest_at && now - g_chest_at < 200000 && in.look_x == 0) g_cam.turn = ac_wrap(g_cam.turn + ac_wrap(g_chest_yaw - g_cam.turn) * ac_blend(in.dt, 0.6f));
    ac_step(&g_cam, &in);
    static float dot;
    dot += (((used || g_cam.loaded) ? g_cam.aim : 0) - dot) * (1 - expf(-12 * in.dt));
    g_dot = dot;
    bool catapult = g_cam.loaded || in.seated;  // the rings are not found at every goal
    if (g_catapult != catapult) bs_log("catapult %s", !catapult ? "done" : g_cam.loaded ? "ready: R2" : "ready: R2, no rings seen");
    g_catapult = catapult;
    if (g_cam.behind || g_cam.aimed) {
        yaw = ac_wrap(g_cam.eye_yaw - in.seat_yaw);  // the seat goes on looking the same way
        pitch = ac_clamp(g_cam.eye_pitch, -1.4f, 1.4f);
    } else {
        const float step = AC_LOOK * in.dt * (g_cam.loaded || (in.arena && in.aiming) ? 0.4f : 1);  // finer, for the rings, and for a boss with L2
        yaw = ac_wrap(yaw - in.look_x * step + in.tilt_x);
        pitch = ac_clamp(pitch + in.look_y * step + in.tilt_y, -1.4f, 1.4f);
        if (in.arena && !in.seated && !g_cam.loaded) {
            float to = ac_wrap(yaw + in.seat_yaw);
            bool shoots = g_gadget && g_buttons & (ORBIS_PAD_BUTTON_L1 | ORBIS_PAD_BUTTON_R1 | ORBIS_PAD_BUTTON_R2);
            ac_watch_boss(&g_cam, &in, in.look_x != 0 || in.look_y != 0 || in.aiming || shoots, g_gadget, &to, &pitch);
            yaw = ac_wrap(to - in.seat_yaw);
        }
    }
    lock();
    g_shared.following = g_cam.behind;
    const float side = cosf(g_cam.eye_yaw), ahead_x = sinf(g_cam.eye_yaw);
    float nodded[3];
    astro_nod(g_cam.eye_yaw, g_cam.eye_pitch, nod, nodded);
    const float at[3] = { g_cam.eye.x + side * lean + nodded[0], g_cam.eye.y + nodded[1], g_cam.eye.z - ahead_x * lean + nodded[2] };
    memcpy(g_shared.at, at, 12);
    g_shared.nodding = nod > 0.01f;
    const float seat_nod[3] = { lean, 0, -nod }, none[3] = {0, 0, 0};
    memcpy(g_shared.nod, in.seen && !g_cam.behind ? seat_nod : none, sizeof(none));  // not in menus, where the D-pad chooses
    g_shared.low = low;
    g_shared.tilt = tilt;
    g_shared.reach = reach;
    bool in_astro = g_hidden && g_gadget && g_cam.behind;
    if (in_astro && !(g_shared.in_astro && g_rope_out)) {  // Astro walks on the rope, so its start stays where it was shot from
        const float from[3] = { g_cam.hero.x - ahead_x * 0.15f, g_cam.hero.y + 0.12f, g_cam.hero.z - side * 0.15f };
        memcpy(g_shared.from, from, 12);
        astro_look(g_cam.eye_yaw, g_cam.eye_pitch + (AC_AIM_UP + g_cam.lift) * (1 - g_cam.aim), g_shared.aim);
    }
    g_shared.in_astro = in_astro;
    g_shared.dark = g_cam.dark * (1 - g_cam.aim);
    astro_look(g_cam.eye_yaw, g_cam.eye_pitch, g_shared.turn);
    astro_look(yaw, pitch, g_shared.look);
    static const float straight[4] = { 0, 0, 0, 1 };
    float target[3];
    astro_bot_target(target, g_shared.seat, g_cam.behind ? g_shared.at : g_shared.seat, g_cam.behind ? g_shared.turn : straight);
    memcpy(g_shared.cast, g_cam.cast, sizeof(g_cam.cast));
    g_shared.sent = g_cam.casts;
    unlock();
    char *bots = *(char **)(g_bs_text + ASTRO_BOT_SETTINGS);
    if (bots) for (int i = 0; i < 3; i++) BS_FIELD(float, bots, ASTRO_BOT_TARGET + i * 0xb0) = target[i];
    if (followed != g_cam.behind) bs_log("camera %s, Astro at %.2f %.2f %.2f", g_cam.behind ? "behind Astro" : "at the seat",
                                            (double)in.hero.x, (double)in.hero.y, (double)in.hero.z);
    char *zoom = BS_FIELD(char *, app, ASTRO_ZOOM);
    if (!zoom) return;
    if (!zoom_at_one) zoom_at_one = BS_FIELD(float, zoom, 0x90);
    BS_FIELD(float, zoom, 0x90) = zoom_at_one * g_cam.eye_zoom;
}

static void hk_choose_mode(char *app) {
    static unsigned frame;
    static uint64_t before;
    char *choice = BS_FIELD(char *, app, 0x6e8);
    uint64_t now = sceKernelGetProcessTime();
    skip_setup();
    settings_without_a_head();
    move_camera(app, now);
    if (choice) BS_FIELD(int, choice, 0x90) = FLAT;
    ((void (*)(char *))o_choose_mode)(app);
    if (frame++ % 300 == 0) {
        bs_log("frame %u: %u ms for 300, mode %#x, following %d, answers %u, Astro %.2f %.2f %.2f, camera %.2f %.2f %.2f, turned %.2f %.2f, out %.2f, dark %.1f, rings %d, boss %d, cart %d, buttons %#x, waits %u, kept %u, gadget %d, hidden %d, aim %.1f, reach %.1f",
               frame - 1, (unsigned)((now - before) / 1000), BS_FIELD(int, app, 0xa80), g_cam.following, g_answers,
               (double)g_cam.hero.x, (double)g_cam.hero.y, (double)g_cam.hero.z, (double)g_cam.at.x, (double)g_cam.at.y, (double)g_cam.at.z,
               (double)g_cam.yaw, (double)g_cam.pitch, (double)(g_cam.radius - g_cam.intrusion), (double)g_cam.dark, g_cam.loaded, g_arena, g_cam.riding, g_buttons, g_waits, g_kept, g_gadget, g_hidden, (double)g_cam.aim, (double)g_cam.reach);
        before = now;
    }
}

static bool mod_start(void) {
    if (g_bs_text_size < ASTRO_MARK + sizeof(ASTRO_MARK_TEXT) || memcmp((void *)(g_bs_text + ASTRO_MARK), ASTRO_MARK_TEXT, sizeof(ASTRO_MARK_TEXT))) {
        bs_log("REFUSED: this is not Astro Bot Rescue Mission 1.04");
        return false;
    }
#define X(rva, name) if (!bs_hook_at((uint8_t *)g_bs_text + rva, "astro", #name, hk_##name, &o_##name)) return false;
    ASTRO_HOOKS(X)
#undef X
    catch_crashes();
    return true;
}
