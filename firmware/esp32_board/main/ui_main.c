#include "lvgl.h"
#include "ui_main.h"
#include "lvgl_port.h"
#include <string.h>
#include <stdint.h>

/* 自定义 GB2312 全字字体(7539字, bpp1, 由 lv_font_conv 生成), 定义在 my_font_16.c */
LV_FONT_DECLARE(my_font_16);

/* ===== UI 内部对象句柄 (仅本文件使用) ===== */
static lv_obj_t *s_eye_l = NULL;         /* 左眼 */
static lv_obj_t *s_eye_r = NULL;         /* 右眼 */
static lv_obj_t *s_mouth = NULL;         /* 嘴巴(arc弧) */
static lv_obj_t *s_reply_label = NULL;   /* AI回复字幕 */

/**
 * @brief 眨眼动画回调
 * @param var 动画变量
 * @param v 动画值
 */
static void blink_anim_cb(void *var, int32_t v)
{
    if (s_eye_l) lv_obj_set_height(s_eye_l, v);
    if (s_eye_r) lv_obj_set_height(s_eye_r, v);
}

/**
 * @brief 嘴巴呼吸动画回调
 * @param var 动画变量
 * @param v 动画值
 */
static void mouth_anim_cb(void *var, int32_t v)
{
    if (!s_mouth) return;
    int start = 200 + (100 - v) / 5;
    int end   = 340 - (100 - v) / 5;
    lv_arc_set_angles(s_mouth, start, end);
}

/**
 * @brief 创建笑脸表情
 * @param parent 父对象
 */
