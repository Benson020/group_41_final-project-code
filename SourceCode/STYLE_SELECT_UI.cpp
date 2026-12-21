#include "STYLE_SELECT_UI.h"

using namespace StyleButtonSetting;

void STYLE_SELECT_UI::init() {
	// 順序要跟 STYLE_SELECT_BUTTON_TYPE 一樣
	buttons.add(button_img_path[0], hover_button_img_path[0], Point{87, 682});    // 返回主選單
	buttons.add(button_img_path[1], hover_button_img_path[1], Point{206, 164});   // DEFAULT 造型
	buttons.add(button_img_path[2], hover_button_img_path[2], Point{908, 164});   // STYLE_2 造型
}

// 在 Game::game_update() 中呼叫
int STYLE_SELECT_UI::update() {
	return buttons.update();
}

void STYLE_SELECT_UI::draw() {
	buttons.draw();
}
