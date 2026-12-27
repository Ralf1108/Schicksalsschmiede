/* Plattform ohne Bild, Ton und Eingabe fuer die automatischen Tests. Die Uhr laeuft kuenstlich: jede Abfrage kostet 1 ms. */
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include "dsa_platform.h"

const char *g_dsa_last_func = "";
int g_dsa_coverage_enabled = 1; /* jeder Funktionsaufruf zaehlt und wird vermerkt */
extern void funktion_erreicht(int id, const char *name);
static unsigned char vram[DSA_VRAM_SIZE], palette[256 * 3];
static uint32_t uhr = 1000;
extern void pruefe_budget(void);

#define LEER(name, args) void name args {}
#define NULLWERT(typ, name, args) typ name args { return 0; }

NULLWERT(int, dsa_platform_init, (const char *t, int w, int h, const char *d))
LEER(dsa_platform_shutdown, (void))
LEER(dsa_platform_pump_and_present_if_due, (void))
LEER(dsa_platform_poll_events_only, (void))
LEER(dsa_platform_set_mode, (int m, int w, int h))
int dsa_platform_get_width(void) { return 320; }
int dsa_platform_get_height(void) { return 200; }
unsigned char *dsa_platform_get_vram(void) { return vram; }
LEER(dsa_platform_present, (void))
LEER(dsa_platform_wait_vsync, (void))
LEER(dsa_platform_turn_hint, (int m, int x, int y))
int dsa_platform_get_scale(void) { return 1; }
LEER(dsa_platform_cycle_scale, (void))
void dsa_platform_set_palette_entry(int i, unsigned char r, unsigned char g, unsigned char b) { palette[i * 3] = r; palette[i * 3 + 1] = g; palette[i * 3 + 2] = b; }
void dsa_platform_set_palette_range(int f, int n, const unsigned char *p) { memcpy(palette + f * 3, p, n * 3); }
void dsa_platform_get_palette_entry(int i, unsigned char *r, unsigned char *g, unsigned char *b) { *r = palette[i * 3]; *g = palette[i * 3 + 1]; *b = palette[i * 3 + 2]; }
void dsa_platform_get_palette_range(int f, int n, unsigned char *p) { memcpy(p, palette + f * 3, n * 3); }
void dsa_platform_get_mouse(int *x, int *y, int *b) { *x = *y = *b = 0; }
void dsa_platform_poll_mouse_events(int *x, int *y, int *m, int *l, int *r) { *m = *l = *r = 0; }
LEER(dsa_platform_set_mouse_pos, (int x, int y))
LEER(dsa_platform_set_mouse_range_x, (int a, int b))
LEER(dsa_platform_set_mouse_range_y, (int a, int b))
unsigned short dsa_platform_key_ready(void) { pruefe_budget(); return 0x1C0D; }
unsigned short dsa_platform_key_read(void) { return 0x1C0D; }
NULLWERT(unsigned short, dsa_platform_key_shift_status, (void))
NULLWERT(unsigned char, dsa_platform_get_scancode_state, (int s))
uint32_t dsa_platform_get_ticks_ms(void) { return uhr++; }
void dsa_platform_delay_ms(uint32_t ms) { uhr += ms; pruefe_budget(); }
LEER(dsa_platform_set_game_dir, (const char *p))
const char *dsa_platform_get_game_dir(void) { return "/spiel"; }
LEER(dsa_platform_set_save_dir, (const char *p))
const char *dsa_platform_get_save_dir(void) { return "/spiel"; }
NULLWERT(int, dsa_platform_is_save_dir_redirected, (void))
NULLWERT(int, dsa_platform_is_replay_active, (void))
const char *dsa_platform_resolve_path(const char *p, char *buf, size_t n)
{
	char *c;
	snprintf(buf, n, "%s", p);
	for (c = buf; *c; c++) if (*c == '\\') *c = '/';
	if (buf[0] != '/' && access(buf, 0)) { snprintf(buf, n, "/spiel/%s", p); for (c = buf; *c; c++) if (*c == '\\') *c = '/'; }
	return buf;
}
int dsa_platform_open_ci(const char *f, int flags, int mode) { char b[512]; if (flags & O_CREAT) return open(f, flags, mode); return open(dsa_platform_resolve_path(f, b, sizeof(b)), flags, mode); }
int dsa_platform_unlink_ci(const char *f) { char b[512]; return unlink(dsa_platform_resolve_path(f, b, sizeof(b))); }
LEER(dsa_platform_set_music_mode, (int m))
NULLWERT(int, dsa_platform_get_music_mode, (void))
NULLWERT(int, dsa_platform_play_cd_track, (int t))
LEER(dsa_platform_pause_cd_audio, (int p))
LEER(dsa_platform_stop_cd_audio, (void))
LEER(dsa_platform_load_adlib_bank, (const unsigned char *d, uint32_t l))
NULLWERT(int, dsa_platform_play_xmidi, (const unsigned char *d, uint32_t l, int o))
NULLWERT(int, dsa_platform_has_ship_track, (void))
LEER(dsa_platform_stop_music, (void))
LEER(dsa_platform_pause_music, (int p))
LEER(dsa_platform_set_music_volume, (int v))
NULLWERT(int, dsa_platform_get_music_volume, (void))
NULLWERT(int, dsa_platform_play_voc, (const unsigned char *d, uint32_t l))
LEER(dsa_platform_stop_voc, (void))
NULLWERT(int, dsa_platform_is_voc_playing, (void))
LEER(dsa_platform_set_sfx_volume, (int v))
NULLWERT(int, dsa_platform_get_sfx_volume, (void))
LEER(dsa_platform_set_dump_wav, (const char *p))
LEER(dsa_platform_get_audio_stats, (uint32_t *a, uint32_t *b, uint32_t *c, int *d))
LEER(dsa_platform_register_crash_state_cb, (void (*cb)(char *, int)))
LEER(dsa_platform_log_stub, (const char *n))
void dsa_platform_trace_func_hit(int id, const char *n) { funktion_erreicht(id, n); }
LEER(dsa_platform_set_record_file, (const char *p))
LEER(dsa_platform_set_replay_file, (const char *p))
LEER(dsa_platform_set_fast_replay, (int e))
int dsa_platform_is_fast_replay(void) { return 1; }
LEER(dsa_platform_save_screenshot_bmp, (const char *p))
NULLWERT(int, dsa_run_original_intro, (void))
void dsa_platform_sync_savegames(void) {}
/* Heldenerschaffung und deren Vorspann fehlen im Testprogramm */
int ngen_run_intro(void) { return 0; }
int ngen_run(int a, int b) { return 0; }
void ngen_load_tables_from_exe(const unsigned char *p) {}
