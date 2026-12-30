"""LEONIDA tab rows added in 2.0.0: one row for every option, so nobody needs settings.txt.

layout.py relocates the v1.2.0 tab data for one version of the game and then calls extend() here; --verify compares that
version's data_tab.h with the result, --write puts it there. extend() works on the relocated records only and never on the
game's data:

* the label area at LABELS (lookup list, text objects, their shared vtable, strings) is built again from the 1.2.0
  labels still in use plus the new ones, with the 1.2.0 texts unchanged; it grows past the old 0xE808000 end;
* the row list leaves the BSS tail (24 slots) for ROW_LIST in the own block;
* two 1.2.0 rows change section (Radio Volume to Radio, Skip Intro Logos to System), and the seven Gyro rows get
  one description each instead of a shared one, No Motion Blur a true one and the two filter rows theirs for the new looks (RETEXT, MORE);
* the new rows' title records (TITLES), row objects (after the labels) and u32 values (slots from 23) are added;
* a second tab, LEONIDA PLAY, stands beside the first one (TAB_HEADS): a header more for asm/tab_list.asm, and a page number in the rows' records;
* some rows show a picture beside their text (PICTURES): they answer the game's picture field with a name of ours, through a class each
  (ROW_CLASSES) whose two functions are asm/row_field.asm;
* the rows a version leaves out go: record, object, texts. Every row keeps its place for the title record and its value,
  so the defines are the same with and without it, and vipatch.c's row_here() finds nothing there.

Record formats (decoded from the 1.2.0 data, notes/ee200-tabrows.md): a title record is 20 u32 words {page, page,
section label, section priority, title label = joaat(key), description label, kind 0 bool / 1 uint / 2 list, option list, 0, row
priority, min, max, step, whole number min, max, 0...}; a row object is 104 bytes of links the game's menu code follows to the value and the
title record; sections sort by priority (high first), rows inside a section by row priority.
"""
import struct

BASE = 0x400000
HEAD = 0xE806040                  # the 1.2.0 tab's header
ACCESSOR = 0xE806070              # vtable the game asks a row's metadata through (1.2.0 record)
LABELS = 0xE806400                # label area start (the lookup cave reads the list here)
TITLES = 0xE80D000                # new title records, 80 bytes each, behind the labels and the row objects
TABS = 0xE80F000                  # the headers of our tabs (TAB_HEADS below), read by asm/tab_list.asm
CONTEXT = 0xE80F100               # what the game's row-add function gets, 0xC0 bytes
COUNTER = 0xE80F1C0               # label lookups, for debugging
VALUES = 0xE80F200                # u32 row values, slot n at VALUES + 4 n (slots 4, 21 and 22 are inert)
ROW_CLASSES = 0xE80F400           # the classes of the rows with a picture, 0x20 each: three functions, the picture's name
ROW_FIELD = 0xE825000             # asm/row_field.asm: the first two of those functions, the second 0x10 on
ROW_LIST = 0xE805C00              # new row list: in the free gap 0xE805BD0..0xE806040
TAB_END = 0xE810000               # end of the tab's own-block reservation (caves.map, TAB_HI in vipatch.c)
SLOTS = 128                       # row values there is room for
PICTURE_NAMES = 0x4C454F00        # asm/row_pic.asm: up to eight names, in no program and no list of the game's
OLD_LABELS = (0xE806400, 0xE806800, 0xE806C00, 0xE807000, 0xE807400, 0xE807800)
CHUNK = 1024                      # line size for the label area


def joaat(s):
    h = 0
    for c in s.encode():
        h = (h + c) & 0xFFFFFFFF
        h = (h + (h << 10)) & 0xFFFFFFFF
        h ^= h >> 6
    h = (h + (h << 3)) & 0xFFFFFFFF
    h ^= h >> 11
    return (h + (h << 15)) & 0xFFFFFFFF


