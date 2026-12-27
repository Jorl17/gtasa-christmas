/* AppRecipes.Christmas.asi 1.0.0: hides the Christmas decorations of Open San Andreas in GTA San Andreas 1.0 US.
 *
 * The decorations are ordinary buildings of the game, placed by the map files of Open San Andreas. When they are off, we clear
 * the flags for "visible" and "has collision" of each one, and we set the flags back when they are turned on again.
 * Open San Andreas also moves furniture out of the way of the tree in the Mulholland villa, and turns a toy train there with
 * a sound. We put the furniture back and stop the train, but only in the build of Open San Andreas that we know.
 *
 * The setting is Enabled in AppRecipes.Christmas.ini. Call AppRecipes_ReadSettings after changing it while the game runs. */

#include <windows.h>
#include "plugin_log.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#ifndef CHRISTMAS_TEST
#define GAME_PROCESS_CALL 0x53E981u /* in Idle: call CGame::Process */
#define GET_MODEL_INFO 0x4C5940u    /* CBaseModelInfo *__cdecl CModelInfo::GetModelInfo(const char *name, int *id) */
#define BUILDING_POOL (*(Pool **)0xB74498u)
#define DUMMY_POOL (*(Pool **)0xB744A0u)
#endif
#define FRAMES_BETWEEN_SEARCHES 120

/* Open San Andreas 1.0.8.2 */
#define OSA_BUILD 0x6B2AB5B8u
#define OSA_STATES 0x13AD58u   /* std::vector<State> */
#define OSA_SPINNERS 0x13BD08u /* std::vector<Spinner> */
#define STATE_SIZE 0x168u
#define STATE_CHOICE 0x104u    /* -1: automatic, 0: off, 1: on */
#define SPINNER_SIZE 0x38u     /* the model id is the first field */
#define VILLA "VillaMulhollandChristmas"

#define VISIBLE_AND_SOLID 0x81u

typedef void(__cdecl *Function)(void);
typedef void *(__cdecl *GetModelInfo)(const char *name, int *id);

typedef struct { /* CBuilding and CDummy */
    uint8_t before[0x1C];
    uint8_t flags; /* 0x01: has collision, 0x80: visible */
    uint8_t between[5];
    uint16_t model;
    uint8_t after[0x14];
} Entity;
_Static_assert(sizeof(Entity) == 0x38 && offsetof(Entity, model) == 0x22, "the layout of CBuilding");

typedef struct {
    Entity *entities;
    int8_t *slots; /* negative: the slot is free */
    int size;
} Pool;

static const char *const NAMES[] = {
    "tree1", "tree2", "tree3", "tree4", "box1", "box2", "box3", "box4", "box5", "line1", "line2", "line3", "bauble1", "bauble2",
    "lantern", "nutcracker", "snowman", "snowman2", "wreath", "banner", "banner2", "banner3", "flakes", "canes", "sack", "bells",
    "star", "tinsel1", "vtree", "vstory", "vtrain"};
#define NAME_COUNT ((int)(sizeof NAMES / sizeof NAMES[0]))

static uint8_t g_is_decoration[65536 / 8]; /* one bit for each model id */
static int g_train = -1;                   /* model id of the toy train */
static struct { Entity *entity; uint8_t flags; } g_hidden[4096];
static int g_hidden_count;
static int g_enabled, g_changed = 1;
static char g_ini[MAX_PATH], g_log[MAX_PATH];

static void log_line(const char *format, ...) {
    va_list args;
    va_start(args, format);
    plugin_log_v(g_log, format, args);
    va_end(args);
}

static int is_decoration(int model) { return g_is_decoration[model >> 3] >> (model & 7) & 1; }

/* Return the number of decorations that are models of the game now. */
static int find_models(void) {
    int found = 0;
    for (int i = 0; i < NAME_COUNT; i++) {
        char name[32] = "osa_xm_";
        int id = -1;
        strcat(name, NAMES[i]);
        ((GetModelInfo)GET_MODEL_INFO)(name, &id);
        if (id < 0 || id > 65535) continue;
        g_is_decoration[id >> 3] |= (uint8_t)(1 << (id & 7));
        if (!strcmp(NAMES[i], "vtrain")) g_train = id;
        found++;
    }
    return found;
}

static void hide(Entity *entity) {
    int i = 0;
    if (!(entity->flags & VISIBLE_AND_SOLID)) return;
    while (i < g_hidden_count && g_hidden[i].entity != entity) i++;
    if (i == g_hidden_count) {
        if (i == (int)(sizeof g_hidden / sizeof g_hidden[0])) return;
        g_hidden[i].entity = entity;
        g_hidden[i].flags = entity->flags & VISIBLE_AND_SOLID;
        g_hidden_count++;
    }
    entity->flags &= (uint8_t)~VISIBLE_AND_SOLID;
}