static void create_smile_face(lv_obj_t *parent)
{
    /* 脸: 黄色圆 */
    lv_obj_t *face = lv_obj_create(parent);
    lv_obj_set_size(face, 100, 100);
    lv_obj_align(face, LV_ALIGN_CENTER, 0, -15);
    lv_obj_set_style_radius(face, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(face, lv_color_hex(0xFFE000), 0);
    lv_obj_set_style_bg_opa(face, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(face, lv_color_black(), 0);
    lv_obj_set_style_border_width(face, 3, 0);
    lv_obj_set_scrollable(face, false);

    /* 左眼: 黑色圆点 */
    s_eye_l = lv_obj_create(face);
    lv_obj_set_size(s_eye_l, 10, 10);
    lv_obj_align(s_eye_l, LV_ALIGN_CENTER, -18, -15);
    lv_obj_set_style_radius(s_eye_l, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(s_eye_l, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(s_eye_l, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(s_eye_l, 0, 0);
    lv_obj_set_style_pad_all(s_eye_l, 0, 0);
    lv_obj_set_scrollable(s_eye_l, false);

    /* 右眼: 黑色圆点 */
    s_eye_r = lv_obj_create(face);
    lv_obj_set_size(s_eye_r, 10, 10);
    lv_obj_align(s_eye_r, LV_ALIGN_CENTER, 18, -15);
    lv_obj_set_style_radius(s_eye_r, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(s_eye_r, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(s_eye_r, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(s_eye_r, 0, 0);
    lv_obj_set_style_pad_all(s_eye_r, 0, 0);
    lv_obj_set_scrollable(s_eye_r, false);

    /* 嘴: arc 画下半弧 */
    s_mouth = lv_arc_create(face);
    lv_obj_set_size(s_mouth, 50, 50);
    lv_obj_align(s_mouth, LV_ALIGN_CENTER, 0, 20);
    lv_arc_set_range(s_mouth, 0, 100);
    lv_arc_set_value(s_mouth, 0);
    lv_arc_set_angles(s_mouth, 200, 340);
    lv_obj_set_style_arc_color(s_mouth, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_arc_width(s_mouth, 3, LV_PART_MAIN);
    lv_obj_set_style_arc_color(s_mouth, lv_color_black(), LV_PART_INDICATOR);
    lv_obj_set_style_arc_width(s_mouth, 3, LV_PART_INDICATOR);
    /* 隐藏 knob */
    lv_obj_set_style_pad_all(s_mouth, 0, LV_PART_KNOB);
    lv_obj_set_style_bg_opa(s_mouth, LV_OPA_TRANSP, LV_PART_KNOB);
    lv_obj_set_clickable(s_mouth, false);

    /* 眨眼动画: 10→0→10, 150ms+150ms, 每 2.5s 重复一次 */
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, s_eye_l);
    lv_anim_set_values(&a, 10, 0);
    lv_anim_set_time(&a, 150);
    lv_anim_set_playback_time(&a, 150);
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_repeat_delay(&a, 2500);
    lv_anim_set_exec_cb(&a, blink_anim_cb);
    lv_anim_start(&a);

    /* 嘴巴呼吸动画: 30→100→30, 1500ms+1500ms, 无限循环 (轻微张合) */
    lv_anim_t m;
    lv_anim_init(&m);
    lv_anim_set_var(&m, s_mouth);
    lv_anim_set_values(&m, 30, 100);
    lv_anim_set_time(&m, 1500);
    lv_anim_set_playback_time(&m, 1500);
    lv_anim_set_repeat_count(&m, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_exec_cb(&m, mouth_anim_cb);
    lv_anim_start(&m);
}

void ui_create_main(void)
{
    /* 标题 (中文字体) */
    lv_obj_t *label_title = lv_label_create(lv_screen_active());
    lv_label_set_text(label_title, "AI小智助手");
    lv_obj_set_style_text_font(label_title, &my_font_16, 0);
    lv_obj_align(label_title, LV_ALIGN_TOP_MID, 0, 15);

    /* 中央笑脸表情 (带眨眼/嘴巴动画) */
    create_smile_face(lv_screen_active());

    /* 底部AI回复字幕 (滚动显示) */
    s_reply_label = lv_label_create(lv_screen_active());
    lv_label_set_long_mode(s_reply_label, LV_LABEL_LONG_MODE_SCROLL_CIRCULAR);
    lv_obj_set_width(s_reply_label, 280);
    lv_obj_set_style_text_font(s_reply_label, &my_font_16, 0);
    lv_obj_set_style_text_align(s_reply_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(s_reply_label, LV_ALIGN_BOTTOM_MID, 0, -20);
    lv_label_set_text(s_reply_label, "等待中...");
}

void ui_set_reply_text(const char *text)
{
    if (text == NULL || s_reply_label == NULL) return;   /* UI未创建时静默忽略 */

    /* 加锁更新 label, lv_label_set_text 内部会拷贝 */
    if (lvgl_port_lock(0)) {
        lv_label_set_text(s_reply_label, text);
        lvgl_port_unlock();
    }
}

/**
 * @brief 解码一个UTF-8码点
 * @param s 字节流指针
 * @param len 输出该字符占用的字节数(1~4, 非法序列时为0)
 * @return 码点值
 */
static uint32_t utf8_decode(const uint8_t *s, uint32_t *len)
{
    uint8_t c = s[0];
    uint32_t cp = c;
    uint32_t n = 1;

    if((c & 0xE0) == 0xC0){                 /*110xxxxx: 2字节序列*/
        cp = c & 0x1F; n = 2;
    }else if((c & 0xF0) == 0xE0){           /*1110xxxx: 3字节序列(常用汉字在此区间)*/
        cp = c & 0x0F; n = 3;
    }else if((c & 0xF8) == 0xF0){           /*11110xxx: 4字节序列(emoji在此区间)*/
        cp = c & 0x07; n = 4;
    }

    /*后续字节必须是10xxxxxx, 否则视为非法序列*/
    for(uint32_t i = 1; i < n; i++){
        if((s[i] & 0xC0) != 0x80){
            *len = 0;
            return 0;
        }
        cp = (cp << 6) | (s[i] & 0x3F);
    }

    *len = n;
    return cp;
}

void ui_set_reply_text_filtered(const char *raw_text)
{
    if (raw_text == NULL) return;

    /* 过滤字体里没有的字形(emoji)和Markdown符号, 防止乱码/星号上屏 */
    static char buf[1024];
    const uint8_t *p = (const uint8_t *)raw_text;
    size_t o = 0;

    buf[0] = '\0';
    while(*p && o + 4 < sizeof(buf)){       /*一个字符最多4字节, 预留'\0'*/
        uint32_t len = 0;
        uint32_t cp = utf8_decode(p, &len);
        if(len == 0){                       /*非法字节, 跳过*/
            p++;
            continue;
        }
        bool keep = (cp == '\n');           /*换行符无字形但必须保留*/
        if(!keep){
            /* Markdown格式符号(*#`)直接丢弃, 避免大模型回复里的**加粗**符号原样上屏 */
            keep = (cp != '*' && cp != '#' && cp != '`');
        }
        if(keep){
            lv_font_glyph_dsc_t dsc;
            keep = lv_font_get_glyph_dsc(&my_font_16, &dsc, cp, 0);  /*字体里有字形才保留*/
        }
        if(keep){
            memcpy(buf + o, p, len);
            o += len;
        }
        p += len;
    }
    buf[o] = '\0';

    if(buf[0] == '\0') return;              /*过滤后没内容, 不动字幕*/
    ui_set_reply_text(buf);
}
