// Astro Bot Rescue Mission for two: one in the PSVR is the robot with the controller, as always. The other sits at the TV, which gets
// its own picture, a camera behind Astro, and walks Astro with a second controller (a second user, signed in on the PS4).
// With nobody signed in the player in the headset does both, and only the TV's picture is new.
// Only works in the headset; without one use astro-novr instead, never both at once.
// SPDX-License-Identifier: GPL-3.0-only
#define BS_NATIVE
#include "bsmod.h"
#include "astro-coop.h"
#include "astro-camera.h"
#include "astro-world.h"
#include <orbis/Pad.h>
#include <orbis/UserService.h>

BSMOD("astro-coop", "Astro Bot Rescue Mission for two: PSVR and TV", "HyperNfs", 0x002);

#define X(rva, name) static void *o_##name;
COOP_HOOKS(X)
#undef X

static bool g_arena, g_follows;       // a boss room; the TV shows our camera
static int g_wish;                    // what the game itself wants the TV to show
static int g_first = -1, g_second = -1;  // the pads' handles, -1 = none
static unsigned char g_pad[ASTRO_ENTRY];  // the second pad as it is now
static bool g_two;                    // it is there
static unsigned char g_look[2] = {128, 128};  // the headset player's right stick
static AstroCam g_cam = { .zoom = 1 };
static CoopView g_view;               // over the robot's shoulder

// What the game's threads tell each other.
static struct {
    uint64_t seen_at, cart_at;     // when Astro was last found, and in a mine cart
    AcV hero;
    float seat[3], seat_turn[4], head_yaw;  // where the game puts the player, and where he looks in the level
    int sent; AcCast cast[AC_CASTS];
    int hits; float hit[AC_CASTS]; AcCast pushed[AC_CASTS];
    bool ask, told; AcCast beside[2]; float free[2];  // right and left of the camera
    bool show; float at[3], yaw, pitch, zoom;  // the TV's camera
} g_shared = { .seat_turn = {0, 0, 0, 1}, .zoom = 1 };
static char g_locked;
static void lock(void) { while (__atomic_test_and_set(&g_locked, __ATOMIC_ACQUIRE)) sceKernelUsleep(20); }
static void unlock(void) { __atomic_clear(&g_locked, __ATOMIC_RELEASE); }

static void hk_game_log(int level, const char *fmt, ...) {
    (void)level;
    char text[400];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(text, sizeof(text), fmt, ap);
    va_end(ap);
    char *name = strstr(text, "data/multi_platformer/levels/"), *end = name ? strchr(name += 29, '/') : NULL;
    if (end) {
        static char last[48];
        *end = 0;
        g_arena = strstr(name, "boss") != NULL;
        if (strncmp(last, name, sizeof(last) - 1)) { snprintf(last, sizeof(last), "%s", name); bs_log("level %s", last); }
    } else if (strstr(text, "SocialScreen") || strstr(text, "ChangeDisplayMode")) {
        text[strcspn(text, "\r\n")] = 0;
        bs_log("game: %s", text);
    }
}

static bool hk_head(char *head, bool newest) {
    bool seen = ((bool (*)(char *, bool))o_head)(head, newest);
    if ((uint64_t)__builtin_return_address(0) != g_bs_text + ASTRO_PLAYER_HEAD) return seen;
    const float ahead[3] = {0, 0, -1};
    float turn[4], f[3];
    astro_mul((float *)(head + 0x70), (float *)(head + 0xe0), turn);
    astro_turn(turn, ahead, f);
    lock();
    memcpy(g_shared.seat_turn, head + 0x70, 16);
    memcpy(g_shared.seat, head + 0x80, 12);
    if (ac_len(f[0], 0, f[2]) > 0.1f) g_shared.head_yaw = atan2f(-f[0], -f[2]);  // not while looking straight up or down
    unlock();
    return seen;
}

