/* splitlay.inc: the split-screen LAYOUT of the game's own split screen (0.3.4; model layout_logic.h, tests\test_layout.c).
 * Included from coop3.c after lobbymust.inc. Stock = the game's two staggered 800x360 viewports; side by side = two half-screen views, left and right.
 *   1. the two CALLs of Camera_RefreshViewports (0x4AE570) to FUN_004AC310 (layout rect -> screen rect: the call at 0x4AE6E8 for viewport 0, at 0x4AE732 for viewport 1) are redirected
 *      to two stdcall wrappers that put the half-screen rect in before the game's own conversion (the same two call sites ThirteenAG's Fusion Fix hooks, MIT; this code is our own);
 *   2. a change of the layout forces the camera to rebuild its viewports (Camera_ApplyMode 0x4AC5A0 sets the refresh byte, then Camera_RefreshViewports);
 *   3. the HUD: every GUI object is drawn by one function (0xE18040) whose shader constants c[0..3] (scale x, scale y, offset x, offset y in clip space) are written at 0xE182A3; a stub there
 *      hands them to lay_gui_adjust, which fits the stock 800x360 HUD into the half viewport (uniform scale, no stretching) while the layout is side by side;
 *   4. the setting: rev2_coop.ini split_layout=0|1 (menu.c), REV2_SPLITLAYOUT=0|1 (lab), `net lay [0|1]`, the pause page's row (menu.c).
 * Cutscenes, the pause menu and every full-screen mode (SetMode 0, 2, 3, 5) never reach any of this: their viewport is the whole screen. */
#include "layout_logic.h"

#define LAY_LOG "layout: "
extern int menu_split_layout(void);          /* menu.c: rev2_coop.ini split_layout */
extern void menu_split_layout_save(int v);   /* menu.c: write it back */

static int g_lay, g_lay_env_done, g_lay_installed, g_lay_gui_installed, g_lay_dirty;
static unsigned g_lay_rect_calls, g_lay_gui_calls, g_lay_gui_fit, g_lay_gui_unstretch, g_lay_log_n, g_lay_refreshes;
static int g_lay_hud_mode = 1;   /* 0 = leave the HUD to the game, 1 = fit (lay_hud_fit) */
static float g_lay_k_adj, g_lay_yoff_adj;   /* lab tuning */
typedef void(__stdcall *lay_conv_t)(void *out, int *rect);

int coop_layout(void) { return g_lay; }

static unsigned lay_cam(void) { return rd32(0x15DE88C); }
static unsigned lay_gm(void) { return rd32(0x157AE00); }
/* the GUI hook runs for every GUI object of every frame: plain reads of the game's own live data (no ReadProcessMemory per value) */
static inline unsigned lay_rd(unsigned a) { return *(volatile unsigned *)(uintptr_t)a; }

/* the two redirected calls */
static void __stdcall lay_rect_call(int vp, void *out, int *rect)
{
    int r[4];
    g_lay_rect_calls++;
    if (lay_rect(g_lay, vp, r)) memcpy(rect, r, sizeof r);
    ((lay_conv_t)0x4AC310)(out, rect);
}
static void __stdcall lay_rect0(void *out, int *rect) { lay_rect_call(0, out, rect); }
static void __stdcall lay_rect1(void *out, int *rect) { lay_rect_call(1, out, rect); }

static int lay_patch_call(unsigned site, const unsigned char *tail, int tail_n, void *fn)
{
    unsigned char cur[16];
    if (!r2_safe_read((void *)site, cur, (unsigned)(5 + tail_n)) || cur[0] != 0xE8 || memcmp(cur + 5, tail, (size_t)tail_n) != 0) return 0;
    unsigned tgt = site + 5 + *(unsigned *)(cur + 1);
    if (tgt != 0x4AC310) return 0;
    unsigned char b[5];
    b[0] = 0xE8;
    *(int *)(b + 1) = (int)((unsigned)fn - (site + 5));
    DWORD old;
    if (!VirtualProtect((void *)site, 5, PAGE_EXECUTE_READWRITE, &old)) return 0;
    memcpy((void *)site, b, 5);
    VirtualProtect((void *)site, 5, old, &old);
    FlushInstructionCache(GetCurrentProcess(), (void *)site, 5);
    return 1;
}

