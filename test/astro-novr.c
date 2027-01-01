// Host check: every place the Astro Bot mod changes can be moved safely. Needs the private game file, else it is skipped.
#undef NDEBUG
#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "bsreloc.h"
#include "astro-novr.h"

static void forward(float yaw, float pitch, float out[3]) {  // where -z points after the turn
    float q[4];
    astro_look(yaw, pitch, q);
    out[0] = -2 * (q[0] * q[2] + q[3] * q[1]);
    out[1] = -2 * (q[1] * q[2] - q[3] * q[0]);
    out[2] = -(1 - 2 * (q[0] * q[0] + q[1] * q[1]));
}

static void check_look(void) {
    float f[3];
    forward(0, 0, f); assert(f[2] < -0.999f);
    forward(1.5708f, 0, f); assert(f[0] < -0.999f);   // left
    forward(0, 1, f); assert(f[1] > 0.84f && f[2] < -0.54f);  // up
    forward(1.5708f, 1, f); assert(f[0] < -0.54f && f[1] > 0.84f && fabsf(f[2]) < 0.001f);  // left and up, not tilted
}

static void check_low(void) {
    const float dt = 1 / 60.0f;
    float low = astro_low(ASTRO_LOW_AWAY, true, dt);
    assert(low <= ASTRO_LOW_EDGE);                      // a new gadget: seen at once
    for (int i = 0; i < 60; i++) low = astro_low(low, true, dt);
    assert(fabsf(low - ASTRO_LOW_SEEN) < 0.01f);
    int frames = 0;
    while (low <= ASTRO_LOW_GONE && frames < 100) low = astro_low(low, false, dt), frames++;
    assert(frames > 10 && frames < 40);                 // goes, and can be seen going
    for (int i = 0; i < 200; i++) low = astro_low(low, false, dt);
    assert(low > 1.15f);
    assert(astro_chest_line("Play: data/multi_platformer/anim/mup_gadget_rope_anim_chest_appear.anim"));
    assert(!astro_chest_line("Finished: data/multi_platformer/anim/mup_gadget_rope_anim_chest_appear.anim"));
    assert(astro_touchpad_line("Play: data/multi_platformer/anim/mup_controller_anim_touchpad_open_for_lost_bot.anim") == 1);
    assert(astro_touchpad_line("Play: data/multi_platformer/anim/mup_controller_anim_touchpad_open_underwater.anim") == 1);
    assert(!astro_touchpad_line("Finished: data/multi_platformer/anim/mup_controller_anim_touchpad_open.anim"));
    assert(!astro_touchpad_line("Play: data/multi_platformer/anim/mup_controller_anim_touchpad_close.anim"));
    assert(astro_touchpad_line("Finished: data/multi_platformer/anim/mup_controller_anim_touchpad_close.anim") == -1);
    // the middle of the seen controller, 0.45 m ahead, in a picture 60 degrees high
    float down = 0.5f + ASTRO_LOW_SEEN / 0.45f / (2 * tanf(30 * 3.14159265f / 180));
    assert(down > 0.78f && down < 0.86f);
}

static void check_private(void) {
    const char *const names[] = { "Login: Some_Body (id:1)", "HMD open for user Some_Body", "HMD close for user Some_Body", "DS4 connected for Some_Body", "DS4 disconnected for Some_Body",
        "SaveData for Some_Body is ready play count = 3", "VrTracker::_RegisterDevice type = 6 for Some_Body", "VrTracker::UnregisterDevice type = 6 for Some_Body" };
    for (unsigned i = 0; i < sizeof(names) / sizeof(*names); i++) assert(astro_private_line(names[i]));
    assert(!astro_private_line("GP01_Title Load begin") && !astro_private_line("level beanstalk"));
}

static void check_in_level(void) {
    const int steps[] = { 0, 1, 2, 3, 4, 10, 4, 5, 6, 7, 10, 11, 7, 8, 9, 4 }, level[] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 0, 0, 0 };
    bool in = false;
    for (unsigned i = 0; i < sizeof(steps) / sizeof(*steps); i++) { in = astro_in_level(steps[i], in); assert(in == level[i]); }
}

