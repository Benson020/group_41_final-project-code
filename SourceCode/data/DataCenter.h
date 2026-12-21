// 所有物件都放在 DC 裡

#ifndef DATACENTER_H_INCLUDED
#define DATACENTER_H_INCLUDED

#include <vector>
#include <allegro5/keycodes.h>
#include <allegro5/mouse.h>
#include "../shapes/Point.h"

class Domi;
class DomiBullet;
class Aga;
class AgaBullet;
class AgaSoldier;

// 全遊戲共用的資料：FPS、視窗大小、鍵盤滑鼠狀態，還有所有遊戲物件
class DataCenter
{
public:
	static DataCenter *get_instance() {
		static DataCenter DC;// 只有第一次呼叫會建立，之後回傳同一個。
		return &DC;
	}
	~DataCenter();

public:
	// ---- 視窗 / 畫面 ----
	double FPS;
	int window_width, window_height;
	int game_field_width; //戰鬥區寬度（從視窗左邊開始，右邊是側邊面板）

	// ---- 鍵盤 / 滑鼠 ----
	// 現在這一幀的狀態在 Game::execute() 收到事件時更新
	// prev_ 是上一幀的狀態，在 Game::game_update() 最後更新，用來判斷「剛按下」
	bool key_state[ALLEGRO_KEY_MAX];
	bool prev_key_state[ALLEGRO_KEY_MAX];
	Point mouse;                                    // 滑鼠在視窗裡的位置
	bool mouse_state[ALLEGRO_MOUSE_MAX_EXTRA_AXES];
	bool prev_mouse_state[ALLEGRO_MOUSE_MAX_EXTRA_AXES];

public:
	// ---- 遊戲物件 ----
	Domi *Domi_MC;
	Aga *Aga_ANTAG;
	std::vector<DomiBullet*> DomiBullets;
	std::vector<AgaBullet*> AgaBullets;      // Aga 和嘎家軍的子彈都放這裡
	std::vector<AgaSoldier*> AgaSoldiers;    // 嘎家軍：第二型態 Aga 召喚的小兵

private:
	DataCenter();
};

#endif
