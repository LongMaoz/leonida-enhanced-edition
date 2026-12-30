/* 60 and 40 FPS, the 120 Hz output they need, and the speed of the game on it. Included by vipatch.c, whose hz_install puts the
   hook of 120 Hz in.
   The game's clock counts every picture as at least 1/30 s (SPEED_STEP), however short it was. With its own 30 FPS it shows each
   picture for two refreshes: right at 60 Hz, up to twice too fast at 120 Hz. 60 and 40 FPS both make that step small. So 120 Hz is
   switched on only with one of the two chosen, and should the chosen one not go in, the step alone is made small (speed_right). */
#ifndef LEONIDA_FRAME_RATE_H
#define LEONIDA_FRAME_RATE_H
#include "zh_names.h"

static int g_hz_state; static int64_t g_hz_t0; static uint32_t g_hz_seen[6];
static const char *g_hz_off;   /* why 120 Hz cannot come on in this launch; NULL = it can (or not known yet) */
static const char HZ_LATE[] = "payload 在 GTA 启动后才加载";   /* g_hz_off when the late load itself is the reason */
static const char HZ_30[] = "60 FPS 和 40 FPS 都未开启，游戏自带的 30 FPS 保持在 60 Hz";
static const char HZ_THEIRS[] = "其他 mod 设置了帧率";
static int g_hz_hook;          /* our hook was in this game when it was patched, from this run or an earlier one */
static int g_40_wait;          /* 40 FPS waits for 120 Hz (fps40_in) */
static int g_rate_told;        /* the player knows that 60 or 40 FPS is not in, or it is in */
static int g_steps;            /* how often SPEED_STEP was made small on its own in this game */
static int g_fast;             /* seconds in a row the game's clock was too fast; FAST_SECONDS = it is for sure, and stays that way in this game */
static int g_again;            /* Leonida was in this running game before (next_start.h) */
#define FAST_SECONDS 10
static struct { int seconds, windows, lock, said, lines; uint32_t least; long pictures, ms; } g_shown;   /* rate_second */
#define HZ_ASKS_MS 10000        /* the game opens its screen twice, the second time 1 to 4 s after the first */

static int rate_chosen(void) {                         /* the group that goes in, -1 = the game's own 30 FPS */
    int g60 = cfg_index("60 FPS"), g40 = cfg_index("40 FPS");
    return g60 >= 0 && g_on[g60] ? g60 : g40 >= 0 && g_on[g40] ? g40 : -1;
}
static int hz_wanted(void) { int gi = cfg_index("120 Hz"); return gi >= 0 && g_on[gi] && g_hz_off != HZ_30; }
static void rate_new_game(uint64_t base) {             /* before the hook goes in */
    uint64_t slot = 0;
    g_hz_off = NULL; g_hz_hook = g_40_wait = g_rate_told = g_steps = g_fast = 0;
    memset(&g_shown, 0, sizeof g_shown);
    if (!hz_wanted()) g_hz_off = "settings.txt 中 120 Hz 已关闭";
    /* a game that an earlier run put the hook in has 120 Hz already, whatever is chosen now */
    else if (rate_chosen() < 0 && (phys_rw(base + HZ_GOT, &slot, 8, 0) || slot != base + HZ_CAVE)) g_hz_off = HZ_30;
}

/* Another mod holds the frame rate: the places of the chosen one have bytes of its own, or some of ours and it has the slot of 120 Hz too
   (slot_taken). Rate and 120 Hz belong together, so both are left to it and the player is told once. Asked before our hook goes in and at
   every look of code_wait: when the mod came after us our hook goes out at once, unless the screen is open already, so that the mod can find the slot
   free (ViceTuner looks once, after it wrote its frame rate). The slot is one write: no thread has to stop for it. */
