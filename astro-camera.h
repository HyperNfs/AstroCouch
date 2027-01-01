// The camera behind Astro: made like the one in Astro Bot (PS5). Only numbers in and out, no game code, so it can be tested anywhere.
// Rewritten in C from ps-river's flat_camera.h (https://github.com/sormy/ps-river), Copyright 2026 shadPS4 Emulator Project.
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <math.h>
#include <stdbool.h>
#include <string.h>

// Places are in the game's world, in metres. Yaw turns left, pitch looks up; both in radians. Forward is -z.
typedef struct { float x, y, z; } AcV;
typedef struct { AcV from, to; float radius; } AcCast;  // a ball pushed through the level; the answer is how far it gets, 0 to 1
enum { AC_LIFTS = 4 };  // how high the camera may go over a wall: not, or one to three steps
enum { AC_GROUND, AC_WALL = 1, AC_OPEN = 5, AC_REACH = 13, AC_ROOM = 14, AC_AHEAD = AC_ROOM + AC_LIFTS, AC_CASTS = AC_AHEAD + 2 };

typedef struct {
    float dt;                        // seconds since the last frame
    float look_x, look_y;            // right stick, -1 to 1, right and up are +
    float move_x, move_y;            // left stick, the same
    bool seen; AcV hero;             // is Astro there, and where
    AcV seat; float seat_yaw;        // where the game puts the player in the level
    float view_yaw, view_pitch;      // where the player looks now, for when the camera is at the seat
    bool aiming; float tilt_x, tilt_y;  // aiming a gadget, and how far the controller was turned for it since the last frame (left and up are +)
    bool close;                      // aiming: to the player's seat, which is the real VR view
    bool cart;                       // Astro rides a mine cart, and hero is the cart's place
    bool seated;                     // Astro sits in the controller, the catapult at a level's end
    bool rings_seen; AcV rings;      // the gold rings there
    bool arena;                      // a boss room: the boss stands where the player's seat looks
} AcIn;

typedef struct {
    // out
    bool following; AcV at; float yaw, pitch, zoom;
    bool loaded;    // the catapult and its rings are there, until Astro has landed
    bool aimed;     // at the seat, turning to the rings by itself: yaw and pitch are to be used there too. Ends when the player aims
    float dark;     // 0 to 1: how black the picture is
    int casts; AcCast cast[AC_CASTS];  // to be answered with ac_answer before the next frame
    // what the casts found
    bool has_floor; float floor, blocked, ahead, openness, reach;  // reach: metres to the level in the middle of the picture
    // The picture itself: the camera behind Astro (at, yaw, pitch, zoom), or on its way to the seat and back.
    AcV eye; float eye_yaw, eye_pitch, eye_zoom;
    bool behind;         // false: the player's seat is used, and the player looks around there
    float aim, aim_for;  // 0 = behind Astro, 1 = at the seat; and the time that takes, 0 to 1
    float look_yaw, look_pitch;  // where the seat's view looks
    // inside
    float seen_for, gone_for, mounted_for;
    AcV hero, velocity, pivot, orbited;
    float turn_was, turn_speed;  // how fast the camera goes around Astro
    float turn, tilt, radius, intrusion, intrusion_speed, free_for, look_in_x, look_in_y, turn_in, idle_for, rest_from, rested, extra;
    float room[AC_LIFTS], lift, lift_speed, lower_for;  // the share of the way that is free at each height, and how far up the camera is
    int lifted;
    float ground, stood, fallen_for, lost_for, across_for, along_for;
    bool resting, side_on, side_turned, falling, brought_back;
    bool riding; float aside, slope;  // in a mine cart: how far the stick turned the view, and how steep the track is
    bool leaving, arriving; AcV seat;  // Astro is gone: on the way to the seat; he is new: slowly from there; where the seat was a frame ago
    float landed_for, still_for;
    AcV fall_last, fall_across;
    float dark_for;
    float wide, quiet_for;  // 0 to 1: how much wider the seat's view is, for a boss; and how long the player has left that view alone
    bool shot, steered; AcV low, high, shot_hero; float rested_for, flown_for;  // where the rings have been, how long Astro lies still after the shot, and how long ago that was
} AstroCam;

