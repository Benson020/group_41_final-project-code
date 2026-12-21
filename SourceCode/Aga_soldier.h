#ifndef AGA_SOLDIER_H_INCLUDED
#define AGA_SOLDIER_H_INCLUDED

#include "Object.h"
#include "shapes/Point.h"
#include <allegro5/bitmap.h>

// 嘎家軍：第二型態 Aga 召喚的小兵，會從 Aga 身上飛到自己的位置，然後一直朝 Domi 開砲
namespace AgaSoldierSetting {
	constexpr char img_path[] = "./assets/image/Aga/Aga_military.png";
	constexpr char bullet_img_path[] = "./assets/image/tower/Canon_Beam.png";

	constexpr double size = 70;            // 小兵的大小：圖片是 70x70，碰撞箱直徑也用這個
	constexpr int HP = 60;                 // Domi 普通子彈 15 傷害，打 4 下死
	constexpr int hurt_frames = 3;         // 被打到後變紅幾幀
	constexpr double enter_sec = 0.6;      // 從 Aga 身上飛到定位要幾秒
	constexpr int fire_freq = 100;         // 每幾幀開一砲
	constexpr double bullet_speed = 250;
	constexpr int bullet_dmg = 10;
	constexpr int bullet_fly_dist = 1200;
}

class AgaSoldier : public Object
{
public:
	// from：出生的位置（Aga 身上），to：要站的位置，spot：站在第幾個站位
	AgaSoldier(const Point &from, const Point &to, int spot);

	void update();
	void draw() override;
	void get_hit(int dmg) { HP -= dmg; hurt_count = AgaSoldierSetting::hurt_frames; }   // 被 Domi 子彈打到時呼叫
	bool died() const { return HP <= 0; }
	int get_spot() const { return spot; }

	int HP = AgaSoldierSetting::HP;
	int hurt_count = 0;    // 被打到後變紅幾幀

private:
	ALLEGRO_BITMAP *bitmap;
	int spot;              // 站位編號，Aga 用來判斷這個位置有沒有人了

	// ---- 進場 ----
	Point from, to;
	int enter_frame = 0;   // 進場過了幾幀
	bool entering = true;  // 還在飛向定位

	// ---- 開砲 ----
	int fire_counter;      // 還剩幾幀開下一砲
	void fire();
};

#endif
