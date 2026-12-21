#include "Aga_soldier.h"
#include "Aga_bullet.h"
#include "Domi.h"
#include "data/DataCenter.h"
#include "data/ImageCenter.h"
#include "shapes/Circle.h"
#include <allegro5/allegro.h>
#include <cstdlib>

using namespace AgaSoldierSetting;

AgaSoldier::AgaSoldier(const Point &from, const Point &to, int spot)
	: spot(spot), from(from), to(to) {
	bitmap = ImageCenter::get_instance()->get(img_path);

	// 碰撞箱：從出生點開始，半徑是畫面大小的一半
	shape.reset(new Circle{from.x, from.y, size / 2});

	// 第一砲的時間打散，不然所有小兵會同一幀一起開砲
	fire_counter = fire_freq / 2 + rand() % fire_freq;
}

// 由 OC.cpp 的 _update_AgaSoldier() 呼叫
void AgaSoldier::update() {
	DataCenter *DC = DataCenter::get_instance();

	if(hurt_count > 0) hurt_count--;

	// ---- 進場：從 Aga 身上飛到定位（緩入緩出，跟 Aga 的移動表一樣）----
	if(entering) {
		enter_frame++;
		double t = enter_frame / (enter_sec * DC->FPS);
		if(t >= 1) {
			t = 1;
			entering = false;
		}
		double s = t * t * (3 - 2 * t);
		shape->update_center_x(from.x + (to.x - from.x) * s);
		shape->update_center_y(from.y + (to.y - from.y) * s);
		return;   // 還在飛的時候不開砲
	}

	// ---- 開砲 ----
	if(fire_counter > 0) fire_counter--;
	else {
		fire();
		fire_counter = fire_freq;
	}
}

// 朝 Domi 現在的位置射一發 Canon_Beam
// 子彈放進 AgaBullets，所以打到 Domi 的判定直接沿用 Aga 子彈的
void AgaSoldier::fire() {
	DataCenter *DC = DataCenter::get_instance();
	Point p(shape->center_x(), shape->center_y());
	Point target(DC->Domi_MC->shape->center_x(), DC->Domi_MC->shape->center_y());
	DC->AgaBullets.emplace_back(new AgaBullet(
		p, target, bullet_img_path, bullet_speed, bullet_dmg, bullet_fly_dist));
}

void AgaSoldier::draw() {
	// 從中心往左上退半張圖
	double x = shape->center_x() - al_get_bitmap_width(bitmap) / 2.;
	double y = shape->center_y() - al_get_bitmap_height(bitmap) / 2.;

	// 被打到時染紅：tint 的綠、藍調低，只剩紅色
	ALLEGRO_COLOR tint = (hurt_count > 0) ? al_map_rgb(255, 90, 90) : al_map_rgb(255, 255, 255);
	al_draw_tinted_bitmap(bitmap, tint, x, y, 0);
}
