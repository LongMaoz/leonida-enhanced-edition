/* What does not go together among Frame Rate, 120 Hz and Resolution: said to the player, nothing is changed. By what is chosen in the rows and
   in settings.txt, not by what is in this game. Included by vipatch.c. */
#ifndef LEONIDA_RATE_HINT_H
#define LEONIDA_RATE_HINT_H
#define HINT_FILE DIR_ "/told-40fps.txt"   /* the message was shown */
static int chosen(const char *name) { int i = cfg_index(name); return i >= 0 && g_cfg[i]; }

/* 40 FPS at 1440p: a base PS5 and a Slim make about 30 there. One message, once and not again at the next start. Once a second. */
static void rate_hint(void) {
    static int told;
    if (told || !g_no_pro || !g_play_s || !chosen("40 FPS") || chosen("60 FPS") || chosen("1080p") || chosen("720p")) return;
    told = 1;
    if (!access(HINT_FILE, F_OK)) return;
    FILE *f = fopen(HINT_FILE, "w");
    if (f) { fputs("The message about 40 FPS and 1440p was shown. Without this file it comes once more.\n", f); fclose(f); }
    lg("40 FPS and 1440p are chosen on a base PS5: said once");
    notify("此 PS5 上 40 FPS 需要 1080p，1440p 下大约只有 30 FPS");
}
/* The end of the message of a row that was changed to v and counts from the next start. */
static const char *hz_hint(const char *setting, int v) {
    return v && !strcmp(setting, "120 Hz") && !chosen("60 FPS") && !chosen("40 FPS") ? "。帧率为 0（30 FPS）时，屏幕保持 60 Hz" : "";
}
#endif
