// Places and sums for co-op in Astro Bot Rescue Mission 1.04 (CUSA12392); the places both mods use are in astro-novr.h.
// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "astro-novr.h"
#include "astro-camera.h"
#define COOP_HOOKS(X) \
    X(0xc68c70, choose_mode)  /* every frame: picks how the picture is shown */ \
    X(0xcda720, game_log)     /* the game's own log line */ \
    X(0xcc8980, head)         /* takes over where the head is and looks */ \
    X(0xcf66d0, physics)      /* moves everything in one room a step further */ \
    X(0x755d70, cart)         /* every frame, a mine cart or boat */ \
    X(0xcc7280, own_picture)  /* (TV, 1 = the TV has its own picture, 0 = it shows the headset's) */ \
    X(0xbab5f0, camera)       /* a camera of the game is about to be used: makes its view and lens from the fields below */
#define COOP_LIVE_MODE 0xa80     // in the main object: how the picture is shown now
#define COOP_VR 0xc              // = in the headset
#define COOP_TV 0x2ed54a8        // -> the TV's own picture; +0x434: is it on
#define COOP_TV_ON 0x434
#define COOP_CAMERA_SCENE 0x10   // in a camera: 0 = main (the headset), 1 = TV, 2 = on top of the TV's
#define COOP_CAMERA_AT 0x30      // place, up and forward, 4 floats each
#define COOP_CAMERA_UP 0x40
#define COOP_CAMERA_AHEAD 0x50
#define COOP_CAMERA_LENS 0x134   // degrees from bottom to top; only in the kind of camera with this table:
#define COOP_CAMERA_KIND 0x16eba58

enum { COOP_CROSS = 0x4000, COOP_SQUARE = 0x8000, COOP_OPTIONS = 8 };

static inline float coop_axis(unsigned char b) {  // -1 to 1, with the middle cut out
    float v = (b - 128) / 127.0f, a = fabsf(v);
    return a < 0.12f ? 0 : v < 0 ? -fminf((a - 0.12f) / 0.88f, 1) : fminf((a - 0.12f) / 0.88f, 1);
}

static inline unsigned char coop_byte(float v) { return (unsigned char)(128 + 127 * fmaxf(-1, fminf(1, v))); }

// The second player walks Astro: their left stick, jump and punch go into the first player's pad, OPTIONS works on both.
// The game takes the stick as seen from the headset, but the second player sees the TV: turned is how far left the TV looks from there.
static inline void coop_mix(unsigned char *entry, const unsigned char *second, float turned) {
    unsigned first, other;
    memcpy(&first, entry, 4);
    memcpy(&other, second, 4);
    first = (first & ~(COOP_CROSS | COOP_SQUARE)) | (other & (COOP_CROSS | COOP_SQUARE | COOP_OPTIONS));
    memcpy(entry, &first, 4);
    float x = (second[4] - 128) / 127.0f, y = -(second[5] - 128) / 127.0f, s = sinf(turned), c = cosf(turned);
    entry[4] = coop_byte(x * c - y * s);
    entry[5] = coop_byte(-(y * c + x * s));
}

static inline float coop_lens(float zoom) { return 2 * atanf(1.262872f / 1.9f / zoom) * 57.29578f; }  // as the picture without VR has it

// The camera behind Astro ends up in the robot's head, or behind its back: Astro is only a metre or two ahead of it. Then the TV looks
// over the robot's shoulder instead, with the robot at the side of the picture and Astro still in the middle.
#define COOP_ASIDE 0.9f  // metres to the side, and as much back
typedef struct { float aside, back; bool left; float free[2]; } CoopView;  // aside: + = right. free: how far the level lets us, right and left, 0 to 1

static inline float coop_in_the_way(AcV robot, AcV camera, AcV hero) {  // 1 = between the camera and Astro, or in the camera, seen from above
    float x = hero.x - camera.x, z = hero.z - camera.z, l = x * x + z * z;
    float t = l > 0 ? ac_clamp(((robot.x - camera.x) * x + (robot.z - camera.z) * z) / l, 0, 1) : 0;
    return ac_clamp((1.1f - ac_len(robot.x - camera.x - t * x, 0, robot.z - camera.z - t * z)) / 0.5f, 0, 1);
}

static inline AcV coop_beside(AcV at, float yaw, float aside, float back) {
    float s = sinf(yaw), c = cosf(yaw);
    return (AcV){ at.x + (c * aside + s * back) * COOP_ASIDE, at.y, at.z + (-s * aside + c * back) * COOP_ASIDE };
}

// yaw + = left, pitch + = up, as everywhere here.
static inline void coop_view(CoopView *v, AcV robot, AcV hero, float dt, AcV *at, float *yaw, float *pitch) {
    if (v->free[!v->left] > v->free[v->left] + 0.3f) v->left = !v->left;
    // shortcut: with walls close on both sides the camera can still be in the robot, lift it over the head if that shows
    float much = fminf(coop_in_the_way(robot, *at, hero), v->free[v->left]), blend = 1 - expf(-4 * dt);
    v->aside += ((v->left ? -much : much) - v->aside) * blend;
    v->back += (much - v->back) * blend;
    float far = ac_len(hero.x - at->x, 0, hero.z - at->z);
    AcV to = { at->x - sinf(*yaw) * far, at->y + tanf(*pitch) * far, at->z - cosf(*yaw) * far };  // the middle of the picture stays there
    *at = coop_beside(*at, *yaw, v->aside, v->back);
    float x = to.x - at->x, y = to.y - at->y, z = to.z - at->z;
    if (ac_len(x, 0, z) < 0.1f) return;
    *yaw = atan2f(-x, -z);
    *pitch = atan2f(y, ac_len(x, 0, z));
}
