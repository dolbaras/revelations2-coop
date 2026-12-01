/*
 * layout_logic.h (0.3.4): the split-screen LAYOUT of the game's own split screen. Pure C, no game, no Windows: splitlay.inc applies it, tests/test_layout.c checks it.
 *
 * The stock game builds two 800x360 viewports STAGGERED in its 1280x720 layout space (Camera_RefreshViewports 0x4AE570): viewport 0 = (136, 0)-(936, 360) top left, viewport 1 =
 * (344, 360)-(1144, 720) bottom right, the rest black. The layout space is what the game maps to the screen (FUN_004AC310: rect * screen / 1280x720), whatever the window size.
 * Layout 1 gives each player one HALF of the screen, side by side: (0, 0)-(640, 720) and (640, 0)-(1280, 720), two tall views; the game takes the camera's aspect from the
 * viewport (the picture is not stretched), the HUD of each half is fitted by lay_hud_* below (the HUD is authored for an 800x360 box).
 */
#ifndef LAYOUT_LOGIC_H
#define LAYOUT_LOGIC_H

#include <math.h>
#include <string.h>

enum { LAY_STOCK = 0, LAY_SIDE = 1, LAY_COUNT = 2 };

/* the stock viewport boxes of the game, layout units */
enum { LAY_STOCK_W = 800, LAY_STOCK_H = 360, LAY_SPACE_W = 1280, LAY_SPACE_H = 720 };

static inline int lay_valid(int layout) { return layout == LAY_STOCK || layout == LAY_SIDE; }

/* the rect (left, top, right, bottom in layout units) of viewport vp (0 / 1) for a layout; returns 0 when the layout leaves the game's own rect alone */
static inline int lay_rect(int layout, int vp, int rect[4])
{
    if (layout != LAY_SIDE || (vp != 0 && vp != 1)) return 0;
    rect[0] = vp == 0 ? 0 : LAY_SPACE_W / 2;
    rect[1] = 0;
    rect[2] = vp == 0 ? LAY_SPACE_W / 2 : LAY_SPACE_W;
    rect[3] = LAY_SPACE_H;
    return 1;
}

/* ------------------------------------------------------------------ the HUD
 * Every GUI object is drawn with shader constants c[0..3] = (scale x, scale y, offset x, offset y) in clip space of the viewport it is drawn into (measured on the N100, split
 * mode, 1280x720: an 800x360 viewport gives c = (2/800, -2/360, -1, 1) for an object at the viewport's top left, a half viewport 640x720 gives (2/640, -2/720, -1, 1): the game
 * divides by the viewport size but keeps the pixel size of the HUD, authored for an 800x360 box where one unit is gx / gy pixels (the GUI scale globals 0x153C628 / 0x153C62C, 1.0 at 720p).
 * FIT   (most objects): the box is scaled uniformly to the half's width (k = w / (800 gx)), left edge kept, then placed at the top, middle or bottom of the half (lay_class_anchor): no stretching, nothing cut off.
 * STRETCH (the full-viewport layers: damage splatter, damage 2, fades): the box fills the whole half (kx = w / (800 gx), ky = h / (360 gy)), the picture of a layer is meant to cover the view. */
enum { LAY_HUD_FIT = 0, LAY_HUD_STRETCH = 1 };

/* the inventory screens (uGUIInventory...) keep the game's own constants: their 2D panel and the 3D item views (placed by FUN_0096C410 with min(w / 1280, h / 720), the same 0.5 in the
 * stock 800x360 view and in a 640x720 half) agree with each other as drawn, and the panel (about 600 units wide) fits the half's width; any shift or scale of ours would part them */
static inline int lay_class_keep(const char *name)
{
    return name && !strncmp(name, "uGUIInventory", 13);
}

/* where a FIT object sits in the half, 0 = top, 0.5 = middle, 1 = bottom: the stock HUD hugs the corners of its 800x360 box (ammo, herb count, flashlight and the item popup at the bottom,
 * objective markers and hints at the top); a box centred in a half 720 high would leave all of it in the middle. Objects centred on the view (reticle, action prompt, search, weak points,
 * prompts) stay in the middle, where the box's centre is the half's centre; unknown objects go to the bottom like the ammo block. */
static inline float lay_class_anchor(const char *name)
{
    static const char *const middle[] = {"uGUIReticle", "uGUIActionIcon", "uGUISearch", "uWeakPoint", "uGUIGesture", "uGUICommand", "uGUIIndicator", "uGUITextVoice"};
    static const char *const top[] = {"uGUICutin", "uGUITimer", "uGUIPurpose", "uGUIGuide", "uGUITutorial", "uGUIMissionFailed"};
    if (!name) return 0.5f;
    for (unsigned i = 0; i < sizeof middle / sizeof middle[0]; i++)
        if (!strncmp(name, middle[i], strlen(middle[i]))) return 0.5f;
    for (unsigned i = 0; i < sizeof top / sizeof top[0]; i++)
        if (!strncmp(name, top[i], strlen(top[i]))) return 0.0f;
    return 1.0f;
}

