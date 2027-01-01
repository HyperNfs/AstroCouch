// Beat Saber PS4 mod base for GoldHEN. Include it once in a mod's .c file, then write mod_start().
// Hooking and startup are adapted from Custom4Saber (GPL-3.0): https://github.com/Mateusz-Dera/Custom4Saber
// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "bsreloc.h"
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <orbis/libkernel.h>

#define BS_PUBLIC __attribute__((visibility("default")))
#define BS_API static __attribute__((unused))
#define BS_FIELD(type, obj, offset) (*(type *)((char *)(obj) + (offset)))
#define BS_RWX 7  // read, write, execute

#define BSMOD(id, desc, author, version) \
    BS_PUBLIC const char *g_pluginName = id; \
    BS_PUBLIC const char *g_pluginDesc = desc; \
    BS_PUBLIC const char *g_pluginAuth = author; \
    BS_PUBLIC uint32_t g_pluginVersion = version

extern const char *g_pluginName;
// The mod's own setup: look things up, install hooks. Return false if anything is missing.
static bool mod_start(void);
// Optional, with #define BS_EARLY before this file. Runs twice: with the game's module handle as soon as it is loaded, and
// with 0 when IL2CPP has just begun, before the first C# code of the game.
#ifdef BS_EARLY
static void mod_early(int game);
#else
#define mod_early(game) ((void)0)
#endif

typedef void BsClass, BsMethod;

// ---------------------------------------------------------------- log and notification

static int g_bs_log = -1;

// Starts an empty file for writing. The game's umask removes every permission, so they are set again for FTP.
BS_API int bs_create(const char *path) {
    int fd = sceKernelOpen(path, 0x0001 | 0x0200 | 0x0400, 0666);  // write, create, start empty
    if (fd >= 0) sceKernelFchmod(fd, 0666);
    return fd;
}

BS_API void bs_log(const char *fmt, ...) {
    if (g_bs_log < 0) return;
    char line[512];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(line, sizeof(line) - 1, fmt, ap);
    va_end(ap);
    if (n < 0) return;
    if (n > (int)sizeof(line) - 2) n = sizeof(line) - 2;
    line[n++] = '\n';
    sceKernelWrite(g_bs_log, line, n);
}

// icon: a picture on the PS4, as the system sees it (/user/data/...), or NULL
BS_API void bs_send(const char *message, const char *icon) {
    OrbisNotificationRequest req;
    memset(&req, 0, sizeof(req));
    req.targetId = -1;
    snprintf(req.message, sizeof(req.message), "%s", message);
    if (icon) {
        req.useIconImageUri = 1;
        snprintf(req.iconUri, sizeof(req.iconUri), "%s", icon);
    }
    sceKernelSendNotificationRequest(0, &req, sizeof(req), 0);
}

BS_API void bs_notify(const char *text) {
    char message[256];
    snprintf(message, sizeof(message), "%s: %s", g_pluginName, text);
    bs_send(message, NULL);
}

// What a plugin says once it runs; define BS_LOADED() before this file for something else.
#ifndef BS_LOADED
#define BS_LOADED() bs_notify("ready")
#endif

// ---------------------------------------------------------------- IL2CPP

static uint64_t g_bs_text, g_bs_text_size;

#define BS_IL2CPP(X) \
    X(void *, domain_get, (void)) \
    X(void **, domain_get_assemblies, (void *, size_t *)) \
    X(void *, assembly_get_image, (void *)) \
    X(BsClass *, class_from_name, (void *, const char *, const char *)) \
    X(BsClass *, class_get_nested_types, (BsClass *, void **)) \
    X(const char *, class_get_name, (BsClass *)) \
    X(BsMethod *, class_get_methods, (BsClass *, void **)) \
    X(const char *, method_get_name, (BsMethod *)) \
    X(uint32_t, method_get_param_count, (BsMethod *)) \
    X(bool, method_is_generic, (BsMethod *)) \
    X(void *, class_get_field_from_name, (BsClass *, const char *)) \
    X(size_t, field_get_offset, (void *)) \
    X(void *, string_new, (const char *)) \
    X(void *, object_new, (BsClass *)) \
    X(void *, array_new, (BsClass *, uintptr_t)) \
    X(void *, class_get_type, (BsClass *)) \
    X(void *, type_get_object, (void *)) \
    X(uint32_t, gchandle_new, (void *, bool)) \
    X(void, gchandle_free, (uint32_t)) \
    X(void *, resolve_icall, (const char *)) \
    X(void *, thread_attach, (void *)) \
    X(void, thread_detach, (void *))
#define X(ret, name, args) static ret (*il2cpp_##name) args;
BS_IL2CPP(X)
#undef X

