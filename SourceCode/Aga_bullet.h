#ifndef AGA_BULLET_H_INCLUDED
#define AGA_BULLET_H_INCLUDED

#include "Object.h"
#include "shapes/Point.h"
#include <allegro5/bitmap.h>
#include <string>

// Aga 和嘎家軍射出的子彈（都放在 DC->AgaBullets）
// 傳入：起點、方向（目標 / 角度）、子彈圖片、速度、傷害、最長飛行距離額度
class AgaBullet : public Object
{
public:
	// 往目標直飛（嘎家軍用）
	AgaBullet(const Point &p, const Point &target, const std::string &path, double v, int dmg, int fly_dist);

	// 往指定角度直線飛（angle 是弧度，0 = 往右，π/2 = 往下）
	AgaBullet(const Point &p, double angle, const std::string &path, double v, int dmg, int fly_dist);

	// 曲線飛到 target
	AgaBullet(const Point &p, const Point &target, double angle, const std::string &path, double v, int dmg, int fly_dist);

	void update();
	void draw();
	const double &get_fly_dist() const { return fly_dist; }
	const int &get_dmg() const { return dmg; }

private:
	void setup(const Point &p, const std::string &path, int dmg, int fly_dist);   // 三個 constructor 共用的部分

	double vx;               // x 方向速度
	double vy;               // y 方向速度
	double fly_dist;         // 飛行最遠距離的額度，會在 update() 一直 -=movement(每偵移動距離)，歸零就刪除
	int dmg;                 // 打到時的傷害
	ALLEGRO_BITMAP *bitmap;

	//曲線彈
	bool curving = false;   // 是否還在曲線階段
	Point P0, P1, P2;       // 起點、控制點、終點
	double t = 0;           // 曲線走到哪裡（0 ~ 1）
	double dt = 0;          // 每幀 t 增加多少
	double speed = 0;       // 記住速度，曲線結束後轉直線要用
};

#endif