# The two tabs: how the game looks, sounds and is controlled, and what you can do in it. A row is in the tab whose page number its record has.
PAGE = 0xF2C8EDFE                 # LEONIDA, as in 1.2.0. The 1.2.0 rows are all in it (tab_other_build in vipatch.c knows a Leonida by them)
PLAY = joaat("leonida_page_play")
# (page number, key of the tab, key of its title, title). The first one's are 1.2.0's.
TAB_HEADS = ((PAGE, joaat("vipatch"), "vip_tab", "LEONIDA"), (PLAY, joaat("leonida_play"), "leonida_tab_play", "LEONIDA 玩法"))
# section: (label hash = joaat("vip_sec_<name>"), text, priority in its tab, the tab's page). Picture, Camera, Screen and Radio are 1.2.0 labels.
SECTIONS = {name: (joaat("vip_sec_" + name), text, prio, page) for page, sections in (
    (PAGE, (("performance", "性能", 10), ("picture", "画面", 8), ("camera", "镜头", 7), ("screen", "屏幕", 6),
            ("weather", "天气", 5), ("driving", "驾驶", 3), ("radio", "电台", 2), ("system", "系统", 1))),
    (PLAY, (("looks", "外观", 10), ("advanced_looks", "高级外观", 9), ("action", "动作", 8), ("gore", "血腥", 7), ("rules", "规则", 6),
            ("money", "金钱与地图", 5))),
) for name, text, prio in sections}
# The rows with a picture for each of their settings, in the order of rowpic.h RP_ROWS; at most eight. The pictures: src/rowpics/<row without vip_>/<setting>.jpg
PICTURES = ("vip_color_filter", "vip_jason_look", "vip_lucia_look")
# 1.2.0 rows that move: title hash -> (section, row priority)
MOVED = {
    0x948A2432: ("radio", 0x3E5),   # Radio Volume, was Experimental
    0xF456E802: ("system", 0x3E2),  # Skip Intro Logos, was Game Start
}
# 1.2.0 rows that get their own description: title hash -> (description key, text). In 1.2.0 the seven Gyro rows
# shared one text (label 0x7F70E965), which started "(off by default)" even on a row that showed On. No Motion Blur's
# text said the game's own setting only lowers the blur; at 0 it removes it.
RETEXT = {
    0xA9D5ACF6: ("vip_gyro_aim_desc", "步行时按住 L2 并转动手柄来瞄准。下方陀螺仪各行设置适用范围、转动速度和方向。"),
    0x94EE7B37: ("vip_gyro_tp_desc", "陀螺仪瞄准在第三人称下生效。"),
    0x69E0111F: ("vip_gyro_fp_desc", "陀螺仪瞄准在第一人称下生效，机瞄（R3）时也生效。"),
    0x9C011DBD: ("vip_gyro_sens_desc", "陀螺仪瞄准左右转动的速度。10 = 1:1（1 到 30）。"),
    0xDE138BE8: ("vip_gyro_sens_y_desc", "陀螺仪瞄准上下转动的速度。10 = 1:1（1 到 30）。"),
    0x06B41B53: ("vip_gyro_inv_x_desc", "左右转动手柄时，瞄准向相反方向移动。"),
    0x3B948517: ("vip_gyro_inv_y_desc", "上下倾斜手柄时，瞄准向相反方向移动。"),
    0x875C11E4: ("vip_no_motion_blur_text", "高速驾驶或转动镜头时移除动态模糊。关闭后，游戏自带的动态模糊强度会保留原值并重新生效。"),
    0x24619EA2: ("vip_color_filter_text", "0 关闭，1 Vice 霓虹，2 迈阿密粉，3 墨西哥滤镜，4 黄金时刻，5 合成波，6 黑色电影，7 老电影，"
                 "8 夜视，9 漂白，10 冷蓝，11 矩阵，12 鲜艳，13 深黑，14 青橙，15 80 年代褪色，16 棕褐，17 晴朗，18 圣安地列斯 PS2。"),
    0x9CE56C7B: ("vip_filter_strength_text", "0 = 各滤镜使用自身强度，1-10 = 10-100%。滤镜 1 到 11 由 SoftCastleCode 制作。"),
}
# 1.2.0 rows with more values than they had: title hash -> the highest one
MORE = {0x24619EA2: 18}           # Color Filter: colorlooks.h
# 1.2.0 labels nothing shows any more: Experimental and Game Start (sections now empty), the old Radio row and
# Car Only row with their descriptions (no row since 1.2.0), the shared Gyro text and the old ones of No Motion Blur and the two filter rows
# (RETEXT). The inert rows 4, 21 and 22 keep their Unused labels.
DROPPED = {0x4EFABB6A, 0xDB978DFC, 0x3D69EFD6, 0x10F5829C, 0x0FDCBE8C, 0x57A7FFE2, 0x7F70E965, 0x1654789A, 0x1CA0320B, 0x3A8A5696}

