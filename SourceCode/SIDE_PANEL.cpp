#include "SIDE_PANEL.h"
#include "data/DataCenter.h"
#include "data/ImageCenter.h"
#include "data/FontCenter.h"
#include "Domi.h"
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_font.h>
#include <cmath>
#include <cstdio>

using namespace SidePanelSetting;

void SidePanel::draw(int play_frames) {
	DataCenter *DC = DataCenter::get_instance();
	ImageCenter *IC = ImageCenter::get_instance();
	FontCenter *FC = FontCenter::get_instance();
	Domi *Domi_MC = DC->Domi_MC;

	// ---- 灰色底 ----
	double px = DC->game_field_width;            // 面板左邊界
	double pw = DC->window_width - px;           // 面板寬
	double ph = DC->window_height;
	al_draw_filled_rectangle(px, 0, px + pw, ph, al_map_rgb(60, 60, 60));
	al_draw_line(px, 0, px, ph, al_map_rgb(25, 25, 25), 4);   // 分隔線

	// ---- 頭像：照 Domi 現在的狀態挑頭像，所以變警察、受傷時頭像也會跟著變 ----
	double ix = px + padding;
	double iy = top;
	ALLEGRO_BITMAP *portrait = IC->get(DomiSetting::Domi_portrait_img_path[static_cast<int>(Domi_MC->state)]);
	al_draw_filled_rectangle(ix, iy, ix + portrait_size, iy + portrait_size, al_map_rgb(35, 35, 35));
	al_draw_bitmap(portrait, ix + 5, iy + 5, 0);
	al_draw_rectangle(ix, iy, ix + portrait_size, iy + portrait_size, al_map_rgb(200, 200, 200), 2);

	// ---- 名字、血條、經驗條（在頭像右邊）----
	double bx = ix + portrait_size + padding;
	al_draw_text(FC->caviar_dreams[FontSize::MEDIUM], al_map_rgb(240, 240, 240), bx, iy, ALLEGRO_ALIGN_LEFT, "Domi");

	double hp_y = iy + 40;
	double exp_y = iy + 75;
	draw_bar(bx, hp_y, Domi_MC->HP, Domi_MC->max_HP, al_map_rgb(190, 40, 35), "HP");
	draw_bar(bx, exp_y, Domi_MC->EXP, DomiSetting::exp_max, al_map_rgb(60, 140, 220), "EXP");

	// 經驗條上的門檻線：黃線 = police，紅線 = angry，超過就能放
	double mx = bx + bar_w * DomiSetting::police_cost / DomiSetting::exp_max;
	al_draw_line(mx, exp_y - 3, mx, exp_y + bar_h + 3, al_map_rgb(255, 210, 60), 2);
	double ax = bx + bar_w * DomiSetting::angry_cost / DomiSetting::exp_max;
	al_draw_line(ax, exp_y - 3, ax, exp_y + bar_h + 3, al_map_rgb(240, 80, 60), 2);

	// ---- 技能框：先把每格的資訊填好，再一格一格畫 ----
	SkillSlotInfo slots[slot_num];          // 沒填的格子就是空格

	slots[0].icon = IC->get(police_icon_path);
	slots[0].key = "I";
	slots[0].active = Domi_MC->police_active();
	slots[0].cd_left = Domi_MC->police_cd_left();
	slots[0].cd_total = DomiSetting::police_cooldown_sec * DC->FPS;
	slots[0].affordable = Domi_MC->EXP >= DomiSetting::police_cost;

	slots[1].icon = IC->get(sprint_icon_path);
	slots[1].key = "SPC";
	slots[1].cd_left = Domi_MC->sprint_cd_left();
	slots[1].cd_total = DomiSetting::sprint_cooldown_sec * DC->FPS;
	// 不用經驗值，affordable 維持預設的 true

	slots[2].icon = IC->get(angry_icon_path);
	slots[2].key = "O";
	slots[2].active = Domi_MC->angry_active();
	slots[2].cd_left = Domi_MC->angry_cd_left();
	slots[2].cd_total = DomiSetting::angry_cooldown_sec * DC->FPS;
	slots[2].affordable = Domi_MC->EXP >= DomiSetting::angry_cost;

	double sy = iy + portrait_size + padding;
	for(int i = 0; i < slot_num; i++) {
		double sx = bx + i * (slot_size + slot_gap);
		draw_skill_slot(sx, sy, slots[i]);
	}

	// ---- 花費時間（在技能框下面，跟面板一樣寬）----
	double ty = sy + slot_size + padding * 2;
	draw_timer(ix, ty, px + pw - padding - ix, play_frames);

	// ---- 操作說明（在花費時間下面）----
	draw_controls(ix, ty + timer_h + padding * 2);
}

