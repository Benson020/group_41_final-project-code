#include "END_MENU_UI.h"
#include "MENU_UI.h"            // 結束遊戲按鈕的圖片路徑
#include "STYLE_SELECT_UI.h"    // 回到主選單按鈕的圖片路徑
#include "data/DataCenter.h"
#include "data/ImageCenter.h"
#include <allegro5/allegro.h>

using namespace EndMenuSetting;

void END_MENU_UI::init() {
	DataCenter *DC = DataCenter::get_instance();

	// 沿用主選單的「結束遊戲」、造型選擇的「回到主選單」
	int end_i = static_cast<int>(MENU_BUTTON_TYPE::END_GAME);
	int back_i = static_cast<int>(STYLE_SELECT_BUTTON_TYPE::MENU);
	const std::string &end_path = ButtonSetting::button_img_path[end_i];
	const std::string &back_path = StyleButtonSetting::button_img_path[back_i];

	// 兩個按鈕在畫面正中間左右排開
	int end_w = al_get_bitmap_width(ImageCenter::get_instance()->get(end_path));
	double cx = DC->window_width / 2.0;
	double end_x = cx - button_gap / 2 - end_w;
	double back_x = cx + button_gap / 2;

	// 順序要跟 END_MENU_BUTTON_TYPE 一樣
	buttons.add(end_path, ButtonSetting::hover_button_img_path[end_i], Point{end_x, button_y});
	buttons.add(back_path, StyleButtonSetting::hover_button_img_path[back_i], Point{back_x, button_y});
}

// 在 Game::game_update() 中呼叫
int END_MENU_UI::update() {
	return buttons.update();
}

void END_MENU_UI::draw() {
	buttons.draw();
}
