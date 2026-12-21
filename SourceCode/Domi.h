#ifndef DOMI_H_INCLUDED
#define DOMI_H_INCLUDED
#include "Object.h"
#include "Domi_bullet.h"
#include "shapes/Point.h"
#include <allegro5/bitmap.h>
#include <array>
#include <string>
#include <deque>

enum class DomiState {
	DOMI_STYLE_1,
	DOMI_STYLE_1_HURT,
	DOMI_STYLE_2,
	DOMI_STYLE_2_HURT,
	DOMI_POLICE,
	DOMI_POLICE_HURT,
	DOMI_ANGRY,          // 生氣（無敵，所以不需要受傷圖）
	DOMISTATE_NUM
};

enum class DomiBulletType {
	ARCANE, ARCHER, CANON, POISON, STORM, DOMIBULLETTYPE_NUM
};

namespace DomiSetting {
	// ---- 圖片 ----
	const std::array<std::string, static_cast<int>(DomiState::DOMISTATE_NUM)> Domi_full_img_path = {
		"./assets/image/Domi/Domi_style_1.png",
		"./assets/image/Domi/Domi_style_1_hurt.png",
		"./assets/image/Domi/Domi_style_2.png",
		"./assets/image/Domi/Domi_style_2_hurt.png",
		"./assets/image/Domi/Domi_police.png",
		"./assets/image/Domi/Domi_police_hurt.png",
		"./assets/image/Domi/Domi_angry.png"
	};
	// 側邊面板的頭像（100x100），順序跟 Domi_full_img_path 一樣
	const std::array<std::string, static_cast<int>(DomiState::DOMISTATE_NUM)> Domi_portrait_img_path = {
		"./assets/image/Domi/portrait/Domi_style_1.png",
		"./assets/image/Domi/portrait/Domi_style_1_hurt.png",
		"./assets/image/Domi/portrait/Domi_style_2.png",
		"./assets/image/Domi/portrait/Domi_style_2_hurt.png",
		"./assets/image/Domi/portrait/Domi_police.png",
		"./assets/image/Domi/portrait/Domi_police_hurt.png",
		"./assets/image/Domi/portrait/Domi_angry.png"
	};
	const std::array<std::string, static_cast<int>(DomiBulletType::DOMIBULLETTYPE_NUM)> Domi_bullet_img_path = {
		"./assets/image/tower/Arcane_Beam.png",
		"./assets/image/tower/Archer_Beam.png",
		"./assets/image/tower/Canon_Beam.png",
		"./assets/image/tower/Poison_Beam.png",
		"./assets/image/tower/Storm_Beam.png"
	};

	// Domi 的大小：圖片都是 60x60，碰撞箱直徑也用這個
	constexpr double draw_size = 60;

	// ---- 基本數值 ----
	constexpr int HP = 1000;
	constexpr double move_step = 5;           // 每幀移動幾個像素
	constexpr double start_y_ratio = 0.77;    // 出生位置 y：視窗高度的幾成（x 在戰鬥區正中間）
	constexpr int hurt_frames = 3;            // 被打到後換成受傷圖幾幀

	// ---- 普通攻擊 ----
	constexpr int normal_attack_freq = 30;   // 平常：每 30 幀射一發
	constexpr int normal_dmg = 15;
	constexpr double bullet_speed = 300;
	constexpr int bullet_fly_dist = 700;

	// ---- 經驗值 ----
	constexpr int exp_max = 100;       // 上限
	constexpr int exp_per_hit = 3;     // 打中 Boss 一次 +3

	// ---- 技能 Domi_police（I 鍵）----
	constexpr int police_cost = 50;          // 消耗經驗值
	constexpr int police_attack_freq = 12;   // 技能中：每 12 幀射一發
	constexpr int police_dmg = 30;
	constexpr double police_duration_sec = 5.0;
	constexpr double police_cooldown_sec = 8.0;
	constexpr char police_sound_path[] = "./assets/sound/bibobibobibo.wav";   // 警笛（4.3 秒，比技能短，播一次就好）

	// ---- 技能 Domi_sprint（SPACE 鍵，閃現）----
	constexpr double sprint_dist = 180;          // 閃多遠（像素）
	constexpr double sprint_cooldown_sec = 3.0;  // 冷卻
	constexpr int trail_num = 5;                 // 路徑上放幾個殘影
	constexpr int trail_fade_frames = 15;        // 殘影幾幀後消失（15 幀 = 0.25 秒）