# zh: the 1.2.0 labels come from the game's data_tab records; these English texts are replaced by their Chinese ones
# when the label area is built again. Brand names (Leonida / LEONIDA) stay as they are.
ZH_OLD = {
    "Field of View": "视野",
    "Adjusts the first-person field of view.": "调整第一人称视野。",
    "Vehicle Field of View": "载具视野",
    "Adjusts the first-person field of view in vehicles.": "调整载具内的第一人称视野。",
    "Camera Auto Level": "镜头自动回正",
    "Automatically levels the first-person camera.": "自动让第一人称镜头保持水平。",
    "Head Bob": "镜头晃动",
    "Adjusts how much the first-person camera bobs while moving.": "调整移动时第一人称镜头的晃动幅度。",
    "First Person Ragdoll": "第一人称布娃娃",
    "Stays in first person when your character ragdolls.": "角色进入布娃娃状态时仍保持第一人称。",
    "First Person in Cover": "掩体内第一人称",
    "Uses the first-person camera while in cover.": "在掩体中时使用第一人称镜头。",
    "First Person in Vehicles": "载具内第一人称",
    "Uses the first-person camera in vehicles.": "在载具内使用第一人称镜头。",
    "First Person Hood Camera": "第一人称引擎盖视角",
    "Uses the hood camera as the first-person vehicle view.": "使用引擎盖机位作为载具第一人称视角。",
    "Stays in first person while underwater.": "在水下时仍保持第一人称。",
    "First Person Aim and Look": "第一人称瞄准与观察",
    "Picture": "画面",
    "Screen": "屏幕",
    "Ultrawide": "超宽屏",
    "0 = Off, 1 = 21:9, 2 = 32:9. For ultrawide monitors: set the monitor to stretch / full wide. Third person FOV is off while it is on.":
        "0 = 关闭，1 = 21:9，2 = 32:9。使用超宽屏显示器时，请把显示器设为拉伸/全屏宽。开启期间第三人称视野不生效。",
    "Skip Intro Logos": "跳过开场标志",
    "Skips the logos when the game starts. Applies the next time you start the game.": "跳过游戏启动时的厂商标志。下次启动游戏时生效。",
    "Unused": "未使用",
    "Does nothing in Leonida Enhanced.": "在 Leonida Enhanced 中无效果。",
    "No Depth of Field": "关闭景深",
    "Removes the background blur (depth of field).": "移除背景虚化（景深）。",
    "No Lens Flare": "关闭镜头光晕",
    "Removes the lens flares from the sun and lights.": "移除太阳和灯光产生的镜头光晕。",
    "No Vignette": "关闭暗角",
    "Removes the dark corners when driving fast or aiming.": "移除高速驾驶或瞄准时四角变暗的效果。",
    "Radio": "电台",
    "Radio Volume": "电台音量",
    "Volume of the Custom radio music only (not the game or the PS5 volume). 0-10, default 10 = 100 %.":
        "仅控制自定义电台音乐的音量（不是游戏或 PS5 音量）。0-10，默认 10 = 100%。",
    "Custom": "自定义",
    "No Bloom": "关闭泛光",
    "Removes the bloom glow around lights, the sun and the sky. Works together with No Lens Flare.":
        "移除灯光、太阳和天空周围的泛光光晕。与“关闭镜头光晕”配合使用。",
    "No Motion Blur": "关闭动态模糊",
    "No Dark Edges": "关闭暗边",
    "Removes the dark shading at the top, bottom and sides of the screen.": "移除屏幕顶部、底部和两侧的暗影。",
    "Camera": "镜头",
    "First Person FOV": "第一人称视野",
    "0 = Off: only the game setting (Camera > First Person > Field of View). 1-74 widens or narrows the first-person view on top of it: 14 = 100 %, each step 5 % (35 % to 400 %).":
        "0 = 关闭：仅使用游戏设置（镜头 > 第一人称 > 视野）。1-74 在此基础上扩大或缩小第一人称视野：14 = 100%，每档 5%（35% 到 400%）。",
    "Gyro Aim": "陀螺仪瞄准",
    "Gyro Third Person": "陀螺仪第三人称",
    "Gyro First Person": "陀螺仪第一人称",
    "Gyro Sensitivity X": "陀螺仪灵敏度 X",
    "Gyro Sensitivity Y": "陀螺仪灵敏度 Y",
    "Gyro Invert X": "陀螺仪反转 X",
    "Gyro Invert Y": "陀螺仪反转 Y",
    "Color Filter": "色彩滤镜",
    "0 Off, 1 Vice Neon, 2 Miami Pink, 3 Mexico Filter, 4 Golden Hour, 5 Synthwave, 6 Noir, 7 Old Film, 8 Night Vision, 9 Bleach, 10 Cold Blue, 11 Matrix. By SoftCastleCode.":
        "0 关闭，1 Vice 霓虹，2 迈阿密粉，3 墨西哥滤镜，4 黄金时刻，5 合成波，6 黑色电影，7 老电影，8 夜视，9 漂白，10 冷蓝，11 矩阵。作者 SoftCastleCode。",
    "Filter Strength": "滤镜强度",
    "0 = each filter at its own strength, 1-10 = 10-100 %.": "0 = 各滤镜使用自身强度，1-10 = 10-100%。",
    "No Camera Shake": "关闭镜头抖动",
    "Removes the camera shake when shooting, from explosions and while driving fast. Controller vibration stays.":
        "移除射击、爆炸和高速驾驶时的镜头抖动。手柄震动保留。",
    "Gore": "血腥",
    "Performance": "性能",
    "Weather": "天气",
    "World": "世界",
    "Driving": "驾驶",
    "System": "系统",
}