static void hide_all_in(const Pool *pool) {
    if (!pool || !pool->entities || !pool->slots) return;
    for (int i = 0; i < pool->size; i++)
        if (pool->slots[i] >= 0 && is_decoration(pool->entities[i].model)) hide(&pool->entities[i]);
}

/* Only the decorations that we hid are shown again, with the flags they had. */
static void show_all(void) {
    for (int i = 0; i < g_hidden_count; i++)
        if (is_decoration(g_hidden[i].entity->model)) g_hidden[i].entity->flags |= g_hidden[i].flags;
    g_hidden_count = 0;
}

static uint8_t *osa(void) {
    static int logged;
    uint8_t *module = (uint8_t *)GetModuleHandleA("OSAScripts.asi");
    if (!module) return NULL;
    const IMAGE_NT_HEADERS32 *nt = (const IMAGE_NT_HEADERS32 *)(module + ((const IMAGE_DOS_HEADER *)module)->e_lfanew);
    if (nt->FileHeader.TimeDateStamp == OSA_BUILD) return module;
    if (!logged++) log_line("Open San Andreas is another build: the furniture and the toy train in the villa stay as they are.");
    return NULL;
}

/* `state` starts with the std::string of its name, which is on the heap when it is longer than 15 characters. */
static void set_villa(uint8_t *states, const uint8_t *end, int enabled) {
    for (uint8_t *state = states; state < end; state += STATE_SIZE)
        if (*(uint32_t *)(state + 0x10) == sizeof VILLA - 1 && !strcmp(*(const char **)state, VILLA))
            *(int *)(state + STATE_CHOICE) = enabled ? -1 : 0;
}

/* A spinner turns the building with its model id, so one with the id -1 does nothing. */
static void set_train(uint8_t *spinners, const uint8_t *end, int enabled) {
    if (g_train < 0) return;
    for (uint8_t *spinner = spinners; spinner < end; spinner += SPINNER_SIZE) {
        int *model = (int *)spinner;
        if (!enabled && *model == g_train) *model = -1;
        else if (enabled && *model == -1) *model = g_train;
    }
}

static void apply_to_villa(int enabled) {
    uint8_t *module = osa();
    if (!module) return;
    uint8_t **states = (uint8_t **)(module + OSA_STATES), **spinners = (uint8_t **)(module + OSA_SPINNERS);
    set_villa(states[0], states[1], enabled);
    set_train(spinners[0], spinners[1], enabled);
}

static void update(void) {
    static int found, frame;
    int search = frame++ % FRAMES_BETWEEN_SEARCHES == 0;
    if (!found) {
        if (!search || !(found = find_models())) return;
        log_line("1.0.0 on: %d kinds of decorations.", found);
    }
    if (g_changed) {
        if (g_enabled) show_all();
    } else if (g_enabled || !search) {
        return;
    }
    if (!g_enabled) {
        hide_all_in(BUILDING_POOL);
        hide_all_in(DUMMY_POOL);
    }
    apply_to_villa(g_enabled);
    if (g_changed) log_line(g_enabled ? "The decorations are shown." : "%d decorations are hidden.", g_hidden_count);
    g_changed = 0;
}

__declspec(dllexport) void __cdecl AppRecipes_ReadSettings(void) {
    int enabled = GetPrivateProfileIntA("Christmas", "Enabled", 0, g_ini) != 0;
    if (enabled != g_enabled) g_changed = 1;
    g_enabled = enabled;
}

#ifndef CHRISTMAS_TEST
static Function g_game_process;

static void game_process_hook(void) {
    g_game_process();
    update();
}

/* Replace the target of the call instruction at `at`. Return the old target, or NULL if there is no call there. */
static void *replace_call(uintptr_t at, void *target) {
    uint8_t *code = (uint8_t *)at;
    DWORD protection;
    if (code[0] != 0xE8 || !VirtualProtect(code, 5, PAGE_EXECUTE_READWRITE, &protection)) return NULL;
    int32_t *offset = (int32_t *)(code + 1);
    void *old_target = code + 5 + *offset;
    *offset = (int32_t)((uint8_t *)target - (code + 5));
    VirtualProtect(code, 5, protection, &protection);
    FlushInstructionCache(GetCurrentProcess(), code, 5);
    return old_target;
}

BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(self);
        DWORD n = GetModuleFileNameA(self, g_ini, MAX_PATH);
        char *dot = strrchr(g_ini, '.');
        if (!n || n >= MAX_PATH || !dot) return TRUE;
        strcpy(dot, ".ini");
        strcpy(g_log, g_ini);
        strcpy(strrchr(g_log, '.'), ".log");
        AppRecipes_ReadSettings();
        g_game_process = (Function)replace_call(GAME_PROCESS_CALL, (void *)game_process_hook);
        if (!g_game_process) log_line("The call to CGame::Process is not where we expect it: off.");
    }
    return TRUE;
}
#endif