#define AC_DEG 0.017453293f
#define AC_UNIT 0.9f  // Astro's size against the PS5 game's, whose numbers these are
#define AC_PITCH_MIN (-40 * AC_DEG)  // pitch inside is + when looking down
#define AC_PITCH_MAX (80 * AC_DEG)
#define AC_PITCH_REST (20 * AC_DEG)
#define AC_PITCH_BOSS (10 * AC_DEG)  // bosses are tall
#define AC_BOSS_ZOOM 0.8504f  // at the seat in a boss room: 76 degrees high instead of 67.2, so the boss and Astro both fit
#define AC_NEAREST (0.9f * AC_UNIT)  // no wall pulls the camera closer to Astro than this
#define AC_TIGHT (0.25f * AC_UNIT)  // but when it would be behind the wall there, up to this
#define AC_GAP 0.1f  // metres to keep from a wall, or its near side is cut open
#define AC_EARLY 0.3f  // seconds: a wall the camera is turning into counts this much before it gets there
#define AC_LIFT_STEP (18 * AC_DEG)
#define AC_AIM_IN 0.6f    // seconds to glide to the seat, and back
#define AC_AIM_BACK 0.6f
#define AC_ARRIVE 1.2f   // and from the seat to behind Astro when he comes into the level
#define AC_LOOK 2.2f      // how fast the stick looks around at the seat: about 125 degrees a second
#define AC_CART_OUT 2.2f  // metres behind a mine cart
#define AC_CART_HOLD 3    // seconds to wait for a crashed one to come back
#define AC_SIGHT 10.0f  // looks this far for the level