static int rate_theirs(int slot_taken) {
    int i = rate_chosen();
    uint64_t slot = 0, real = 0, ours = g_base + HZ_CAVE;
    uint32_t stat = 0;
    if (i < 0 || g_hz_off == HZ_THEIRS) return i >= 0;
    int o = cfg_index(GROUPS[i].l == g0 ? "40 FPS" : "60 FPS");
    if (g_found_running && o >= 0 && group_state(g_base, &GROUPS[o]) == S_DONE) return 0;   /* the other choice of our row, from before Leonida was loaded again */
    if (!code_foreign(g_base, &GROUPS[i]) && !(slot_taken && half_in(GROUPS[i].l, GROUPS[i].n))) return 0;
    if (phys_rw(g_base + HZ_GOT, &slot, 8, 0)) return 0;
    if (slot == ours) {
        if (phys_rw(g_base + HZ_S + 24, &stat, 4, 0) || stat || phys_rw(g_base + HZ_S, &real, 8, 0) || !real || phys_rw(g_base + HZ_GOT, &real, 8, 1)) return 0;
        if (!phys_rw(g_base + HZ_S + 24, &stat, 4, 0) && stat) { phys_rw(g_base + HZ_GOT, &ours, 8, 1); return 0; }   /* opened just now */
        lg("120 Hz: our screen hook is out again");
    }
    g_hz_off = HZ_THEIRS; g_rate_told = 1;
    lg("%s: another mod sets the frame rate, so it and 120 Hz are left to that mod", GROUPS[i].name);
    notify("其他 mod 设置了帧率：Leonida 不干预帧率和 120 Hz，交由它处理");
    return 1;
}

/* HAS_DATA_LOOK (data_code.h of a version): a place without original bytes is written only when it holds what it should.
   Elsewhere this is always 1 and costs nothing. */
#if HAS_DATA_LOOK
#define FRAME_US_START 1000    /* the game's own start code writes it (0x8504D29; 01.003.001: 0x84799B9), until its settings are read */
static int frame_data_ok(void) {                   /* FRAME_US not set yet, the start value or 5 to 100 ms, FRAMELOCK auto or 0 to 4 refreshes */
    uint32_t us = 0; uint8_t lock = 0;
    if (phys_rw(g_base + FRAME_US, &us, 4, 0) || phys_rw(g_base + FRAMELOCK, &lock, 1, 0)) { lg("frame time: not readable, left alone"); return 0; }
    if ((!us || us == FRAME_US_START || (us >= 5000 && us <= 100000)) && (lock == 0xFF || lock <= 4)) return 1;
    lg("frame time: %x holds %u, %x holds 0x%02x, not a frame time and lock: left alone", FRAME_US, us, FRAMELOCK, lock);
    return 0;
}
#else
static int frame_data_ok(void) { return 1; }
#endif

/* 120 Hz + 60 FPS pacing (issue #111: flicker on a PS5 Pro): with frame lock auto the game shows each frame for
   60 / fps refreshes (0x43581AD, clamp 1..4; two more copies). Our 60 FPS sets fps = 60, so at 120 Hz that is 1 refresh
   and frames are shown for uneven times. Like HSgod's payload (ps5-fpsunlocker-gta6, built-in 120 Hz) the 60 / 61
   constants become 120 / 121 while 120 Hz is on: 120 / 60 = 2 refreshes = even 60 FPS. Only with 60 FPS (40 FPS uses its
   own fixed lock); never when 120 Hz did not come on (60 FPS would become 30). */