MARKERS = 60                      # More Map Markers: the same number as in the versions' gMK (check_asm.py), 60 at most: the room in the game's list
NEXT = "下次启动游戏时生效。"
# The new rows: (slot, key, title, description, section, row priority, max or 0 for on/off). The slot numbers the
# OWNTOG_TITLE_n / OWNTOG_VAL_n defines and the value slot. Free: 68 to 127. The section says which tab. Order inside a section: priority, high first.
ROWS = [
    (23, "vip_frame_rate", "帧率",
     "0 = 30 FPS（游戏原版），1 = 60 FPS，2 = 40 FPS（需要 120 Hz）。没有 PS5 Pro 时，40 FPS 仅在 1080p 下稳定。" + NEXT, "performance", 0x3E9, 2),
    (24, "vip_120hz", "120 Hz",
     "将视频输出切换为 120 Hz，让帧间隔更均匀。电视必须支持。40 FPS 需要它。"
     "帧率为 0（30 FPS）时屏幕保持 60 Hz。" + NEXT,
     "performance", 0x3E8, 0),
    (67, "vip_vrr_low_fps", "VRR 低帧率",
     "适用于支持 VRR 的电视，需帧率 1（60 FPS）和 120 Hz 开启：低于 36 FPS 的掉帧看起来更均匀。"
     "请先在 PS5 设置：屏幕和视频 > 视频输出 > VRR 自动，并对不支持的游戏应用开启。"
     "没有 VRR 时无效。40 FPS 不需要它。", "performance", 0x3E7, 0),
    (25, "vip_resolution", "分辨率",
     "0 = 1440p（游戏原版），1 = 1080p，2 = 720p。降低分辨率能让帧率更稳。"
     "没有 PS5 Pro 时，40 FPS 仅在 1080p 下稳定。" + NEXT,
     "performance", 0x3E6, 2),
    (26, "vip_pro_preset", "PS5 Pro 预设",
     "仅限 PS5 Pro：改用基础版 PS5 的画面预设以提高帧数。0 = 关闭，1 = 启用 PSSR，2 = 启用 TAA。" + NEXT,
     "performance", 0x3E5, 2),
    (27, "vip_pssr_exposure", "PSSR 自动曝光",
     "仅限开启 PSSR 的 PS5 Pro：高速驾驶时天空闪烁更少。" + NEXT, "performance", 0x3E4, 0),
    (55, "vip_fps_counter", "FPS 计数器",
     "屏幕底部显示游戏自带的计数器，为每半秒的平均值。CPU 是仅靠游戏主线程能达到的帧数："
     "若它高于 FPS，说明瓶颈在画面或帧数限制。GPU 没有对应数值。", "performance", 0x3E3, 0),
    (54, "vip_no_heat_haze", "关闭热浪",
     "在炎热天气下，移除炙热路面和远处空气中闪烁的热浪。", "picture", 0x3DF, 0),
    (56, "vip_no_yellow_tint", "去除黄绿色偏",
     "去掉晴朗或薄霾的炎热夏日里偏黄绿的色调。其他天气保持原样。", "picture", 0x3DE, 0),
    (28, "vip_tp_fov", "第三人称视野",
     "0 = 关闭：使用游戏原版视野。1-74 扩大或缩小视野：14 = 100%，每档 5%"
     "（35% 到 400%）。该值也会保存到 fov.txt。开启超宽屏时不生效。", "camera", 0x3E2, 74),
    (29, "vip_first_person", "第一人称",
     "R3 + 方向键右可在第一人称和第三人称之间切换。" + NEXT, "camera", 0x3E1, 0),
    (62, "vip_fp_sights", "第一人称机瞄",
     "第一人称下，瞄准时按一次 R3：之后每次 L2 都会使用机瞄，直到再按一次 R3。仅限步行。"
     "红点瞄具也适用，瞄准镜保持原样。", "camera", 0x3E0, 0),
    (30, "vip_freecam", "自由视角",
     "R3 + 方向键左：用摇杆飞行的自由镜头。再按 R3 + 方向键左返回。"
     "右摇杆遵循游戏的反转控制设置。", "action", 0x3D5, 0),
    (58, "vip_prone", "匍匐",
     "步行时连按两次蹲伏键（圆圈键，经典操作方案下为 L3）趴下并爬行。按一次蹲伏键或跳跃键起身蹲下。"
     "趴着时可以瞄准手枪或冲锋手枪。使用其他武器时会蹲下。第一人称下不可用。", "action", 0x3D4, 0),
    (31, "vip_weather_fix", "天气修复",
     "处理原版游戏未覆盖的天气边界情况：任务结束后卡住不变的天气。雨水问题请用雨水修复。", "weather", 0x3E8, 0),
    (32, "vip_rain_fix", "雨水修复",
     "让雨天和阵雨恢复应有的雨云，使雨量按游戏设定的强度落下。", "weather", 0x3E7, 0),
    (49, "vip_water_sun", "水面阳光修复",
     "乌云遮住太阳时，水面的阳光倒影会变暗。晴空下没有变化。", "weather", 0x3E4, 0),
    (33, "vip_no_criminal_profile", "关闭犯罪档案",
     "犯罪不再让你的犯罪档案降到零以下。读档时坏名声会重置为零，之后存档会永久保持。好名声仍可能降到零。" + NEXT,
     "rules", 0x3E6, 0),
    (34, "vip_atm_steps", "现金步进",
     "用方向键左/右、L1/R1 和 L2/R2 按固定档位调整金额：ATM 为 $1、$100、$1,000，BuckMe 为 $100、"
     "$1,000、$10,000。",
     "money", 0x3E5, 0),
    (51, "vip_cash_keypad", "现金键盘",
     "开启现金步进后，在 ATM 按三角键打开数字键盘，可直接输入想要的金额。ATM 不允许的金额不会产生任何变化。",
     "money", 0x3E3, 0),
    (35, "vip_smooth_steering", "平滑转向",
     "载具中小幅推动摇杆时转向更柔和。打满方向时保持不变。", "driving", 0x3E8, 0),
    (36, "vip_custom_radio", "自定义电台",
     "在自定义电台播放你自己的音乐（文件放在 /data/leonida-ee/radio）。" + NEXT, "radio", 0x3E6, 0),
    (37, "vip_close_game_fix", "关闭游戏修复",
     "读档后从 PS5 菜单关闭游戏，不再报错 CE-108255-1。" + NEXT,
     "system", 0x3E1, 0),
    (38, "vip_rp_vibration", "远程游玩震动修复",
     "通过远程游玩时手柄也能震动。", "system", 0x3E0, 0),
    (39, "vip_allow_recording", "允许随处录制",
     "游戏不再暂停 PS5 录制，也不会阻止截图。", "system", 0x3DF, 0),
    (40, "vip_store_notice", "离线商店提示",
     "隐藏商店小圆点，并让商店显示简短提示而非网络错误（文字在 "
     "/data/leonida-ee/store.txt）。", "system", 0x3DE, 0),
    (42, "vip_no_clothing", "关闭衣物",
     "按住 R3 并按方向键上，步行或驾驶时均可：杰森或露西亚会脱掉衣物，同样操作可穿回。"
     "帽子、眼镜、首饰、包和装备会保留。存档会保留衣物状态。", "looks", 0x3DC, 0),
    (52, "vip_au_items", "无删减",
     "仅适用于澳/新版游戏：恢复 Coke Baggie 以及 Vitality 和 Pure Manifestick。Basic Beach 和 "
     "The Lock Box 以每个 $5 出售这两种棒状物。关闭该选项后读取存档，会移除已有的物品。" + NEXT, "rules", 0x3D8, 0),
    (60, "vip_no_relationship_loss", "关系不下降",
     "失去关系时不再降低杰森和露西亚的关系值。剧情和游戏本身的限制仍会降低。"
     "关系被拦下时，游戏仍会显示心碎图标。", "rules", 0x3E2, 0),
    (59, "vip_no_workout", "不去健身房",
     "杰森和露西亚不去健身房时不再损失力量和体力。训练仍会正常生效。"
     "已经损失的部分不会恢复。", "rules", 0x3E0, 0),
    (48, "vip_jason_look", "杰森外观",
     "0 = 关闭，1 = Cal，2 = Brian，3 = Kent Paul，4 = Raul，5 = Donnie，6 = Dre'Quan，7 = Boobie，"
     "8 = Skunk Ape，9 = Kirk。让杰森拥有该角色的脸、头发、胡须、肤色、体型、身高和步态。"
     "Kent Paul、Kirk：保持杰森的步态。读档后生效。不会存入存档。", "looks", 0x3E1, 9),
    (57, "vip_lucia_look", "露西亚外观",
     "0 = 关闭，1 = Mandy，2 = Vicki，3 = Andrea，4 = Roxy，5 = Bae-Luxe。"
     "让露西亚拥有该角色的脸、头发、体型、身高和步态，肤色也随之匹配，以及 Vicki 的纹身。"
     "Mandy、Vicki：保持露西亚的步态。读档后生效。不会存入存档。", "looks", 0x3E0, 5),
    (64, "vip_jason_hair", "杰森发型",
     "0 = 同“杰森外观”，1 = 杰森原版，2 = Cal，3 = Brian，4 = Kent Paul，5 = Raul，6 = Donnie，"
     "7 = Dre'Quan，8 = Boobie，9 = Skunk Ape，10 = Kirk。"
     "仅用于混搭；选择外观时会自带发型。也可单独使用。Kirk 没有头发。读档或更换衣物后生效。", "advanced_looks", 0x3E8, 10),
    (65, "vip_jason_beard", "杰森胡须",
     "0 = 同“杰森外观”，1 = 杰森原版，2 = Cal，3 = Brian，4 = Kent Paul，5 = Raul，6 = Donnie，"
     "7 = Dre'Quan，8 = Boobie，9 = Skunk Ape。"
     "仅用于混搭；选择外观时会自带胡须。也可单独使用。Kent Paul 没有胡须。读档或更换衣物后生效。",
     "advanced_looks", 0x3E7, 9),
    (66, "vip_lucia_hair", "露西亚发型",
     "0 = 同“露西亚外观”，1 = 露西亚原版，2 = Mandy，3 = Vicki，4 = Andrea，5 = Roxy，6 = Bae-Luxe。"
     "仅用于混搭；选择外观时会自带发型。也可单独使用。读档或更换衣物后生效。", "advanced_looks", 0x3E6, 6),
    (61, "vip_more_map_markers", "更多地图标记",
     f"地图上自己的标记上限从 10 个提升到 {MARKERS} 个。存档会保留这些标记，关掉 Leonida 也一样。关闭后，"
     "标记少于 10 个时新标记才会重新生效。", "money", 0x3E1, 0),
    (43, "vip_gore_bodies", "尸体血腥",
     "人死后很久仍可打断四肢。游戏原本 10 秒后就不再允许。", "gore", 0x3DB, 0),
    (44, "vip_dismemberment", "肢解",
     "子弹打掉四肢或头部的概率百分比，整条手臂和腿也算。0 = 游戏原版概率，"
     "100 = 每枪必断。", "gore", 0x3DA, 100),
    (45, "vip_explosion_gore", "爆炸肢解",
     "靠近某人的爆炸会炸掉手臂、腿和头部。", "gore", 0x3D9, 0),
    (50, "vip_menu_music", "菜单音乐",
     "暂停菜单和地图上听到的声音。0 = 游戏：原版菜单音乐，1 = 关闭，2 = 电台：从下次打开菜单起继续播放你的电台。"
     "若电台原本关闭则静音。", "radio", 0x3E4, 2),
    (41, "vip_hidden_settings", "解锁隐藏设置",
     "显示游戏的隐藏设置和两个 LEONIDA 标签页。关闭后，它们会在下次启动游戏时消失（开启自定义电台可保留"
     "标签页）。要恢复，请在 /data/leonida-ee/settings.txt 中设置 Unlock hidden settings=1。",
     "system", 0x3DD, 0),
    (63, "vip_messages", "开关提示消息",
     "切换某个选项时显示的消息：比如自由视角或 LEONIDA 标签页里的某一行。关闭后不显示消息，只写入日志。"
     "问题、更新以及下次启动游戏才生效的变更始终会显示。", "system", 0x3DB, 0),
    (53, "vip_update_check", "检查更新",
     "越狱后检测到新版 Leonida 时通知你。只检查，不安装任何东西。", "system", 0x3DC, 0),
    # Not settings: 0 in every new game (src/world_rows.h).
    (46, "vip_weather", "天气",
     "选定后一直保持，直到你改选剧情或关闭游戏。剧情是游戏自带的天气。任务指定的天气优先，任务结束后恢复你选的。"
     "雷暴的雨最大。", "weather", 0x3EB, 13),
    (47, "vip_time_of_day", "时间",
     "1-23 会立即把时钟调到当天的对应小时，任务中也可用。选择更早的小时会把时间往回拨。时间继续流动，"
     "存档会保留新时间。0 = 不改动时钟。", "weather", 0x3EA, 23),
]

