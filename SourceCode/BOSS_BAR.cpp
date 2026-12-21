#include "BOSS_BAR.h"
#include "data/DataCenter.h"
#include "data/ImageCenter.h"
#include "data/FontCenter.h"
#include <allegro5/allegro_font.h>

void BossBar::init(int start_HP) {
	ImageCenter *IC = ImageCenter::get_instance();
	frame = IC->get(BossBarSetting::frame_img_path);
	fill  = IC->get(BossBarSetting::fill_img_path);
	trail = IC->get(BossBarSetting::trail_img_path);

	HP = last_HP = start_HP;
	max_HP = start_HP;
	trail_HP = start_HP;
	delay = 0;
}

void BossBar::update(int HP, int max_HP) {
	if(HP < 0) HP = 0;

	// 剛被打，而且殘影原本已經跟上了 → 殘影先停住
	if(HP < last_HP && trail_HP <= last_HP) delay = BossBarSetting::trail_delay;
	// 血變多（例如變身補滿）→ 殘影直接跟上，不用動畫
	if(HP > last_HP) trail_HP = HP;
	last_HP = HP;

	this->HP = HP;
	this->max_HP = max_HP;

	// 停完了就慢慢縮，縮到跟紅條一樣長為止
	if(delay > 0) delay--;
	else if(trail_HP > HP) {
		trail_HP -= BossBarSetting::trail_speed;
		if(trail_HP < HP) trail_HP = HP;
	}
}

void BossBar::draw(const std::string &name) {
	DataCenter *DC = DataCenter::get_instance();
	FontCenter *FC = FontCenter::get_instance();

	int fw = al_get_bitmap_width(frame);    // 外框寬高
	int fh = al_get_bitmap_height(frame);
	int bw = al_get_bitmap_width(fill);     // 血量條寬高
	int bh = al_get_bitmap_height(fill);

	// 外框：水平置中、貼近底部
	double fx = (DC->game_field_width - fw) / 2.0;
	double fy = DC->window_height - BossBarSetting::bottom_margin;
	// 血量條：放在外框正中間
	double bx = fx + (fw - bw) / 2.0;
	double by = fy + (fh - bh) / 2.0;

	// 剩下幾成血（0 ~ 1）
	double ratio = static_cast<double>(HP) / max_HP;
	double trail_ratio = trail_HP / max_HP;
	if(ratio > 1) ratio = 1;
	if(trail_ratio > 1) trail_ratio = 1;

	// 由下往上疊：外框 → 殘影 → 紅條
	al_draw_bitmap(frame, fx, fy, 0);

	//al_draw_bitmap_region(圖, 以圖為座標的來源x, 以圖為座標的來源y, 來源寬, 來源高, 絕對座標的x, 絕對座標的y, flags);
	//它只會畫出圖片上「從 (以圖為座標的來源x, 以圖為座標的來源y) 開始、寬 × 高」的那一塊。來源寬給 bw * ratio，就只會畫左邊那一段。剩 30% 的血，就只畫左邊 270 像素。
	//為做出扣血功能用
	al_draw_bitmap_region(trail, 0, 0, bw * trail_ratio, bh, bx, by, 0);
	al_draw_bitmap_region(fill, 0, 0, bw * ratio, bh, bx, by, 0);

	// Boss 名字在左上方
	al_draw_text(
		FC->caviar_dreams[FontSize::MEDIUM], al_map_rgb(225, 215, 195),
		fx + 4, fy - 30, ALLEGRO_ALIGN_LEFT, name.c_str());
}