/* ------------------------------------------------------------------ the HUD */
/* the viewport (cam + vp * 400 + 0x48 .. 0x54: left, top, right, bottom in pixels, set by FUN_004AC780) that a GUI draw of w x h pixels is for, -1 = none */
static int lay_vp_of(int w, int h)
{
    unsigned cam = lay_rd(0x15DE88C);
    if (!cam) return -1;
    for (int vp = 0; vp < 2; vp++) {
        unsigned b = cam + (unsigned)vp * 400 + 0x48;
        int l = (int)lay_rd(b), t = (int)lay_rd(b + 4), r = (int)lay_rd(b + 8), bt = (int)lay_rd(b + 12);
        if (abs((r - l) - w) <= 1 && abs((bt - t) - h) <= 1 && w > 0 && h > 0) return vp;
    }
    return -1;
}

static struct { char name[32]; float a; } g_lay_ovr[16];   /* lab: `net lay anchor <class> <0..1>` */
static int g_lay_ovr_n;

/* the GUI object's class name (vtable slot 4 = its type info, name at +4), cached per vtable; the names are logged once each (lab: what is drawn in a half) */
static struct { unsigned vt; char name[32]; int stretch; } g_lay_cls[64];
static int g_lay_cls_n;
static int lay_class_of(void *obj, const char **name_out)
{
    unsigned vt = obj ? lay_rd((unsigned)(uintptr_t)obj) : 0;
    for (int i = 0; i < g_lay_cls_n; i++)
        if (g_lay_cls[i].vt == vt) {
            if (name_out) *name_out = g_lay_cls[i].name;
            return g_lay_cls[i].stretch;
        }
    if (g_lay_cls_n >= 64 || vt < 0x400000 || vt > 0x1700000) return 0;
    char nm[32];
    snprintf(nm, sizeof nm, "vt%08x", vt);
    unsigned fn = lay_rd(vt + 16);
    if (fn >= 0x400000 && fn < 0x1700000) {
        unsigned dti = ((unsigned(__attribute__((thiscall)) *)(void *))(uintptr_t)fn)(obj);
        unsigned sp = dti >= 0x400000 && dti < 0x1700000 ? lay_rd(dti + 4) : 0;
        if (sp >= 0x400000 && sp < 0x1700000) {
            const char *src = (const char *)(uintptr_t)sp;
            size_t k = 0;
            for (; k < sizeof nm - 1 && src[k] >= 0x20 && src[k] < 0x7F; k++) nm[k] = src[k];
            nm[k] = 0;
        }
    }
    int i = g_lay_cls_n++;
    g_lay_cls[i].vt = vt, g_lay_cls[i].stretch = lay_class_stretch(nm);
    snprintf(g_lay_cls[i].name, sizeof g_lay_cls[i].name, "%s", nm);
    if (name_out) *name_out = g_lay_cls[i].name;
    return g_lay_cls[i].stretch;
}

/* the HUD of a split view; called for every GUI object drawn. Any layout: an object that the game stretches (non-uniform pixel scale: the subtitles) is made uniform; side by side
 * only: the stock HUD (authored for an 800x360 box at the viewport's top left, layout_logic.h) is fitted into the half. */
void lay_gui_adjust(float *c, int w, int h, void *obj)
{
    g_lay_gui_calls++;
    if (!g_lay_hud_mode) return;
    unsigned gm = lay_rd(0x157AE00);
    if (!gm || lay_rd(gm + 0x8F4) != 1) return;   /* only the game's split mode */
    int vp = lay_vp_of(w, h);
    if (vp < 0) return;
    const char *name = "";
    int stretch = lay_class_of(obj, &name);
    if (lay_class_keep(name)) return;
    float before[4] = {c[0], c[1], c[2], c[3]};
    const char *how = "";
    if (lay_hud_unstretch(c, w, h, !strcmp(name, "uBioGUISubtitles") ? 1.0f : 0.5f)) {
        how = "unstretched";
        g_lay_gui_unstretch++;
    } else if (g_lay == LAY_SIDE) {
        float anchor = lay_class_anchor(name);
        for (int i = 0; i < g_lay_ovr_n; i++)
            if (!strcmp(g_lay_ovr[i].name, name)) anchor = g_lay_ovr[i].a;
        lay_hud_fit(c, w, h, *(volatile float *)(uintptr_t)0x153C628, *(volatile float *)(uintptr_t)0x153C62C, stretch ? LAY_HUD_STRETCH : LAY_HUD_FIT, anchor);
        how = stretch ? "stretch" : "fit";
        g_lay_gui_fit++;
    }
    if (g_lay_log_n && how[0]) {
        g_lay_log_n--;
        r2_log(LAY_LOG "gui %s vp %d %dx%d %s: c %.4f %.4f %.4f %.4f -> %.4f %.4f %.4f %.4f", name, vp, w, h, how, before[0], before[1], before[2], before[3], c[0], c[1], c[2], c[3]);
    }
}