# Rows that show a name instead of their number: the row's key -> the game's option list the row uses, that list's own keys, and the names,
# option 0 up. weather_names.h puts a longer list of ours in its place. The game asks the list too (here for the colors of the icons in shop
# lists), so its options keep their keys and our labels have those; the options behind them have keys of our own (row key _10, _11, ...).
LISTS = {
    "vip_weather": (0x6D126853, (0x3EE7FD18, 0x2C1D9043, 0xE15BD158, 0x3D5DFBCB, 0x1BB37A9B, 0x68292FDC, 0x4A995F1D, 0x7E01B79A, 0x24403D9D,
                                 0xF4C2B832), ("剧情", "晴朗", "多云", "夏日薄霾", "阴天", "雾", "浓雾", "毛毛雨", "小雨",
                                 "雨", "大雨", "雷阵雨", "雷暴", "飓风")),
}

# Texts that are not true for every version: version -> {key of the row: description}. 01.002.001 does not put a wrong
# season right by itself, so Weather Fix does it there.
TEXTS = {
    "01.002.001": {
        "vip_weather_fix": "修正存档中被游戏写错的季节，并解除任务卡住遗留的天气。要修雨水，请用雨水修复。",
    },
}
# Every row, by the key its title hash is made of, and what it needs of a version's folder (patch groups, HAS_... parts).
NEEDS = {
    "vip_no_vignette": "g3", "vip_no_dark_edges": "gD", "vip_no_dof": "g4", "vip_no_lens_flare": "gL",
    "vip_no_motion_blur": "gMB", "vip_no_bloom": "gNB", "vip_no_heat_haze": "gHH", "vip_no_yellow_tint": "gYT", "vip_fps_counter": "gFP", "vip_color_filter": "gCFS", "vip_filter_strength": "gCFS",
    "vip_ultrawide": "gW21 gW32", "vip_fp_fov": "gV", "vip_tp_fov": "gV", "vip_no_cam_shake": "gCS",
    "vip_first_person": "g2", "vip_fp_sights": "gSI", "vip_freecam": "gFC", "vip_prone": "gPRN",
    "vip_gyro": "gGY", "vip_gyro_tp": "gGY", "vip_gyro_fp": "gGY", "vip_gyro_sens": "gGY", "vip_gyro_sens_y": "gGY",
    "vip_gyro_inv_x": "gGY", "vip_gyro_inv_y": "gGY",
    "vip_frame_rate": "g0 g40", "vip_120hz": "gHZ", "vip_vrr_low_fps": "gHZ", "vip_resolution": "g1 g720", "vip_pro_preset": "gPS gPT",
    "vip_pssr_exposure": "gPAE",
    "vip_weather": "HAS_WORLD gWR", "vip_time_of_day": "HAS_WORLD gWR", "vip_weather_fix": "HAS_WORLD",
    "vip_rain_fix": "HAS_WORLD", "vip_no_workout": "HAS_WORLD", "vip_jason_look": "HAS_WORLD", "vip_lucia_look": "HAS_WORLD", "vip_jason_hair": "HAS_WORLD", "vip_jason_beard": "HAS_WORLD", "vip_lucia_hair": "HAS_WORLD", "vip_water_sun": "HAS_WORLD",
    "vip_no_criminal_profile": "gNCP", "vip_no_relationship_loss": "gRL", "vip_more_map_markers": "gMK", "vip_atm_steps": "HAS_CASH gCA", "vip_cash_keypad": "HAS_CASH gCAK",
    "vip_no_clothing": "HAS_CLOTHES gNC", "vip_au_items": "gUC", "vip_gore_bodies": "gGD", "vip_dismemberment": "gDM", "vip_explosion_gore": "gEXD",
    "vip_smooth_steering": "gSS",
    "vip_custom_radio": "HAS_RADIO gCRG", "vip_radio_vol": "HAS_RADIO gCRG", "vip_menu_music": "gMM gMR",
    "vip_skip_logos": "g5", "vip_close_game_fix": "gX", "vip_rp_vibration": "gRPV", "vip_allow_recording": "gAR",
    "vip_store_notice": "gSN", "vip_hidden_settings": "g_names",
    "vip_update_check": "", "vip_messages": "",
}


