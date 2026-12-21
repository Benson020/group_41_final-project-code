#include "Aga_bullet.h"
#include "data/DataCenter.h"
#include "data/ImageCenter.h"
#include "shapes/Circle.h"
#include <allegro5/bitmap_draw.h>
#include <algorithm>
#include <cmath>

// .h寫宣告，.cpp 寫定義。

// 三個 constructor 共用：數值、圖片、碰撞箱
void AgaBullet::setup(const Point &p, const std::string &path, int dmg, int fly_dist) {
	this->dmg = dmg;
	this->fly_dist = fly_dist;
	bitmap = ImageCenter::get_instance()->get(path);
	double r = std::min(al_get_bitmap_width(bitmap), al_get_bitmap_height(bitmap)) * 0.8;
	shape.reset(new Circle{p.x, p.y, r}); //子彈碰撞箱，shape這個變數被宣告在Object裡
}

// 往 target 直飛：速度方向 = 起點指向目標
AgaBullet::AgaBullet(const Point &p, const Point &target, const std::string &path, double v, int dmg, int fly_dist) {
	setup(p, path, dmg, fly_dist);
	double d = Point::dist(p, target);
	vx = (target.x - p.x) * v / d;
	vy = (target.y - p.y) * v / d;
}

// 直線彈：往 angle 方向飛
AgaBullet::AgaBullet(const Point &p, double angle, const std::string &path, double v, int dmg, int fly_dist) {
	setup(p, path, dmg, fly_dist);
	vx = v * cos(angle);   // 速度拆成 x 分量
	vy = v * sin(angle);   // 速度拆成 y 分量
}

// 曲線彈：先往 angle 方向飛出，沿弧線落在 target，之後繼續直線飛
AgaBullet::AgaBullet(const Point &p, const Point &target, double angle, const std::string &path, double v, int dmg, int fly_dist) {
	setup(p, path, dmg, fly_dist);
	DataCenter *DC = DataCenter::get_instance();
	speed = v;
	vx = v * cos(angle);
	vy = v * sin(angle);

	double L = Point::dist(p, target) * 0.5;                    // 控制點離起點多遠
	P0 = p;
	P1 = Point(p.x + L * cos(angle), p.y + L * sin(angle));     // 沿發射角度走 L
	P2 = target;
	double path_len = Point::dist(P0, P1) + Point::dist(P1, P2); // 估計曲線長度
	if(path_len < 1) return;          // 目標就在腳下，就不走曲線，直接直線飛
	dt = v / DC->FPS / path_len;      // 讓子彈的速度大約等於 v
	curving = true;
}

// 由 OC.cpp 的 _update_AgaBullet() 呼叫
// 子彈飛出去後，每幀位置怎麼變（要不要刪除由 OC 判斷 fly_dist）
void AgaBullet::update() {
	if(fly_dist == 0) return;

	//若為曲線彈
	if(curving) {
		t += dt;

		if(t >= 1) {  // 到達目標點
			t = 1;
			curving = false;
			double len = Point::dist(P1, P2);
			if(len > 0) {     // 改成沿著 P1→P2 的方向繼續直線飛
				vx = (P2.x - P1.x) * speed / len;
				vy = (P2.y - P1.y) * speed / len;
			}
		}

		// 二次貝茲曲線：位置 = (1-t)²·P0 + 2(1-t)t·P1 + t²·P2
		double a = (1 - t) * (1 - t);
		double b = 2 * (1 - t) * t;
		double c = t * t;
		shape->update_center_x(a * P0.x + b * P1.x + c * P2.x);
		shape->update_center_y(a * P0.y + b * P1.y + c * P2.y);
		return;  // 曲線階段不跑下面的直線邏輯
	}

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

void AgaBullet::draw() {
	al_draw_bitmap(
		bitmap,
		shape->center_x() - al_get_bitmap_width(bitmap) / 2,
		shape->center_y() - al_get_bitmap_height(bitmap) / 2, 0);
}
