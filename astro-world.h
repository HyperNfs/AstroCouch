// What the Astro Bot mods share inside the game: the crash report, finding Astro, and pushing balls through the level for the camera.
// SPDX-License-Identifier: GPL-3.0-only
#pragma once

// The PS4's own crash report is encrypted, so write down where it happened, then crash the normal way.
int sceKernelInstallExceptionHandler(int, void (*)(int, void *));
int sceKernelRemoveExceptionHandler(int);
static const int g_signals[] = { 4, 5, 6, 8, 10, 11, 12 };  // bad instruction, trap, abort, sum, bus, memory, system call
static void crashed(int sig, void *context) {
    static int done;
    for (unsigned i = 0; i < sizeof(g_signals) / sizeof(*g_signals); i++) sceKernelRemoveExceptionHandler(g_signals[i]);
    if (__atomic_exchange_n(&done, 1, __ATOMIC_RELAXED)) return;
    const uint64_t *m = (const uint64_t *)((char *)context + 0x40);  // the registers as FreeBSD 9 saves them, 0x30 bytes later on the PS4
    bs_log("CRASH signal %d at %#lx (game + %#lx), address %#lx, error %#lx", sig, m[20], m[20] - g_bs_text, m[17], m[19]);
    bs_log("rax %#lx rbx %#lx rcx %#lx rdx %#lx rsi %#lx rdi %#lx rbp %#lx rsp %#lx", m[7], m[8], m[4], m[3], m[2], m[1], m[9], m[23]);
    bs_log("r8 %#lx r9 %#lx r10 %#lx r11 %#lx r12 %#lx r13 %#lx r14 %#lx r15 %#lx", m[5], m[6], m[10], m[11], m[12], m[13], m[14], m[15]);
    OrbisKernelModule handles[128];
    struct { uint64_t from, to; } code[128];
    size_t count = 0, n = 0;
    if (sceKernelGetModuleList(handles, 128, &count) != 0) count = 0;
    for (size_t i = 0; i < count; i++) {
        OrbisKernelModuleInfo info;
        memset(&info, 0, sizeof(info));
        info.size = sizeof(info);
        if (sceKernelGetModuleInfo(handles[i], &info) != 0) continue;
        code[n].from = (uint64_t)info.segmentInfo[0].address;
        code[n].to = code[n].from + info.segmentInfo[0].size;
        bs_log("module %#lx to %#lx %s", code[n].from, code[n].to, info.name);
        n++;
    }
    const uint64_t *stack = (const uint64_t *)m[23];
    for (int i = 0; i < 400; i++) for (size_t k = 0; k < n; k++)  // last: a broken stack ends it here
        if (stack[i] >= code[k].from && stack[i] < code[k].to) { bs_log("stack +%#x: %#lx (game + %#lx)", i * 8, stack[i], stack[i] - g_bs_text); break; }
    bs_log("end of the crash");
}
static void catch_crashes(void) {
    for (unsigned i = 0; i < sizeof(g_signals) / sizeof(*g_signals); i++) {
        int e = sceKernelInstallExceptionHandler(g_signals[i], crashed);
        if (e) bs_log("crash signal %d not watched: %#x", g_signals[i], e);
    }
}

static float body_apart(const char *bodies, int a, int b) {
    const float *p = (const float *)(bodies + a * ASTRO_BODY + 0x40), *q = (const float *)(bodies + b * ASTRO_BODY + 0x40);
    return ac_len(p[0] - q[0], p[1] - q[1], p[2] - q[2]);
}

// Astro in the room that was just moved, if it is a level: its bodies start with the player's head, and Astro is the sixth.
// At a level's end Astro sits in the controller instead, a catapult, and gold rings swing above it: then the middle of the rings.
enum { NOBODY, ASTRO, SEATED, RINGS };
// hand: the controller's body, 0 = none. ours: we put the controller where it is.
static int find_hero(const char *library, unsigned hand, bool ours, float scale, AcV *found) {
    const char *b = BS_FIELD(char *, library, 0x1a8);
    unsigned count = BS_FIELD(unsigned, library, 0x1a0);
    if (!b || count <= 7) return NOBODY;
#define MOTION(i) b[(i) * ASTRO_BODY + 1]
    if (MOTION(0) != 2 || MOTION(1) != 0 || MOTION(2) != 4 || MOTION(5) != 1) return NOBODY;
#undef MOTION
    float head = body_apart(b, 0, 2) / scale;  // 0.18 m long, bigger or smaller in some rooms
    if (head < 0.12f || head > 0.46f) return NOBODY;
    const float *p = (const float *)(b + 5 * ASTRO_BODY + 0x40);
    if (ac_len(p[0], p[1], p[2]) < 0.01f) return NOBODY;  // still waiting for the level to start
    if (ours || !hand || body_apart(b, 5, hand) >= 0.1f * scale) {
        *found = (AcV){ p[0] / scale, p[1] / scale, p[2] / scale };
        return BS_FIELD(unsigned, b, 5 * ASTRO_BODY + ASTRO_IS) ? ASTRO : NOBODY;
    }
    AcV sum = {0, 0, 0};
    int rings = 0;
    const float *controller = (const float *)(b + hand * ASTRO_BODY + 0x40);
    for (unsigned i = 8; i < count; i++) {
        const float *q = (const float *)(b + i * ASTRO_BODY + 0x40);
        if (BS_FIELD(unsigned, b, i * ASTRO_BODY + 8) != ASTRO_RINGS || q[1] <= controller[1] || body_apart(b, i, hand) >= 8 * scale) continue;
        sum.x += q[0]; sum.y += q[1]; sum.z += q[2];
        rings++;
    }
    if (!rings) return SEATED;
    *found = (AcV){ sum.x / rings / scale, sum.y / rings / scale, sum.z / rings / scale };
    return RINGS;
}

typedef struct __attribute__((aligned(16))) { float from[4], to[4], radius; unsigned is, touches; } BallQuestion;
typedef struct __attribute__((aligned(16))) { uint8_t hit, a[0x33]; float how_far; uint8_t b[0x48]; } BallAnswer;

static float push_ball(char *world, const AcCast *c, unsigned touches) {
    BallQuestion q = { { c->from.x, c->from.y, c->from.z, 0 }, { c->to.x, c->to.y, c->to.z, 0 }, c->radius, 0x80000000, touches };
    BallAnswer a;
    memset(&a, 0, sizeof(a));
    a.how_far = 1;
    ((void *(*)(BallAnswer *, char *, const BallQuestion *))(g_bs_text + ASTRO_BALL_CAST))(&a, world, &q);
    return a.hit ? ac_clamp(a.how_far, 0, 1) : 1;
}
static void push_balls(char *world, const AcCast *cast, int n, float *hit) {
    for (int i = 0; i < n; i++) hit[i] = push_ball(world, &cast[i], 0x10);  // 0x10 = the level itself
}

static void replace_call(unsigned slot, void *with, const char *what) {
    void **call = (void **)(g_bs_text + slot);
    if (sceKernelMprotect(call, sizeof(*call), 3) < 0) bs_log("FAILED: %s, mprotect", what);  // 3 = read and write
    else __atomic_store_n(call, with, __ATOMIC_RELEASE);
}