// "Namespace.Class", or "Namespace.Class/Nested" for a nested class.
BS_API BsClass *bs_class(const char *path) {
    char buf[256];
    if (strlen(path) >= sizeof(buf)) return NULL;
    strcpy(buf, path);
    char *nested = strchr(buf, '/');
    if (nested) *nested++ = 0;
    char *name = strrchr(buf, '.');
    const char *ns = name ? buf : "";
    if (name) *name++ = 0; else name = buf;
    size_t count = 0;
    void **assemblies = il2cpp_domain_get_assemblies(il2cpp_domain_get(), &count);
    BsClass *k = NULL;
    for (size_t i = 0; i < count && !k; i++) {
        void *image = il2cpp_assembly_get_image(assemblies[i]);
        if (image) k = il2cpp_class_from_name(image, ns, name);
    }
    while (k && nested) {
        char *next = strchr(nested, '/');
        if (next) *next++ = 0;
        void *it = NULL;
        BsClass *n;
        while ((n = il2cpp_class_get_nested_types(k, &it)) && strcmp(il2cpp_class_get_name(n), nested)) {}
        k = n;
        nested = next;
    }
    if (!k) bs_log("NOT FOUND class %s", path);
    return k;
}

// Offset of a field in an object, or -1.
BS_API int bs_field(const char *cls, const char *field) {
    BsClass *k = bs_class(cls);
    void *f = k ? il2cpp_class_get_field_from_name(k, field) : NULL;
    if (!f) { bs_log("NOT FOUND field %s.%s", cls, field); return -1; }
    int offset = (int)il2cpp_field_get_offset(f);
    bs_log("field %s.%s = %#x", cls, field, offset);
    return offset;
}

// The only method with this name and parameter count, not counting generic ones (they cannot be called by address).
// Overloads that share both are refused, not guessed.
BS_API BsMethod *bs_method(const char *cls, const char *name, unsigned argc) {
    BsClass *k = bs_class(cls);
    BsMethod *m, *found = NULL;
    void *it = NULL;
    while (k && (m = il2cpp_class_get_methods(k, &it))) {
        if (strcmp(il2cpp_method_get_name(m), name) || il2cpp_method_get_param_count(m) != argc || il2cpp_method_is_generic(m)) continue;
        if (found) { bs_log("AMBIGUOUS method %s.%s/%u", cls, name, argc); return NULL; }
        found = m;
    }
    if (!found) bs_log("NOT FOUND method %s.%s/%u", cls, name, argc);
    return found;
}

// Code address of a method, to call it: BS_CODE(m, void, void *, float)(self, 1.0f, m)
#define BS_CODE(m, ret, ...) ((ret (*)(__VA_ARGS__, const BsMethod *))*(void *const *)(m))

// ---------------------------------------------------------------- hooks

// Sends calls of the game code at `fn` to `hook`. For mod_early(), where no name can be looked up yet: compare the code first.
// shortcut: no locking between plugins, add it if two plugins ever hook the same method at the same moment.
BS_API bool bs_hook_at(uint8_t *fn, const char *cls, const char *name, void *hook, void **original) {
    if ((uint64_t)fn < g_bs_text || (uint64_t)fn >= g_bs_text + g_bs_text_size) {
        bs_log("REFUSED %s.%s: %p is not game code", cls, name, fn);
        return false;
    }
    uint64_t rva = (uint64_t)fn - g_bs_text;
    if (bs_is_jump(fn)) {  // another mod was here first: call it as the original
        if (sceKernelMprotect(fn, BS_JUMP, BS_RWX) < 0) { bs_log("REFUSED %s.%s: mprotect", cls, name); return false; }
        memcpy(original, fn + 6, 8);
        memcpy(fn + 6, &hook, 8);
        bs_log("hooked %s.%s (rva %#lx) on top of another mod", cls, name, rva);
        return true;
    }
    uint8_t moved[BS_MOVED_MAX];
    int stolen;
    const char *why = "";
    int len = bs_relocate(fn, (uint64_t)fn, moved, &stolen, &why);
    if (!len) { bs_log("REFUSED %s.%s (rva %#lx): %s", cls, name, rva, why); return false; }
    void *stub = NULL;
    // Executable in a second step: a PS5 maps memory asked for as executable without it, and says nothing.
    if (sceKernelMmap(0, 0x4000, BS_RWX & ~4, 0x1000 | 0x2, -1, 0, &stub) < 0 || !stub ||
        sceKernelMprotect(stub, 0x4000, BS_RWX) < 0 || sceKernelMprotect(fn, stolen, BS_RWX) < 0) {
        bs_log("REFUSED %s.%s: no executable memory", cls, name);
        return false;
    }
    memcpy(stub, moved, len);
    *original = stub;
    uint8_t patch[BS_MOVED_MAX];
    memset(patch, 0x90, sizeof(patch));
    bs_write_jump(patch, (uint64_t)hook);
    memcpy(fn, patch, stolen);
    bs_log("hooked %s.%s (rva %#lx, %d bytes)", cls, name, rva, stolen);
    return true;
}