class Mem:
    """Read access across the relocated records (address -> bytearray)."""
    def __init__(self, data):
        self.data = data

    def rd(self, a, n):
        for b, d in self.data.items():
            if b <= a and a + n <= b + len(d):
                return bytes(d[a - b:a - b + n])
        raise ValueError(f"tab data: {a:#x}..{a + n:#x} is not in one record")

    def q(self, a):
        return struct.unpack("<Q", self.rd(a, 8))[0]

    def cstr(self, a):
        out = bytearray()
        while True:
            c = self.rd(a + len(out), 1)
            if c == b"\0":
                return out.decode("ascii")
            out += c


def text_ok(s):
    # zh: UTF-8 (Chinese) labels are allowed now; still no game text token, no em dash, same length cap.
    try:
        s.encode("utf-8")
    except UnicodeEncodeError:
        raise ValueError(f"label text is not valid UTF-8: {s!r}")
    if "~" in s or "—" in s or len(s) > 260:
        raise ValueError(f"label text has a game text token or is too long: {s!r}")
    return s


def old_labels(mem):
    count = mem.q(LABELS)
    out = []
    for i in range(count):
        h = mem.q(LABELS + 8 + 16 * i)
        obj = mem.q(LABELS + 16 + 16 * i) - BASE
        out.append((h, mem.cstr(mem.q(obj + 8) - BASE)))
    return out, mem.q(LABELS + 16) - BASE          # the first object: its vtable is the shared one


def label_area(labels, vtable):
    """List {u64 count, {u64 hash, u64 object}...}, objects {u64 vtable, u64 text}, the vtable, the strings.
    Returns it with the addresses of its pointers."""
    n = len(labels)
    objs = LABELS + 8 + 16 * n
    vt = objs + 16 * n
    strings = vt + len(vtable)
    area = bytearray(struct.pack("<Q", n))
    pool, where = bytearray(), {}
    for h, s in labels:
        if s not in where:
            where[s] = strings + len(pool)
            pool += s.encode("utf-8") + b"\0"
    for i, (h, s) in enumerate(labels):
        area += struct.pack("<QQ", h, BASE + objs + 16 * i)
    for h, s in labels:
        area += struct.pack("<QQ", BASE + vt, BASE + where[s])
    area += vtable + pool
    return area, {LABELS + 16 + 16 * i for i in range(n)} | set(range(objs, strings, 8))