static void hz_pacing(void) {
    int g60 = cfg_index("60 FPS"), g40 = cfg_index("40 FPS");
    if (g60 < 0 || !g_on[g60] || (g40 >= 0 && g_on[g40])) { lg("120 Hz pacing: left stock (60 FPS not the active cap)"); return; }
    if (group_state(g_base, &GROUPS[g60]) != S_DONE) { lg("120 Hz pacing: 60 FPS bytes did not match"); return; }
    if (!frame_data_ok()) return;
    int st = lines_state(gHZK, N_LINES(gHZK));
    if (st != S_DONE) {
        if (st != S_ORIG) { lg("120 Hz pacing: SKIPPED (bytes not " GAME_VERSION " originals)"); return; }
        if (lines_write(gHZK, N_LINES(gHZK), 1)) { lg("120 Hz pacing: write FAILED"); return; }
    }
    /* the byte holds the interval the game already picked (1 with the old constants): set it back to auto (0xFF, like
       HSgod's SetFlipRate recalculation) so the game picks again with 120 -> 2 (console 2026-12-01: 0x01 -> 0x02) */
    uint8_t lock = 0, ff = 0xFF;
    phys_rw(g_base + FRAMELOCK, &lock, 1, 0);
    phys_rw(g_base + FRAMELOCK, &ff, 1, 1);
    lg("120 Hz pacing: each 60 FPS frame on 2 refreshes (frame lock was 0x%02x, set to auto)", lock);
}
/* 40 FPS = 3 refreshes per frame: 40 at 120 Hz, but 20 at 60 Hz. It goes in only once 120 Hz is on in this launch:
   patch_game leaves it to hz_tick (g_40_wait), which writes it when 120 Hz comes on and leaves it out when it does not.
   So the game keeps its own 30 until then, and 40 FPS never has to be taken out of running code. */
static void fps40_left_out(const char *why) {
    g_rate_told = 1;                               /* the caller does, with the reason */
    lg("40 FPS: left out this launch (120 Hz is not on: %s); at 60 Hz it would run at 20 FPS, so the game keeps its"
       " own 30", why);
}
static int rate_state(const struct pgroup *g) {         /* half in (another mod at the same rate has some of the bytes): written whole, as patch_game does */
    int st = group_state(g_base, g);
    return st == S_MIXED && half_in(g->l, g->n) ? S_ORIG : st;
}
static void fps40_in(void) {
    if (!g_40_wait) return;
    g_40_wait = 0;
    const struct pgroup *g = &GROUPS[cfg_index("40 FPS")];
    const char *why = "the game could not be stopped to write it";
    int st = rate_state(g), r = -1;
    if (st == S_ORIG && !kill(g_pid, SIGSTOP)) {   /* code changes with the game's threads stopped, as hz_install */
        usleep(10000);                              /* a moment for every thread to reach the stop */
        st = proc_cr3(g_pid) == g_cr3 ? rate_state(g) : S_FAIL;
        if (st == S_ORIG && !frame_data_ok()) why = "its frame time is not as expected";
        else if (st == S_ORIG && (r = apply_group(g_base, g))) why = "a write FAILED";
        else if (st == S_ORIG) {
            uint32_t us = 1000000 / 40; uint8_t lock = 3;   /* the frame time the game computed at 30; 3 vblanks = 40 */
            phys_rw(g_base + FRAME_US, &us, 4, 1);
            phys_rw(g_base + FRAMELOCK, &lock, 1, 1);
        }
        kill(g_pid, SIGCONT);
    }
    if (!r) lg("40 FPS: applied (120 Hz is on: 3 refreshes per frame = 40)");
    else if (st == S_DONE) lg("40 FPS: already in place");
    else if (st == S_ORIG) lg("40 FPS: SKIPPED (%s)", why);
    else lg("40 FPS: SKIPPED (bytes are not " GAME_VERSION " originals, state %d)", st);
}
static int hz_installed(void) {
    uint64_t slot = 0;
    return !phys_rw(g_base + HZ_GOT, &slot, 8, 0) && slot == g_base + HZ_CAVE && lines_state(gHZ, N_LINES(gHZ)) == S_DONE;
}
/* The same for hzkeep.asm: the game's two calls are its own again. While the first screen is still kept for the second opening the
   code goes back in instead: without it the game would open a screen that is open, and get none. */