// Sends calls of a game method to `hook`. *original then calls the game's own code.
// Hook signature: (self, arguments..., const BsMethod *method); a static method has no self.
BS_API bool bs_hook(const char *cls, const char *name, unsigned argc, void *hook, void **original) {
    BsMethod *m = bs_method(cls, name, argc);
    return m && bs_hook_at(*(uint8_t **)m, cls, name, hook, original);  // a method's record starts with its code address
}

// ---------------------------------------------------------------- startup

static int bs_find_game(OrbisKernelModuleInfo *info) {
    OrbisKernelModule handles[256];
    size_t count = 0;
    if (sceKernelGetModuleList(handles, 256, &count) != 0) return -1;
    for (size_t i = 0; i < count && i < 256; i++) {
        memset(info, 0, sizeof(*info));
        info->size = sizeof(*info);
        if (sceKernelGetModuleInfo(handles[i], info) == 0 && strstr(info->name, "Il2CppUserAssemblies")) return handles[i];
    }
    return -1;
}

static bool bs_attach(void) {
    OrbisKernelModuleInfo info;
    int game;
    while ((game = bs_find_game(&info)) < 0) sceKernelUsleep(1000);
    g_bs_text = (uint64_t)info.segmentInfo[0].address;
    g_bs_text_size = info.segmentInfo[0].size;
    mod_early(game);
#define X(ret, name, args) \
    if (sceKernelDlsym(game, "il2cpp_" #name, (void **)&il2cpp_##name) != 0 || !il2cpp_##name) { \
        bs_log("NOT FOUND il2cpp_" #name); return false; }
    BS_IL2CPP(X)
#undef X
    // il2cpp_domain_get() would create the domain too early, so watch the variable it reads (mov rax, [rip+d]).
    const uint8_t *code = (const uint8_t *)il2cpp_domain_get;
    if (memcmp(code, "\x48\x8b\x05", 3)) { bs_log("REFUSED: il2cpp_domain_get looks different"); return false; }
    int32_t disp;
    memcpy(&disp, code + 3, 4);
    void *volatile *domain = (void *volatile *)(code + 7 + disp);
    while (!*domain) sceKernelUsleep(1000);
    mod_early(0);
    sceKernelUsleep(3000000);  // the domain exists before IL2CPP has finished starting
    return true;
}

// With #define BS_NATIVE before this file: for a game that is not Unity. mod_start() then runs before the game's own start.
BS_API bool bs_attach_native(void) {
    OrbisKernelModule handles[256];
    size_t count = 0;
    OrbisKernelModuleInfo info;
    memset(&info, 0, sizeof(info));
    info.size = sizeof(info);
    if (sceKernelGetModuleList(handles, 256, &count) != 0 || !count || sceKernelGetModuleInfo(handles[0], &info) != 0) return false;
    g_bs_text = (uint64_t)info.segmentInfo[0].address;  // the first module is the game itself
    g_bs_text_size = info.segmentInfo[0].size;
    bs_log("game %s at %#lx, code %#lx bytes", info.name, g_bs_text, g_bs_text_size);
    return true;
}

__attribute__((unused)) static void *bs_main(void *arg) {
    (void)arg;
    bool ok = false;
    if (bs_attach()) {
        void *thread = il2cpp_thread_attach(il2cpp_domain_get());
        ok = thread && mod_start();
        if (thread) il2cpp_thread_detach(thread);
    }
    bs_log(ok ? "READY" : "FAILED");
    if (ok) BS_LOADED(); else bs_notify("failed, see the log in /data/bsmods");
    return NULL;
}

BS_PUBLIC int32_t plugin_load(int32_t argc, const char *argv[]) {
    (void)argc; (void)argv;
    char path[128];
    if (sceKernelMkdir("/data/bsmods", 0777) >= 0) sceKernelChmod("/data/bsmods", 0777);
    snprintf(path, sizeof(path), "/data/bsmods/%s.log", g_pluginName);
    g_bs_log = bs_create(path);
#ifdef BS_NATIVE
    bool ok = bs_attach_native() && mod_start();
    bs_log(ok ? "READY" : "FAILED");
    if (ok) BS_LOADED(); else bs_notify("failed, see the log in /data/bsmods");
    return 0;
#else
    OrbisPthreadAttr attr;
    OrbisPthread thread;
    scePthreadAttrInit(&attr);
    scePthreadAttrSetstacksize(&attr, 256 * 1024);
    return scePthreadCreate(&thread, &attr, bs_main, NULL, "bsmod");
#endif
}

BS_PUBLIC int32_t plugin_unload(int32_t argc, const char *argv[]) { (void)argc; (void)argv; return 0; }
__attribute__((visibility("hidden"))) int32_t module_start(size_t argc, const void *args) { (void)argc; (void)args; return 0; }
__attribute__((visibility("hidden"))) int32_t module_stop(size_t argc, const void *args) { (void)argc; (void)args; return 0; }
