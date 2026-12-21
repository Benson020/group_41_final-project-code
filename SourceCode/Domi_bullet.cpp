#include "Domi_bullet.h"
#include "data/DataCenter.h"
#include "data/ImageCenter.h"
#include "shapes/Circle.h"
#include <allegro5/bitmap_draw.h>
#include <algorithm>
#include <cmath>

// .h寫宣告，.cpp 寫定義。

// 從 Domi.cpp 的 attack()（往上）和 fire_ring()（四面八方）呼叫
DomiBullet::DomiBullet(const Point &p, double angle, const std::string &path, double v, int dmg, int fly_dist) {
	this->dmg = dmg;
	this->fly_dist = fly_dist;
	bitmap = ImageCenter::get_instance()->get(path);
	double r = std::min(al_get_bitmap_width(bitmap), al_get_bitmap_height(bitmap)) * 0.8;
	shape.reset(new Circle{p.x, p.y, r}); //子彈碰撞箱，shape這個變數被宣告在Object裡
	vx = v * cos(angle);   // 速度拆成 x 分量
	vy = v * sin(angle);   // 速度拆成 y 分量
}

// 由 OC.cpp 的 _update_DomiBullet() 呼叫
// 更新 bullet 移動（要不要刪除由 OC 判斷 fly_dist）
void DomiBullet::update() {
	if(fly_dist == 0) return;
	DataCenter *DC = DataCenter::get_instance();
	//dx, dy是每偵在x,y方向的移動距離
	double dx = vx / DC->FPS;
	double dy = vy / DC->FPS;
	//movement = 每偵移動距離
	double movement = Point::dist(Point{dx, dy}, Point{0, 0});
	if(fly_dist > movement) {
		shape->update_center_x(shape->center_x() + dx);
		shape->update_center_y(shape->center_y() + dy);
		fly_dist -= movement;
	} else {
		shape->update_center_x(shape->center_x() + dx * fly_dist / movement);
		shape->update_center_y(shape->center_y() + dy * fly_dist / movement);
		fly_dist = 0;
	}
}

void DomiBullet::draw() {
	al_draw_bitmap(
		bitmap,
		shape->center_x() - al_get_bitmap_width(bitmap) / 2,
		shape->center_y() - al_get_bitmap_height(bitmap) / 2, 0);
}