static void hk_cart(char *cart, float dt) {
    typedef float Four __attribute__((vector_size(16)));
    ((void (*)(char *, float))o_cart)(cart, dt);
    char *hero = BS_FIELD(char *, cart, ASTRO_CART_HERO), *body = BS_FIELD(char *, cart, ASTRO_CART_BODY);
    if (!hero || !BS_FIELD(char *, hero, 8) || !body) return;
    unsigned state = BS_FIELD(unsigned, cart, ASTRO_CART_STATE);
    if (state > 9 || ASTRO_CART_OUT >> state & 1 || cart[ASTRO_CART_OFF] || cart[ASTRO_CART_GONE]) return;
    Four at = ((Four (*)(char *))(g_bs_text + ASTRO_BODY_PLACE))(body);
    lock();
    g_shared.hero = (AcV){ at[0], at[1], at[2] };
    g_shared.seen_at = g_shared.cart_at = sceKernelGetProcessTime();
    unlock();
}

static void *hk_physics(char *library) {
    void *r = ((void *(*)(char *))o_physics)(library);
    char *game = *(char **)(g_bs_text + ASTRO_GAME), *world = game ? BS_FIELD(char *, game, 0x10) : NULL;
    char *inside = world ? BS_FIELD(char *, world, 8) : NULL;
    if (!inside || BS_FIELD(char *, inside, 0x20) != library) return r;  // not the level
    float scale = BS_FIELD(float, inside, 0x58);
    AcV hero;
    if (!(scale > 0) || find_hero(library, 0, true, scale, &hero) != ASTRO) return r;
    AcCast cast[AC_CASTS], beside[2];
    float hit[AC_CASTS], free[2];
    uint64_t now = sceKernelGetProcessTime();
    lock();
    if (g_shared.cart_at && now - g_shared.cart_at < 100000) { unlock(); return r; }  // the cart says where he is
    g_shared.hero = hero;
    g_shared.seen_at = now;
    int n = g_shared.sent;
    memcpy(cast, g_shared.cast, sizeof(cast));
    g_shared.sent = 0;
    bool ask = g_shared.ask;
    memcpy(beside, g_shared.beside, sizeof(beside));
    g_shared.ask = false;
    unlock();
    if (ask) {
        push_balls(world, beside, 2, free);
        lock();
        memcpy(g_shared.free, free, sizeof(free));
        g_shared.told = true;
        unlock();
    }
    if (!n) return r;
    push_balls(world, cast, n, hit);
    lock();
    memcpy(g_shared.hit, hit, sizeof(hit));
    memcpy(g_shared.pushed, cast, sizeof(cast));
    g_shared.hits = n;
    unlock();
    return r;
}

// The first user that is not the one in the headset. The game opens the pad of everyone who signs in. Never open it here: if we are
// first the game's own try fails, and it may stop. Only the pad's state is asked for, its queue belongs to the game.
static void find_pads(void) {
    int first = -1;
    OrbisUserServiceLoginUserIdList users;
    if (sceUserServiceGetInitialUser(&first) != 0 || sceUserServiceGetLoginUserIdList(&users) != 0) return;
    if (g_first < 0) g_first = scePadGetHandle(first, 0, 0);
    for (int i = 0; i < ORBIS_USER_SERVICE_MAX_LOGIN_USERS && g_second < 0; i++) {
        if (users.userId[i] == -1 || users.userId[i] == first) continue;
        static int told;
        g_second = scePadGetHandle(users.userId[i], 0, 0);
        if (g_second != told) bs_log("second player: pad %#x", g_second);
        told = g_second;
    }
}

static void read_second(void) {
    static unsigned frame;
    if ((g_first < 0 || g_second < 0) && frame++ % 60 == 0) find_pads();
    OrbisPadData now;
    memset(&now, 0, sizeof(now));
    int e = g_second < 0 ? -1 : scePadReadState(g_second, &now);
    bool two = e == 0 && now.connected && !(now.buttons & 0x80000000);  // taken by the system's menu
    if (g_second >= 0 && e != 0) { bs_log("second player's pad is gone: %#x", e); g_second = -1; }
    if (two != g_two) bs_log("Astro is played by %s", two ? "the second player" : "the player in the headset");
    if (two) memcpy(g_pad, &now, sizeof(g_pad));
    g_two = two;
}

