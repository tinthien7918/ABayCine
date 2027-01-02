#ifndef CINE_LANG_H
#define CINE_LANG_H

/*
 * Compile-time On-Camera Language Packs for ABayCine (0 extra RAM / 0 lag):
 *   Default          : English (CineA7C_v3.mod)
 *   -DCINE_LANG_VI=1 : Tiếng Việt (CineA7C_v3_vi.mod)
 *   -DCINE_LANG_ZH=1 : 简体中文 (CineA7C_v3_zh.mod)
 */

#if defined(CINE_LANG_VI)

#define L_DONE            "XONG"
#define L_TAB_HUD         "HUD"
#define L_TAB_LOOK        "MÀU"
#define L_TAB_CINE        "QUAY"
#define L_TAB_PHOTO       "ẢNH"
#define L_TAB_SYS         "HỆ THỐNG"

#define L_SEC_HUD         "HUD & KHUNG TỈ LỆ"
#define L_SEC_LOOK        "MÀU SẮC & 3D LUT"
#define L_SEC_CINE        "QUAY PHIM PRO"
#define L_SEC_PHOTO       "CHỤP ẢNH STUDIO"
#define L_SEC_SYS         "HỆ THỐNG"

#define L_HUD_GUIDE       "Khung Tỉ Lệ (16)"
#define L_HUD_MATTE       "Nền Khung Tỉ Lệ"
#define L_HUD_MARKS       "Tâm & Góc Khung"
#define L_HUD_CINEMA      "Màn Hình Cinema"
#define L_HUD_DESQ        "Kéo Dãn Anamorphic"

#define L_LOOK_PICKER     "Mở Bảng 56 LUT"
#define L_LOOK_STR        "Độ Đậm LUT"
#define L_LOOK_AB         "So Sánh Gốc A/B"
#define L_LOOK_LCD        "Giám Sát LCD"
#define L_LOOK_TINT       "Khử Ám Màu LCD"

#define L_CINE_BR         "Bitrate Video"
#define L_CINE_422        "Màu 10b 4:2:2"
#define L_CINE_LOCK       "Khóa AWB/AE Quay"
#define L_CINE_OG         "Open Gate 3:2"
#define L_CINE_NR         "Khử Nhiễu Video"
#define L_CINE_GOP        "XAVC S-I (GOP)"
#define L_CINE_ECS        "Màn Trập Lẻ (ECS)"

#define L_PHOTO_DBL       "Phơi Sáng Kép"
#define L_PHOTO_AUTO2     "Tự Ghép 2 Tấm"
#define L_PHOTO_PREV      "Xem Ảnh Đã Ghép"
#define L_PHOTO_FB        "Chồng Nét (FB)"
#define L_PHOTO_BLINK     "Âm & Viền Im Lặng"
#define L_PHOTO_ESHUT     "Tốc Cao Im Lặng"

#define L_SYS_TRASH       "Nút Rác Mở Menu"
#define L_SYS_SW_LOOK     "Vuốt Trái Mở Màu"
#define L_SYS_SW_MENU     "Vuốt Trên Mở Menu"
#define L_SYS_RESET       "Đặt Lại Về Zin"
#define L_SYS_UNINST      "Gỡ Auto-Boot"

#define L_HINT_RAIL       "Lên/Xuống Tab   OK Vào   MENU Đóng"
#define L_HINT_ITEM       "Lên/Xuống Mục   OK Chọn   Trái Tab   MENU Đóng"

#elif defined(CINE_LANG_ZH)

#define L_DONE            "完成"
#define L_TAB_HUD         "监看"
#define L_TAB_LOOK        "色彩"
#define L_TAB_CINE        "视频"
#define L_TAB_PHOTO       "拍照"
#define L_TAB_SYS         "系统"

#define L_SEC_HUD         "监看与画幅参考"
#define L_SEC_LOOK        "色彩与 3D LUT"
#define L_SEC_CINE        "专业视频参数"
#define L_SEC_PHOTO       "摄影工坊"
#define L_SEC_SYS         "系统设置"

#define L_HUD_GUIDE       "画幅参考线 (16)"
#define L_HUD_MATTE       "画幅遮罩样式"
#define L_HUD_MARKS       "中心与边角标记"
#define L_HUD_CINEMA      "电影监看界面"
#define L_HUD_DESQ        "变形镜头反挤压"