static inline float ac_mix(float a, float b, float t) { return a + (b - a) * t; }
static inline float ac_clamp(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
static inline float ac_wrap(float a) { while (a > 3.1415927f) a -= 6.2831853f; while (a < -3.1415927f) a += 6.2831853f; return a; }
static inline float ac_blend(float dt, float time) { return 1 - expf(-dt / time); }
static inline float ac_keep(float x, float to, float keep, float dt) { return to + powf(fmaxf(keep, 0), 60 * dt) * (x - to); }  // keep: share kept each 1/60 s
static inline float ac_ease(float u) { return 0.5f * (1 - cosf(3.1415927f * ac_clamp(u, 0, 1))); }
static inline float ac_len(float x, float y, float z) { return sqrtf(x * x + y * y + z * z); }
static inline float ac_dist(AcV a, AcV b) { return ac_len(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline void ac_approach(AcV *a, AcV to, float t) { a->x = ac_mix(a->x, to.x, t); a->y = ac_mix(a->y, to.y, t); a->z = ac_mix(a->z, to.z, t); }

// How far out the camera belongs at a pitch, and how much the picture is enlarged there: 60 to 50 degrees high, 1 is 67.2 degrees. Returns the share between near and far.
static inline float ac_frame(const AstroCam *c, float tilt, float *radius, float *zoom) {
    float share = powf(ac_clamp((tilt - AC_PITCH_MIN) / (AC_PITCH_MAX - AC_PITCH_MIN), 0, 1), 0.9f);
    *radius = (ac_mix(0.4f, 2.0f, share) + c->extra) * AC_UNIT;
    *zoom = 1.15124f * tanf(30 * AC_DEG) / tanf(ac_mix(60, 50, share) / 2 * AC_DEG);
    return share;
}

static inline void ac_cast(AstroCam *c, AcV from, AcV to) { c->cast[c->casts++] = (AcCast){ from, to, 0.05f * AC_UNIT }; }

// The answers for the casts that were asked for: how far each got.
static inline void ac_answer(AstroCam *c, const AcCast *sent, const float *hit, int n) {
    if (n > AC_GROUND) {
        const AcCast *down = &sent[AC_GROUND];
        c->has_floor = hit[AC_GROUND] < 1;
        c->floor = ac_mix(down->from.y, down->to.y, hit[AC_GROUND]) - down->radius;
    }
    if (n < AC_CASTS) return;
    float first = 1, second = 1;  // one of the four alone is a corner or a thin thing: that does not count
    for (int i = AC_WALL; i < AC_OPEN; i++) {
        if (hit[i] < first) second = first, first = hit[i];
        else second = fminf(second, hit[i]);
    }
    c->blocked = 1 - second;
    c->ahead = 1 - fminf(hit[AC_AHEAD], hit[AC_AHEAD + 1]);
    for (int i = 0; i < AC_LIFTS; i++) c->room[i] = hit[AC_ROOM + i];
    c->openness = 0;
    for (int i = AC_OPEN; i < AC_REACH; i++) c->openness += hit[i] / (AC_REACH - AC_OPEN);
    c->reach = fmaxf(hit[AC_REACH] * AC_SIGHT, 1);
}

static inline void ac_cast_ground(AstroCam *c) {
    ac_cast(c, (AcV){ c->hero.x, c->hero.y + 0.1f * AC_UNIT, c->hero.z }, (AcV){ c->hero.x, c->hero.y - 10 * AC_UNIT, c->hero.z });
}

// Astro falls to the end: the camera stays at its height and looks down after them, until they are back or have landed.
static inline bool ac_fall(AstroCam *c, float dt) {
    float above = c->hero.y - c->floor;
    if (!c->falling) {
        bool near_floor = c->has_floor && above < 3 * AC_UNIT;
        if (near_floor || c->hero.y >= c->stood - AC_UNIT || c->velocity.y >= -5 * AC_UNIT) return false;
        c->falling = true;
        c->landed_for = c->still_for = 0;
        c->fall_last = c->hero;
        c->fall_across = (AcV){ c->at.x - c->hero.x, 0, c->at.z - c->hero.z };
    } else {
        c->landed_for = c->has_floor && above < 0.1f * AC_UNIT ? c->landed_for + dt : 0;
        if (ac_dist(c->hero, c->fall_last) < 0.15f * AC_UNIT) c->still_for += dt;
        else c->fall_last = c->hero, c->still_for = 0;
        c->brought_back = c->hero.y >= c->stood - AC_UNIT;
        if (c->brought_back || c->landed_for >= 1 || c->still_for >= 2) {
            c->falling = c->following = false;  // starts again behind Astro in the next frame
            c->seen_for = 0.5f;
            return true;
        }
    }
    ac_cast_ground(c);
    c->at.x = c->hero.x + c->fall_across.x;
    c->at.z = c->hero.z + c->fall_across.z;
    AcV to = { c->hero.x - c->at.x, c->hero.y - c->at.y, c->hero.z - c->at.z };
    c->yaw = ac_wrap(c->yaw + ac_wrap(atan2f(-to.x, -to.z) - c->yaw) * ac_blend(dt, 1));
    c->pitch += (atan2f(to.y, ac_len(to.x, 0, to.z)) - c->pitch) * ac_blend(dt, 1);
    return true;
}

// The levels are built to be seen from the player's seat: when Astro runs across that view for a while, look along it.
static inline void ac_side(AstroCam *c, const AcIn *in, float x, float z) {
    float out = ac_len(x, 0, z), speed = ac_len(c->velocity.x, 0, c->velocity.z);
    if (out < AC_UNIT || speed < 0.3f * AC_UNIT) return;
    float along = fabsf(c->velocity.x * x + c->velocity.z * z) / out, across = fabsf(c->velocity.x * z - c->velocity.z * x) / out;
    bool sideways = across > 2 * along;
    c->across_for = sideways ? c->across_for + in->dt : 0;
    c->along_for = sideways ? 0 : c->along_for + in->dt;
    if (c->across_for >= 0.5f && !c->side_turned) c->side_on = true;
    else if (c->along_for >= 1) c->side_on = c->side_turned = false;
}

static inline void ac_rotate(AstroCam *c, const AcIn *in) {
    float dt = in->dt, lx = in->look_x, ly = in->look_y;
    c->look_in_x = ac_keep(c->look_in_x, lx, 0.86f, dt);
    c->look_in_y = ac_keep(c->look_in_y, ly, 0.86f, dt);
    float speed = ac_len(c->velocity.x, 0, c->velocity.z) / AC_UNIT;
    float across = fabsf(c->velocity.x * cosf(c->turn) - c->velocity.z * sinf(c->turn)) / AC_UNIT;
    c->turn_in = ac_keep(c->turn_in, in->move_x * fminf(speed, 1) * (1 - fabsf(lx)) * (1 - fabsf(in->move_y) / 2), 0.8f, dt);
    if (lx != 0) c->side_on = false, c->side_turned = true;  // the player turned it: leave it there
    float x = c->hero.x - in->seat.x, z = c->hero.z - in->seat.z;
    if (in->aiming || in->arena) c->side_on = false, c->turn_in = 0;
    else ac_side(c, in, x, z);
    if (in->arena && !in->aiming && lx == 0) c->turn = ac_wrap(c->turn + ac_wrap(in->seat_yaw - c->turn) * ac_blend(dt, 1));
    if (c->side_on) c->turn = ac_wrap(c->turn + ac_wrap(atan2f(-x, -z) - c->turn) * ac_blend(dt, 0.67f));
    else c->turn = ac_wrap(c->turn - (90 * AC_DEG * c->look_in_x + 60 * AC_DEG * fminf(across, 1) * c->turn_in) * dt);

    float tilt = -80 * AC_DEG * c->look_in_y * dt, room = tilt < 0 ? c->tilt - AC_PITCH_MIN : AC_PITCH_MAX - c->tilt;
    c->tilt = ac_clamp(c->tilt + tilt * fminf(1, fmaxf(room, 0) / (20 * AC_DEG)), AC_PITCH_MIN, AC_PITCH_MAX);
    c->turn = ac_wrap(c->turn + in->tilt_x);
    c->tilt = ac_clamp(c->tilt - in->tilt_y, AC_PITCH_MIN, AC_PITCH_MAX);
    if (lx != 0 || ly != 0 || in->aiming) { c->idle_for = 0; c->resting = false; return; }
    c->idle_for += dt;
    if (c->idle_for < 0.5f) return;
    if (!c->resting) c->resting = true, c->rest_from = c->tilt, c->rested = 0;
    c->rested += dt * ac_len(in->move_x, in->move_y, 0);
    c->tilt = ac_mix(c->rest_from, in->arena ? AC_PITCH_BOSS : AC_PITCH_REST, ac_ease(c->rested / 1.5f));
}

// The height the camera follows: the ground under Astro, not the jumps.
static inline void ac_ground(AstroCam *c, float dt) {
    float y = c->hero.y;
    if (!c->has_floor) {
        c->lost_for += dt / (y <= c->ground ? 0.5f : 10);
        c->ground = ac_mix(c->ground, y, ac_ease(c->lost_for));
    } else if (y - c->floor < 0.1f * AC_UNIT) {
        c->ground = c->stood = y;
        c->fallen_for = c->lost_for = 0;
    } else if (c->floor > c->ground) {
        c->ground = ac_keep(c->ground, c->floor, 0.92f, dt);
        c->fallen_for = c->lost_for = 0;
    } else if (y < c->ground) {
        c->lost_for = 0;
        c->fallen_for += dt;
        c->ground = ac_keep(c->ground, y, c->fallen_for < 0.2f ? 0.85f : ac_mix(0.85f, 0.5f, ac_ease((c->fallen_for - 0.2f) / 0.5f)), dt);
    }
    ac_cast_ground(c);
}

static inline void ac_follow(AstroCam *c, float dt, float share) {
    float low = (c->tilt - AC_PITCH_MIN) / (AC_PITCH_MAX - AC_PITCH_MIN), in = c->intrusion / c->radius;
    float weight = fmaxf(low < 0.3f ? 1 - low / 0.3f : 0, in);
    float rise = ac_clamp((c->hero.y - (1 - weight) * 0.35f * AC_UNIT - c->ground) / (ac_mix(3, 0.1f, weight) * AC_UNIT), 0, 1);
    float height = c->ground + sinf(rise * 1.5707963f) * (c->hero.y - c->ground);
    float across = 1 - powf(fminf(ac_len(c->velocity.x, 0, c->velocity.z) / AC_UNIT / 5, 1), 3);
    float up = 1 - powf(fminf(fmaxf(0, -c->velocity.y) / AC_UNIT / 5, 1), 3);
    if (in > 0.85f) up *= (1 - in) / 0.15f;
    if (share < 0.5f) up *= share / 0.5f;
    c->pivot.x = ac_keep(c->pivot.x, c->hero.x + c->velocity.x * dt, across * 0.85f, dt);
    c->pivot.z = ac_keep(c->pivot.z, c->hero.z + c->velocity.z * dt, across * 0.85f, dt);
    c->pivot.y = ac_keep(c->pivot.y, height, up * 0.95f, dt);
}

static inline AcV ac_back(float yaw, float tilt) { return (AcV){ sinf(yaw) * cosf(tilt), sinf(tilt), cosf(yaw) * cosf(tilt) }; }

// Goes to a place softly, starting and stopping without a jerk, in about twice the time given.
static inline float ac_spring(float x, float *speed, float to, float time, float dt) {
    float w = 2 / time, e = expf(-w * dt), d = x - to, v = (*speed + w * d) * dt;
    *speed = (*speed - w * v) * e;
    return to + (d + v) * e;
}

static inline float ac_lift(const AstroCam *c, int steps) { return fminf(steps * AC_LIFT_STEP, fmaxf(0, 70 * AC_DEG - c->tilt)); }

// A wall behind Astro: the camera first rises to look over Astro's head, as far as there is more room up there. Only what is still
// missing pulls it in, softly and never right up to Astro's back. It goes back slowly, once the way has been free for a moment.
static inline void ac_walls(AstroCam *c, const AcIn *in) {
    float dt = in->dt;
    int best = 0;
    float worth = 0;
    for (int i = 0; i < AC_LIFTS && c->tilt > 0 && c->room[0] < (c->lifted ? 0.8f : 0.7f); i++) {
        float dear = fminf(1, c->room[0] / 0.5f);  // right at a wall every bit counts: only looking down from above works there
        float w = fminf(c->room[i], 0.7f) - dear * 0.05f * i + (i == c->lifted ? dear * 0.06f : 0);  // no higher than needed, and no back and forth
        if (w > worth) best = i, worth = w;
    }
    c->lower_for = best < c->lifted ? c->lower_for + dt : 0;
    if (best > c->lifted || c->lower_for > 0.4f) c->lifted = best;
    c->lift = ac_spring(c->lift, &c->lift_speed, ac_lift(c, c->lifted), ac_lift(c, c->lifted) < c->lift ? 0.55f : 0.3f, dt);

    // Soft means late, and late is inside the wall: so it starts before the wall is there.
    if (dt > 0) c->turn_speed = ac_mix(c->turn_speed, ac_clamp(ac_wrap(c->turn - c->turn_was) / dt, -4, 4), ac_blend(dt, 0.05f));
    c->turn_was = c->turn;
    float needed = fminf(c->radius * fmaxf(c->blocked, c->ahead), fmaxf(0, c->radius - AC_NEAREST));
    const float was = c->intrusion;
    c->free_for = needed > c->intrusion - 0.02f ? 0 : c->free_for + dt;
    if (c->free_for == 0) c->intrusion = ac_spring(c->intrusion, &c->intrusion_speed, needed, 0.16f, dt);
    else c->intrusion = ac_spring(c->intrusion, &c->intrusion_speed, c->free_for < 0.25f ? c->intrusion : needed, 0.5f, dt);
    // What is still too far out goes in, in a narrow place also closer to Astro: better close than behind the wall. At 1 m/s, as rising may
    // solve it; what will be missing up there too at 3 m/s.
    float most = fminf(c->radius * c->blocked + (c->blocked > 0 ? AC_GAP : 0), fmaxf(0, c->radius - AC_TIGHT)), room = c->room[c->lifted];
    if (c->intrusion < most) c->intrusion = fminf(most, c->intrusion + 1 * dt);
    if (room < 1) c->intrusion = fmaxf(c->intrusion, fminf(fminf(most, c->radius * (1 - room) + AC_GAP), was + 3 * dt));
    c->intrusion = ac_clamp(c->intrusion, 0, c->radius);
    const float a = 4 * AC_DEG, u = 2.25f * AC_DEG, length = c->radius / (cosf(a) * cosf(u));
    for (int i = 0; i < 4; i++) {
        AcV way = ac_back(c->turn + (i & 1 ? a : -a), c->tilt + c->lift + (i & 2 ? u : -u));
        ac_cast(c, c->orbited, (AcV){ c->orbited.x + way.x * length, c->orbited.y + way.y * length, c->orbited.z + way.z * length });
    }
    AcV from = { c->hero.x, c->hero.y + AC_UNIT, c->hero.z };  // how open it is around Astro
    for (int i = 0; i < AC_REACH - AC_OPEN; i++) {
        float way = 6.2831853f * i / (AC_REACH - AC_OPEN);
        ac_cast(c, from, (AcV){ from.x + sinf(way) * 3 * AC_UNIT, from.y, from.z + cosf(way) * 3 * AC_UNIT });
    }
    AcV back = ac_back(c->turn, c->tilt + c->lift);
    ac_cast(c, c->at, (AcV){ c->at.x - back.x * AC_SIGHT, c->at.y - back.y * AC_SIGHT, c->at.z - back.z * AC_SIGHT });
    for (int i = 0; i < AC_LIFTS; i++) {
        AcV way = ac_back(c->turn, c->tilt + ac_lift(c, i));
        ac_cast(c, c->orbited, (AcV){ c->orbited.x + way.x * c->radius, c->orbited.y + way.y * c->radius, c->orbited.z + way.z * c->radius });
    }
    for (int i = 1; i <= 2; i++) {
        float soon = AC_EARLY * i / 2;
        AcV way = ac_back(c->turn + c->turn_speed * soon, c->tilt + c->lift), then = { c->orbited.x + c->velocity.x * soon, c->orbited.y, c->orbited.z + c->velocity.z * soon };
        ac_cast(c, c->orbited, (AcV){ then.x + way.x * c->radius, then.y + way.y * c->radius, then.z + way.z * c->radius });
    }
}

static inline void ac_behind(AstroCam *c, const AcIn *in) {
    float dt = in->dt, zoom, radius;
    if (!c->following) {
        c->hero = c->pivot = in->hero;
        c->velocity = (AcV){ 0, 0, 0 };
        c->turn = c->brought_back ? in->seat_yaw : atan2f(-(in->hero.x - c->at.x), -(in->hero.z - c->at.z));
        c->tilt = in->arena ? AC_PITCH_BOSS : AC_PITCH_REST;
        c->ground = c->stood = in->hero.y;
        c->turn_was = c->turn;
        c->turn_speed = c->ahead = c->intrusion = c->intrusion_speed = c->free_for = c->lift = c->lift_speed = c->lower_for = c->look_in_x = c->look_in_y = c->turn_in = c->idle_for = c->mounted_for = 0;
        c->lifted = 0;
        for (int i = 0; i < AC_LIFTS; i++) c->room[i] = 1;
        c->blocked = c->across_for = c->along_for = c->fallen_for = c->lost_for = 0;
        c->resting = c->side_on = c->side_turned = c->brought_back = c->has_floor = false;
        ac_frame(c, c->tilt, &c->radius, &zoom);
        c->following = true;
    }
    c->mounted_for += dt;
    if (dt > 0) {
        AcV moved = { (in->hero.x - c->hero.x) / dt, (in->hero.y - c->hero.y) / dt, (in->hero.z - c->hero.z) / dt };
        ac_approach(&c->velocity, moved, ac_blend(dt, 0.1f));
    }
    c->hero = in->hero;
    if (ac_fall(c, dt)) return;
    ac_rotate(c, in);
    ac_ground(c, dt);
    float share = ac_frame(c, c->tilt, &radius, &zoom);
    if (radius < c->radius) c->intrusion = fmaxf(0, c->intrusion - (c->radius - radius));
    c->radius = radius;
    ac_follow(c, dt, share);
    c->orbited = (AcV){ c->pivot.x, c->pivot.y + ac_mix(ac_mix(0.28f, 0.5f, share), 0.175f, c->intrusion / c->radius) * AC_UNIT, c->pivot.z };
    ac_walls(c, in);
    AcV back = ac_back(c->turn, c->tilt + c->lift);
    float out = c->radius - c->intrusion;
    AcV target = { c->orbited.x + back.x * out, c->orbited.y + back.y * out, c->orbited.z + back.z * out };
    if (c->mounted_for < 0.7f && ac_dist(target, c->at) < 3 * AC_UNIT) ac_approach(&c->at, target, ac_blend(dt, 0.15f));
    else c->at = target;
    AcV to = { c->orbited.x - c->at.x, c->orbited.y - c->at.y, c->orbited.z - c->at.z };
    c->yaw = atan2f(-to.x, -to.z);
    c->pitch = atan2f(to.y, ac_len(to.x, 0, to.z));
    c->zoom = ac_mix(c->zoom, zoom, ac_blend(dt, 0.4f));
}

// Behind a mine cart, looking along the track like the seat, which rides behind it and turns with the curves. The stick looks
// around for as long as it is held. No balls are cast here, so no walls and no falls.
static inline void ac_cart(AstroCam *c, const AcIn *in) {
    float dt = in->dt;
    AcV moved = { in->hero.x - c->hero.x, in->hero.y - c->hero.y, in->hero.z - c->hero.z };
    bool anew = !c->riding || !c->following, jumped = ac_len(moved.x, moved.y, moved.z) > 3;  // put back on the track after a crash
    if (anew) c->turn = in->seat_yaw, c->aside = c->slope = c->mounted_for = c->look_in_y = 0;
    if (anew || jumped) c->velocity = (AcV){ 0, 0, 0 };
    else if (dt > 0) ac_approach(&c->velocity, (AcV){ moved.x / dt, moved.y / dt, moved.z / dt }, ac_blend(dt, 0.1f));
    c->riding = c->following = true;
    c->falling = c->side_on = false;
    c->hero = in->hero;
    c->mounted_for += dt;
    c->turn = ac_wrap(c->turn + ac_wrap(in->seat_yaw - c->turn) * (jumped ? 1 : ac_blend(dt, 0.15f)));
    c->aside += (-1.2f * in->look_x - c->aside) * ac_blend(dt, 0.2f);
    c->look_in_y += (in->look_y - c->look_in_y) * ac_blend(dt, 0.2f);
    float across = ac_len(c->velocity.x, 0, c->velocity.z), steep = across > 1 ? ac_clamp(atan2f(-c->velocity.y, across), -0.5f, 0.8f) : 0;
    c->slope += (steep - c->slope) * ac_blend(dt, 0.4f);  // slow: a jump is no slope
    c->tilt = ac_clamp(AC_PITCH_REST + c->slope - 0.5f * c->look_in_y, -0.2f, 1.2f);
    AcV back = ac_back(c->turn + c->aside, c->tilt), mid = { c->hero.x, c->hero.y + 0.3f, c->hero.z };
    AcV to = { mid.x + back.x * AC_CART_OUT, mid.y + back.y * AC_CART_OUT, mid.z + back.z * AC_CART_OUT };
    // Comes from where it was, along with the cart: the way left gets shorter, however fast the cart is.
    float left = jumped ? 0 : ac_clamp(1 - c->mounted_for / 0.8f, 0, 1);
    if (anew) c->orbited = (AcV){ c->at.x - to.x, c->at.y - to.y, c->at.z - to.z };
    if (jumped) c->mounted_for = 1;
    left = ac_ease(left);
    c->at = (AcV){ to.x + c->orbited.x * left, to.y + c->orbited.y * left, to.z + c->orbited.z * left };
    c->yaw = ac_wrap(c->turn + c->aside);
    c->pitch = -c->tilt;
    c->zoom = ac_mix(c->zoom, 1.15f, ac_blend(dt, 0.4f));  // 60 degrees high
    c->reach = 4;
}

// The end of a level: Astro is shot at the rings from the seat, which is used until Astro has landed.
static inline bool ac_shot(AstroCam *c, const AcIn *in) {
    bool swings = c->shot && ac_dist(c->low, c->high) >= 0.5f;
    if (in->rings_seen) {
        AcV r = in->rings;
        if (!c->shot) c->shot = true, c->low = c->high = r;
        c->low = (AcV){ fminf(c->low.x, r.x), fminf(c->low.y, r.y), fminf(c->low.z, r.z) };
        c->high = (AcV){ fmaxf(c->high.x, r.x), fmaxf(c->high.y, r.y), fmaxf(c->high.z, r.z) };
        c->rested_for = c->flown_for = 0;
    } else if (c->shot && !swings) c->shot = false;
    else if (c->shot && ((c->flown_for += in->dt) > 5 || in->seen)) {
        c->rested_for = !in->seen || ac_dist(in->hero, c->shot_hero) < 0.2f * in->dt ? c->rested_for + in->dt : 0;
        if (c->rested_for >= 0.5f) c->shot = false;
    }
    if (in->seen) c->shot_hero = in->hero;
    if (!c->shot) c->steered = false;
    else if (in->look_x != 0 || in->look_y != 0 || in->aiming) c->steered = true;
    return c->shot && swings;
}

// Turns the seat's view to the middle of the rings' swing.
static inline void ac_look_at_rings(const AstroCam *c, const AcIn *in, float *yaw, float *pitch) {
    float t = ac_blend(in->dt, 0.5f), x = (c->low.x + c->high.x) / 2 - in->seat.x, y = (c->low.y + c->high.y) / 2 - in->seat.y, z = (c->low.z + c->high.z) / 2 - in->seat.z;
    *yaw = ac_wrap(*yaw + ac_wrap(atan2f(-x, -z) - *yaw) * t);
    *pitch += (atan2f(y, ac_len(x, 0, z)) - *pitch) * t;
}

// A fall to the end turns the picture black, until a moment after Astro is back.
static inline void ac_fade(AstroCam *c, const AcIn *in) {
    bool end = c->falling && (!in->seen || c->hero.y < c->stood - 8 * AC_UNIT);
    c->dark_for = end ? 0.4f : fmaxf(0, c->dark_for - in->dt);
    c->dark = ac_clamp(c->dark + (end || c->dark_for > 0 ? in->dt / 0.4f : -in->dt / 0.5f), 0, 1);
}

// From the seat, look at what was in the middle of the picture, or at Astro if that is too near or below the seat.
static inline void ac_look_from_seat(AstroCam *c, const AcIn *in) {
    AcV back = ac_back(c->yaw, -c->pitch), at = c->hero;
    float far = ac_clamp(c->reach, 1, 4);
    AcV middle = { c->at.x - back.x * far, c->at.y - back.y * far, c->at.z - back.z * far };
    if (ac_len(middle.x - in->seat.x, 0, middle.z - in->seat.z) > 1) at = middle;
    float x = at.x - in->seat.x, y = at.y - in->seat.y, z = at.z - in->seat.z;
    c->look_yaw = ac_len(x, 0, z) > 0.1f ? atan2f(-x, -z) : in->seat_yaw;
    c->look_pitch = ac_clamp(atan2f(y, ac_len(x, 0, z)), -1.4f, 1.4f);
}

// A boss room is played from the seat. When the player leaves the view alone for a second it turns back to the boss, or stays if a
// gadget points there, but only as far as Astro is still well inside the picture. yaw is in the world.
static inline void ac_watch_boss(AstroCam *c, const AcIn *in, bool busy, bool armed, float *yaw, float *pitch) {
    c->quiet_for = busy || !in->seen ? 0 : c->quiet_for + in->dt;
    if (c->quiet_for < 1) return;
    float x = in->hero.x - in->seat.x, y = in->hero.y - in->seat.y, z = in->hero.z - in->seat.z, far = ac_len(x, 0, z);
    float astro_yaw = far > 0.3f ? atan2f(-x, -z) : in->seat_yaw, astro_pitch = atan2f(y, fmaxf(far, 0.3f)), t = ac_blend(in->dt, 0.6f);
    float to_yaw = astro_yaw + ac_clamp(ac_wrap((armed ? *yaw : in->seat_yaw) - astro_yaw), -40 * AC_DEG, 40 * AC_DEG);
    float to_pitch = ac_clamp(ac_clamp(armed ? *pitch : 0, astro_pitch - 20 * AC_DEG, astro_pitch + 31 * AC_DEG), -40 * AC_DEG, 40 * AC_DEG);
    *yaw = ac_wrap(*yaw + ac_wrap(to_yaw - *yaw) * t);
    *pitch += (to_pitch - *pitch) * t;
}

// Between behind Astro and the seat. The camera behind Astro goes on by itself all the time, so there is a place to come back to.
static inline void ac_glide(AstroCam *c, const AcIn *in) {
    bool close = in->close || in->seated || c->loaded || c->leaving;
    c->wide += ((in->arena ? 1 : 0) - c->wide) * ac_blend(in->dt, 0.5f);
    float seat_zoom = ac_mix(1, AC_BOSS_ZOOM, c->wide);
    c->aimed = c->loaded && !c->steered;
    if (!c->following) {
        c->aim = c->aim_for = 1;  // the glide to Astro starts at the seat, once he is there and the player does not aim
        c->arriving = true;
        c->behind = false;
        if (c->aimed) c->yaw = in->view_yaw, c->pitch = in->view_pitch, ac_look_at_rings(c, in, &c->yaw, &c->pitch);
        c->eye = c->at; c->eye_yaw = c->yaw; c->eye_pitch = c->pitch; c->eye_zoom = seat_zoom;
        return;
    }
    if (c->aim_for >= 1) c->look_yaw = in->view_yaw, c->look_pitch = in->view_pitch;
    else if (close && c->aim_for <= 0) ac_look_from_seat(c, in);
    else if (close) {
        if (c->aimed) ac_look_at_rings(c, in, &c->look_yaw, &c->look_pitch);
        c->look_yaw = ac_wrap(c->look_yaw - in->look_x * AC_LOOK * in->dt + in->tilt_x);
        c->look_pitch = ac_clamp(c->look_pitch + in->look_y * AC_LOOK * in->dt + in->tilt_y, -1.4f, 1.4f);
    }
    c->aim_for = ac_clamp(c->aim_for + (close ? in->dt / AC_AIM_IN : -in->dt / (c->arriving ? AC_ARRIVE : AC_AIM_BACK)), 0, 1);
    if (c->aim_for <= 0) c->arriving = false;
    c->aim = ac_ease(c->aim_for);
    c->behind = c->aim_for < 1;
    if (!c->behind) c->turn = c->look_yaw;  // comes back looking the same way
    c->eye = (AcV){ ac_mix(c->at.x, in->seat.x, c->aim), ac_mix(c->at.y, in->seat.y, c->aim), ac_mix(c->at.z, in->seat.z, c->aim) };
    c->eye_yaw = ac_wrap(c->yaw + ac_wrap(c->look_yaw - c->yaw) * c->aim);
    c->eye_pitch = ac_mix(c->pitch, c->look_pitch, c->aim);
    c->eye_zoom = ac_mix(c->zoom, seat_zoom, c->aim);
    if (!c->behind && (in->seated || c->loaded || c->leaving)) c->following = false, c->at = in->seat, c->zoom = 1;  // starts again from here once Astro is back
}

static inline void ac_move(AstroCam *c, const AcIn *in);
// Once a frame. Afterwards c->behind says whether to use c->eye; if not, the player's seat is used.
static inline void ac_step(AstroCam *c, const AcIn *in) {
    AcIn astro = *in;
    if (in->close) astro.look_x = astro.look_y = astro.tilt_x = astro.tilt_y = 0, astro.aiming = true;  // these turn the view at the seat
    ac_move(c, &astro);
    ac_fade(c, in);
    ac_glide(c, in);
    c->seat = in->seat;
}

static inline void ac_move(AstroCam *c, const AcIn *in) {
    c->casts = 0;
    c->seen_for = in->seen ? c->seen_for + in->dt : 0;
    c->gone_for = in->seen ? 0 : c->gone_for + in->dt;
    c->extra = ac_keep(c->extra, in->arena ? 1 : ac_clamp(2 * c->openness - 1, 0, 1), 0.98f, in->dt);  // further out in the open
    c->loaded = ac_shot(c, in);
    c->leaving = false;
    if (c->following && (in->seated || c->loaded)) { c->falling = false; return; }  // stays until the glide to the seat is done
    if (!c->loaded && in->seen && in->cart) { ac_cart(c, in); return; }
    if (c->riding && c->following && !in->seen && c->gone_for < AC_CART_HOLD && ac_dist(in->seat, c->seat) < 3) {  // crashed: go on with the seat
        c->at.x += in->seat.x - c->seat.x; c->at.y += in->seat.y - c->seat.y; c->at.z += in->seat.z - c->seat.z;
        return;
    }
    if (c->riding) c->riding = c->following = false;  // on foot again: starts anew, from where the camera is
    if (!c->loaded && in->seen && (c->following || c->seen_for >= 0.5f)) { ac_behind(c, in); return; }
    if (c->following && c->gone_for < (c->falling ? 3 : 0.3f)) return;  // lost for a moment, or fallen to the end: hold
    if (c->following && !c->falling && ac_dist(in->seat, c->seat) < 3) { c->leaving = true; return; }  // not into the next level
    c->following = c->falling = false;
    c->at = in->seat;
    c->zoom = 1;
}