static void check_bot_target(void) {
    const float seat[3] = { 5, 1, -30 }, eye[3] = { 7, 3, -40 }, straight[4] = { 0, 0, 0, 1 }, back[4] = { 0, 1, 0, 0 };
    float to[3];
    astro_bot_target(to, seat, seat, straight);  // from the seat: the game's own numbers
    assert(fabsf(to[0]) < 1e-5f && fabsf(to[1] - 0.1f) < 1e-5f && fabsf(to[2] + 0.4f) < 1e-5f);
    astro_bot_target(to, seat, eye, back);  // the camera elsewhere, looking the other way: seat + this = in front of it
    assert(fabsf(seat[0] + to[0] - 7) < 1e-4f && fabsf(seat[1] + to[1] - 3.1f) < 1e-4f && fabsf(seat[2] + to[2] + 39.6f) < 1e-4f);
}

static void check_hint(void) {
    AstroHint h = {0};
    const int a = 0, b = 0;
    const uint64_t minute = 60000000;
    assert(!astro_hint(&h, &a, false, 5, 1) && !astro_hint(&h, &b, true, 1, 1) && !h.known);       // far away; and one that was broken already
    assert(astro_hint(&h, &a, false, 1.5f, 2) && !astro_hint(&h, &a, false, 1.5f, minute));         // once, then quiet for a minute
    assert(astro_hint(&h, &a, false, 1, 2 * minute) && astro_hint(&h, &a, false, 1, 4 * minute) && !astro_hint(&h, &a, false, 1, 9 * minute));  // three times
    h = (AstroHint){0};
    assert(astro_hint(&h, &a, false, 1, 1) && !astro_hint(&h, &b, true, 1, 2) && !h.known);
    assert(!astro_hint(&h, &a, true, 9, 3) && h.known && !astro_hint(&h, &b, false, 1, 9 * minute));  // broke it: never again
    AstroHint ball = { .block = &a };  // all balls count as one thing: a headbutt at the very first one is enough
    assert(!astro_hint(&ball, &a, true, 0, 1) && ball.known && !astro_hint(&ball, &a, false, 0, minute));
}
static void check_bats(void) {
    const float head[3] = { 0, 2, 0 }, near[3] = { 0, 2, -1 }, far[3] = { 0, 2, -2 }, comes[3] = { 0, 0, 15 }, goes[3] = { 0, 0, -15 }, still[3] = {0};
    assert(astro_bats(head, near, comes) && !astro_bats(head, far, comes));
    assert(!astro_bats(head, near, goes) && !astro_bats(head, near, still));  // once sent back it is not hit again
    assert(ASTRO_HEAD_SPEED > 2.4f);                                          // fast enough to shake everything off
}
static void check_chest(void) {
    const int large[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 16 }, small[] = { 0, 1, 2, 11, 12, 14, 16 };  // as the game goes through them
    for (int i = 1; i < 12; i++) assert(astro_chest_stays(large[i - 1], large[i]));  // from waking up to the end
    for (int i = 1; i < 7; i++) assert(astro_chest_stays(small[i - 1], small[i]) == (small[i] <= 12));
    assert(!astro_chest_stays(0, 0));
    const float rest[4] = { 1, 2, 3, 1 }, up[3] = { 0, 2, 0 };  // twice as big: 0.1 in the model is 0.2 in the level
    float at[4];
    astro_chest_down(at, rest, up, 0.1f);
    assert(at[0] == 1 && fabsf(at[1] - 1.8f) < 1e-5f && at[2] == 3 && at[3] == 1);
    assert(!astro_chest_comes(0) && !astro_chest_comes(1) && astro_chest_comes(2) && astro_chest_comes(10) && !astro_chest_comes(16));
}

static void check_shot(void) {
    char bodies[3 * ASTRO_BODY] = {0};
    const unsigned stone[2] = { 0x20000, 0x241b1f }, fallen[2] = { 0x20000, 0x4001f }, bee[2] = { 0x1000, 0xd7a63fdf };
    const float head[3] = { 0, 10, 0 }, far[3] = { 0, 8, -10 }, close[3] = { 0, 8, 0 }, at[3] = { 0, 10, -7 };  // ten units a metre
    memcpy(bodies + ASTRO_BODY + 0x40, at, 12);
    memcpy(bodies + ASTRO_BODY + 8, stone, 8);
    assert(astro_shot_near(bodies, 3, head, far, 10) && !astro_shot_near(bodies, 3, head, close, 10) && !astro_shot_near(bodies, 3, head, far, 6) && !astro_shot_near(bodies, 1, head, far, 10));
    memcpy(bodies + ASTRO_BODY + 8, fallen, 8); assert(!astro_shot_near(bodies, 3, head, far, 10));
    memcpy(bodies + ASTRO_BODY + 8, bee, 8); assert(!astro_shot_near(bodies, 3, head, far, 10));
}

