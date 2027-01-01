// Host check of the camera behind Astro, in a made-up level: a floor, and maybe a wall behind the camera.
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include "astro-novr.h"
#include "astro-camera.h"

static float g_floor = -1, g_wall = 1e9f;

static float push(AcCast c) {
    float first = 1, t;
    if (c.to.y != c.from.y && (t = (g_floor + c.radius - c.from.y) / (c.to.y - c.from.y)) >= 0 && t < first) first = t;
    if (c.to.z != c.from.z && (t = (g_wall - c.radius - c.from.z) / (c.to.z - c.from.z)) >= 0 && t < first) first = t;
    return first;
}

static void run(AstroCam *c, AcIn *in, float seconds, AcV speed) {
    for (int i = 0; i < seconds * 60; i++) {
        float hit[AC_CASTS];
        in->dt = 1 / 60.0f;
        in->hero.x += speed.x * in->dt; in->hero.y += speed.y * in->dt; in->hero.z += speed.z * in->dt;
        for (int k = 0; k < c->casts; k++) hit[k] = push(c->cast[k]);
        ac_answer(c, c->cast, hit, c->casts);
        ac_step(c, in);
        assert(c->casts <= AC_CASTS && isfinite(c->at.x + c->at.y + c->at.z + c->yaw + c->pitch + c->zoom));
    }
}