static int (*o_pad_read)(int, void *, int);
static int pad_read(int handle, uint8_t *entries, int most) {
    int n = o_pad_read(handle, entries, most);
    static int known[4], count;
    int k = 0;
    while (k < count && known[k] != handle) k++;
    if (k == count && count < 4) { known[count++] = handle; bs_log("the game reads pad %#x, the headset's is %#x", handle, g_first); }
    if (n <= 0 || handle != g_first) return n;
    memcpy(g_look, entries + (n - 1) * ASTRO_ENTRY + 6, 2);
    if (!g_two || !g_follows) return n;  // in the menus the player in the headset chooses
    lock();
    float turned = ac_wrap(g_shared.yaw - g_shared.head_yaw);
    unlock();
    for (int i = 0; i < n; i++) coop_mix(entries + i * ASTRO_ENTRY, g_pad, turned);
    return n;
}

static void hk_own_picture(char *tv, int on) {
    g_wish = on;
    ((void (*)(char *, int))o_own_picture)(tv, g_follows ? 1 : on);
}

static void move_camera(char *app, uint64_t now) {
    static uint64_t before, seen;
    AcIn in = { .dt = before ? fminf((now - before) / 1e6f, 0.1f) : 0, .arena = g_arena };
    before = now;
    const unsigned char *stick = g_two ? g_pad + 6 : g_look;
    in.look_x = coop_axis(stick[0]);
    in.look_y = -coop_axis(stick[1]);
    if (g_two) in.move_x = coop_axis(g_pad[4]), in.move_y = -coop_axis(g_pad[5]);
    lock();
    in.seen = g_shared.seen_at && now - g_shared.seen_at < 100000;
    in.cart = g_shared.cart_at && now - g_shared.cart_at < 100000;
    in.hero = g_shared.hero;
    in.seat = (AcV){ g_shared.seat[0], g_shared.seat[1], g_shared.seat[2] };
    const float ahead[3] = {0, 0, -1};
    float f[3];
    astro_turn(g_shared.seat_turn, ahead, f);
    in.seat_yaw = atan2f(-f[0], -f[2]);
    if (g_shared.hits) ac_answer(&g_cam, g_shared.pushed, g_shared.hit, g_shared.hits);
    g_shared.hits = 0;
    if (g_shared.told) memcpy(g_view.free, g_shared.free, sizeof(g_view.free));
    unlock();
    // Not ac_step: that also glides to the player's seat and back, which the TV must not. While Astro is away its last picture stays.
    ac_move(&g_cam, &in);
    g_cam.seat = in.seat;
    if (in.seen) seen = now;
    lock();
    if (g_cam.following) {
        AcV at = g_cam.at;
        float yaw = g_cam.yaw, pitch = g_cam.pitch;
        for (int i = 0; i < 2; i++) g_shared.beside[i] = (AcCast){ at, coop_beside(at, yaw, i ? -1 : 1, 1), 0.15f };
        g_shared.ask = true;
        coop_view(&g_view, in.seat, g_cam.hero, in.dt, &at, &yaw, &pitch);
        g_shared.at[0] = at.x; g_shared.at[1] = at.y; g_shared.at[2] = at.z;
        g_shared.yaw = yaw; g_shared.pitch = pitch; g_shared.zoom = g_cam.zoom;
    }
    bool follows = seen && now - seen < 5000000 && BS_FIELD(int, app, COOP_LIVE_MODE) == COOP_VR;
    g_shared.show = follows;
    memcpy(g_shared.cast, g_cam.cast, sizeof(g_cam.cast));
    g_shared.sent = g_cam.casts;
    unlock();
    if (follows == g_follows) return;
    g_follows = follows;
    char *tv = *(char **)(g_bs_text + COOP_TV);
    bs_log("TV: %s (the game wants %d)", follows ? "camera behind Astro" : "as the game wants it", g_wish);
    if (tv) ((void (*)(char *, int))o_own_picture)(tv, follows ? 1 : g_wish);
}