#define L_LOOK_PICKER     "打开 56 款 LUT"
#define L_LOOK_STR        "LUT 强度"
#define L_LOOK_AB         "A/B 原图对比"
#define L_LOOK_LCD        "LCD 伪色 / Log"
#define L_LOOK_TINT       "LCD 偏色校准"

#define L_CINE_BR         "视频码率"
#define L_CINE_422        "10b 4:2:2 色度"
#define L_CINE_LOCK       "录制自动锁定"
#define L_CINE_OG         "片门全开 3:2"
#define L_CINE_NR         "视频降噪 (NR)"
#define L_CINE_GOP        "XAVC S-I (GOP)"
#define L_CINE_ECS        "可变电子快门 (ECS)"

#define L_PHOTO_DBL       "机内双重曝光"
#define L_PHOTO_AUTO2     "自动双拍合成"
#define L_PHOTO_PREV      "预览重曝样片"
#define L_PHOTO_FB        "景深包围对焦"
#define L_PHOTO_BLINK     "静音快门反馈"
#define L_PHOTO_ESHUT     "高速静音快门"

#define L_SYS_TRASH       "垃圾桶键呼出菜单"
#define L_SYS_SW_LOOK     "左边缘右滑开 LUT"
#define L_SYS_SW_MENU     "上边缘下滑开菜单"
#define L_SYS_RESET       "重置全部模块"
#define L_SYS_UNINST      "卸载开机自启"

#define L_HINT_RAIL       "上下选页   OK 进入   MENU 关闭"
#define L_HINT_ITEM       "上下选项   OK 切换   左键返页   MENU 关闭"

#else /* Default: English */

#define L_DONE            "DONE"
#define L_TAB_HUD         "HUD"
#define L_TAB_LOOK        "LOOK"
#define L_TAB_CINE        "CINE"
#define L_TAB_PHOTO       "PHOTO"
#define L_TAB_SYS         "SYSTEM"

#define L_SEC_HUD         "HUD & GUIDES"
#define L_SEC_LOOK        "COLOR & LUT"
#define L_SEC_CINE        "CINEMA PRO"
#define L_SEC_PHOTO       "PHOTO STUDIO"
#define L_SEC_SYS         "SYSTEM"

#define L_HUD_GUIDE       "Aspect Guide (16)"
#define L_HUD_MATTE       "Guide Matte"
#define L_HUD_MARKS       "Markers"
#define L_HUD_CINEMA      "Cinema HUD"
#define L_HUD_DESQ        "Desqueeze LCD"

#define L_LOOK_PICKER     "Open LookPicker"
#define L_LOOK_STR        "LUT Strength"
#define L_LOOK_AB         "A/B Bypass LUT"
#define L_LOOK_LCD        "LCD Monitor"
#define L_LOOK_TINT       "LCD Tint / WB"

#define L_CINE_BR         "Bitrate"
#define L_CINE_422        "Chroma 10b 4:2:2"
#define L_CINE_LOCK       "REC Auto Lock"
#define L_CINE_OG         "Open Gate 3:2"
#define L_CINE_NR         "Movie NR (Sharp)"
#define L_CINE_GOP        "XAVC S-I (GOP)"
#define L_CINE_ECS        "Var. Shutter (ECS)"

#define L_PHOTO_DBL       "Double Exposure"
#define L_PHOTO_AUTO2     "Auto 2-Shot"
#define L_PHOTO_PREV      "Preview Double"
#define L_PHOTO_FB        "Focus Bracketing"
#define L_PHOTO_BLINK     "Silent Shutter FX"
#define L_PHOTO_ESHUT     "Hi-Speed Silent"

#define L_SYS_TRASH       "Trash/C Menu"
#define L_SYS_SW_LOOK     "Swipe Left Look"
#define L_SYS_SW_MENU     "Swipe Top Menu"
#define L_SYS_RESET       "Reset All Mods"
#define L_SYS_UNINST      "Uninstall AutoBoot"

#define L_HINT_RAIL       "UP/DN Tab   OK Enter   MENU Close"
#define L_HINT_ITEM       "UP/DN Item   OK Toggle   LEFT Tabs   MENU Close"

#endif

#endif /* CINE_LANG_H */
