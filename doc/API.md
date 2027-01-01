# Справочник API

[Руководство](GUIDE.md) · [Низкоуровневые исходники](../src)

## FILE

[Исходник](../src/file.inc)

~~~c
uint16_t rke_fload(const char *path, uint8_t *buf, uint16_t max);
void rke_fpos(uint16_t pos);
uint16_t rke_fread(const char *path, uint8_t *buf, uint16_t len);
uint8_t rke_fsave(const char *path, const uint8_t *buf, uint16_t len);
uint8_t rke_fdel(const char *path);
uint8_t rke_fmkdir(const char *path);
uint8_t rke_finit(void);
void rke_fexit(void);
uint16_t rke_sd_list(const char *directory, uint8_t *entries, uint16_t capacity);
uint8_t rke_sd_size(const char *path, uint8_t *size_le);
uint8_t rke_sd_move(const char *from, const char *to);
~~~

## GFX

[Исходник](../src/gfx.inc)

~~~c
void rke_ginit(uint8_t *buf, uint8_t font);
void rke_gcolor(uint8_t g);
void rke_gop(uint8_t op);
void rke_gcls(void);
void rke_gall(void);
void rke_gshow(void);
void rke_gfont(uint8_t *font, uint8_t groups);
void rke_gpoint(uint8_t x, uint8_t y);
uint8_t rke_gget(uint8_t x, uint8_t y);
void rke_gline(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1);
void rke_gfill(uint8_t x, uint8_t y, uint8_t w, uint8_t h);
void rke_gbox(uint8_t x, uint8_t y, uint8_t w, uint8_t h);
void rke_spr(int8_t x, int8_t y, const uint8_t *img);
void rke_gblit(uint8_t cx, uint8_t cy, const uint8_t *img);
extern uint8_t *rke_gbuf;
~~~

## MAP

[Исходник](../src/map.inc)

~~~c
void rke_mmap(const uint8_t *map, const uint8_t *tiles);
void rke_mwin(uint8_t x, uint8_t y, uint8_t w, uint8_t h);
void rke_mdraw(uint16_t x, uint16_t y);
uint8_t rke_mtile(uint8_t tx, uint8_t ty);
void rke_mset(uint8_t tx, uint8_t ty, uint8_t t);
void rke_mbuf(uint8_t *buf, uint16_t size);
void rke_mscroll(uint16_t x, uint16_t y);
void rke_mstep(int8_t dx, int8_t dy);
extern uint16_t rke_mx;
extern uint16_t rke_my;
~~~

## PLAT

[Исходник](../src/plat.inc)

~~~c
void rke_screen(uint8_t mode);
void rke_page(uint8_t *buf);
void rke_view(uint8_t *buf);
void rke_cls(void);
void rke_video(void);
uint8_t *rke_at(uint8_t x, uint8_t y);
void rke_put(uint8_t x, uint8_t y, uint8_t c);
void rke_done(void);
uint8_t rke_poll(void);
void rke_set_hook(void (*fn)(void));
void rke_wait(uint8_t n);
void rke_tick(uint8_t n);
uint8_t rke_joy(void);
uint8_t rke_input(void);
uint8_t rke_row(uint8_t col);
uint8_t rke_mods(void);
uint8_t rke_key(void);
uint8_t rke_inkey(void);
uint8_t rke_fkeys(void);
uint8_t rke_anykey(void);
void rke_waitkey(void);
uint8_t rke_os(void);
extern uint8_t rke_mode;
extern uint8_t *rke_vram;
extern uint8_t *rke_buf;
extern uint8_t rke_bpl;
extern uint8_t rke_w;
extern uint8_t rke_h;
extern uint8_t *rke_shown;
extern volatile uint16_t rke_frames;
extern uint8_t rke_held;
extern uint8_t rke_hit;
~~~

## PROF

[Исходник](../src/prof.inc)

~~~c
uint8_t rke_pfload(uint8_t *buf);
uint8_t rke_pfsave(void);
char *rke_pfname(uint8_t p);
uint8_t rke_pfnext(uint8_t p);
uint8_t rke_pfwho(void);
void rke_pfset(uint8_t p);
uint8_t rke_pfadd(const char *name);
void rke_pfdel(uint8_t p);
uint8_t *rke_pfget(const char *id, uint8_t p);
uint8_t *rke_pfrec(const char *id, uint8_t p);
uint8_t rke_pfsput(const char *id, const uint8_t *buf, uint16_t len);
uint16_t rke_pfsget(const char *id, uint8_t *buf, uint16_t max);
void rke_pfsdel(const char *id);
uint8_t rke_pfmenu(void);
~~~

## RND

[Исходник](../src/rnd.inc)

~~~c
void rke_seed(uint16_t s);
uint8_t rke_rnd(void);
uint8_t rke_rndn(uint8_t n);
void rke_shuffle(uint8_t *buf, uint8_t n);
~~~

## SND

[Исходник](../src/snd.inc)

~~~c
void rke_sfx(const uint8_t *s);
void rke_play(const uint8_t *song);
uint8_t rke_mus(void);
~~~

## SPR

[Исходник](../src/spr.inc)

~~~c
void rke_slist(uint8_t *tab, uint8_t n, uint8_t w, uint8_t h);
void rke_sput(uint8_t n, int8_t x, int8_t y, const uint8_t *img);
void rke_sputc(uint8_t n, int8_t cx, int8_t cy, const uint8_t *img);
void rke_scolor(uint8_t n, uint8_t g);
void rke_sdraw(void);
void rke_shide(void);
void rke_sreset(void);
uint8_t rke_scoll(uint8_t a, uint8_t b);
uint8_t rke_spix(uint8_t a, uint8_t b);
uint8_t rke_sfind(uint8_t n, uint8_t from, uint8_t exact);
uint8_t rke_sbg(uint8_t n);
~~~

## TEXT

[Исходник](../src/text.inc)

~~~c
void rke_locate(uint8_t x, uint8_t y);
void rke_putc(uint8_t c);
void rke_tmap(const uint8_t *tab);
void rke_puts(const char *s);
void rke_print(uint8_t x, uint8_t y, const char *s);
void rke_center(uint8_t y, const char *s);
void rke_rep(uint8_t c, uint8_t n);
void rke_putu(uint16_t n);
void rke_putn(uint16_t n, uint8_t w);
void rke_putz(uint16_t n, uint8_t w);
void rke_puti(int16_t n, uint8_t w);
void rke_puth(uint8_t b);
void rke_rect(uint8_t x, uint8_t y, uint8_t w, uint8_t h);
void rke_fill(uint8_t c);
void rke_win(void);
void rke_box(void);
uint8_t rke_menu(const char *items, uint8_t n, uint8_t sel);
uint8_t rke_gets(char *buf, uint8_t max);
extern uint8_t rke_tx;
extern uint8_t rke_ty;
extern uint8_t rke_mark;
~~~

## Камера, параллакс и кэш

[Интерфейс rke_game.h](../include/rke_game.h)

- rke_camera_follow — ограничение камеры и шаг за целью.
- rke_layer_draw — повторяющиеся слои и сдвиг по точкам.
- rke_pager_open, rke_pager_byte — кэш SD на 512 байт.