static void hk_camera(char *camera) {
    if (BS_FIELD(int, camera, COOP_CAMERA_SCENE) == 1) {
        static char *last;
        bool known = BS_FIELD(uint64_t, camera, 0) == g_bs_text + COOP_CAMERA_KIND;
        float *at = &BS_FIELD(float, camera, COOP_CAMERA_AT), *up = &BS_FIELD(float, camera, COOP_CAMERA_UP), *to = &BS_FIELD(float, camera, COOP_CAMERA_AHEAD);
        if (camera != last) bs_log("TV camera, kind %#lx, lens %.1f, at %.2f %.2f %.2f", BS_FIELD(uint64_t, camera, 0) - g_bs_text, known ? (double)BS_FIELD(float, camera, COOP_CAMERA_LENS) : 0, (double)at[0], (double)at[1], (double)at[2]);
        last = camera;
        lock();
        if (g_shared.show && known) {
            float turn[4];
            const float above[3] = {0, 1, 0}, ahead[3] = {0, 0, -1};
            astro_look(g_shared.yaw, g_shared.pitch, turn);
            memcpy(at, g_shared.at, 12);
            astro_turn(turn, above, up);
            astro_turn(turn, ahead, to);
            BS_FIELD(float, camera, COOP_CAMERA_LENS) = coop_lens(g_shared.zoom);
        }
        unlock();
    }
    ((void (*)(char *))o_camera)(camera);
}

static void hk_choose_mode(char *app) {
    static unsigned frame;
    static uint64_t before;
    uint64_t now = sceKernelGetProcessTime();
    read_second();
    move_camera(app, now);
    ((void (*)(char *))o_choose_mode)(app);
    if (frame++ % 300) return;
    char *tv = *(char **)(g_bs_text + COOP_TV);
    bs_log("frame %u: %u ms for 300, mode %#x, TV own picture %d (game wants %d), follows %d, two %d, Astro %.2f %.2f %.2f, camera %.2f %.2f %.2f, turned %.2f, head %.2f, boss %d, robot %.2f %.2f %.2f, aside %.2f, back %.2f, free %.1f %.1f",
           frame - 1, (unsigned)((now - before) / 1000), BS_FIELD(int, app, COOP_LIVE_MODE), tv ? BS_FIELD(int, tv, COOP_TV_ON) : -1, g_wish, g_follows, g_two,
           (double)g_cam.hero.x, (double)g_cam.hero.y, (double)g_cam.hero.z, (double)g_cam.at.x, (double)g_cam.at.y, (double)g_cam.at.z, (double)g_cam.yaw, (double)g_shared.head_yaw, g_arena,
           (double)g_shared.seat[0], (double)g_shared.seat[1], (double)g_shared.seat[2], (double)g_view.aside, (double)g_view.back, (double)g_view.free[0], (double)g_view.free[1]);
    before = now;
}

static bool mod_start(void) {
    if (g_bs_text_size < ASTRO_MARK + sizeof(ASTRO_MARK_TEXT) || memcmp((void *)(g_bs_text + ASTRO_MARK), ASTRO_MARK_TEXT, sizeof(ASTRO_MARK_TEXT))) {
        bs_log("REFUSED: this is not Astro Bot Rescue Mission 1.04");
        return false;
    }
#define X(rva, name) if (bs_is_jump((uint8_t *)g_bs_text + rva)) { bs_log("REFUSED: another mod is on here, astro-novr? Use only one"); return false; }
    COOP_HOOKS(X)
#undef X
#define X(rva, name) if (!bs_hook_at((uint8_t *)g_bs_text + rva, "astro", #name, hk_##name, &o_##name)) return false;
    COOP_HOOKS(X)
#undef X
    o_pad_read = *(int (**)(int, void *, int))(g_bs_text + ASTRO_PAD_READ);
    replace_call(ASTRO_PAD_READ, pad_read, "pad");
    catch_crashes();
    return true;
}