def title_record(sec, title, desc, order, maxv, options=0):
    label, _, prio, page = SECTIONS[sec]
    w = [page, page, label, prio, title, desc, 1 if maxv else 0, 0, 0, order, 0, maxv, 1 if maxv else 0] + [0] * 7
    if options:                                    # kind 2: the list's option texts; its range is in the words for whole numbers too
        w[6], w[7], w[14] = 2, options, maxv
    return bytearray(struct.pack("<20I", *w))


def row_class(key):
    """Where the class of a row's record is, by its key"""
    return ROW_CLASSES + 0x20 * PICTURES.index(key) if key in PICTURES else ACCESSOR


def row_object(at, value, title_at, uint, vtable, key):
    o = bytearray(104)
    struct.pack_into("<QQQQQQ", o, 0, BASE + at + 0x18, 0, BASE + value, vtable, BASE + at + 0x28, BASE + at + 0x58)
    struct.pack_into("<IBBHH", o, 0x40, joaat(key + "_row"), 6 if uint else 0, 0, 1, 0xFFFF)
    struct.pack_into("<QQ", o, 0x58, BASE + row_class(key), BASE + title_at)
    return o


ROW_POINTERS = (0, 0x10, 0x18, 0x20, 0x28, 0x58, 0x60)   # of a row object, as row_object() writes them


