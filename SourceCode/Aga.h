#ifndef AGA_H_INCLUDED
#define AGA_H_INCLUDED
#include "Object.h"
#include "shapes/Point.h"
#include <allegro5/bitmap.h>
#include <array>
#include <string>
#include <vector>

enum class AgaState {
	DEFAULT_AGA,
	DEFAULT_AGA_HURT,
	AGA_CRAZY,
	AGA_CRAZY_HURT,
	AGASTATE_NUM
};

enum class AgaSkill {
	FAN,       // 扇形：瞄準 Domi，一次射一排
	SPIRAL,    // 曲線：各角度齊發，沿弧線落在 Domi 剛剛的位置
	RANDOM8,   // 隨機：n 顆子彈各自往隨機角度
	SUMMON     // 召喚嘎家軍：空著的站位補上小兵
};

//出招表一列
struct SkillEvent {
	double start_sec;     // 第幾秒開始
	AgaSkill skill;       // 哪一招
	double duration_sec;  // 持續幾秒
	int interval;         // 持續期間每幾幀射一次（60 幀 = 1 秒），不能是 0
};

//移動表一列
struct MoveEvent {
	double start_sec;      // 第幾秒開始移動
	double x_ratio;        // 目的地 x：戰鬥區寬度的幾成（0 = 最左，1 = 最右）
	double y_ratio;        // 目的地 y：視窗高度的幾成（0 = 最上，1 = 最下）
	double duration_sec;   // 花幾秒移過去（0 = 瞬移）
};

namespace AgaSetting {
	// ---- 圖片 / 音效 ----
	const std::array<std::string, static_cast<int>(AgaState::AGASTATE_NUM)> Aga_full_img_path = {
		"./assets/image/Aga/Aga.png",
		"./assets/image/Aga/Aga_hurt.png",
		"./assets/image/Aga/Aga_crazy.png",
		"./assets/image/Aga/Aga_crazy_hurt.png"
	};
	constexpr char bullet_img_path[] = "./assets/image/tower/Arcane_Beam.png";
	constexpr char attack_sound_path[] = "./assets/sound/Arrow.wav";

	// ---- 基本數值 ----
	constexpr int HP = 1200;               // 第一型態的血量
	constexpr double start_y_ratio = 1 / 6.0;   // 出生位置 y：視窗高度的幾成（x 在戰鬥區正中間）
	constexpr int hurt_frames = 3;         // 被打到後換成受傷圖幾幀

	// ---- 子彈數值 ----
	constexpr double bullet_speed = 400;        // 直線彈
	constexpr int bullet_dmg = 10;
	constexpr double curve_bullet_speed = 350;  // 曲線彈
	constexpr int curve_bullet_dmg = 25;
	constexpr int bullet_fly_dist = 1200;

	// ---- 招式參數 ----
	constexpr int fan_num = 5;            // 扇形：幾顆
	constexpr double fan_spread_deg = 15; //        每顆間隔幾度
	constexpr int spiral_num = 6;         // 曲線：幾顆
	constexpr double spiral_spread_deg = 45;
	constexpr int random_num = 25;        // 隨機：幾顆

	// ================= 第一型態 =================

	//出招表：要照開始時間排好，跑完一輪會從頭再來
	const std::vector<SkillEvent> timeline = {
		//開始秒數, 招式, 持續秒數, 每幾幀射一次
		{  1.0, AgaSkill::FAN,     8.0, 30 },
		{  9.0, AgaSkill::SPIRAL, 10.0, 40 },
		{ 20.0, AgaSkill::RANDOM8, 8.0, 20 },
	};
	constexpr double timeline_length_sec = 29.0;  //一輪總長幾秒

	// ================= 第二型態（crazy）=================

	constexpr int crazy_HP = 1000;   // 第二型態的血量

	const std::vector<SkillEvent> crazy_timeline = {
		//開始秒數, 招式, 持續秒數, 每幾幀射一次
		{  0.0, AgaSkill::SUMMON,  0.1, 60 },   // 召喚一次（0.1 秒內只會觸發第 0 幀那一次）
		{  0.5, AgaSkill::FAN,     5.0, 15 },
		{  6.0, AgaSkill::SPIRAL,  6.0, 25 },
		{ 12.3, AgaSkill::SUMMON,  0.1, 60 },   // 補兵：被打死的站位再補上
		{ 13.0, AgaSkill::RANDOM8, 6.0, 10 },
	};
	constexpr double crazy_timeline_length_sec = 20.0;

	//第二型態移動表：跟 crazy_timeline 共用同一個時鐘，一輪 20 秒
	const std::vector<MoveEvent> crazy_moves = {
		//開始秒數, 目的地x, 目的地y, 花幾秒
		{  0.0, 0.50, 0.15, 0.5 },   // 回到上方中間
		{  2.5, 0.25, 0.20, 1.0 },   // 邊射扇形邊往左
		{  4.0, 0.75, 0.20, 1.5 },   // 掃到右邊
		{  6.0, 0.50, 0.15, 1.0 },   // 回中間放曲線彈
		{ 13.0, 0.50, 0.40, 1.5 },   // 壓到場中間放隨機彈
		{ 18.0, 0.50, 0.15, 1.5 },   // 退回上方，準備下一輪
	};

	//嘎家軍站位：螢幕周邊，用比例表示（x 是戰鬥區寬度的幾成，y 是視窗高度的幾成）
	const std::vector<Point> soldier_spots = {
		Point(0.08, 0.10),   // 左上角
		Point(0.92, 0.10),   // 右上角
		Point(0.05, 0.45),   // 左邊中間
		Point(0.95, 0.45),   // 右邊中間
	};
}

class Aga : public Object {
	public:
		void init();
		void update();
		void draw() override;
		bool Aga_died() const;
		void get_hit(int dmg);   // 被 Domi 子彈打到時呼叫
		void enter_crazy();      // 變身成第二型態

		int phase = 1;        // 1 = 第一型態，2 = crazy
		int HP = AgaSetting::HP;
		int max_HP = 0;       // 這個型態的滿血
		int hurt_count = 0;
		AgaState state = AgaState::DEFAULT_AGA;
		ALLEGRO_BITMAP *bitmap;

	private:
		void change_state(AgaState s);   // 換狀態 + 換圖
		void update_hurt();

		// ---- 出招表 ----
		int frame = 0;              // 這一輪開始後過了幾幀
		size_t next_event = 0;      // 下一招是 timeline 的第幾個
		bool skill_active = false;  // 現在有沒有在出招
		SkillEvent current{};       // 現在這一招
		int skill_frame = 0;        // 這一招開始後過了幾幀
		void run_timeline();
		void use_skill(AgaSkill skill);

		// ---- 移動表 ----
		size_t next_move = 0;       // 下一個移動是 crazy_moves 的第幾個
		bool moving = false;        // 現在有沒有在移動
		MoveEvent cur_move{};       // 現在這一段移動
		int move_frame = 0;         // 這一段移動開始後過了幾幀
		double move_from_x = 0, move_from_y = 0;   // 這一段移動的起點
		void run_move_timeline();

		// ---- 發射工具 ----
		void shoot(double angle);
		void shoot_curve(double angle, const Point &target);
		double angle_to_Domi();

		// ---- 招式 ----
		void fire_fan(int n, double spread_deg);
		void fire_spiral(int n, double spread_deg);
		void fire_random(int n);
		void summon_soldiers();
};

#endif
