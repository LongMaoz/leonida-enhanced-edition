/* The looks of the Color Filter row: the row's value is the index in CF_PRESETS, 0 = Off. A saved number has to keep its look, so new ones
 * go at the end, and the row's text and highest number (port/tabrows.py) follow (tests/test_colorfilter.c compares).
 * hash = joaat of the name of one of the game's timecycle modifiers. Our own looks (CF_VARS, colorfilter.h) are lists {var, value, value B}. What
 * a list does not name stays the game's, day and night included. Neutral: tint 1 1 1 (seen on the
 * console; the 0.451 0.478 0.443 in the game's own table of fields is a third too dark), saturation 0.7, shift 0, the
 * photo mode's saturation and contrast 1 (they count while CF_PHOTO_GRADE is 1). */
#ifndef LEONIDA_COLORLOOKS_H
#define LEONIDA_COLORLOOKS_H
#include "colorfilter.h"

#define CF_NV(a) (uint8_t)(sizeof a / sizeof a[0])
static const struct cf_prm CF_V_MEXICO[] = { {CF_TINT_R, 1.0f, 0}, {CF_TINT_G, 0.6f, 0}, {CF_TINT_B, 0.2f, 0}, {CF_SATURATION, 0.8f, 0} };
static const struct cf_prm CF_V_BLEACH[] = { {CF_PHOTO_GRADE, 1.0f, 1.0f}, {CF_PHOTO_SATURATION, 0.4f, 0}, {CF_PHOTO_CONTRAST, 1.4f, 0} };
static const struct cf_prm CF_V_COLD[] = { {CF_TINT_R, 0.5f, 0}, {CF_TINT_G, 0.75f, 0}, {CF_TINT_B, 1.0f, 0}, {CF_SATURATION, 0.8f, 0} };
static const struct cf_prm CF_V_MATRIX[] = { {CF_TINT_R, 0.6f, 0}, {CF_TINT_G, 1.0f, 0}, {CF_TINT_B, 0.6f, 0}, {CF_PHOTO_GRADE, 1.0f, 1.0f}, {CF_PHOTO_CONTRAST, 1.2f, 0} };
/* 3.3.0: 12, 13, 17 and 18 set by eye on the console at noon, sunset and night */
#define CF_PHOTO(color, contrast) {CF_PHOTO_GRADE, 1.0f, 1.0f}, {CF_PHOTO_SATURATION, color, 0}, {CF_PHOTO_CONTRAST, contrast, 0}
#define CF_TINT(r, g, b)  {CF_TINT_R, r, 0}, {CF_TINT_G, g, 0}, {CF_TINT_B, b, 0}
#define CF_SHIFT(r, g, b) {CF_SHIFT_R, r, 0}, {CF_SHIFT_G, g, 0}, {CF_SHIFT_B, b, 0}
static const struct cf_prm CF_V_VIVID[] = { CF_PHOTO(1.50f, 1.12f) };
static const struct cf_prm CF_V_BLACK[] = { CF_PHOTO(1.10f, 1.27f), CF_SHIFT(-0.030f, -0.030f, -0.030f) };
static const struct cf_prm CF_V_TEAL[] = { CF_TINT(1.12f, 0.96f, 0.80f), CF_PHOTO(1.10f, 1.10f), CF_SHIFT(-0.015f, 0.0f, 0.02f) };
static const struct cf_prm CF_V_FADED[] = { CF_TINT(1.00f, 0.92f, 0.94f), CF_PHOTO(0.90f, 0.86f), CF_SHIFT(0.02f, 0.02f, 0.02f) };
static const struct cf_prm CF_V_SEPIA[] = { CF_TINT(1.24f, 0.96f, 0.64f), {CF_SATURATION, 0.0f, 0}, CF_PHOTO(1.0f, 1.05f) };
static const struct cf_prm CF_V_CLEAR[] = { CF_TINT(0.82f, 0.92f, 1.02f), CF_PHOTO(1.28f, 1.13f), CF_SHIFT(-0.010f, -0.008f, -0.004f) };
/* the warm orange picture of GTA San Andreas on the PS2: orange over everything, brownish raised shadows, a soft glow around lamps and clouds. More glow
   than this lays white fog over everything (seen from 1.0 on) */
static const struct cf_prm CF_V_ANDREAS[] = { CF_TINT(1.24f, 0.87f, 0.38f), CF_PHOTO(1.35f, 1.00f), CF_SHIFT(0.060f, 0.016f, -0.026f), {CF_BLOOM, 0.4f, 0} };
static const struct cf_preset CF_PRESETS[] = {
  { "关闭", CF_GAME, 0, 0, NULL, 0 },
  { "Vice 霓虹", CF_GAME, 0x31ff0742u, 10, NULL, 0 },
  { "迈阿密粉", CF_GAME, 0x1ed22753u, 8, NULL, 0 },
  { "墨西哥滤镜", CF_VARS, 0, 10, CF_V_MEXICO, CF_NV(CF_V_MEXICO) },
  { "黄金时刻", CF_GAME, 0xbe2a1262u, 10, NULL, 0 },
  { "合成波", CF_GAME, 0x4c573bf2u, 10, NULL, 0 },
  { "黑色电影", CF_GAME, 0x4d59e4ecu, 10, NULL, 0 },
  { "老电影", CF_GAME, 0x01057e68u, 10, NULL, 0 },
  { "夜视", CF_GAME, 0xcbb5568au, 10, NULL, 0 },
  { "漂白", CF_VARS, 0, 10, CF_V_BLEACH, CF_NV(CF_V_BLEACH) },
  { "冷蓝", CF_VARS, 0, 10, CF_V_COLD, CF_NV(CF_V_COLD) },
  { "矩阵", CF_VARS, 0, 10, CF_V_MATRIX, CF_NV(CF_V_MATRIX) },
  { "鲜艳", CF_VARS, 0, 10, CF_V_VIVID, CF_NV(CF_V_VIVID) },
  { "深黑", CF_VARS, 0, 10, CF_V_BLACK, CF_NV(CF_V_BLACK) },
  { "青橙", CF_VARS, 0, 10, CF_V_TEAL, CF_NV(CF_V_TEAL) },
  { "80 年代褪色", CF_VARS, 0, 10, CF_V_FADED, CF_NV(CF_V_FADED) },
  { "棕褐", CF_VARS, 0, 10, CF_V_SEPIA, CF_NV(CF_V_SEPIA) },
  { "晴朗", CF_VARS, 0, 10, CF_V_CLEAR, CF_NV(CF_V_CLEAR) },
  { "圣安地列斯 PS2", CF_VARS, 0, 10, CF_V_ANDREAS, CF_NV(CF_V_ANDREAS) },
};
#define CF_N (int)(sizeof CF_PRESETS / sizeof CF_PRESETS[0])
#endif
