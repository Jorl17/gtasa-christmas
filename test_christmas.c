/* Tests hiding and showing the decorations with pools, a state list and a spinner list like those of the game. */
#include <stddef.h>
#include <stdint.h>
#define CHRISTMAS_TEST
static void *get_model_info(const char *name, int *id);
#define GET_MODEL_INFO get_model_info
#define BUILDING_POOL g_buildings
#define DUMMY_POOL g_dummies
static void *g_buildings_memory, *g_dummies_memory;
#define g_buildings ((Pool *)g_buildings_memory)
#define g_dummies ((Pool *)g_dummies_memory)
#include "christmas.c"

static int failures, models_ready;
static void check(const char *what, int ok) { printf("%s: %s\n", ok ? "ok" : "FAILED", what); failures += !ok; }
static void *get_model_info(const char *name, int *id) {
    if (!models_ready) return NULL;
    if (!strcmp(name, "osa_xm_tree1")) *id = 15260;
    if (!strcmp(name, "osa_xm_vtrain")) *id = 15932;
    return NULL;
}
static void frames(int n) { while (n--) update(); }

int main(void) {
    static Entity buildings[6], dummies[1];
    static int8_t slots[6] = {1, 1, 1, -127, 1, 1}, dummy_slots[1] = {1};
    Pool building_pool = {buildings, slots, 6}, dummy_pool = {dummies, dummy_slots, 1};
    for (int i = 0; i < 6; i++) { buildings[i].model = 15260; buildings[i].flags = 0xFF; }
    buildings[1].model = 700;            /* an ordinary building */
    buildings[2].flags = 0x7E;           /* a decoration that someone else hid */
    buildings[4].model = 15932;
    buildings[5].flags = 0xFE;           /* a decoration without collision */
    dummies[0].model = 15260; dummies[0].flags = 0x81;
    strcpy(g_log, "test_christmas.log");

    frames(FRAMES_BETWEEN_SEARCHES * 2);
    check("nothing happens before the game has models and pools", !g_hidden_count);
    models_ready = 1;
    frames(FRAMES_BETWEEN_SEARCHES);
    g_buildings_memory = &building_pool; g_dummies_memory = &dummy_pool;
    frames(FRAMES_BETWEEN_SEARCHES);
    check("the decorations are hidden", buildings[0].flags == 0x7E && buildings[4].flags == 0x7E && buildings[5].flags == 0x7E && dummies[0].flags == 0);
    check("other buildings and free slots stay as they are", buildings[1].flags == 0xFF && buildings[3].flags == 0xFF);
    buildings[0].flags = 0xFF;
    frames(FRAMES_BETWEEN_SEARCHES);
    check("one that appears again is hidden again", buildings[0].flags == 0x7E && g_hidden_count == 4);

    g_enabled = 1; g_changed = 1; frames(1);
    check("they come back at once, with the flags they had", buildings[0].flags == 0xFF && buildings[4].flags == 0xFF && buildings[5].flags == 0xFE && dummies[0].flags == 0x81);
    check("the one that someone else hid stays hidden", buildings[2].flags == 0x7E);
    frames(FRAMES_BETWEEN_SEARCHES * 2);
    check("they stay", buildings[0].flags == 0xFF);
    g_enabled = 0; g_changed = 1; frames(1);
    check("and they go away at once", buildings[0].flags == 0x7E);

    static uint8_t states[2 * STATE_SIZE], spinners[2 * SPINNER_SIZE];
    *(const char **)states = "CrackPalaceBurntAndMore1"; *(uint32_t *)(states + 0x10) = 24; *(int *)(states + STATE_CHOICE) = -1;
    uint8_t *villa = states + STATE_SIZE;
    *(const char **)villa = VILLA; *(uint32_t *)(villa + 0x10) = 24; *(int *)(villa + STATE_CHOICE) = -1;
    *(int *)spinners = 15932; *(int *)(spinners + SPINNER_SIZE) = 4000;
    set_villa(states, states + sizeof states, 0); set_train(spinners, spinners + sizeof spinners, 0);
    check("only the villa is set to off", *(int *)(villa + STATE_CHOICE) == 0 && *(int *)(states + STATE_CHOICE) == -1);
    check("only the train stops", *(int *)spinners == -1 && *(int *)(spinners + SPINNER_SIZE) == 4000);
    set_villa(states, states + sizeof states, 1); set_train(spinners, spinners + sizeof spinners, 1);
    check("both go back to automatic", *(int *)(villa + STATE_CHOICE) == -1 && *(int *)spinners == 15932);
    printf("%d failed\n", failures);
    return failures;
}
