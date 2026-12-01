/* test_layout.c (0.3.4): the viewport rects of the split-screen layouts (native/layout_logic.h): the game's own stock layout is left alone, side by side gives each
 * viewport one half of the 1280x720 layout space, the halves tile the screen without a gap or an overlap, each is taller than wide (the game derives the camera's aspect from it). */
#include <math.h>
#include <stdio.h>

#include "../native/layout_logic.h"

static int bad, n;
#define CHECK(c, ...) do { n++; if (!(c)) { bad++; printf("FAIL: "); printf(__VA_ARGS__); printf("\n"); } } while (0)

int main(void)
{
    int r0[4] = {136, 0, 936, 360}, r1[4] = {344, 360, 1144, 720};
    CHECK(lay_valid(LAY_STOCK) && lay_valid(LAY_SIDE) && !lay_valid(2) && !lay_valid(-1), "valid layouts");
    CHECK(!lay_rect(LAY_STOCK, 0, r0) && r0[0] == 136 && r0[2] == 936, "stock leaves the game's rect 0 alone");
    CHECK(!lay_rect(LAY_STOCK, 1, r1) && r1[0] == 344 && r1[3] == 720, "stock leaves the game's rect 1 alone");
    CHECK(!lay_rect(LAY_SIDE, 2, r0), "no third viewport");
    int a[4], b[4];
    CHECK(lay_rect(LAY_SIDE, 0, a) && lay_rect(LAY_SIDE, 1, b), "side by side sets both");
    CHECK(a[0] == 0 && a[1] == 0 && a[2] == 640 && a[3] == 720, "left half 0,0-640,720 (%d,%d-%d,%d)", a[0], a[1], a[2], a[3]);
    CHECK(b[0] == 640 && b[1] == 0 && b[2] == 1280 && b[3] == 720, "right half 640,0-1280,720 (%d,%d-%d,%d)", b[0], b[1], b[2], b[3]);
    CHECK(a[2] == b[0] && a[3] == b[3] && a[1] == b[1], "the halves tile the layout space");
    CHECK((a[3] - a[1]) > (a[2] - a[0]), "tall views (%dx%d)", a[2] - a[0], a[3] - a[1]);
    CHECK(a[2] - a[0] == b[2] - b[0], "equal halves");
    /* the HUD constants of an object at the viewport's top left (measured live: c = (2/w, -2/h, -1, 1) at 1 px per unit) */
    {
        float c[4] = {2.0f / 640, -2.0f / 720, -1.0f, 1.0f};
        lay_hud_fit(c, 640, 720, 1.0f, 1.0f, LAY_HUD_FIT, 0.5f);
        CHECK(fabsf(c[0] - 0.0025f) < 1e-6f && fabsf(c[1] + 2.0f * 0.8f / 720) < 1e-6f && fabsf(c[2] + 1.0f) < 1e-6f && fabsf(c[3] - 0.4f) < 1e-5f, "fit, half 640x720: %.5f %.5f %.5f %.5f", c[0], c[1], c[2], c[3]);
        /* the box is 800 x 360 units = 640 x 288 px, centred: its top edge at 216 px = clip 0.4, its bottom at 504 px = clip -0.4 */
        float bottom = c[3] + c[1] * 360.0f;
        CHECK(fabsf(bottom + 0.4f) < 1e-4f, "fit: the box bottom is at clip %.4f", bottom);
        float x1 = c[2] + c[0] * 800.0f;
        CHECK(fabsf(x1 - 1.0f) < 1e-5f, "fit: the box right edge is the half's right edge (%.4f)", x1);
        float d[4] = {2.0f / 640, -2.0f / 720, -1.0f, 1.0f};
        lay_hud_fit(d, 640, 720, 1.0f, 1.0f, LAY_HUD_STRETCH, 0.0f);
        CHECK(fabsf(d[0] - 2.0f / 800) < 1e-6f && fabsf(d[1] + 2.0f / 360) < 1e-6f && d[2] == -1.0f && d[3] == 1.0f, "stretch: the stock clip transform again");
        /* 1080p: the GUI scale globals are 1.5, the half is 960 x 1080: the same picture as at 720p */
        float e[4] = {2.0f / 960, -2.0f / 1080, -1.0f, 1.0f}, e0[4] = {2.0f / 960 * 1.5f, -2.0f / 1080 * 1.5f, -1.0f, 1.0f};
        lay_hud_fit(e0, 960, 1080, 1.5f, 1.5f, LAY_HUD_FIT, 0.5f);
        CHECK(fabsf(e0[0] - 0.0025f) < 1e-6f && fabsf(e0[3] - 0.4f) < 1e-5f, "fit at 1080p: %.5f %.5f", e0[0], e0[3]);
        (void)e;
        float b[4] = {2.0f / 640, -2.0f / 720, -1.0f, 1.0f}, t[4] = {2.0f / 640, -2.0f / 720, -1.0f, 1.0f};
        lay_hud_fit(b, 640, 720, 1.0f, 1.0f, LAY_HUD_FIT, 1.0f);
        CHECK(fabsf(b[3] + b[1] * 360.0f + 1.0f) < 1e-4f, "bottom anchor: the box bottom is the half's bottom (%.4f)", b[3] + b[1] * 360.0f);
        lay_hud_fit(t, 640, 720, 1.0f, 1.0f, LAY_HUD_FIT, 0.0f);
        CHECK(fabsf(t[3] - 1.0f) < 1e-5f, "top anchor: the box top is the half's top (%.4f)", t[3]);
        float z[4] = {1, 1, 1, 1};
        lay_hud_fit(z, 0, 720, 1.0f, 1.0f, LAY_HUD_FIT, 0.5f);
        CHECK(z[0] == 1 && z[3] == 1, "no width: nothing changes");
    }
    CHECK(lay_class_stretch("uGUIDamage") && lay_class_stretch("uGUIDamage2") && lay_class_stretch("uGUIFade") && !lay_class_stretch("uGUIReticle") && !lay_class_stretch(NULL), "the stretched layers");
    CHECK(lay_class_keep("uGUIInventoryCampaign") && lay_class_keep("uGUIInventoryRaid") && !lay_class_keep("uGUIReticle") && !lay_class_keep(NULL), "the inventory screens keep the game's constants");
    CHECK(lay_class_anchor("uGUIReticle") == 0.5f && lay_class_anchor("uGUIActionIcon2") == 0.5f && lay_class_anchor("uGUICutin") == 0.0f && lay_class_anchor("uGUITimer") == 0.0f && lay_class_anchor("uGUIEquipShortcut") == 1.0f && lay_class_anchor("uGUIHeal") == 1.0f && lay_class_anchor("uGUIGetItem") == 1.0f && lay_class_anchor(NULL) == 0.5f, "class anchors");
    /* the unstretch rule: subtitles, the 1280x720 layout fitted per axis */
    {
        float c[4] = {2.0f / 1280, -2.0f / 720, -1.0f, 1.0f};
        CHECK(lay_hud_unstretch(c, 800, 360, 1.0f) && fabsf(c[0] - 1.0f / 800) < 1e-7f && fabsf(c[1] + 2.0f * 0.5f / 360) < 1e-7f && fabsf(c[2] + 0.8f) < 1e-6f && fabsf(c[3] - 1.0f) < 1e-6f, "stock view: subtitles uniform 0.5, centred: %.5f %.5f %.5f %.5f", c[0], c[1], c[2], c[3]);
        float d[4] = {2.0f / 1280, -2.0f / 720, -1.0f, 1.0f};
        CHECK(lay_hud_unstretch(d, 640, 720, 1.0f) && fabsf(d[0] - 1.0f / 640) < 1e-7f && fabsf(d[1] + 1.0f / 720) < 1e-7f && fabsf(d[2] + 1.0f) < 1e-6f && fabsf(d[3]) < 1e-6f, "half view: subtitles uniform 0.5, at the bottom: %.5f %.5f %.5f %.5f", d[0], d[1], d[2], d[3]);
        float u[4] = {2.0f / 640, -2.0f / 720, -1.0f, 1.0f};
        CHECK(!lay_hud_unstretch(u, 640, 720, 1.0f) && u[0] == 2.0f / 640, "a uniform object is left alone");
        float z[4] = {0, 0, 0, 0};
        CHECK(!lay_hud_unstretch(z, 640, 720, 1.0f), "no scale: left alone");
    }
    /* the field of view of the half views */
    {
        float f = lay_fov_for(60.0f, 640.0f / 720.0f, 1.5f);
        CHECK(f > 85.0f && f < 92.0f, "60 degrees at 0.89 with the 1.5 reference: %.2f", f);
        CHECK(lay_fov_for(60.0f, 16.0f / 9.0f, 1.5f) == 60.0f, "a 16:9 view keeps the game's FOV");
        CHECK(lay_fov_for(60.0f, 800.0f / 360.0f, 1.5f) == 60.0f, "the stock 800x360 view keeps the game's FOV");
        CHECK(lay_fov_for(60.0f, 0.89f, 0.0f) == 60.0f, "reference 0 = the game's own");
        CHECK(lay_fov_for(0.0f, 0.89f, 1.5f) == 0.0f && lay_fov_for(200.0f, 0.89f, 1.5f) == 200.0f, "a nonsense FOV is left alone");
        CHECK(lay_fov_for(60.0f, 0.89f, 0.5f) == 60.0f, "never narrower than the game's own");
        CHECK(lay_fov_for(140.0f, 0.89f, 1.78f) <= 150.0f, "capped at 150 degrees");
    }
    printf("%d checks, %d failed\n", n, bad);
    return bad != 0;
}