static void hz_keep_guard(void) {
    int st = lines_state(gHZ1, 1), mine[3] = { 0 }, r = 0;
    int32_t kept = 0;
    if (st == S_DONE || st == S_FAIL) return;
    for (int k = 1; k < 3; k++) mine[k] = lines_state(&gHZ1[k], 1) == S_DONE;
    if ((!mine[1] && !mine[2]) || game_stop()) return;
    if (phys_rw(g_base + HZ_S + 0x2C, &kept, 4, 0)) { game_cont(); return; }   /* read with the game stopped: it may be closing that screen right now */
    if (kept > 0) r = lines_write(gHZ1, 1, 1);
    else for (int k = 2; k; k--) if (mine[k]) r |= lines_write(&gHZ1[k], 1, 0);
    game_cont();
    lg("120 Hz: another mod wrote over the code of the two openings: %s rc %d", kept > 0 ? "written again" : "taken out", r);
}
/* Another mod wrote over the hook after the game opened its screen: the slot goes back to the game's own function, so
   the next screen open cannot run into the other code. The output stays at 120 Hz. */
static void hz_guard(void) {
    uint64_t slot = 0, real = 0;
    hz_keep_guard();
    if (own_gone(g_pid)) return;
    if (phys_rw(g_base + HZ_GOT, &slot, 8, 0) || slot != g_base + HZ_CAVE) return;
    int st = lines_state(gHZ, N_LINES(gHZ));
    if (st == S_DONE || st == S_FAIL || phys_rw(g_base + HZ_S, &real, 8, 0) || !real) return;
    int r = phys_rw(g_base + HZ_GOT, &real, 8, 1);
    lg("120 Hz: another mod wrote over the screen hook: hook taken out rc %d", r);
}
/* 120 Hz could not be set up after the game started: say why; 40 FPS, if it waited for 120 Hz, stays out */
static void hz_failed(const char *why) {
    g_hz_state = 3;
    if (g_hz_off) return;                                   /* already said at game start */
    g_hz_off = why;
    if (!g_40_wait) return;
    g_40_wait = 0;
    fps40_left_out(why);
    notify("120 Hz 未生效（%s）：已跳过 40 FPS，游戏将以 30 FPS 运行", why);
}
/* For the log: what the console said at each opening of the screen, once per answer. The second opening asks nothing when it gets the
   screen of the first (hzkeep.asm), so that the output changes once. */
static void hz_answer(const uint32_t *r) {
    if (!memcmp(g_hz_seen, r, sizeof g_hz_seen)) return;
    memcpy(g_hz_seen, r, sizeof g_hz_seen);
    lg("120 Hz: screen opened %u time(s)%s; asked for 120 Hz on handle 0x%x: IsOutputSupported = 0x%x ConfigureOutput = 0x%x, %s", r[4],
       r[5] == ~0u ? ", the second time it got the first screen: one change of the output" : r[5] ? ", the first screen stays open" : "", r[3], r[1], r[2],
       r[0] == 1 ? "accepted" : (int32_t)r[1] <= 0 ? "the console says this screen does not take it" : "refused");
}
static void hz_tick(void) {
    if (!hz_wanted() || g_hz_state > 2) return;
    if (g_hz_off) { g_hz_state = 3; return; }   /* decided at game start (late load, or an earlier run's result) */
    if (g_hz_state < 2 && !hz_installed()) { hz_failed("屏幕 hook 缺失或已改变"); return; }
    if (g_hz_state == 0) { g_hz_state = 1; g_hz_t0 = now_ms(); memset(g_hz_seen, 0, sizeof g_hz_seen); return; }
    uint32_t r[6];                                                  /* stat, r1, r2, handle, openings, the first screen's handle */
    if (phys_rw(g_base + HZ_S + 24, r, sizeof r, 0)) return;
    if (r[0]) hz_answer(r);
    if (g_hz_state == 2) { check_value("120 Hz", r[0] == 1, "screen opened %u time(s), result 0x%x", r[4], r[2]); return; }
    int64_t looked = now_ms() - g_hz_t0;
    if (!r[0]) { if (looked > 60000) { lg("120 Hz: Open never ran"); hz_failed("游戏没有通过 hook 打开屏幕"); } return; }
    if (r[0] != 1 && looked < HZ_ASKS_MS) return;                   /* refused at the first opening: the second one asks again */
    g_hz_state = 2;
    if (r[0] != 1) { lg("120 Hz: not supported by this display, staying at 60 Hz"); hz_failed("显示器不支持 120 Hz"); return; }
    /* 40 FPS goes in now, with its lock of 3 vblanks = 40 at 120 Hz (as with PS Patch System 120 Hz forced); 60 FPS
       gets hz_pacing() */
    lg("120 Hz: on");
    notify("120 Hz 已开启");
    hz_pacing();
    fps40_in();
}

