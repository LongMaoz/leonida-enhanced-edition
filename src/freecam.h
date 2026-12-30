/* Freecam (asm/freecam.asm, R3 + D-pad Left): the cave keeps its state at FC_S (bss tail). Once per game start the
   payload gives it the speed / look values of freecam.txt; when D-pad Up / Down change the speed in game it is saved
   back. On / off is shown as a notification, and the hook counters go to the log (H_CAM has to count every frame). Included by vipatch.c. */
#ifndef LEONIDA_FREECAM_H
#define LEONIDA_FREECAM_H
#define FCCFG    DIR_ "/freecam.txt"
struct fcst { uint32_t on, prev, npad, ncam, ncamon, supp; float yaw, pitch, pos[4], right[4], fwd[4], up[4], speed, look; uint32_t ntog, inv; };
static int g_fc_init; static uint32_t g_fc_tog; static float g_fc_speed, g_fc_look;
static void fc_save(float speed, float look) {
    FILE *f = fopen(FCCFG, "w");
    if (!f) return;
    fprintf(f, "# Leonida Enhanced Freecam (R3 + D-pad Left). Left stick move, right stick look, R1 / L1 up / down,\n"
               "# R2 faster (x5), L2 slower (x0.1), D-pad Up / Down double / halve the speed (saved here).\n"
               "# speed = metres per second (0.25 to 128), look = turn speed in radians per second.\n"
               "speed=%g\nlook=%g\n", (double)speed, (double)look);
    fclose(f);
}
static void fc_read(float *speed, float *look) {
    *speed = 5.0f; *look = 2.0f;
    FILE *f = fopen(FCCFG, "r");
    if (!f) { fc_save(*speed, *look); return; }
    char b[128];
    while (fgets(b, sizeof b, f)) {
        char *k = b; while (*k == ' ' || *k == '\t') k++;
        if (*k == '#' || !strchr(k, '=')) continue;
        float v = (float)atof(strchr(k, '=') + 1);
        if (keyis(k, "speed") && v > 0) *speed = v < 0.25f ? 0.25f : v > 128.0f ? 128.0f : v;
        if (keyis(k, "look") && v > 0) *look = v > 20.0f ? 20.0f : v;
    }
    fclose(f);
}
/* The game's setting Inverted Controls: Look: 0 as it is, 1 up / down, 2 left / right, 3 both. A new player's starts as the PS5's own choice for games.
   -1 = not read. The settings end in a mark, the second one on a PS5 set to performance. */
#define FC_SET_LOOK 0x9ECu
#define FC_SET_END  0xEA0u
static int fc_inverted(void) {
    uint64_t o = settings_obj(); uint32_t v = 0, end = 0;
    if (!o || phys_rw(o + FC_SET_LOOK, &v, 4, 0) || phys_rw(o + FC_SET_END, &end, 4, 0) || (end != 0xCAFED00Du && end != 0xCAFEBABEu) || v > 3) return -1;
    return (int)v;
}
static void fc_tick(void) {
    const struct pgroup *g = NULL;
    for (int i = 0; i < (int)(sizeof GROUPS / sizeof GROUPS[0]); i++) if (GROUPS[i].l == gFC) g = &GROUPS[i];
    if (!g || group_state(g_base, g) != S_DONE) return;
    struct fcst s;
    if (phys_rw(g_base + FC_S, &s, sizeof s, 0)) return;
    check_ran("Freecam", s.npad);
    static int no_look;
    int inv = fc_inverted();
    if (inv >= 0 && (uint32_t)inv != s.inv && !phys_rw(g_base + FC_S + offsetof(struct fcst, inv), &inv, 4, 1))
        lg("Freecam: looks around as the game's Inverted Controls: Look says (%s)", inv == 3 ? "both inverted" : inv == 2 ? "left / right inverted" : inv ? "up / down inverted" : "not inverted");
    if (inv < 0 && !no_look) lg("Freecam: the game's Look setting is not readable yet: looks around as before");
    no_look = inv < 0;
    if (!g_fc_init) {
        fc_read(&g_fc_speed, &g_fc_look);
        phys_rw(g_base + FC_S + offsetof(struct fcst, speed), &g_fc_speed, 4, 1);
        phys_rw(g_base + FC_S + offsetof(struct fcst, look), &g_fc_look, 4, 1);
        g_fc_init = 1; g_fc_tog = s.ntog;
        lg("Freecam: speed %g m/s, look %g rad/s", (double)g_fc_speed, (double)g_fc_look);
        return;
    }
    static int every; static uint32_t last_pad = 0xffffffffu, last_cam;
    if (++every >= 10 && (s.npad != last_pad || s.ncam != last_cam)) {   /* both hooks must count every frame */
        lg("Freecam hooks: pad %u (+%u), camera %u (+%u) in ~10 s, held %08x, %s", s.npad, s.npad - last_pad,
           s.ncam, s.ncam - last_cam, s.prev, s.on ? "on" : "off");
        every = 0; last_pad = s.npad; last_cam = s.ncam;
    }
    if (s.ntog != g_fc_tog) {
        g_fc_tog = s.ntog;
        if (s.on) switched("自由视角已开启\n左摇杆移动，右摇杆观察\nR1 / L1 下降 / 上升，R2 加速，L2 减速\n"
                           "十字键 上 / 下：速度翻倍 / 减半（%g 米/秒）\nR3 + 左：返回", (double)s.speed);
        else switched("自由视角已关闭");
        lg("Freecam %s: hooks pad %u, camera %u (%u while on)", s.on ? "on" : "off", s.npad, s.ncam, s.ncamon);
    }
    if (s.speed > 0 && s.speed != g_fc_speed) {
        g_fc_speed = s.speed; fc_save(g_fc_speed, g_fc_look);
        lg("Freecam: speed %g m/s (saved)", (double)g_fc_speed);
    }
}
#endif