// 操作說明：標題 + 一列一列「按鍵框 + 說明」
void SidePanel::draw_controls(double x, double y) {
	FontCenter *FC = FontCenter::get_instance();
	char police_desc[32], angry_desc[32];

	al_draw_text(FC->caviar_dreams[FontSize::MEDIUM], al_map_rgb(240, 240, 240), x, y, ALLEGRO_ALIGN_LEFT, "CONTROLS");
	y += 40;

	// 經驗值消耗直接拿 DomiSetting 的數字，改數值時這裡會跟著變
	snprintf(police_desc, sizeof(police_desc), "Police  (%d EXP)", DomiSetting::police_cost);
	snprintf(angry_desc, sizeof(angry_desc), "Angry  (%d EXP)", DomiSetting::angry_cost);

	draw_key_row(x, y + control_row_h * 0, "WASD", "Move");
	draw_key_row(x, y + control_row_h * 1, "SPACE", "Sprint");
	draw_key_row(x, y + control_row_h * 2, "I", police_desc);
	draw_key_row(x, y + control_row_h * 3, "O", angry_desc);
	draw_key_row(x, y + control_row_h * 4, "ESC", "Pause / Menu");

	// 普通攻擊是自動的，提醒一下
	al_draw_text(FC->caviar_dreams[FontSize::MEDIUM], al_map_rgb(150, 150, 150),
		x, y + control_row_h * 5 + 6, ALLEGRO_ALIGN_LEFT, "Normal attack is automatic");
}

// 畫一列：左邊圓角按鍵框（裡面寫按鍵），右邊說明
void SidePanel::draw_key_row(double x, double y, const char *key, const char *desc) {
	FontCenter *FC = FontCenter::get_instance();
	ALLEGRO_FONT *font = FC->caviar_dreams[FontSize::MEDIUM];
	double cy = y + key_cap_h / 2;                                  // 這一列的中心 y
	double text_y = cy - al_get_font_line_height(font) / 2.0;      // 文字垂直置中

	al_draw_filled_rounded_rectangle(x, y, x + key_cap_w, y + key_cap_h, 6, 6, al_map_rgb(35, 35, 35));
	al_draw_rounded_rectangle(x, y, x + key_cap_w, y + key_cap_h, 6, 6, al_map_rgb(200, 200, 200), 2);
	al_draw_text(font, al_map_rgb(255, 255, 255), x + key_cap_w / 2, text_y, ALLEGRO_ALIGN_CENTRE, key);

	al_draw_text(font, al_map_rgb(210, 210, 210), x + key_cap_w + padding, text_y, ALLEGRO_ALIGN_LEFT, desc);
}

// 畫花費時間：深色框 + 左邊「TIME」 + 右邊大大的 分:秒
void SidePanel::draw_timer(double x, double y, double w, int play_frames) {
	DataCenter *DC = DataCenter::get_instance();
	FontCenter *FC = FontCenter::get_instance();

	int total_sec = static_cast<int>(play_frames / DC->FPS);   // 幀換秒
	int min = total_sec / 60;
	int sec = total_sec % 60;

	al_draw_filled_rectangle(x, y, x + w, y + timer_h, al_map_rgb(35, 35, 35));
	al_draw_rectangle(x, y, x + w, y + timer_h, al_map_rgb(200, 200, 200), 2);

	// 文字垂直置中：字型高度用 al_get_font_line_height 算
	ALLEGRO_FONT *label_font = FC->caviar_dreams[FontSize::MEDIUM];
	ALLEGRO_FONT *time_font = FC->caviar_dreams[FontSize::LARGE];
	double cy = y + timer_h / 2;
	al_draw_text(label_font, al_map_rgb(170, 170, 170),
		x + 16, cy - al_get_font_line_height(label_font) / 2.0, ALLEGRO_ALIGN_LEFT, "TIME");
	al_draw_textf(time_font, al_map_rgb(255, 255, 255),
		x + w - 16, cy - al_get_font_line_height(time_font) / 2.0, ALLEGRO_ALIGN_RIGHT, "%02d:%02d", min, sec);
}

