/* SPDX-License-Identifier: MPL-2.0 */
/* Wavers: the simulator's layout check (v0.17.1, the owner's "on some of the menus the text overlaps"), included by
 * app.c on the host only (the FM-1's compiler has no stdio): every text drawn and its box; "expect audit" in
 * tests/layout.txt walks every page, knob and value, HOME's panel, the popups and the patch names */
#include <stdio.h>
#ifdef AUDIT_PART2
/* every page's panel at every value of every knob, focused and not, each track chosen: texts that run into each other
 * or off the screen, printed (the owner's "on some of the menus the text overlaps") */
static int aud_check(const char *where)
{
    int bad = 0;
    for (int i = 0; i < aud_n; i++) {
        if (aud_box[i].x0 < 0 || aud_box[i].x1 > 240) { fprintf(stderr, "AUDIT %s: \"%s\" off the screen (%d..%d)\n", where, aud_box[i].s, aud_box[i].x0, aud_box[i].x1); bad++; }
        for (int j = i + 1; j < aud_n; j++) {
            int ox = (aud_box[i].x1 < aud_box[j].x1 ? aud_box[i].x1 : aud_box[j].x1) - (aud_box[i].x0 > aud_box[j].x0 ? aud_box[i].x0 : aud_box[j].x0);
            int oy = (aud_box[i].y1 < aud_box[j].y1 ? aud_box[i].y1 : aud_box[j].y1) - (aud_box[i].y0 > aud_box[j].y0 ? aud_box[i].y0 : aud_box[j].y0);
            if (ox > -3 && oy > 3 && !(aud_box[i].x0 == aud_box[j].x0 && aud_box[i].y0 == aud_box[j].y0 && !strcmp(aud_box[i].s, aud_box[j].s))) {
                fprintf(stderr, "AUDIT %s: \"%s\" and \"%s\" overlap (%d x %d px)\n", where, aud_box[i].s, aud_box[j].s, ox, oy); bad++; }
        }
    }
    return bad;
}
static void aud_panel(void)
{
    aud_n = 0; aud_on = 1;
    cv_begin(240, PANEL_H, C_BLACK); cv_oy = -PANEL_TOP; cv_y0 = 0; cv_y1 = PANEL_H;
    draw_panel_rows(PANEL_TOP);
    aud_on = 0;
}
static int audit_all(void)
{
    int bad = 0, pg0 = ui.page, sel0 = ui.sel; aud_bad = 0;
    char seen[64][40]; int ns;
    for (int pg = 1; pg < NPAGES; pg++) {
        ui.page = pg;
        for (int sel = 0; sel < (page_has_trk(pg) ? NTRK : 1); sel++) {
            ui.sel = sel;
            ui.knob_at = 0; aud_panel();
            { char w[48]; snprintf(w, sizeof w, "%s", PAGE_NAME[pg]); bad += aud_check(w); }
            for (int k = 0; k < 4; k++) {
                if (knob_of(pg, k)->kind == K_TSPD) {   /* (PRINT: a reprint each turn; its three set straight) */
                    uint8_t *pp = knob_ptr(pg, k), was = *pp;
                    for (int v3 = 0; v3 < 3; v3++) { char w[64]; *pp = (uint8_t)v3; ui.knob_at = plat_ms() | 1u; ui.last_knob = k; aud_panel();
                        snprintf(w, sizeof w, "%s PRINT %d (turned)", PAGE_NAME[pg], v3); bad += aud_check(w);
                        ui.knob_at = 0; aud_panel(); snprintf(w, sizeof w, "%s PRINT %d", PAGE_NAME[pg], v3); bad += aud_check(w); }
                    *pp = was; continue;
                }
                if (knob_of(pg, k)->kind == K_NONE) continue;
                ns = 0;
                for (int d = 0; d < 200; d++) knob_turn(k, -1);
                for (int d = 0; d < 260; d++) {
                    char v[24]; knob_text(pg, k, v);
                    int dup = 0; for (int q = 0; q < ns; q++) if (!strcmp(seen[q], v)) dup = 1;
                    if (!dup && ns < 64) {
                        snprintf(seen[ns++], 40, "%s", v);
                        char w[64];
                        ui.knob_at = 0; aud_panel(); snprintf(w, sizeof w, "%s %s=%s", PAGE_NAME[pg], knob_of(pg, k)->name, v); bad += aud_check(w);
                        ui.knob_at = plat_ms() | 1u; ui.last_knob = k; aud_panel(); snprintf(w, sizeof w, "%s %s=%s (turned)", PAGE_NAME[pg], knob_of(pg, k)->name, v); bad += aud_check(w);
                    }
                    knob_turn(k, 1);
                }
            }
        }
    }
    {   /* HOME's panel: every speed, the levels, MUTE */
        Patch keep = set.cur; ui.page = PG_HOME;
        for (int sp = 0; sp < NUM_SPEEDS; sp++) for (int kind = 0; kind < 2; kind++) {
            for (int t = 0; t < NTRK; t++) { set.cur.spd[t] = (uint8_t)sp; set.cur.level[t] = 100; }
            set.cur.ext[EXT_MUTE] = (uint8_t)(sp & 1 ? 0xF : 0); ui.panel_kind = (uint8_t)kind;
            ui.knob_at = 0; aud_panel(); { char w[40]; snprintf(w, sizeof w, "HOME %s %d", SPEED_NAME[sp], kind); bad += aud_check(w); }
        }
        set.cur = keep;
    }
    {   /* the popups at their widest: REC's (every kind, every scale, F# and eight bars), a track's, the info */
        static const char *const HEAD[] = { "NEW CHARACTER, NEXT BAR", "NEW PHRASES, ON PLAY", "AIRPORT, NEXT BAR", "LULLABY, NEXT BAR", "CHORALE, NEXT BAR", "MACHINE, ON PLAY" };
        cv_begin(240, 60, C_BLACK);
        for (unsigned h = 0; h < sizeof HEAD / sizeof *HEAD; h++)
            for (int sc = 0; sc < NUM_SCALES; sc++) for (uint32_t sd = 0; sd < 256; sd += 17) {
                char nm[32]; patch_name(sd * 2654435761u, nm);
                app_say(HEAD[h], nm); ui.pop_3[0] = 0;
                text_cat(ui.pop_3, "F# "); text_cat(ui.pop_3, SCALES[sc].name); text_cat(ui.pop_3, "  8 BARS, DRONE");
                draw_popup();
            }
        app_say("NEW SOUND, NEXT BAR", "MELODY"); draw_popup();
        app_say("MELODY", "REVERSED -X1/4"); ui.pop_3[0] = 0; draw_popup();   /* (v0.18.1: a speed key's, at its widest) */
        app_say("WAVERS, 999 LATE, NO SAVING", "CPU 100%"); ui.pop_3[0] = 0; text_cat(ui.pop_3, "2 CORES  99999 DROPS  TAPE 23.4 S"); draw_popup();
        bad += aud_bad;
        for (uint32_t sd = 0; sd < 4096; sd++) {  /* every patch name: the header (and its *), the PATCHES list's row */
            char nm[40], row[48] = "16  "; patch_name(sd * 2654435761u, nm); text_cat(nm, "*"); text_cat(row, nm);
            if (text_w(&FONT_B, nm) > 232 || text_w(&FONT_S, row) > 208) { fprintf(stderr, "AUDIT name too wide: %s\n", nm); bad++; }
        }
    }
    ui.page = pg0; ui.sel = sel0; ui.knob_at = 0; ui.pop_until = 0;
    return bad;
}
#else
static void aud_note(const char *what, const char *a, const char *b, const char *c);
static int aud_on, aud_n, aud_bad;
static struct { int x0, y0, x1, y1; char s[28]; } aud_box[96];
static int32_t cv_text_aud(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    if (aud_on && aud_n < 96 && *s) {
        int w = (int)text_w(f, s), q = aud_n++, j = 0;
        aud_box[q].x0 = (int)x; aud_box[q].x1 = (int)x + w; aud_box[q].y0 = (int)y; aud_box[q].y1 = (int)y + f->h;
        for (; s[j] && j < 27; j++) aud_box[q].s[j] = s[j];
        aud_box[q].s[j] = 0;
    }
    return cv_text(x, y, f, s, c);
}
#define cv_text cv_text_aud
static void aud_note(const char *what, const char *a, const char *b, const char *c)
{
    fprintf(stderr, "AUDIT %s: \"%s\" \"%s\" \"%s\"\n", what, a, b ? b : "", c ? c : ""); aud_bad++;
}
#endif