/* The first line of 60 and of 40 FPS: the least time a picture counts for in the game's clock, a float in the game's data. The game writes
   it only where it applies its settings, so one write and a look every second are enough: no code is changed, no thread stopped.
   Another mod's value that is too large for 120 Hz goes too: with the small one the clock takes the real time, whatever the frame rate. */
#define SPEED_STEP (&g0[0])
#define STEP_FITS  (1.0f / 120)    /* at 120 Hz no picture is shorter */
static int speed_right(void) {     /* 1 = the game runs at the right speed at 120 Hz (again), 0 = could not be written, -1 = not known now */
    float step = 0;
    if (phys_rw(g_base + SPEED_STEP->rva, &step, 4, 0) || proc_cr3(g_pid) != g_cr3) return -1;
    if (step <= STEP_FITS) return 1;
    int r = lines_write(SPEED_STEP, 1, 1);
    if (++g_steps <= 5) lg("120 Hz: every picture counts for %.4f s or more, with which the game would run too fast: %s (rva %x, time %d)",
                           (double)step, r ? "taking that out FAILED" : "taken out", SPEED_STEP->rva, g_steps);
    return !r;
}
/* The output can be at 120 Hz without our hook: another tool switched it. Then the game's own 30 FPS is too fast as well, and so
   is a chosen 40 that was left out. The clock itself shows it: at 60 Hz it cannot be ahead of real time for long. Called once for
   every second (look.h), with 0 for one that does not count. 1 = now it is for sure. */
static int speed_seen(uint32_t game_ms, uint32_t ms) {
    if (g_fast >= FAST_SECONDS) return 0;
    g_fast = game_ms * 100ull > ms * 115ull ? g_fast + 1 : 0;
    if (g_fast < FAST_SECONDS) return 0;
    lg("Speed: the game's clock ran too fast for %d s (now %u ms in %u), and the 120 Hz of Leonida is %s: as if something else had the screen at 120 Hz",
       FAST_SECONDS, game_ms, ms, g_hz_hook ? "in" : "not in");
    return 1;
}
static int hz_on(void) {                               /* the game's screen was opened at 120 Hz through our hook */
    uint32_t stat = 0;
    return g_hz_hook && !phys_rw(g_base + HZ_S + 24, &stat, 4, 0) && stat == 1;
}
/* What the screen really does, for the log. A picture stays for `lock` refreshes or more, so pictures x lock over ten seconds is at most
   the rate of the output: more than 64 is no 60 Hz. The even 60 of a game that waits for the screen looks like one. Anything else tells
   nothing. Called for every second of play (look.h), with 0 pictures for one that does not count. Said 20 to 30 s into the play (before
   that the game catches up after its load), and again when it is another. */
