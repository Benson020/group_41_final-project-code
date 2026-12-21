#ifndef BOSS_BAR_H_INCLUDED
#define BOSS_BAR_H_INCLUDED

#include <allegro5/bitmap.h>
#include <string>

namespace BossBarSetting {
	constexpr char frame_img_path[] = "./assets/image/UI/boss_bar_frame.png";
	constexpr char fill_img_path[]  = "./assets/image/UI/boss_bar_fill.png";
	constexpr char trail_img_path[] = "./assets/image/UI/boss_bar_trail.png";
	constexpr int trail_delay = 40;          // 被打之後，殘影停住幾幀才開始縮
	constexpr double trail_speed = 4;        // 殘影每幀縮掉多少 HP
	constexpr double bottom_margin = 60;     // 外框離畫面底部多遠
}

class BossBar
{
public:
	void init(int start_HP);
	void update(int HP, int max_HP);       // 每幀呼叫：處理殘影
	void draw(const std::string &name);    // 畫血條和名字

private:
	ALLEGRO_BITMAP *frame;
	ALLEGRO_BITMAP *fill;
	ALLEGRO_BITMAP *trail;

	int HP = 0;            // 現在的血量
	int max_HP = 1;        // 滿血（不能是 0，會拿來當除數）
	int last_HP = 0;       // 上一幀的血量，用來判斷「剛被打」
	double trail_HP = 0;   // 殘影目前停在多少血
	int delay = 0;         // 殘影還要停幾幀
};

#endif