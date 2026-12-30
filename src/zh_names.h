/* zh: Chinese display names for things that are called by their settings.txt / code name in
   notifications and on / off messages. The code names themselves are never changed (they are
   the keys of settings.txt and the log). Included by vipatch.c (and everything it includes). */
#ifndef LEONIDA_ZH_NAMES_H
#define LEONIDA_ZH_NAMES_H
#include <string.h>

static inline const char *zh_face(const char *s) {
    static const char *const ZH_FACES[][2] = {
    { "Cal", "卡尔" }, { "Brian", "布莱恩" }, { "Kent Paul", "肯特·保罗" }, { "Raul", "拉乌尔" },
    { "Donnie", "唐尼" }, { "Dre'Quan", "德雷奎恩" }, { "Boobie", "波比" }, { "Skunk Ape", "臭鼬猿" },
    { "Kirk", "柯克" }, { "Mandy", "曼迪" }, { "Vicki", "薇琪" }, { "Andrea", "安德莉娅" },
    { "Roxy", "柔茜" }, { "Bae-Luxe", "贝拉克斯" }, { "Jason", "杰森" }, { "Lucia", "露西亚" },
        { NULL, NULL }
    };
    for (int i = 0; ZH_FACES[i][0]; i++) if (!strcmp(ZH_FACES[i][0], s)) return ZH_FACES[i][1];
    return s;
}
static inline const char *zh_name(const char *s) {
    static const char *const ZH_AS[] = { "Jason as ", "Lucia as ", "Jason hair as ", "Jason beard as ", "Lucia hair as " };
    for (size_t i = 0; i < sizeof ZH_AS / sizeof ZH_AS[0]; i++) {
        size_t n = strlen(ZH_AS[i]);
        if (!strncmp(s, ZH_AS[i], n)) return zh_face(s + n);
    }
    static const char *const ZH_NAMES[][2] = {
    { "No Vignette", "关闭暗角" },
    { "No Dark Edges", "关闭暗边" },
    { "No depth of field", "关闭景深" },
    { "No lens flare", "关闭镜头光晕" },
    { "No Motion Blur", "关闭动态模糊" },
    { "No Bloom", "关闭泛光" },
    { "No Camera Shake", "关闭镜头抖动" },
    { "Gyro aim", "陀螺仪瞄准" },
    { "Skip intro logos", "跳过开场标志" },
    { "Frame rate", "帧率" },
    { "120 Hz", "120 Hz" },
    { "VRR low FPS", "VRR 低帧率" },
    { "Resolution", "分辨率" },
    { "PS5 Pro preset", "PS5 Pro 预设" },
    { "PSSR auto exposure", "PSSR 自动曝光" },
    { "FPS counter", "FPS 计数器" },
    { "No Heat Haze", "关闭热浪" },
    { "No Yellow Tint", "去除黄绿色偏" },
    { "First person", "第一人称" },
    { "Freecam", "自由视角" },
    { "First person sights", "第一人称机瞄" },
    { "Prone", "匍匐" },
    { "Weather fix", "天气修复" },
    { "Rain fix", "雨水修复" },
    { "Water sun fix", "水面阳光修复" },
    { "No criminal profile", "关闭犯罪档案" },
    { "No relationship loss", "关系不下降" },
    { "No workout", "不去健身房" },
    { "Jason's look", "杰森外观" },
    { "Lucia's look", "露西亚外观" },
    { "Jason's hair", "杰森发型" },
    { "Jason's beard", "杰森胡须" },
    { "Lucia's hair", "露西亚发型" },
    { "More map markers", "更多地图标记" },
    { "ATM cash steps", "现金步进" },
    { "Cash keypad", "现金键盘" },
    { "Smooth steering", "平滑转向" },
    { "Custom radio", "自定义电台" },
    { "Close game fix", "关闭游戏修复" },
    { "Remote Play vibration fix", "远程游玩震动修复" },
    { "Allow recording everywhere", "允许随处录制" },
    { "Offline Store notice", "离线商店提示" },
    { "No clothing", "关闭衣物" },
    { "Uncensored", "无删减" },
    { "Gore dead bodies", "尸体血腥" },
    { "Explosion dismemberment", "爆炸肢解" },
    { "Menu music", "菜单音乐" },
    { "Menu music off", "关闭菜单音乐" },
    { "Menu music radio", "菜单音乐用自定义电台" },
    { "Unlock hidden settings", "解锁隐藏设置" },
    { "On / off messages", "开关提示消息" },
    { "Update check", "检查更新" },
    { "PS5 preset on PS5 Pro with PSSR", "PS5 Pro 预设（PSSR）" },
    { "PS5 preset on PS5 Pro with TAA", "PS5 Pro 预设（TAA）" },
    { "Ultrawide 21:9", "超宽屏 21:9" },
    { "Ultrawide 32:9", "超宽屏 32:9" },
    { "FOV", "视野" },
    { "Ultrawide", "超宽屏" },
    { "Color filter", "色彩滤镜" },
    { "Dismemberment", "肢解" },
    { "Third Person FOV", "第三人称视野" },
    { "First person FOV", "第一人称视野" },
    { "Time of Day", "时间" },
    { "Weather", "天气" },
    { "Weather row", "天气" },
    { "Radio Volume", "电台音量" },
    { "Gyro third person", "陀螺仪第三人称" },
    { "Gyro first person", "陀螺仪第一人称" },
    { "Gyro sensitivity X", "陀螺仪灵敏度 X" },
    { "Gyro sensitivity Y", "陀螺仪灵敏度 Y" },
    { "Gyro invert X", "陀螺仪反转 X" },
    { "Gyro invert Y", "陀螺仪反转 Y" },
        { NULL, NULL }
    };
    for (int i = 0; ZH_NAMES[i][0]; i++) if (!strcmp(ZH_NAMES[i][0], s)) return ZH_NAMES[i][1];
    return s;
}
static inline const char *zh_person(const char *s) {
    if (!strcmp(s, "Jason")) return "杰森";
    if (!strcmp(s, "Lucia")) return "露西亚";
    if (!strcmp(s, "everybody")) return "所有人";
    return s;
}
#endif
