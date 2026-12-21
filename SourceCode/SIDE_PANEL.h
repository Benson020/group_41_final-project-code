#ifndef SIDE_PANEL_H_INCLUDED
#define SIDE_PANEL_H_INCLUDED

#include <allegro5/allegro.h>

namespace SidePanelSetting {
	// 技能圖示都是 48x48（技能框 56 - 外框 8），頭像是 100x100（頭像框 110 - 外框 10），直接畫不縮放
	constexpr char police_icon_path[] = "./assets/image/UI/Domi_police_UI.png";
	constexpr char sprint_icon_path[] = "./assets/image/UI/Domi_sprint_UI.png";
	constexpr char angry_icon_path[] = "./assets/image/UI/Domi_angry_UI.png";
	constexpr double padding = 16;          // 元件之間的間距
	constexpr double top = 36;              // 頭像離上面多遠
	constexpr double portrait_size = 110;   // 頭像框大小
	constexpr double bar_w = 250;           // 血條、經驗條寬
	constexpr double bar_h = 18;
	constexpr double slot_size = 56;        // 技能框大小
	constexpr double slot_gap = 12;         // 技能框間距
	constexpr int slot_num = 4;
	constexpr double timer_h = 64;          // 花費時間框的高度
	constexpr double control_row_h = 42;    // 操作說明每一列的高度
	constexpr double key_cap_w = 90;        // 按鍵框大小
	constexpr double key_cap_h = 32;
}

// 畫一格技能框需要知道的資訊
struct SkillSlotInfo {
	ALLEGRO_BITMAP *icon = nullptr;   // 技能圖（nullptr = 空格）
	const char *key = "";             // 按鍵提示
	bool active = false;              // 技能發動中
	int cd_left = 0;                  // 冷卻剩幾幀
	int cd_total = 1;                 // 冷卻總幀數（拿來算比例，不能是 0）
	bool affordable = true;           // 經驗值夠不夠
};

class SidePanel
{
public:
	void draw(int play_frames);   // play_frames：戰鬥已經進行了幾幀（由 Game 計算）

private:
	void draw_bar(double x, double y, int value, int max_value, ALLEGRO_COLOR color, const char *label);
	void draw_skill_slot(double x, double y, const SkillSlotInfo &info);
	void draw_timer(double x, double y, double w, int play_frames);
	void draw_controls(double x, double y);
	void draw_key_row(double x, double y, const char *key, const char *desc);
};

#endif