#include "BUTTON_LIST.h"
#include "data/DataCenter.h"
#include "data/ImageCenter.h"
#include "shapes/Rectangle.h"
#include <allegro5/allegro.h>

void ButtonList::add(const std::string &img_path, const std::string &hover_img_path, const Point &top_left) {
	ImageCenter *IC = ImageCenter::get_instance();
	buttons.push_back({IC->get(img_path), IC->get(hover_img_path), top_left});
}

// 每幀呼叫：先找滑鼠停在哪個按鈕上，再看有沒有點下去
int ButtonList::update() {
	DataCenter *DC = DataCenter::get_instance();
	const Point &mouse = DC->mouse;

	// 找滑鼠停在哪個按鈕上
	on_item = -1;
	for(size_t i = 0; i < buttons.size(); ++i) {
		const Button &b = buttons[i];
		int w = al_get_bitmap_width(b.bitmap);
		int h = al_get_bitmap_height(b.bitmap);
		if(mouse.overlap(Rectangle{b.p.x, b.p.y, b.p.x + w, b.p.y + h})) {
			on_item = static_cast<int>(i);
			break;
		}
	}

	// 剛按下左鍵，而且在按鈕上
	if(on_item != -1 && DC->mouse_state[1] && !DC->prev_mouse_state[1])
		return on_item;

	return -1;
}

// 滑鼠停著的那個畫 hover 圖，其他畫一般圖
void ButtonList::draw() {
	for(size_t i = 0; i < buttons.size(); ++i) {
		const Button &b = buttons[i];
		if(on_item == static_cast<int>(i)) al_draw_bitmap(b.hover_bitmap, b.p.x, b.p.y, 0);
		else al_draw_bitmap(b.bitmap, b.p.x, b.p.y, 0);
	}
}
