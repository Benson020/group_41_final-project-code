#include "MENU_UI.h"
#include "data/ImageCenter.h"
#include <allegro5/allegro.h>

using namespace ButtonSetting;

void MENU_UI::init() {
	big_youtuber = ImageCenter::get_instance()->get(big_youtuber_img_path);

	// 順序要跟 MENU_BUTTON_TYPE 一樣
	buttons.add(button_img_path[0], hover_button_img_path[0], Point{87, 682});     // 結束遊戲
	buttons.add(button_img_path[1], hover_button_img_path[1], Point{608, 682});    // 開始遊戲
	buttons.add(button_img_path[2], hover_button_img_path[2], Point{1130, 682});   // 選擇造型
}

// 在 Game::game_update() 中呼叫
int MENU_UI::update() {
	return buttons.update();
}

void MENU_UI::draw() {
	al_draw_bitmap(big_youtuber, 260, 0, 0);
	buttons.draw();
}
