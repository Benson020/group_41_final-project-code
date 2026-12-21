#ifndef STYLE_SELECT_UI_H_INCLUDED
#define STYLE_SELECT_UI_H_INCLUDED

#include <array>
#include <string>
#include "BUTTON_LIST.h"

// 造型選擇：回到主選單 + 兩個造型按鈕

// 順序 = 按鈕編號，update() 回傳的就是這個
enum class STYLE_SELECT_BUTTON_TYPE {
	MENU,
	STYLE_1,
	STYLE_2,
	BUTTON_TYPE_MAX
};

namespace StyleButtonSetting {
	const std::array<std::string, static_cast<int>(STYLE_SELECT_BUTTON_TYPE::BUTTON_TYPE_MAX)> button_img_path = {
		"./assets/image/Button/back_to_menu.png",
		"./assets/image/Button/default_Domi_select.png",
		"./assets/image/Button/Domi_style_2_select.png"
	};

	const std::array<std::string, static_cast<int>(STYLE_SELECT_BUTTON_TYPE::BUTTON_TYPE_MAX)> hover_button_img_path = {
		"./assets/image/Button/back_to_menu_hover.png",
		"./assets/image/Button/default_Domi_select_hover.png",
		"./assets/image/Button/Domi_style_2_select_hover.png"
	};
}

class STYLE_SELECT_UI
{
public:
	void init();
	int update();   // 回傳點到的按鈕（STYLE_SELECT_BUTTON_TYPE），沒點回傳 -1
	void draw();

private:
	ButtonList buttons;
};

#endif