static void lay_gui_probe(float *c, int w, int h, void *obj)   /* lab: log the GUI draws of the game's own split (any layout), before the fit */
{
    if (!g_lay_log_n || (g_lay == LAY_SIDE && g_lay_hud_mode)) return;
    unsigned gm = lay_rd(0x157AE00);
    if (!gm || lay_rd(gm + 0x8F4) != 1) return;
    const char *name = "";
    lay_class_of(obj, &name);
    g_lay_log_n--;
    r2_log(LAY_LOG "probe %s draw %dx%d: c %.4f %.4f %.4f %.4f (scale globals %.3f %.3f, vp %d)", name, w, h, c[0], c[1], c[2], c[3], rdf(0x153C628), rdf(0x153C62C), lay_vp_of(w, h));
}

void lay_gui_entry(float *c, int w, int h, void *obj)
{
    lay_gui_probe(c, w, h, obj);
    lay_gui_adjust(c, w, h, obj);
}

static int lay_gui_install(void)
{
    static const unsigned char want[7] = {0x83, 0x66, 0x4C, 0xFD, 0x8B, 0x45, 0x08};
    unsigned char cur[7];
    if (g_lay_gui_installed) return 1;
    if (!r2_safe_read((void *)0xE182A3, cur, 7) || memcmp(cur, want, 7) != 0) {
        r2_log(LAY_LOG "GUI transform site 0xE182A3 differs: the HUD fit is NOT installed");
        return 0;
    }
    unsigned char *s = VirtualAlloc(NULL, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!s) return 0;
    static const unsigned char pre[] = {0x60, 0x9C, 0x8D, 0x44, 0x24, 0x24,   /* pushad; pushfd; lea eax,[esp+0x24] (the esp of the hooked code) */
                                        0x8B, 0x48, 0x30, 0x2B, 0x48, 0x0C,   /* mov ecx,[eax+0x30]; sub ecx,[eax+0x0C]   = width in pixels */
                                        0x8B, 0x58, 0x10, 0x2B, 0x58, 0x34,   /* mov ebx,[eax+0x10]; sub ebx,[eax+0x34]   = height */
                                        0xFF, 0x70, 0x3C,                     /* push dword [eax+0x3C]: the GUI object (this of the draw function) */
                                        0x53, 0x51, 0x52,                     /* push ebx; push ecx; push edx (the constants) */
                                        0xB8};                                /* mov eax, imm32 */
    int n = 0;
    memcpy(s + n, pre, sizeof pre), n += (int)sizeof pre;
    *(unsigned *)(s + n) = (unsigned)(uintptr_t)lay_gui_entry, n += 4;
    static const unsigned char mid[] = {0xFF, 0xD0, 0x83, 0xC4, 0x10, 0x9D, 0x61,   /* call eax; add esp,16; popfd; popad */
                                        0x83, 0x66, 0x4C, 0xFD, 0x8B, 0x45, 0x08,   /* the 7 stolen bytes: and dword [esi+4C],-3; mov eax,[ebp+8] */
                                        0x68};                                      /* push imm32 */
    memcpy(s + n, mid, sizeof mid), n += (int)sizeof mid;
    *(unsigned *)(s + n) = 0xE182AA, n += 4;
    s[n++] = 0xC3;
    unsigned char hook[7] = {0xE9, 0, 0, 0, 0, 0x90, 0x90};
    *(int *)(hook + 1) = (int)((unsigned)(uintptr_t)s - (0xE182A3 + 5));
    DWORD old;
    if (!VirtualProtect((void *)0xE182A3, 7, PAGE_EXECUTE_READWRITE, &old)) return 0;
    memcpy((void *)0xE182A3, hook, 7);
    VirtualProtect((void *)0xE182A3, 7, old, &old);
    FlushInstructionCache(GetCurrentProcess(), (void *)0xE182A3, 7);
    g_lay_gui_installed = 1;
    r2_log(LAY_LOG "GUI transform hook installed at 0xE182A3 (stub %p)", (void *)s);
    return 1;
}