// 畫一條橫條：底色 → 依比例填色 → 外框 → 文字
void SidePanel::draw_bar(double x, double y, int value, int max_value, ALLEGRO_COLOR color, const char *label) {
	FontCenter *FC = FontCenter::get_instance();
	if(value < 0) value = 0;
	double ratio = static_cast<double>(value) / max_value;
	if(ratio > 1) ratio = 1;

	al_draw_filled_rectangle(x, y, x + bar_w, y + bar_h, al_map_rgb(25, 25, 25));
	al_draw_filled_rectangle(x, y, x + bar_w * ratio, y + bar_h, color);
	al_draw_rectangle(x, y, x + bar_w, y + bar_h, al_map_rgb(180, 180, 180), 1);
	al_draw_textf(FC->caviar_dreams[FontSize::SMALL], al_map_rgb(255, 255, 255),
		x + 4, y + 3, ALLEGRO_ALIGN_LEFT, "%s %d / %d", label, value, max_value);
}

// 畫一格技能框（英雄聯盟風格）
void SidePanel::draw_skill_slot(double x, double y, const SkillSlotInfo &info) {
	DataCenter *DC = DataCenter::get_instance();
	FontCenter *FC = FontCenter::get_instance();
	double s = slot_size;
	double cx = x + s / 2, cy = y + s / 2;     // 格子中心

	al_draw_filled_rectangle(x, y, x + s, y + s, al_map_rgb(40, 40, 40));

	// 空格：只畫外框
	if(info.icon == nullptr) {
		al_draw_rectangle(x, y, x + s, y + s, al_map_rgb(110, 110, 110), 2);
		return;
	}

	// 1. 技能圖
	al_draw_bitmap(info.icon, x + 4, y + 4, 0);

	// 2. 經驗值不夠：蒙一層藍色（像 LoL 魔力不足）
	if(!info.affordable && !info.active)
		al_draw_filled_rectangle(x, y, x + s, y + s, al_premul_rgba(20, 40, 120, 140));

	// 3. 冷卻中：深色扇形從 12 點鐘方向順時針消失 + 剩餘秒數
	if(info.cd_left > 0) {
		double f = static_cast<double>(info.cd_left) / info.cd_total;   // 還剩幾成（1 → 0）
		double start = -ALLEGRO_PI / 2 + 2 * ALLEGRO_PI * (1 - f);       // 扇形從哪個角度開始
		double delta = 2 * ALLEGRO_PI * f;                               // 扇形張多大

		// 只允許畫在格子裡面，超出去的部分會被裁掉
		int old_x, old_y, old_w, old_h;
		al_get_clipping_rectangle(&old_x, &old_y, &old_w, &old_h);
		al_set_clipping_rectangle(x, y, s, s);
		al_draw_filled_pieslice(cx, cy, s, start, delta, al_premul_rgba(0, 0, 0, 170));
		al_set_clipping_rectangle(old_x, old_y, old_w, old_h);           // 一定要還原

		int sec = static_cast<int>(std::ceil(info.cd_left / DC->FPS));
		al_draw_textf(FC->caviar_dreams[FontSize::MEDIUM], al_map_rgb(255, 255, 255),
			cx, cy - 12, ALLEGRO_ALIGN_CENTRE, "%d", sec);
	}

	// 4. 外框：發動中金色、可以用白色、不能用灰色
	ALLEGRO_COLOR border;
	if(info.active) border = al_map_rgb(255, 210, 60);
	else if(info.cd_left == 0 && info.affordable) border = al_map_rgb(240, 240, 240);
	else border = al_map_rgb(110, 110, 110);
	al_draw_rectangle(x, y, x + s, y + s, border, info.active ? 3 : 2);

	// 5. 右下角按鍵提示
	al_draw_text(FC->caviar_dreams[FontSize::SMALL], al_map_rgb(255, 255, 255),
		x + s - 4, y + s - 15, ALLEGRO_ALIGN_RIGHT, info.key);
}