static void check_apart(void) {
    unsigned astro[4] = { 0x100, 0, 0xffffffff, 0xffffffff }, enemy[4] = { 0x200, 0, 0x1000, 0xd7a63fdf }, was[5][2] = {{0}}, before[5][4];
    unsigned mine[5][4] = { { 0x400, 0, 0x200, 0x104180f }, { 0x200, 0, 0x200, 0xd5061d9f }, { 0x100, 0, 0x200, 0xf5061d9f }, { 0x400, 0, 0x2000000, 0x104180f }, { 0x200, 0, 0x2000000, 0xd5061d9f } };
    memcpy(before, mine, sizeof(mine));
    assert(!astro_keep_apart((char *)astro, was[0], true) && !astro_keep_apart((char *)enemy, was[0], true) && !was[0][0]);
    for (int round = 0; round < 2; round++) {
        for (int i = 0; i < 5; i++) {
            assert(astro_meet((char *)astro, (char *)mine[i]));  // that is what he bumped into
            assert(astro_keep_apart((char *)mine[i], was[i], true) && !astro_keep_apart((char *)mine[i], was[i], true));
            assert(!(astro[2] & mine[i][3]) && !(mine[i][2] & astro[3]));  // from neither side
        }
        for (int i = 0; i < 5; i++) assert(astro_keep_apart((char *)mine[i], was[i], false) && !astro_keep_apart((char *)mine[i], was[i], false));
        assert(!memcmp(before, mine, sizeof(mine)));
    }
    assert(astro_keep_apart((char *)mine[0], was[0], true));  // a new body in its place is left as the game made it
    memcpy(mine[0], enemy, sizeof(enemy));
    assert(!astro_keep_apart((char *)mine[0], was[0], false) && !memcmp(mine[0], enemy, sizeof(enemy)));
}

// Put at a place in the level, a thing has to come out there again when the game does its own sum with the seat.
static void check_pose(void) {
    float seat_turn[4], turn[4], at[3], pose[4], back[3], again[4];
    const float seat[3] = { 1, 2, 3 }, from[3] = { -4, 0.5f, -30 };
    astro_look(0.7f, 0, seat_turn);
    astro_look(-1.1f, 0.3f, turn);
    astro_pose_for(seat_turn, seat, 1.6f, from, turn, at, pose);
    for (int i = 0; i < 3; i++) at[i] *= 1.6f;
    astro_turn(seat_turn, at, back);
    astro_mul(seat_turn, pose, again);
    for (int i = 0; i < 3; i++) assert(fabsf(back[i] + seat[i] - from[i]) < 1e-4f);
    for (int i = 0; i < 4; i++) assert(fabsf(again[i] - turn[i]) < 1e-4f);
    // A nod at the seat, looking 90 degrees left with the seat turned 90 degrees left too: the head goes 0.4 m the other way than the level's -z.
    const float nod[3] = { 0, 0, -0.4f }, scale3 = 3, middle[3] = { 5, 1, 2 };
    float left[4], head[3], seen[3];
    astro_look(1.5707963f, 0, left);
    astro_turn(left, nod, head);
    for (int i = 0; i < 3; i++) head[i] /= scale3;  // as hk_head does
    astro_turn(left, head, seen);                   // and as the game goes on with it
    const float want[3] = { 5, 1, 2.4f };
    for (int i = 0; i < 3; i++) assert(fabsf(middle[i] + seen[i] * scale3 - want[i]) < 0.001f);
}

