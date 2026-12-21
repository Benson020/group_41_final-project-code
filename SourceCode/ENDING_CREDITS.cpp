#include "ENDING_CREDITS.h"
#include "data/DataCenter.h"
#include "data/ImageCenter.h"
#include "data/FontCenter.h"
#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>

using namespace CreditsSetting;

// 把所有圖排成一條很長的「捲軸」：第一張在最上面，往下一張接一張
void ENDING_CREDITS::init() {
	DataCenter *DC = DataCenter::get_instance();
	ImageCenter *IC = ImageCenter::get_instance();

	items.clear();
	double y = 0;   // 下一張圖要放在捲軸的哪裡
	for(const std::string &path : img_paths) {
		ALLEGRO_BITMAP *bmp = IC->get(path);
		double w = al_get_bitmap_width(bmp);
		double h = al_get_bitmap_height(bmp);
		Item it{bmp, w, h, y};
		items.push_back(it);
		y += it.h + gap;
	}
	end_offset = y - gap + end_gap;

	// 捲軸一開始整條在畫面下面（第一張圖的上緣剛好在畫面底部）
	// 畫面上的 y = window_height + offset - scroll
	// 「THE END」要停在畫面中間：window_height + end_offset - scroll = window_height / 2
	stop_scroll = DC->window_height / 2.0 + end_offset;
	speed = stop_scroll / (roll_sec * DC->FPS);
}

void ENDING_CREDITS::start() {
	scroll = 0;
	hold_frame = 0;
}

bool ENDING_CREDITS::update() {
	DataCenter *DC = DataCenter::get_instance();

	// 按 Enter 或點滑鼠可以跳過
	bool skip = (DC->key_state[ALLEGRO_KEY_ENTER] && !DC->prev_key_state[ALLEGRO_KEY_ENTER])
			 || (DC->mouse_state[1] && !DC->prev_mouse_state[1]);
	if(skip) {
		scroll = stop_scroll;
		return true;
	}

	if(scroll < stop_scroll) {
		scroll += speed;
		if(scroll > stop_scroll) scroll = stop_scroll;
		return false;
	}

	// 「THE END」已經停在中間，再等 hold_sec 秒
	hold_frame++;
	return hold_frame >= hold_sec * DC->FPS;
}

void ENDING_CREDITS::draw() {
	DataCenter *DC = DataCenter::get_instance();
	double wh = DC->window_height;
	double cx = DC->window_width / 2.0;

	al_clear_to_color(al_map_rgb(0, 0, 0));   // 黑色背景

	for(const Item &it : items) {
		double y = wh + it.offset - scroll;   // 這張圖現在在畫面上的 y
		if(y > wh || y + it.h < 0) continue;  // 完全在畫面外就不畫

		al_draw_bitmap(it.bitmap, cx - it.w / 2, y, 0);
	}

	double end_y = wh + end_offset - scroll;
	if(end_y < wh + 100) draw_the_end(end_y);
}

void ENDING_CREDITS::draw_the_end(double center_y) {
	DataCenter *DC = DataCenter::get_instance();
	FontCenter *FC = FontCenter::get_instance();
	double cx = DC->window_width / 2.0;

	al_draw_text(FC->caviar_dreams[FontSize::XLARGE], al_map_rgb(255, 255, 255),
		cx, center_y - 110, ALLEGRO_ALIGN_CENTRE, "THE END");
	al_draw_text(FC->caviar_dreams[FontSize::LARGE], al_map_rgb(200, 200, 200),
		cx, center_y + 70, ALLEGRO_ALIGN_CENTRE, "Thanks for playing!");
}