static inline int lay_class_stretch(const char *name)
{
    return name && (!strcmp(name, "uGUIFade") || !strcmp(name, "uGUIDamage") || !strcmp(name, "uGUIDamage2"));
}

/* c: the game's four constants, changed in place; w x h = the viewport in pixels; gx / gy = the GUI scale globals; anchor = 0 top, 0.5 middle, 1 bottom of the half (FIT only) */
static inline void lay_hud_fit(float c[4], int w, int h, float gx, float gy, int mode, float anchor)
{
    if (w <= 0 || h <= 0 || gx <= 0.0f || gy <= 0.0f) return;
    float kx = (float)w / ((float)LAY_STOCK_W * gx);
    if (mode == LAY_HUD_STRETCH) {
        float ky = (float)h / ((float)LAY_STOCK_H * gy);
        c[0] *= kx, c[1] *= ky;
        c[2] = (c[2] + 1.0f) * kx - 1.0f;
        c[3] = (c[3] - 1.0f) * ky + 1.0f;
        return;
    }
    float box_h = (float)LAY_STOCK_H * gy * kx;   /* px */
    float yoff = ((float)h - box_h) * anchor;
    c[0] *= kx, c[1] *= kx;
    c[2] = (c[2] + 1.0f) * kx - 1.0f;
    c[3] = kx * c[3] + (1.0f - kx) - 2.0f * yoff / (float)h;
}

/* UNSTRETCH (measured: the subtitles, uBioGUISubtitles): some objects are authored for the WHOLE 1280x720 layout and the game fits that layout into the viewport axis by axis
 * (x by w / 1280, y by h / 720): in the stock 800x360 views 0.625 against 0.5 (a quarter too wide), in a 640x720 half 0.5 against 1.0 (twice too tall). Such an object has a
 * non-uniform pixel scale (ax != ay in the constants: ax = c0 w / 2, ay = -c1 h / 2). The smaller scale is used for both axes (the layout box 1280 s x 720 s), centred across,
 * and down at the bottom (anchor 1) or in the middle (anchor 0.5) of the view. Returns 0 (c untouched) when the object is uniform. */
static inline int lay_hud_unstretch(float c[4], int w, int h, float anchor)
{
    if (w <= 0 || h <= 0) return 0;
    float ax = c[0] * (float)w * 0.5f, ay = -c[1] * (float)h * 0.5f;
    if (!(ax > 0.0f) || !(ay > 0.0f)) return 0;
    float big = ax > ay ? ax : ay, small = ax > ay ? ay : ax;
    if (big < small * 1.08f) return 0;   /* uniform enough: the game's own */
    float s = small;
    float xu = (c[2] + 1.0f) / c[0], yu = (1.0f - c[3]) / (-c[1]);   /* the object's origin in layout units */
    float off_x = ((float)w - (float)LAY_SPACE_W * s) * 0.5f, off_y = ((float)h - (float)LAY_SPACE_H * s) * anchor;
    if (off_x < 0.0f) off_x = 0.0f;
    if (off_y < 0.0f) off_y = 0.0f;
    c[0] = 2.0f * s / (float)w;
    c[1] = -2.0f * s / (float)h;
    c[2] = 2.0f * (xu * s + off_x) / (float)w - 1.0f;
    c[3] = 1.0f - 2.0f * (yu * s + off_y) / (float)h;
    return 1;
}

/* ------------------------------------------------------------------ the field of view
 * The game keeps the VERTICAL field of view of the gameplay camera whatever the viewport's aspect (the stock 800x360 views are wider than 16:9 and show the whole width). A tall
 * half view (aspect 0.89) would show a narrow slice, the player cut by the picture's edge. The vertical angle is raised so that the half keeps the horizontal field of a view
 * of aspect `ref` (1.5 = three to two; the full-screen 16:9 would need 98 degrees at this aspect, too much). Only views narrower than 1.2:1 are touched (the half views). */
#define LAY_FOV_REF_DEFAULT 1.5f

static inline float lay_fov_for(float fov_deg, float aspect, float ref)
{
    if (!(ref > 0.0f) || !(aspect > 0.2f && aspect < 1.2f) || !(fov_deg > 1.0f && fov_deg < 170.0f)) return fov_deg;
    double t = tan((double)fov_deg * 3.14159265358979 / 360.0) * (double)ref / (double)aspect;
    double nf = 2.0 * atan(t) * 180.0 / 3.14159265358979;
    if (nf > 150.0) nf = 150.0;
    return nf > (double)fov_deg ? (float)nf : fov_deg;
}

#endif
