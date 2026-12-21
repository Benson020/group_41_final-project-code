#ifndef DOMI_BULLET_H_INCLUDED
#define DOMI_BULLET_H_INCLUDED

#include "Object.h"
#include "shapes/Point.h"
#include <allegro5/bitmap.h>
#include <string>

// Domi 射出的子彈（放在 DC->DomiBullets）
// 傳入：起點、角度、子彈圖片、速度、傷害、最長飛行距離額度
class DomiBullet : public Object
{
public:
	// 往指定角度直線飛（angle 是弧度，0 = 往右，π/2 = 往下，-π/2 = 往上）
	DomiBullet(const Point &p, double angle, const std::string &path, double v, int dmg, int fly_dist);

	void update();
	void draw();
	const double &get_fly_dist() const { return fly_dist; }
	const int &get_dmg() const { return dmg; }

private:
	double vx;               // x 方向速度
	double vy;               // y 方向速度
	double fly_dist;         // 飛行最遠距離的額度，會在 update() 一直 -=movement(每偵移動距離)，歸零就刪除
	int dmg;                 // 打到時的傷害
	ALLEGRO_BITMAP *bitmap;
};

#endif
