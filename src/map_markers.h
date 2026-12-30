/* More Map Markers row: 60 of the player's own markers on the map instead of 10. Included by vipatch.c.
   The game asks two things before it adds one: fewer than 10 of them on this map (gMK is that number), and not more than 59 entries, all
   its list has room for. Loading a save asks neither, the save has a length of its own: markers above 10 stay when the row is off or
   Leonida is gone, only new ones have to wait. Each is a map icon from the one pool of all icons, missions and shops too. When that is
   full the game goes without the next icon, so the row goes off before it gets close. */
#ifndef LEONIDA_MAP_MARKERS_H
#define LEONIDA_MAP_MARKERS_H

#define MK_KEEP 40u                /* map icons left for the game */
struct mk_pool { uint64_t data; uint32_t entry, size, used, pad; };   /* the object at MK_POOL */
static struct { uint32_t most; int said, looks, room; } g_mk;         /* this game: most icons in use, the log line, looks with too few left, had MK_ROOM */

static unsigned mk_limit(void) { uint8_t b[3]; line_new(g_base, &gMK[0], b, sizeof b); return b[2]; }
#define MK_ROOM (MK_KEEP + mk_limit() - 10)   /* free icons it takes to go on: the new markers' and the game's */
static int mk_read(struct mk_pool *p) {   /* 0 = there, and as we know it */
    uint64_t at = 0;
    if (phys_rw(g_base + MK_POOL, &at, 8, 0) || !at) return -1;
    return phys_rw(at, p, sizeof *p, 0) || !p->data || p->entry != 0x150 || !p->size || p->size > 0xFFFF || p->used > p->size ? -1 : 0;
}
static int mkr_get(void) { return live_get("More map markers"); }
static int mkr_set(int v) {
    struct mk_pool p;
    if (v && mk_read(&p)) { lg("More map markers row: the game's map icons are not as we know them"); return -1; }
    if (v && p.size - p.used < MK_ROOM) {
        lg("More map markers row: on refused, %u of %u map icons are in use", p.used, p.size);
        notify("更多地图标记保持关闭：游戏只剩 %u 个地图图标空位", p.size - p.used);
        return -2;
    }
    g_mk.room = 1;
    return live_set("More map markers", v);
}
static void mk_new_game(void) { memset(&g_mk, 0, sizeof g_mk); }
/* Once a second in the game: the pool for the log (also with the row off), and the row goes off when the icons run out.
   On from settings.txt it is in before the game has any icons: after a minute, with the save in, it needs what the row asks for. */
static void mk_tick(void) {
    int i = cfg_index("More map markers");
    struct mk_pool p;
    if (!g_play_s) return;
    int there = !mk_read(&p), on = i >= 0 && g_on[i];
    if (there && p.used > g_mk.most) g_mk.most = p.used;
    if (!g_mk.said && g_play_s >= 60) {
        g_mk.said = 1;
        if (there) lg("Map icons: %u of %u in use", p.used, p.size); else lg("Map icons: NOT as we know them");
    }
    if (!on) return;
    if (mkr_get() != 1) { check_none("More map markers"); return; }   /* its number is not in, or was taken out below */
    int first = !g_mk.room && g_play_s >= 60, bad = !there || p.size - p.used < (first ? MK_ROOM : MK_KEEP);
    if (first && !bad) g_mk.room = 1;
    if (!bad)
        check_value("More map markers", CHECK_OK, "up to %u; %u of %u map icons in use, %u at most", mk_limit(), p.used, p.size, g_mk.most);
    if (!check_late(&g_mk.looks, bad, 5) || live_set("More map markers", 0)) return;
    check_none("More map markers");
    check_left("More map markers", "the game has too few map icons left, or they are not as we know them");
    if (there) lg("More map markers: off, %u of %u map icons are in use", p.used, p.size); else lg("More map markers: off, the game's map icons are not as we know them");
    notify("更多地图标记已关闭：游戏没有多余的地图图标位了。你已有的标记会保留。");
}
#endif