int main(int argc, char **argv) {
    float by[3];                                        // headbutts: level ones stay level and as before, looking up they go up and further
    astro_nod(0, -0.4f, astro_nod_reach(-0.4f), by); assert(fabsf(by[2] + 0.4f) < 1e-5f && by[1] == 0);
    astro_nod(0, 1.4f, astro_nod_reach(1.4f), by); assert(by[1] > 0.8f && by[1] < 1 && by[2] > -0.2f);
    float flick = -1;
    int head_out = 0, times = 0;
    for (int i = 0; i < 60; i++) flick = astro_flick(flick, 3, 1 / 60.f);       // calm aiming, or a flick down: nothing
    for (int i = 0; i < 60; i++) flick = astro_flick(flick, -20, 1 / 60.f);
    assert(flick <= 0);
    for (int i = 0; i < 180; i++) {                                             // shaken for three seconds: the head goes out and back each time
        float was = flick;
        flick = astro_flick(flick, 12 * sinf(i * 0.3f), 1 / 60.f);
        head_out += flick > 0; times += flick > 0 && was <= 0;
    }
    assert(times >= 3 && times <= 4 && head_out < 120);
    check_look();
    check_low();
    check_apart();
    check_chest();
    check_hint();
    check_bats();
    check_bot_target();
    check_in_level();
    check_private();
    check_shot();
    check_pose();
    FILE *f = argc > 1 ? fopen(argv[1], "rb") : NULL;
    if (!f) { puts("astro-novr: SKIPPED, no game file"); return 0; }
    uint8_t code[64], out[BS_MOVED_MAX];
    char mark[sizeof(ASTRO_MARK_TEXT)];
    int stolen;
    const char *why = "";
    assert(!fseek(f, 0x4000 + ASTRO_MARK, SEEK_SET) && fread(mark, sizeof(mark), 1, f) && !memcmp(mark, ASTRO_MARK_TEXT, sizeof(mark)));
#define X(rva, name) \
    assert(!fseek(f, 0x4000 + rva, SEEK_SET) && fread(code, sizeof(code), 1, f)); \
    assert(!memcmp(code, "\x55\x48\x89\xe5", 4)); \
    if (!bs_relocate(code, 0x400000 + rva, out, &stolen, &why)) { printf("%s: %s\n", #name, why); return 1; } \
    printf("  %s: %d bytes\n", #name, stolen);
    ASTRO_HOOKS(X)
#undef X
    // a block's table: its update is the one we hook, and a head's hit really is its own code, which asks for nothing but VrHeroAttackable
    uint64_t update, hit;
    const uint8_t asks[] = { 0x80, 0xbb, 0xe0, 0x25, 0, 0, 0 };
    assert(!fseek(f, 0x4000 + 0x168d5b8 + 0x40, SEEK_SET) && fread(&update, 8, 1, f) && update == 0x393830);
    assert(!fseek(f, 0x4000 + 0x168d5b8 + ASTRO_HIT, SEEK_SET) && fread(&hit, 8, 1, f) && hit == 0x396cc0);
    assert(ASTRO_BLOCK_HEAD == 0x25e0 && !fseek(f, 0x4000 + 0x396cf4, SEEK_SET) && fread(code, 7, 1, f) && !memcmp(code, asks, 7));
    int to;  // the flat picture's code really calls draw_scene there
    for (int i = 0; i < 2; i++) {  // and the picture's camera the head hook
        unsigned after = i ? ASTRO_EYE_EARLY : ASTRO_EYE_LATE;
        assert(!fseek(f, 0x4000 + after - 5, SEEK_SET) && fgetc(f) == 0xe8 && fread(&to, 4, 1, f) && after + to == 0xcc8980);
    }
    float near;  // what that camera is made with
    assert(!fseek(f, 0x4000 + 0xbacd95, SEEK_SET) && fgetc(f) == 0xc7 && fgetc(f) == 0x43 && fgetc(f) == ASTRO_EYE_NEAR && fread(&near, 4, 1, f) && near == ASTRO_NEAR_VR);
    assert(!fseek(f, 0x4000 + ASTRO_FLAT_SCENE - 5, SEEK_SET) && fgetc(f) == 0xe8 && fread(&to, 4, 1, f) && ASTRO_FLAT_SCENE + to == 0xf7e290);
    // tearing: the level is drawn into the commands at +0x48 of this thread's list, and that list is sent (table +0x20) before the main one with the swap
    const uint8_t commands[] = { 0x4c, 0x8b, 0x78, ASTRO_LIST_COMMANDS }, sent[] = { 0xff, 0x50, 0x20 };
    assert(!fseek(f, 0x4000 + ASTRO_LIST, SEEK_SET) && fread(code, 0x29, 1, f) && !memcmp(code, "\x55\x48\x89\xe5", 4) && code[0x25] == 0xe0);  // reads -0x20 of the thread
    assert(!fseek(f, 0x4000 + 0xf7e741, SEEK_SET) && fread(code, 4, 1, f) && !memcmp(code, commands, 4));
    assert(!fseek(f, 0x4000 + 0xc6b4d6, SEEK_SET) && fread(code, 3, 1, f) && !memcmp(code, sent, 3));
    assert(!fseek(f, 0x4000 + 0xc6b4e3, SEEK_SET) && fgetc(f) == 0xe8 && fread(&to, 4, 1, f) && 0xc6b4e8 + to == 0xceebe0);
    // the silhouette screen asks for the camera's picture there, and leaves the copy out when the answer is no
    const uint8_t skip[] = { 0x84, 0xc0, 0x74 };
    assert(!fseek(f, 0x4000 + 0x94e77, SEEK_SET) && fgetc(f) == 0xe8 && fread(&to, 4, 1, f) && 0x94e7c + to == 0xccdf50);
    assert(fread(code, 4, 1, f) && !memcmp(code, skip, 3) && 0x94e80 + code[3] == 0x94eab);
    // the controller's body really gets these numbers: motion 2, what it is, what it touches
    const uint8_t made[] = { 0xbe, 0x00, 0x00, 0x00, 0x02 }, touches[] = { 0xbe, 0x9f, 0x1d, 0x06, 0xd5 };
    assert(!fseek(f, 0x4000 + 0x3df2b1, SEEK_SET) && fread(code, 18, 1, f) && !memcmp(code, made, 5) && !memcmp(code + 13, touches, 5));
    // a flower's blow: its settings are at +0x3940 of the flowers', and it reads its length there at +0x40c0
    unsigned part, length;
    assert(!fseek(f, 0x4000 + 0x4ff434, SEEK_SET) && fread(&part, 4, 1, f) && !fseek(f, 0x4000 + 0x5014a1, SEEK_SET) && fread(&length, 4, 1, f));
    assert(part + length == 0x7a00);
    // the catapult's settings, and how long the finger is down compared with the one at +0x4a0
    const uint8_t waits[] = { 0xa0, 0x04, 0x00, 0x00 };
    assert(!fseek(f, 0x4000 + 0x475de8, SEEK_SET) && fread(&to, 4, 1, f) && 0x475dec + to == 0x2edeba8);
    assert(!fseek(f, 0x4000 + 0x475ee3, SEEK_SET) && fread(code, 4, 1, f) && !memcmp(code, waits, 4));
    // the aiming dot: the game draws its own list on the flat picture (switch at +0x95c is on), 2 / 1920 wide and 2 / 1080 high from the top left
    const uint8_t on[] = { 0xc6, 0x83, 0x5c, 0x09, 0x00, 0x00, 0x01 };
    float wide, high[2];
    assert(!fseek(f, 0x4000 + 0xc64ce6, SEEK_SET) && fread(code, 7, 1, f) && !memcmp(code, on, 7));
    assert(!fseek(f, 0x4000 + 0x12ffcd0, SEEK_SET) && fread(&wide, 4, 1, f) && !fseek(f, 0x4000 + 0x12ffc40, SEEK_SET) && fread(high, 8, 1, f));
    assert(fabsf(wide * 960 - 1) < 1e-4f && fabsf(high[1] * 540 + 1) < 1e-4f);
    // so do the two bodies of the head, and Astro's
    const struct { unsigned at, is, touches; } bodies[] = { { 0xa5bfe2, 0x200, 0xf5061d9f }, { 0xa5c150, 0x200, 0xd5061d9f }, { 0x621234, 0x100, 0xd1041a1f } };
    for (int i = 0; i < 3; i++) {
        assert(!fseek(f, 0x4000 + bodies[i].at, SEEK_SET) && fread(code, 22, 1, f));
        assert(code[0] == 0xbe && !memcmp(code + 1, &bodies[i].is, 4) && code[17] == 0xbe && !memcmp(code + 18, &bodies[i].touches, 4));
    }
    float look[4], none[4] = {0};
    astro_look(1, 0.5f, look);
    assert(astro_is_turn(look) && !astro_is_turn(none));
    {   // R1 throws the hook: the game wants a finger going up at 0.8 pads a second or more, 0.1 of the pad far (0xc888a0)
        AstroSwipe r1 = {0};
        float last = -1, far = 0;
        bool flick = false;
        for (int frame = 0; frame < 15; frame++) {
            unsigned char e[ASTRO_ENTRY] = {0};
            unsigned b = frame < 6 ? ASTRO_R1 : 0;  // a short tap
            unsigned short at[2];
            memcpy(e, &b, 4);
            astro_buttons(&r1, e, 1, 1 / 60.f, false);
            if (!e[0x34]) { last = -1; continue; }
            memcpy(at, e + 0x3c, 4);
            float y = at[1] / 942.f;
            if (last >= 0) { if ((last - y) * 60 >= 0.8f) far += last - y; else far = 0; }
            if (far > 0.1f) flick = true;
            last = y;
        }
        assert(flick);
    }
    puts("astro-novr: good");
    return 0;
}