/* the gameplay camera's field of view: the look camera builds its projection (cLookCamera_vf24 0x4B1790, thiscall(this, a) -> a: FUN_00B82960(near, far, fov * pi / 180, aspect) with the
 * fields this+0x34 / 0x30 / 0x3C / 0x38). The game keeps the VERTICAL field of view: a half-screen view (aspect 0.89) would show a narrow slice of the room, the player cut at the picture's
 * edge. The FOV is raised for the call so that the view keeps the horizontal field of a lay_fov_ref aspect (1.5 = three to two); the field is put back afterwards; 0 = the game's own. */
typedef unsigned(__attribute__((thiscall)) *lay_look_t)(void *self, unsigned a);
static lay_look_t o_lay_look;
static float g_lay_fov_ref = LAY_FOV_REF_DEFAULT;
static unsigned g_lay_fov_calls, g_lay_fov_log, g_lay_fov_seen;

static unsigned __attribute__((thiscall)) h_lay_look(void *self, unsigned a)
{
    volatile float *asp = (volatile float *)((char *)self + 0x38), *fov = (volatile float *)((char *)self + 0x3C);
    float of = *fov, oa = *asp;
    g_lay_fov_seen++;
    if (g_lay_fov_seen <= 3 || g_lay_fov_log) {
        if (g_lay_fov_log) g_lay_fov_log--;
        r2_log(LAY_LOG "look camera %p: fov %.2f aspect %.4f", self, of, oa);
    }
    if (g_lay == LAY_SIDE && g_lay_fov_ref > 0.0f) {
        unsigned gm = lay_rd(0x157AE00);
        if (gm && lay_rd(gm + 0x8F4) == 1) {
            float nf = lay_fov_for(of, oa, g_lay_fov_ref);
            if (nf != of) {
                g_lay_fov_calls++;
                *fov = nf;
                unsigned r = o_lay_look(self, a);
                *fov = of;
                return r;
            }
        }
    }
    return o_lay_look(self, a);
}

static int lay_fov_install(void)
{
    static const unsigned char want[5] = {0xF3, 0x0F, 0x10, 0x41, 0x38};   /* movss xmm0, [ecx+0x38] */
    if (o_lay_look) return 1;
    void *t = w_tramp(0x4B1790, want, 5);
    if (!t) {
        r2_log(LAY_LOG "look camera 0x4B1790 differs: the FOV is left to the game");
        return 0;
    }
    o_lay_look = (lay_look_t)t;
    w_jmp(0x4B1790, 5, (void *)h_lay_look);
    r2_log(LAY_LOG "look camera hook installed at 0x4B1790");
    return 1;
}

/* ------------------------------------------------------------------ install / apply */
static int lay_install(void)
{
    static const unsigned char t0[] = {0x6A, 0x01, 0x6A, 0x00, 0x8B, 0xCE, 0xE8};   /* push 1; push 0; mov ecx,esi; call FUN_004A68C0 (viewport 0 on) */
    static const unsigned char t1[] = {0x6A, 0x01, 0x6A, 0x01, 0x8B, 0xCE, 0xE8};
    if (g_lay_installed) return 1;
    int a = lay_patch_call(0x4AE6E8, t0, (int)sizeof t0, (void *)lay_rect0), b = lay_patch_call(0x4AE732, t1, (int)sizeof t1, (void *)lay_rect1);
    r2_log(LAY_LOG "viewport rect calls redirected: viewport 0 %s, viewport 1 %s", a ? "yes" : "NO", b ? "yes" : "NO");
    if (!a || !b) {
        if (a) { /* put the call back is not needed: with the layout stock the wrapper passes the game's own rect through */ }
        return g_lay_installed = (a && b);
    }
    lay_gui_install();
    lay_fov_install();
    return g_lay_installed = 1;
}

/* make the game rebuild its viewports now (game thread) */
static void lay_apply_now(void)
{
    unsigned cam = lay_cam();
    if (!cam || !g_lay_installed) return;
    unsigned a[2] = {cam, 1}, c[1] = {cam};
    do_call(2, 0x4AC5A0, a, 2);   /* Camera_ApplyMode(1): the refresh byte */
    do_call(2, 0x4AE570, c, 1);   /* Camera_RefreshViewports */
    g_lay_refreshes++;
}

void coop_layout_set(int v)   /* the pause page / `net lay`: 0 stock, 1 side by side; saved */
{
    if (!lay_valid(v) || v == g_lay) return;
    g_lay = v;
    g_lay_dirty = 1;
    menu_split_layout_save(v);
    r2_log(LAY_LOG "layout -> %s", v == LAY_SIDE ? "side by side" : "stock (top and bottom)");
}