	// ---- 技能 Domi_angry（O 鍵，生氣）----
	constexpr int angry_cost = 60;               // 消耗經驗值
	constexpr double angry_duration_sec = 5.0;   // 持續 5 秒，期間無敵
	constexpr double angry_cooldown_sec = 12.0;  // 冷卻
	constexpr int angry_ring_num = 16;           // 一圈幾顆子彈
	constexpr int angry_ring_freq = 15;          // 每幾幀射一圈（5 秒共 20 圈）
	constexpr int angry_dmg = 10;
	constexpr double angry_bullet_speed = 350;
	constexpr int angry_fly_dist = 800;
	constexpr double angry_spin_step = 0.15;     // 每圈整體轉多少弧度（約 8.6 度），疊起來像漩渦
	constexpr char angry_bullet_img_path[] = "./assets/image/tower/Storm_Beam.png";
	constexpr char angry_sound_path[] = "./assets/sound/Domi_angry_sound.wav";   // 2.8 秒，比技能短，播一次就好
}

class Domi : public Object {
	public:
		// 用 default constructor
		void init();
		void update();
		void draw() override;
		bool Domi_died() const;

		void get_hit(int dmg);                                        // 被 Aga 子彈打到時呼叫
		void gain_exp();                                              // 打中 Boss / 小兵時呼叫

		// 給 OperationCenter / 面板看的狀態
		bool invincible() const { return angry_timer > 0; }           // 無敵中：Aga 子彈打不到
		bool police_active() const { return police_timer > 0; }       // 技能中嗎
		int police_cd_left() const { return police_cd; }              // 冷卻剩幾幀
		int sprint_cd_left() const { return sprint_cd; }
		bool angry_active() const { return angry_timer > 0; }
		int angry_cd_left() const { return angry_cd; }

		int HP = DomiSetting::HP;
		int max_HP = 0;     // 滿血，畫血條用
		int EXP = 0;        // 經驗值

		int hurt_count = 0; // 用來做被打到變紅的效果。減完hurt_count後會重置。
		DomiState state = DomiState::DOMI_STYLE_1;
		ALLEGRO_BITMAP *bitmap;// 多米角色圖

	private:
		// ---- 移動 ----
		void move();

		// ---- 普通攻擊 ----
		DomiBulletType BulletType = DomiBulletType::POISON; //現在子彈種類
		int attack_freq;                            // 子彈冷卻時間
		int counter;                                // 子彈冷卻剩餘時間
		int bullet_dmg = DomiSetting::normal_dmg;   // 現在的子彈傷害
		void attack();

		// ---- 受傷 ----
		void update_hurt();

		// ---- 換造型的技能共用 ----
		DomiState base_style = DomiState::DOMI_STYLE_1;   // 技能結束後要變回哪個造型
		void save_base_style();                           // 記住原本的造型，技能結束後變回來
		void change_state(DomiState s);                   // 換狀態 + 換圖

		// ---- 技能 Domi_police ----
		int police_timer = 0;   // 技能還剩幾幀（0 = 沒在用）
		int police_cd = 0;      // 冷卻還剩幾幀（0 = 可以用）
		void update_police();
		void start_police();
		void end_police();

		// ---- 技能 Domi_sprint（閃現）----
		int sprint_cd = 0;                      // 冷卻還剩幾幀
		double face_dx = 0, face_dy = -1;       // 最後一次移動的方向（沒按方向鍵時往這裡閃）
		std::deque<Point> trail;                // 殘影位置，trail.front() 是起點
		int trail_timer = 0;                    // 殘影還剩幾幀消失
		void update_sprint();
		void flash();

		// ---- 技能 Domi_angry（生氣）----
		int angry_timer = 0;            // 技能還剩幾幀（0 = 沒在用）
		int angry_cd = 0;               // 冷卻還剩幾幀
		int angry_ring_counter = 0;     // 還剩幾幀射下一圈
		double angry_spin = 0;          // 每圈轉一點角度，子彈才不會每圈都在同一條線上
		void update_angry();
		void start_angry();
		void end_angry();
		void fire_ring();
};

#endif