#define SHOWN_SECONDS 10
#define SHOWN_LINES   5
static const char *rate_why(int i, int hz, uint32_t tenths) {
    if (g_hz_off == HZ_THEIRS) return "left to the other mod";
    if (group_state(g_base, &GROUPS[i]) != S_DONE) return GROUPS[i].l == g40 && g_hz_off ? "left out, it needs 120 Hz" : "not in";
    if (GROUPS[i].l != g40) return "in";
    if (hz == 60) return "in, but the screen is not at 120 Hz";
    return tenths >= 385 ? "in" : "in, but the console does not make 40 here";
}
static void rate_second(uint32_t pictures, uint32_t ms) {
    uint8_t lock = 0;
    if (!pictures || phys_rw(g_base + FRAMELOCK, &lock, 1, 0) || !lock || lock > 4) { g_shown.seconds = 0; return; }
    if (lock != g_shown.lock) { g_shown.lock = lock; g_shown.seconds = 0; }
    if (!g_shown.seconds++) { g_shown.pictures = g_shown.ms = 0; g_shown.least = ~0u; }
    uint32_t tenths = pictures * 10000 / ms;
    g_shown.pictures += pictures; g_shown.ms += ms;
    if (tenths < g_shown.least) g_shown.least = tenths;
    if (g_shown.seconds < SHOWN_SECONDS) return;
    g_shown.seconds = 0;
    if (g_shown.windows++ < 2) return;
    tenths = (uint32_t)(g_shown.pictures * 10000 / g_shown.ms);
    uint32_t rate = tenths * lock;
    int hz = rate > 640 ? 120 : rate >= 590 && rate <= 606 && (g_shown.least + 11) * lock >= 600 ? 60 : 0, i = rate_chosen();
    if (g_shown.lines && (!hz || hz == g_shown.said)) return;
    if (++g_shown.lines > SHOWN_LINES) return;
    g_shown.said = hz;
    int r1080 = cfg_index("1080p"), r720 = cfg_index("720p");
    lg("Screen: %s (%u.%u pictures a second, %d refreshes each); 120 Hz: %s; Frame Rate %s: %s; Resolution %s",
       hz == 120 ? "at 120 Hz" : hz ? "as at 60 Hz" : "rate not known, too few pictures to tell", tenths / 10, tenths % 10, lock,
       g_hz_off ? g_hz_off : hz_on() ? "accepted" : "no answer", i < 0 ? "30 FPS" : GROUPS[i].name, i < 0 ? "the game's own" : rate_why(i, hz, tenths),
       r1080 >= 0 && g_on[r1080] ? "1080p" : r720 >= 0 && g_on[r720] ? "720p" : "1440p");
}
static void rate_tick(void) {                          /* once a second, after hz_tick */
    if (g_40_wait) return;                             /* 40 FPS brings the small step with it */
    int on = hz_on(), i = rate_chosen();
    if (i >= 0 && g_hz_off == HZ_THEIRS) check_left(GROUPS[i].name, HZ_THEIRS);
    int right = on || g_fast >= FAST_SECONDS ? speed_right() : 1;
    if (g_rate_told || i < 0 || right < 0) return;
    if (hz_wanted() && !g_hz_off && g_hz_state < 2) return;   /* 120 Hz may still come; "120 Hz on" is said first */
    int st = group_state(g_base, &GROUPS[i]);
    if (st == S_FAIL) return;
    g_rate_told = 1;
    if (st == S_DONE || (!on && GROUPS[i].l != g40)) return;   /* 60 FPS missing at 60 Hz: patch_game counted it as skipped */
    lg("%s: not in this game (state %d), 120 Hz %s, speed %s", GROUPS[i].name, st, on ? "on" : "off", right ? "right" : "NOT known");
    if (!on) notify("40 FPS 未能应用，见 payload.log。");
    else if (right) notify("%s 未能应用，游戏速度保持正常。见 payload.log。", zh_name(GROUPS[i].name));
    else notify("%s 未能应用，GTA VI 可能运行过快。如果出现这种情况，请关闭 120 Hz 并重启游戏。", zh_name(GROUPS[i].name));
}
#endif