int main(void) {
    float half = tanf(30 * AC_DEG), corner = ASTRO_NEAR * ac_len(1, half, half * 16 / 9);
    assert(corner < 0.05f * AC_UNIT);  // no wall the camera's ball slides along reaches into the picture's cut, at its widest
    const AcV still = {0, 0, 0};
    AstroCam c = { .zoom = 1 };
    AcIn in = { .hero = {0, -1, -3}, .seat = {0, 0, 0} };
    run(&c, &in, 1, still);
    assert(!c.following && c.at.z == 0);                       // nobody to follow: at the seat
    in.seen = true;
    run(&c, &in, 0.3f, still); assert(!c.following);
    run(&c, &in, 4, still); assert(c.following);
    assert(c.at.z > in.hero.z + 0.5f && c.at.y > in.hero.y && fabsf(c.at.x) < 0.01f && c.pitch < 0);  // behind and above, looking down
    float far_out = ac_dist(c.at, c.hero);
    assert(far_out > 1 && far_out < 3.2f);

    in.look_x = 1; run(&c, &in, 1, still); in.look_x = 0;     // stick right turns right, and it stays
    float turned = c.yaw;
    assert(turned < -1.2f && turned > -1.7f);
    run(&c, &in, 2, still); assert(fabsf(c.yaw - turned) < 0.2f);
    in.look_y = 1; run(&c, &in, 1, still); in.look_y = 0;     // stick up looks up
    assert(c.pitch > 0.2f);
    in.move_y = 1; run(&c, &in, 4, (AcV){1, 0, 0}); in.move_y = 0;  // running on, it comes back to rest
    assert(c.pitch < -0.1f && ac_dist(c.at, c.hero) < 4);

    AstroCam round = { .zoom = 1 };                               // once around with a wall 0.6 m behind Astro: never behind the wall
    AcIn ri = { .seen = true, .hero = {0, -1, -3} };
    run(&round, &ri, 5, still);
    g_wall = ri.hero.z + 0.6f;
    run(&round, &ri, 2, still);
    ri.look_x = 1;
    float past = -9;
    for (int i = 0; i < 480; i++) { run(&round, &ri, 1 / 60.0f, still); past = fmaxf(past, round.at.z - g_wall); }
    printf("once around at a wall: at best %.2f m from it\n", -past);
    assert(past < -0.05f);
    g_wall = ri.hero.z + 0.2f;                                 // the same right at the wall, where only looking down from above fits: out of it within half a second
    float behind = 0, longest = 0;
    for (int i = 0; i < 960; i++) { run(&round, &ri, 1 / 60.0f, still); behind = round.at.z > g_wall ? behind + 1 / 60.0f : 0; longest = fmaxf(longest, behind); }
    printf("once around right at a wall: at most %.2f s behind it\n", longest);
    assert(longest < 0.5f);
    g_wall = 1e9f;

    AstroCam j = { .zoom = 1 };
    AcIn ji = { .seen = true, .hero = {0, -1, -3} };
    run(&j, &ji, 5, still);
    float height = j.at.y;
    run(&j, &ji, 0.25f, (AcV){0, 2, 0});                       // a jump of half a metre
    assert(fabsf(j.at.y - height) < 0.25f);
    run(&j, &ji, 0.25f, (AcV){0, -2, 0});
    run(&j, &ji, 3, still);
    float out = ac_dist(j.at, j.hero);
    g_wall = ji.hero.z + 0.5f;                                 // a wall close behind Astro
    float nearest = 9, jump = 0, start = j.pitch;
    for (int i = 0; i < 120; i++) {
        AcV was = j.at;
        run(&j, &ji, 1 / 60.0f, still);
        nearest = fminf(nearest, ac_dist(j.at, j.hero)); jump = fmaxf(jump, ac_dist(j.at, was));
    }
    printf("wall at 0.5 m: nearest %.2f of %.2f m, at most %.3f m a frame, looks %.0f degrees further down\n", nearest, out, jump, (start - j.pitch) / AC_DEG);
    assert(nearest > 0.75f && nearest < out && jump < 0.12f && j.lift > 15 * AC_DEG && j.pitch < start - 10 * AC_DEG);  // softly, over Astro's head, not into the back
    g_wall = 1e9f;
    jump = 0;
    for (int i = 0; i < 300; i++) { AcV was = j.at; run(&j, &ji, 1 / 60.0f, still); jump = fmaxf(jump, ac_dist(j.at, was)); }
    assert(ac_dist(j.at, j.hero) > out - 0.2f && jump < 0.05f && j.lift < 0.02f);  // gone: slowly out and down again
    float hit[AC_CASTS];
    for (int i = 0; i < AC_CASTS; i++) hit[i] = 1;
    AstroCam one = j;
    hit[AC_WALL + 2] = 0.3f; ac_answer(&one, j.cast, hit, AC_CASTS); assert(one.blocked == 0);  // a thin thing does nothing
    hit[AC_WALL + 1] = 0.5f; ac_answer(&one, j.cast, hit, AC_CASTS); assert(one.blocked == 0.5f);
    ji.move_y = 1; run(&j, &ji, 3, still);

    float top = j.at.y;
    g_floor = -100;
    run(&j, &ji, 1.5f, (AcV){0, -9, 0});                       // off the edge: the camera stays up and looks down
    assert(j.dark == 1);
    assert(j.falling && j.following && j.at.y > top - 4.5f && j.pitch < -0.7f);
    ji.seen = false; run(&j, &ji, 1, still); assert(j.following && j.dark == 1);
    ji.seen = true; ji.hero = (AcV){0, -1, -3}; g_floor = -1;  // brought back
    run(&j, &ji, 3, still);
    assert(j.following && !j.falling && ac_dist(j.at, j.hero) < 3.2f && j.dark == 0);
    ji.seen = false; run(&j, &ji, 4, still); assert(!j.following);

    AstroCam s = { .zoom = 1 };
    AcIn si = { .seen = true, .hero = {-3, -1, -4}, .move_x = 1 };
    si.move_x = 0; run(&s, &si, 2, still);
    si.move_x = 1; run(&s, &si, 4, (AcV){1.5f, 0, 0});         // running across the seat's view: looked at along it
    assert(fabsf(s.yaw - atan2f(-s.hero.x, -s.hero.z)) < 0.3f);

    // L2: glides to the player's seat and back, and never jumps, also turned around, let go halfway, and with Astro walking on meanwhile
    for (int kind = 0; kind < 3; kind++) {
        AstroCam a = { .zoom = 1 };
        AcIn ai = { .seen = true, .hero = {0, -1, -3}, .view_yaw = 9 };
        run(&a, &ai, 4, still);
        if (kind) { ai.look_x = 1; run(&a, &ai, 1.5f, still); ai.look_x = 0; run(&a, &ai, 1, still); }
        assert(a.behind && a.aim == 0 && ac_dist(a.eye, a.at) == 0 && a.eye_yaw == a.yaw && a.eye_pitch == a.pitch);
        const float turned = kind ? 3.2f : 0.5f;
        float arrived = 0;
        for (int i = 0; i < 240; i++) {
            AcV old = a.eye;
            float pitch = a.eye_pitch, yaw = a.eye_yaw;
            ai.close = ai.aiming = i < (kind == 2 ? 15 : 120);
            run(&a, &ai, 0.016f, kind ? still : (AcV){0, 0, -0.3f});  // one frame
            if (a.behind) {
                ai.view_yaw = a.eye_yaw; ai.view_pitch = a.eye_pitch;  // as move_camera does
                assert(ac_dist(old, a.eye) < 0.05f * ac_dist(a.at, ai.seat) + 0.03f && fabsf(a.eye_pitch - pitch) < 0.08f && fabsf(ac_wrap(a.eye_yaw - yaw)) < 0.05f * turned + 0.01f);
            } else {
                if (!arrived) arrived = i / 60.0f, assert(ac_dist(old, ai.seat) < 0.05f);
                a.eye = ai.seat;
                a.eye_yaw = ai.view_yaw += 0.005f;  // the player looks around
                a.eye_pitch = ai.view_pitch;
                assert(ai.close);
            }
        }
        assert(kind == 2 ? !arrived : arrived > 0.4f && arrived < 0.8f);
        assert(a.behind && a.aim == 0 && ac_dist(a.at, a.hero) < 3.2f);
        if (kind != 2) assert(fabsf(ac_wrap(a.yaw - ai.view_yaw)) < 0.05f);  // back behind Astro, still looking the way the player looked
    }
    AstroCam m = { .zoom = 1 };                                // Astro comes while the player aims: no glide until they let go
    AcIn mi = { .seen = true, .close = true, .aiming = true, .hero = {0, -1, -3} };
    run(&m, &mi, 2, still); assert(m.following && !m.behind);
    AcV up = { 0, 0, -2 };                                     // looks from the seat at what was in the middle, here straight ahead and level
    AstroCam l = { .at = {0, 0, 1}, .reach = 4, .hero = up }; ac_look_from_seat(&l, &mi); assert(fabsf(l.look_yaw) < 0.01f && fabsf(l.look_pitch) < 0.01f);
    l.yaw = 3.1415927f; ac_look_from_seat(&l, &mi); assert(fabsf(fabsf(l.look_yaw) - 3.1415927f) < 0.01f);

    // the catapult: Astro hops in, a glide to the seat, which turns to the middle of the rings' swing until the player aims
    AstroCam g = { .zoom = 1 };
    AcIn gi = { .seen = true, .hero = {0, -1, -3}, .rings = {0, 3, -4} };
    run(&g, &gi, 3, still); assert(g.behind);
    gi.seen = false; gi.seated = true;
    int glide = 0;
    for (int i = 0; i < 420; i++) {
        AcV old = g.eye;
        float yaw = g.eye_yaw;
        gi.rings_seen = i > 60;
        gi.rings.x = 2 + 2 * sinf(i / 20.0f);
        run(&g, &gi, 0.016f, still);
        if (g.behind) glide++; else g.eye = gi.seat;
        assert(ac_dist(old, g.eye) < 0.2f && fabsf(ac_wrap(g.eye_yaw - yaw)) < 0.1f);
        if (g.behind || g.aimed) gi.view_yaw = g.eye_yaw, gi.view_pitch = g.eye_pitch;
    }
    assert(glide > 25 && glide < 45);
    assert(g.loaded && g.aimed && !g.following && fabsf(g.yaw - atan2f(-2, 4)) < 0.03f && fabsf(g.pitch - atan2f(3, sqrtf(20))) < 0.03f);
    gi.look_x = 1; run(&g, &gi, 0.1f, still); gi.look_x = 0;   // the stick takes over, for good
    run(&g, &gi, 1, still); assert(g.loaded && !g.aimed);
    gi.rings_seen = gi.seated = false;                         // shot: neither is seen for a moment
    run(&g, &gi, 2, still); assert(g.loaded && !g.behind);
    gi.seen = true; gi.hero = (AcV){0, 1, -1};
    run(&g, &gi, 1, (AcV){1, 1, -2}); assert(g.loaded);        // flies: watched until Astro has landed, then a glide back
    AcV eye = gi.seat;
    for (int i = 0; i < 180; i++) {
        run(&g, &gi, 0.016f, still);
        if (!g.behind) g.eye = gi.seat;
        assert(ac_dist(eye, g.eye) < 0.3f);
        eye = g.eye;
    }
    assert(!g.loaded && g.behind && g.aim == 0);
    // a level: starts at the seat, glides behind Astro when he has come out, back to the seat when he is gone, and never jumps
    AstroCam v = { .zoom = 1 };
    AcIn vi = { .hero = {0, -1, -3} };
    int stages = 0;
    for (int i = 0; i < 900; i++) {
        AcV old = v.eye;
        vi.seen = i >= 120 && i < 600;
        run(&v, &vi, 0.016f, still);
        if (!v.behind) v.eye = vi.seat;
        assert(ac_dist(old, v.eye) < 0.12f);
        if (i == 119) assert(!v.behind), stages++;
        if (i == 180) assert(v.behind && v.aim > 0.2f && v.aim < 0.95f), stages++;
        if (i == 400) assert(v.behind && v.aim == 0), stages++;
        if (i == 590) vi.view_yaw = v.eye_yaw;
        if (i == 635) assert(v.behind && v.leaving && v.aim > 0), stages++;
        if (i == 899) assert(!v.behind && !v.following), stages++;
    }
    assert(stages == 5);
    vi.seen = true; run(&v, &vi, 4, still); assert(v.behind && v.aim == 0);
    vi.seen = false; vi.seat = (AcV){0, 0, -200};              // the next level: a cut, not a flight there
    run(&v, &vi, 0.016f, still);
    vi.dt = 0.4f; ac_step(&v, &vi); v.seat = (AcV){0, 0, 0}; ac_step(&v, &vi); assert(!v.following && !v.behind);

    AstroCam p = { .zoom = 1 };                                // 60 degrees high looking up all the way, 50 looking down
    float r1, z1, r2, z2;
    ac_frame(&p, AC_PITCH_MIN, &r1, &z1); ac_frame(&p, AC_PITCH_MAX, &r2, &z2);
    assert(fabsf(2 * atanf(1.262872f / 1.9f / z1) / AC_DEG - 60) < 0.05f && fabsf(2 * atanf(1.262872f / 1.9f / z2) / AC_DEG - 50) < 0.05f);

    AstroCam b = { .zoom = 1 };                                // aiming turns by tilting and nothing else; a boss room looks where the seat does
    AcIn bi = { .seen = true, .hero = {0, -1, -3}, .aiming = true };
    run(&b, &bi, 2, still);
    float from = b.yaw;
    bi.tilt_x = 0.01f; bi.tilt_y = 0.002f; run(&b, &bi, 0.5f, still); bi.tilt_x = bi.tilt_y = 0;
    assert(fabsf(b.yaw - from - 0.3f) < 0.03f && b.pitch > -0.33f);
    bi.aiming = false; bi.arena = true; bi.seat_yaw = -0.5f;
    run(&b, &bi, 6, still);
    assert(fabsf(b.yaw + 0.5f) < 0.02f && b.radius > 1.8f);
    bi.move_y = 1; run(&b, &bi, 3, still);                     // and flatter, for tall ones
    assert(fabsf(b.tilt - AC_PITCH_BOSS) < 0.02f);

    {
    AstroCam v = { .zoom = 1 };                                // a boss, played from the seat: wider, back to the boss when left alone, Astro stays in the picture
    AcIn vi = { .seen = true, .arena = true, .close = true, .seat = {0, 1.24f, 1.15f}, .seat_yaw = 0.2f, .hero = {1.6f, 0.13f, -0.45f}, .dt = 1 / 60.0f };
    run(&v, &vi, 4, still);
    assert(!v.behind && fabsf(v.eye_zoom - AC_BOSS_ZOOM) < 0.001f && fabsf(2 * atanf(1.262872f / 1.9f / AC_BOSS_ZOOM) / AC_DEG - 76) < 0.1f);
    float vy = 2, vp = 1, ax = atan2f(-1.6f, 1.6f), ap = atan2f(-1.11f, 1.6f * 1.4142f);
    vi.dt = 1 / 60.0f;
    for (int i = 0; i < 50; i++) ac_watch_boss(&v, &vi, false, false, &vy, &vp);
    assert(vy == 2 && vp == 1);                                // not at once
    for (int i = 0; i < 400; i++) ac_watch_boss(&v, &vi, false, false, &vy, &vp);
    assert(fabsf(ac_wrap(vy - ax)) < 41 * AC_DEG && vy < 0.2f && vp - ap < 32 * AC_DEG && vp > -0.1f);
    vi.hero.x = 0;                                             // Astro in front of the boss: straight at the boss
    for (int i = 0; i < 400; i++) ac_watch_boss(&v, &vi, false, false, &vy, &vp);
    assert(fabsf(vy - 0.2f) < 0.01f && vp < 0 && vp > -5 * AC_DEG);
    vy = 0.5f; vp = -0.2f;
    for (int i = 0; i < 400; i++) ac_watch_boss(&v, &vi, false, true, &vy, &vp);
    assert(vy == 0.5f && fabsf(vp + 0.2f) < 0.001f);           // a gadget is aimed: not moved while Astro is seen
    vp = 1;
    for (int i = 0; i < 400; i++) ac_watch_boss(&v, &vi, true, true, &vy, &vp);
    assert(vp == 1);                                           // nor while the player looks around or shoots
    vi.arena = vi.close = false; run(&v, &vi, 4, still); assert(v.behind && v.wide < 0.01f);  // the next level is as before
    }

    unsigned char e[2 * ASTRO_ENTRY];
    AstroSwipe w = {0};
    int first = -1, last = -1, fingers = 0;
    for (int i = 0; i < 60; i++) {                              // R1 tapped for 3 frames: a whole swipe up, then the finger is gone
        unsigned held = i < 3 ? ASTRO_R1 : 0;
        memset(e, 0, sizeof(e)); memcpy(e, &held, 4); memcpy(e + ASTRO_ENTRY, &held, 4);
        astro_buttons(&w, e, 2, 1 / 60.0f, false);
        unsigned short y; memcpy(&y, e + ASTRO_ENTRY + 0x3e, 2);
        if (!e[ASTRO_ENTRY + 0x34]) continue;
        if (first < 0) first = y;
        last = y; fingers++;
    }
    assert(first > 690 && last < 230 && fingers > 7 && fingers < 13);
    for (int i = 0; i < 60; i++) {                              // L1 held: pulled down by 0.4 to 0.65 of the pad, and kept there
        unsigned held = ASTRO_L1;
        memset(e, 0, sizeof(e)); memcpy(e, &held, 4);
        astro_buttons(&w, e, 1, 1 / 60.0f, false);
        unsigned short y; memcpy(&y, e + 0x3e, 2);
        assert(e[0x34] == 1);
        if (!i) first = y;
        last = y;
    }
    assert(last - first > 0.4f * 942 && last - first < 0.65f * 942);
    AstroSwipe k = {0};                                         // the catapult: R2 tapped for 3 frames pulls down all the way, then lets go soon
    int down = 0, lowest = 0, pressed = 0;
    for (int i = 0; i < 60; i++) {
        unsigned r2 = i > 4 && i < 8 ? ASTRO_R2 : 0;
        memset(e, 0, sizeof(e)); memcpy(e, &r2, 4);
        astro_buttons(&k, e, 1, 1 / 60.0f, true);
        unsigned short y; memcpy(&y, e + 0x3e, 2); memcpy(&r2, e, 4);
        if (e[0x34]) down++, lowest = y > lowest ? y : lowest;
        if (r2 & ASTRO_TOUCH) pressed++;
    }
    assert(down > 9 && down < 15 && !e[0x34] && lowest > 0.7f * 942 && !pressed);
    unsigned held = ASTRO_R2; unsigned short real = 7;
    memset(e, 0, sizeof(e)); memcpy(e, &held, 4); e[0x34] = 1; memcpy(e + 0x3e, &real, 2);
    astro_buttons(&w, e, 1, 1 / 60.0f, false);
    memcpy(&held, e, 4); memcpy(&real, e + 0x3e, 2);
    assert(held == (ASTRO_R2 | ASTRO_TOUCH) && real == 7);      // pressed, and the real finger stays
    AstroSwipe lost = {0};                                      // R2 held while the catapult is lost from sight: the finger stays down until R2 is let go
    for (int i = 0; i < 40; i++) {
        memset(e, 0, ASTRO_ENTRY);
        unsigned b = i < 30 ? ASTRO_R2 : 0;
        memcpy(e, &b, 4);
        astro_buttons(&lost, e, 1, 1 / 60.0f, i < 5);
        memcpy(&b, e, 4);
        assert(!(b & ASTRO_TOUCH) && (i < 1 || i >= 30 || e[0x34]) && (i < 32 || !e[0x34]));
    }
    astro_buttons(&w, e, 0, 1, false); astro_buttons(&w, e, -1, 1, false);

    // the game's own sum, then back again
    float seat_turn[4], seat[3] = {5, 2, -7}, at[3] = {1, 2, 3}, turn[4], pose_at[3], pose_turn[4], game_at[3], game_turn[4];
    astro_look(0.7f, 0, seat_turn);
    astro_look(-1.1f, 0.4f, turn);
    astro_pose_for(seat_turn, seat, 2, at, turn, pose_at, pose_turn);
    for (int i = 0; i < 3; i++) pose_at[i] *= 2;
    astro_turn(seat_turn, pose_at, game_at);
    astro_mul(seat_turn, pose_turn, game_turn);
    for (int i = 0; i < 3; i++) assert(fabsf(game_at[i] + seat[i] - at[i]) < 1e-4f);
    for (int i = 0; i < 4; i++) assert(fabsf(game_turn[i] - turn[i]) < 1e-5f);
    {   // a mine cart: found again at once, followed at full speed, round a curve, over a crash, and on foot again afterwards
    g_floor = -1; g_wall = 1e9f;
    AstroCam m = { .zoom = 1 };
    AcIn mi = { .seen = true, .hero = {0, -1, -3} };
    run(&m, &mi, 4, still); assert(m.behind);
    mi.seen = false; run(&m, &mi, 0.1f, still);               // his body goes, then the cart has him
    mi.seen = mi.cart = true;
    AcV last_at = m.at;
    for (int i = 0; i < 240; i++) {
        mi.seat.z -= 7 / 60.0f;
        run(&m, &mi, 1 / 60.0f, (AcV){0, 0, -7});
        assert(m.behind && ac_dist(m.at, last_at) < 0.25f && ac_dist(m.at, m.hero) < 3.2f);  // no jumps, never left behind
        last_at = m.at;
    }
    assert(fabsf(ac_dist(m.at, m.hero) - 2.4f) < 0.2f && m.at.z > m.hero.z + 1.5f && m.at.y > m.hero.y + 0.5f && m.pitch < -0.2f);
    mi.seat_yaw = 1; for (int i = 0; i < 60; i++) run(&m, &mi, 1 / 60.0f, (AcV){-5.9f, 0, -3.8f});
    assert(fabsf(m.yaw - 1) < 0.01f && m.at.x > m.hero.x + 1);
    mi.look_x = 1; run(&m, &mi, 1, still); assert(m.yaw < 0); mi.look_x = 0; run(&m, &mi, 1.5f, still); assert(fabsf(m.yaw - 1) < 0.02f);
    AcV kept = m.at;
    mi.seen = mi.cart = false; mi.seat.z -= 1; run(&m, &mi, 1, still);
    assert(m.behind && fabsf(m.at.z - kept.z + 1) < 0.01f);    // a crash: not to the VR view, on with the seat
    mi.seen = mi.cart = true; mi.hero.z += 30; mi.seat.z += 30; run(&m, &mi, 1 / 60.0f, still);
    assert(m.behind && ac_dist(m.at, m.hero) < 2.6f);           // put back on the track
    mi.close = true; run(&m, &mi, 1, still); assert(!m.behind); mi.close = false; run(&m, &mi, 1.5f, still); assert(m.behind);  // L2, and back
    mi.cart = false; last_at = m.at; run(&m, &mi, 1 / 60.0f, still); assert(m.behind && ac_dist(m.at, last_at) < 0.6f);  // steps out
    run(&m, &mi, 3, still); assert(m.behind && ac_dist(m.at, m.hero) < 3.2f);
    mi.cart = true; run(&m, &mi, 1, still); mi.seen = mi.cart = false; run(&m, &mi, 6, still); assert(!m.behind);  // gone for good: the seat
    for (int way = -1; way <= 1; way += 2) {                   // a steep track, up and down: still behind, sees over it, Astro in the picture
        AstroCam t = { .zoom = 1 };
        AcIn ti = { .seen = true, .cart = true, .hero = {0, -1, -3} };
        for (int i = 0; i < 240; i++) { ti.seat.z -= 5 / 60.0f; ti.seat.y += way * 4 / 60.0f; run(&t, &ti, 1 / 60.0f, (AcV){0, way * 4, -5}); }
        float dy = t.hero.y - t.at.y, dz = t.at.z - t.hero.z, over = t.at.y - (t.hero.y - way * 0.8f * dz);  // over: above the track there
        assert(t.behind && dz > 0.8f && over > 0.5f && fabsf(atan2f(dy, dz) - t.pitch) < 0.35f);
    }
    }

    float left[4], ahead[3] = {0, 0, -1}, f[3];
    astro_look(1.5707963f, 0, left);
    astro_turn(left, ahead, f);
    assert(f[0] < -0.999f && fabsf(f[2]) < 1e-3f);
    puts("astro-camera: all good");
    return 0;
}
