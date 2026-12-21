#ifndef MENU_UI_H_INCLUDED
#define MENU_UI_H_INCLUDED

#include <allegro5/bitmap.h>
#include <array>
#include <string>
#include "BUTTON_LIST.h"

// 主選單：大頭貼 + 三個按鈕

// 順序 = 按鈕編號，update() 回傳的就是這個
enum class MENU_BUTTON_TYPE {
	END_GAME,
	START_GAME,
	STYLE_SELECT,
	BUTTON_TYPE_MAX
};

namespace ButtonSetting {
	constexpr char big_youtuber_img_path[] = "./assets/image/big_youtuber.png";

	const std::array<std::string, static_cast<int>(MENU_BUTTON_TYPE::BUTTON_TYPE_MAX)> button_img_path = {
		"./assets/image/Button/end_game.png",
		"./assets/image/Button/start_game.png",
		"./assets/image/Button/style_select.png"
	};

	const std::array<std::string, static_cast<int>(MENU_BUTTON_TYPE::BUTTON_TYPE_MAX)> hover_button_img_path = {
		"./assets/image/Button/end_game_hover.png",
		"./assets/image/Button/start_game_hover.png",
		"./assets/image/Button/style_select_hover.png"
	};
}

class MENU_UI
{
public:
	void init();
	int update();   // 回傳點到的按鈕（MENU_BUTTON_TYPE），沒點回傳 -1
	void draw();

private:
	ButtonList buttons;
	ALLEGRO_BITMAP *big_youtuber;
};

#endif
