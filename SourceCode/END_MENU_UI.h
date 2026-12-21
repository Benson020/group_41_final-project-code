#ifndef END_MENU_UI_H_INCLUDED
#define END_MENU_UI_H_INCLUDED

#include "BUTTON_LIST.h"

// 結束介面（通關、掛掉都用這個）：兩個按鈕「結束遊戲」「回到主選單」
// 背景由 Game 自己畫，這裡只管按鈕

// 順序 = 按鈕編號，update() 回傳的就是這個
enum class END_MENU_BUTTON_TYPE {
	END_GAME,
	BACK_TO_MENU,
	BUTTON_TYPE_MAX
};

namespace EndMenuSetting {
	constexpr double button_y = 690;    // 按鈕上緣的 y
	constexpr double button_gap = 80;   // 兩個按鈕中間的距離
}

class END_MENU_UI
{
public:
	void init();
	int update();   // 回傳點到的按鈕（END_MENU_BUTTON_TYPE），沒點回傳 -1
	void draw();

private:
	ButtonList buttons;
};

#endif
