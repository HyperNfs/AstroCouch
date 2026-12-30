// Checks co-op's sums, and its places in the game's file (first argument, optional). No PS4 needed.
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "../astro-coop.h"

static void look(FILE *f, long at, void *to, size_t n) { assert(!fseek(f, 0x4000 + at, SEEK_SET) && fread(to, n, 1, f) == 1); }

int main(int argc, char **argv) {
    unsigned char first[ASTRO_ENTRY] = {0}, second[ASTRO_ENTRY] = {0};
    unsigned held = COOP_CROSS | ASTRO_R2 | ASTRO_TOUCH, theirs = COOP_SQUARE | COOP_OPTIONS | ASTRO_L1, got;
    memcpy(first, &held, 4); memcpy(second, &theirs, 4);
    memset(first + 4, 10, 4); memset(second + 4, 128, 4);
    second[5] = 1;                                             // second player: straight ahead
    unsigned char e[ASTRO_ENTRY];
    memcpy(e, first, sizeof(e)); coop_mix(e, second, 0);
    memcpy(&got, e, 4);
    assert(got == (COOP_SQUARE | COOP_OPTIONS | ASTRO_R2 | ASTRO_TOUCH));  // gadgets stay with the first player, jump and punch do not
    assert(e[4] == 128 && e[5] <= 2 && e[6] == 10 && !memcmp(e + 8, first + 8, sizeof(e) - 8));
    memcpy(e, first, sizeof(e)); coop_mix(e, second, (float)M_PI / 2);  // the TV looks left of the headset: ahead on the TV is left there
    assert(e[4] <= 2 && e[5] >= 127 && e[5] <= 129);

    // the same with the game's way of making a direction from the stick, for any two views
    for (float tv = -3; tv < 3; tv += 0.37f) for (float head = -3; head < 3; head += 0.41f) {
        second[4] = 200; second[5] = 60;
        memcpy(e, first, sizeof(e)); coop_mix(e, second, tv - head);
        float in[3] = { (second[4] - 128) / 127.0f, 0, (second[5] - 128) / 127.0f }, out[3] = { (e[4] - 128) / 127.0f, 0, (e[5] - 128) / 127.0f }, q[4], a[3], b[3];
        astro_look(tv, 0, q); astro_turn(q, in, a);
        astro_look(head, 0, q); astro_turn(q, out, b);
        assert(fabsf(a[0] - b[0]) < 0.02f && fabsf(a[2] - b[2]) < 0.02f);
    }
    assert(coop_axis(128) == 0 && coop_axis(140) == 0 && coop_axis(255) == 1 && coop_axis(0) == -1);
    assert(fabsf(coop_lens(1) - 67.2f) < 0.2f && coop_lens(1.3f) < coop_lens(1));

    // Where they stood in the log of 2026-12-29: the camera behind Astro is then in the robot's head.
    AcV robot = { 0, 1.15f, -35.70f }, hero = { 0.06f, 0.37f, -37.48f };
    for (int walls = 0; walls < 2; walls++) {  // walls: one right next to the camera, so it takes the left shoulder
        CoopView v = { .free = { walls ? 0.1f : 1, 1 } };
        AcV at = {0, 0, 0};
        float yaw = 0, pitch = 0, before = 0;
        for (int i = 0; i < 180; i++) {
            at = (AcV){ 0, 1.3f, -35.70f }; yaw = 0; pitch = -0.35f;
            coop_view(&v, robot, hero, 1 / 60.0f, &at, &yaw, &pitch);
            assert(fabsf(at.x - before) < 0.08f);  // no jump
            before = at.x;
        }
        float to_robot = ac_wrap(atan2f(-(robot.x - at.x), -(robot.z - at.z)) - yaw), to_astro = ac_wrap(atan2f(-(hero.x - at.x), -(hero.z - at.z)) - yaw);
        assert(ac_len(at.x - robot.x, 0, at.z - robot.z) > 1.1f);          // well out of the robot
        assert(fabsf(to_astro) < 0.05f && fabsf(to_robot) > 0.3f && fabsf(to_robot) < 0.75f);  // Astro in the middle, the robot beside him and in the picture (half of it: 0.87)
        assert((walls ? -at.x : at.x) > 0.7f && pitch < 0);
    }
    CoopView v = { .free = {1, 1} };                                       // the robot is far from the camera and from Astro: nothing changes
    AcV at = { 5, 1, 5 };
    float yaw = 0.3f, pitch = -0.2f;
    coop_view(&v, robot, (AcV){ 4.4f, 0, 3.1f }, 1 / 60.0f, &at, &yaw, &pitch);
    assert(fabsf(at.x - 5) < 1e-4f && fabsf(yaw - 0.3f) < 1e-4f && fabsf(pitch + 0.2f) < 1e-4f);

    if (argc > 1) {
        FILE *f = fopen(argv[1], "rb");
        assert(f);
        const uint8_t camera[] = { 0x55, 0x48, 0x89, 0xe5, 0x53, 0x50, 0x48, 0x89, 0xfb, 0x48, 0x8b, 0x03, 0xff, 0x50, 0x50 };
        const uint8_t picture[] = { 0x55, 0x48, 0x89, 0xe5, 0x53, 0x50, 0x48, 0x89, 0xfb, 0x8b, 0x83, 0x34, 0x04, 0x00, 0x00 };
        uint8_t code[15];
        look(f, 0xbab5f0, code, 15); assert(!memcmp(code, camera, 15));
        look(f, 0xcc7280, code, 15); assert(!memcmp(code, picture, 15));
        fclose(f);
    }
    puts("astro-coop: all good");
}
