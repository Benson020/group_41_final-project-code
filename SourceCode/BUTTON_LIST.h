#ifndef BUTTON_LIST_H_INCLUDED
#define BUTTON_LIST_H_INCLUDED

#include <allegro5/bitmap.h>
#include <vector>
#include <string>
#include "shapes/Point.h"

// 一組可以 hover、點擊的圖片按鈕（主選單、造型選擇、結束介面共用）
// 滑鼠停在按鈕上 → 畫 hover 圖；在按鈕上按下左鍵 → update() 回傳那個按鈕的編號
class ButtonList
{
public:
	// 加一個按鈕：一般圖、hover 圖、左上角位置。編號就是加入的順序（0, 1, 2...）
	void add(const std::string &img_path, const std::string &hover_img_path, const Point &top_left);

	int update();   // 回傳剛點到的按鈕編號，沒點回傳 -1
	void draw();

private:
	struct Button {
		ALLEGRO_BITMAP *bitmap;
		ALLEGRO_BITMAP *hover_bitmap;
		Point p;                       // 左上角
	};
	std::vector<Button> buttons;
	int on_item = -1;                  // 滑鼠停在哪個按鈕上（-1 = 沒有）
};

#endif