def extend(data, pointers, old_list, left_out, texts):
    """Apply the 2.0.0 rows to the relocated v1.2.0 tab records in place. pointers: the addresses of the 8-byte pointers in
    them, kept in step. old_list: the 1.2.0 row list's place, left_out: keys of the rows this version does not have, texts:
    its own descriptions.
    Returns the new defines as (prefix, hex) pairs in layout.py's DEFINE form."""
    if not left_out <= NEEDS.keys():
        raise ValueError(f"no such row: {', '.join(sorted(left_out - NEEDS.keys()))}")

    def drop(at):
        pointers.difference_update(range(at, at + len(data.pop(at)), 8))

    mem = Mem(data)
    labels, first_obj = old_labels(mem)
    vtable = mem.rd(mem.q(first_obj) - BASE, 64)
    rows_old = []
    for i in range(24):
        p = mem.q(old_list + 8 * i)
        if not p:
            break
        rows_old.append(p - BASE)
    if len(rows_old) != 20:
        raise ValueError("expected the 20 visible 1.2.0 rows")
    game_vt = mem.q(rows_old[0] + 0x18)
    known_ids = {struct.unpack("<I", mem.rd(o + 0x40, 4))[0] for o in rows_old}
    hashes = {h for h, s in labels}

    # 1.2.0 rows that move section or get their own description
    moved, retexted, titles = 0, 0, {}
    for o in rows_old:
        rec = mem.q(o + 0x60) - BASE
        w = list(struct.unpack("<20I", mem.rd(rec, 80)))
        before = list(w)
        if w[4] in MOVED:
            sec, order = MOVED[w[4]]
            w[2], w[3], w[9] = SECTIONS[sec][0], SECTIONS[sec][2], order
            if w[0] != SECTIONS[sec][3]:
                raise ValueError(f"1.2.0 row {w[4]:#x}: the 1.2.0 rows stay in the first tab")
            moved += 1
        elif w[2] not in {s[0] for s in SECTIONS.values()} or w[3] != next(s[2] for s in SECTIONS.values() if s[0] == w[2]):
            raise ValueError(f"1.2.0 row {w[4]:#x} is in a section this table does not keep")
        if w[4] in RETEXT:
            w[5] = joaat(RETEXT[w[4]][0])
            retexted += 1
        if w[4] in MORE:
            w[11] = MORE[w[4]]
        titles[w[4]] = (o, rec, w[5])
        if w != before:
            for b, d in data.items():
                if b <= rec < b + len(d):
                    d[rec - b:rec - b + 80] = struct.pack("<20I", *w)
    if moved != len(MOVED) or retexted != len(RETEXT):
        raise ValueError("a moved or retexted 1.2.0 row was not found")
    if {joaat(k) for k in NEEDS} != titles.keys() | {joaat(r[1]) for r in ROWS}:
        raise ValueError("NEEDS does not name exactly the rows there are")

    # the rows with a picture: a class each, and 1.2.0's rows among them point to theirs
    if len(PICTURES) > 8 or not set(PICTURES) <= NEEDS.keys():
        raise ValueError("PICTURES: eight rows at most, by the names they have in NEEDS")
    for i, key in enumerate(PICTURES):
        at = row_class(key)
        data[at] = bytearray(struct.pack("<QQQI4x", BASE + ROW_FIELD, BASE + ROW_FIELD + 0x10, mem.q(ACCESSOR + 16), PICTURE_NAMES + i))
        pointers.update(at + 8 * k for k in range(3))
        if joaat(key) in titles:
            field = titles[joaat(key)][0] + 0x58
            line = next(b for b, d in data.items() if b <= field < b + len(d))
            struct.pack_into("<Q", data[line], field - line, BASE + at)

    # our tabs: 1.2.0's header, and the same with the other one's page number, key and title
    head = bytes(data[HEAD])
    if struct.unpack_from("<3I", head, 0x18) != (PAGE, joaat("vipatch"), joaat("vip_tab")):
        raise ValueError("expected the header of 1.2.0's tab")
    drop(HEAD)
    data[TABS] = bytearray(b"".join(head[:0x18] + struct.pack("<3I", page, tab, joaat(title)) + head[0x24:] for page, tab, title, _ in TAB_HEADS) + bytes(len(head)))
    pointers.update(TABS + len(head) * i for i in range(len(TAB_HEADS)))

    # 1.2.0 rows this version leaves out
    hidden = set()
    for th in {joaat(k) for k in left_out} & titles.keys():
        o, rec, dh = titles[th]
        drop(o)
        drop(rec)
        rows_old.remove(o)
        hidden |= {th, dh}

    # labels: the 1.2.0 ones still shown, then sections, the new 1.2.0 row descriptions and the new rows
    # zh: 1.2.0 English label texts are replaced by their Chinese ones, keyed by the English text
    new = [(h, ZH_OLD.get(s, s)) for h, s in labels if h not in DROPPED | hidden]
    if len(new) != len(labels) - len(DROPPED | hidden & hashes):
        raise ValueError("a dropped label is not in the 1.2.0 list")
    for h, s, *_ in SECTIONS.values():
        if h not in hashes:
            new.append((h, text_ok(s)))
    for key, text in RETEXT.values():
        h = joaat(key)
        if h in hashes or any(h == x for x, _ in new):
            raise ValueError(f"label hash {h:#x} of {key} is taken")
        if h not in hidden:
            new.append((h, text_ok(text)))
    for _, _, key, text in TAB_HEADS[1:]:
        new.append((joaat(key), text_ok(text)))
    defines, records, objects, row_list = [], [], [], [BASE + o for o in rows_old]
    for n, (slot, key, title, desc, sec, order, maxv) in enumerate(ROWS):
        th, dh = joaat(key), joaat(key + "_desc")
        rid = joaat(key + "_row")
        for h in (th, dh):
            if h in hashes or any(h == x for x, _ in new):
                raise ValueError(f"label hash {h:#x} of {key} is taken")
        if rid in known_ids or not rid:
            raise ValueError(f"row id of {key} is taken")
        known_ids.add(rid)
        rec_at = TITLES + 80 * n
        value = VALUES + 4 * slot
        defines.append((f"#define OWNTOG_TITLE_{slot} ", f"{rec_at + 0x10:X}"))
        defines.append((f"#define OWNTOG_VAL_{slot} ", f"{value:X}"))
        if key in left_out:
            continue
        new += [(th, text_ok(title)), (dh, text_ok(texts.get(key, desc)))]
        options, game_keys, names = LISTS.get(key, (0, (), ()))
        if options and len(names) != maxv + 1:
            raise ValueError(f"{key}: a name for each of its values")
        for i, name in enumerate(names):
            h = game_keys[i] if i < len(game_keys) else joaat(f"{key}_{i}")
            if h in hashes or any(h == x for x, _ in new):
                raise ValueError(f"label hash {h:#x} of {key} option {i} is taken")
            new.append((h, text_ok(name)))
        records.append((rec_at, title_record(sec, th, dh, order, maxv, options)))
        objects.append((key, value, rec_at, maxv))
    if len({r[0] for r in ROWS}) != len(ROWS) or min(r[0] for r in ROWS) <= 22 or max(r[0] for r in ROWS) >= SLOTS:
        raise ValueError("row slots must be unique, above the inert slots 21 and 22, and below SLOTS")

    # every label a visible row shows is in the list, and no two rows of a section share a priority
    have = {h for h, _ in new}
    seen = set()
    shown = [struct.unpack("<20I", mem.rd(mem.q(o + 0x60) - BASE, 80)) for o in rows_old] + \
            [struct.unpack("<20I", r) for _, r in records]
    for w in shown:
        if not {w[2], w[4], w[5]} <= have:
            raise ValueError(f"row {w[4]:#x} shows a label that is not in the list")
        if (w[2], w[9]) in seen:
            raise ValueError(f"row {w[4]:#x}: two rows of one section share priority {w[9]:#x}")
        seen.add((w[2], w[9]))

    area, area_pointers = label_area(new, vtable)
    obj_at = (LABELS + len(area) + 0x3F) & ~0x3F
    for i, (key, value, rec_at, maxv) in enumerate(objects):
        at = obj_at + 104 * i
        data[at] = row_object(at, value, rec_at, maxv != 0, game_vt, key)
        pointers.update(at + o for o in ROW_POINTERS)
        row_list.append(BASE + at)
    end = obj_at + 104 * len(objects)
    # The labels' space runs out first: a row takes about 0x128 bytes there (texts, label entries, row object).
    if end > TITLES:
        raise ValueError(f"no label space left: labels and row objects end at {end:#x}, the title records start at "
                         f"{TITLES:#x}. Shorten descriptions or move TITLES up")
    if TITLES + 80 * len(ROWS) > TABS or VALUES + 4 * SLOTS > TAB_END or ROW_LIST + 8 * (len(row_list) + 1) > 0xE806040:
        raise ValueError(f"tab data does not fit (titles to {TITLES + 80 * len(ROWS):#x}, list to "
                         f"{ROW_LIST + 8 * (len(row_list) + 1):#x}, limits {TABS:#x}, 0xe806040)")

    for a in OLD_LABELS + (old_list,):
        drop(a)
    pointers |= area_pointers
    for o in range(0, len(area), CHUNK):
        data[LABELS + o] = area[o:o + CHUNK]
    for at, rec in records:
        data[at] = rec
    data[ROW_LIST] = bytearray(struct.pack(f"<{len(row_list) + 1}Q", *row_list, 0))
    pointers.update(ROW_LIST + 8 * i for i in range(len(row_list)))
    return defines