/* per frame (coop_game_frame) */
static void lay_frame(void)
{
    if (!g_lay_env_done) {
        char v[8];
        g_lay_env_done = 1;
        g_lay = r2_env("REV2_SPLITLAYOUT", v, sizeof v) ? (v[0] == '1' ? LAY_SIDE : LAY_STOCK) : (menu_split_layout() == LAY_SIDE ? LAY_SIDE : LAY_STOCK);
        if (g_lay != LAY_STOCK || (r2_env("REV2_LAYPROBE", v, sizeof v) && v[0] == '1')) lay_install();   /* nothing is patched while the layout is the game's own; the first change installs (REV2_LAYPROBE=1: lab, for the stock draws' log) */
    }
    if (!g_lay_installed && g_lay_env_done) {   /* the game's own split screen starts: the HUD's unstretch rule (subtitles) applies to the stock layout too */
        unsigned gm = lay_gm();
        if (gm && rd32(gm + 0x8F4) == 1) lay_install();
    }
    if (g_lay_dirty) {
        if (!g_lay_installed && !lay_install()) {
            g_lay_dirty = 0;
            g_lay = LAY_STOCK;
            r2_log(LAY_LOG "cannot be applied on this build: stock");
            return;
        }
        g_lay_dirty = 0;
        lay_apply_now();
    }
}

static void lay_command(const char *arg, char *out, int size)
{
    while (*arg == ' ') arg++;
    if (*arg == '0' || *arg == '1') coop_layout_set(*arg - '0');
    else if (!strncmp(arg, "hud", 3)) {   /* net lay hud <0|1> [k adjust] [yoff adjust px] */
        float k = g_lay_k_adj, y = g_lay_yoff_adj;
        int m = g_lay_hud_mode;
        sscanf(arg + 3, "%d %f %f", &m, &k, &y);
        g_lay_hud_mode = m, g_lay_k_adj = k, g_lay_yoff_adj = y;
    } else if (!strncmp(arg, "anchor", 6)) {   /* net lay anchor <class name> <0 top .. 1 bottom> | anchor clear: lab override of a class's place in the half */
        char nm[32] = "";
        float a = 1.0f;
        if (!strncmp(arg + 6, " clear", 6)) g_lay_ovr_n = 0;
        else if (sscanf(arg + 6, "%31s %f", nm, &a) == 2) {
            int i = 0;
            for (; i < g_lay_ovr_n; i++)
                if (!strcmp(g_lay_ovr[i].name, nm)) break;
            if (i == g_lay_ovr_n && g_lay_ovr_n < 16) g_lay_ovr_n++;
            if (i < 16) snprintf(g_lay_ovr[i].name, sizeof g_lay_ovr[i].name, "%s", nm), g_lay_ovr[i].a = a;
        }
    } else if (!strncmp(arg, "inst", 4)) {
        lay_install();
    } else if (!strncmp(arg, "fov", 3)) {   /* net lay fov <reference aspect, 0 = the game's own> [log n] */
        float r = g_lay_fov_ref;
        unsigned lg = 0;
        sscanf(arg + 3, "%f %u", &r, &lg);
        g_lay_fov_ref = r;
        g_lay_fov_log = lg;
    } else if (!strncmp(arg, "log", 3)) {
        int n = 20;
        sscanf(arg + 3, "%d", &n);
        g_lay_log_n = (unsigned)n;
    } else if (!strncmp(arg, "now", 3)) lay_apply_now();
    snprintf(out, (size_t)size, "layout %s (installed %d, gui hook %d, dirty %d): rect calls %u, gui draws %u, fitted %u, unstretched %u, refreshes %u; hud mode %d k+%.3f yoff+%.1f",
             g_lay == LAY_SIDE ? "side by side" : "stock", g_lay_installed, g_lay_gui_installed, g_lay_dirty, g_lay_rect_calls, g_lay_gui_calls, g_lay_gui_fit, g_lay_gui_unstretch, g_lay_refreshes, g_lay_hud_mode, g_lay_k_adj, g_lay_yoff_adj);
    size_t o = strlen(out);
    snprintf(out + o, (size_t)size - o, "; fov ref %.2f (%u raised of %u camera calls), classes seen:", g_lay_fov_ref, g_lay_fov_calls, g_lay_fov_seen);
    for (int i = 0; i < g_lay_cls_n; i++) {
        o = strlen(out);
        snprintf(out + o, (size_t)size - o, " %s%s", g_lay_cls[i].name, g_lay_cls[i].stretch ? "*" : "");
    }
}
