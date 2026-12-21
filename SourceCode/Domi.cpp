#include "Domi.h"
#include "Domi_bullet.h"
#include "data/DataCenter.h"// 存放全遊戲共用資料的管理員
#include "data/ImageCenter.h"
#include "data/SoundCenter.h"
#include "shapes/Circle.h"
#include <allegro5/keycodes.h>
#include <allegro5/allegro_primitives.h>
#include <algorithm>
#include <cmath>

// ================= 初始化 / 每幀更新 =================

// 在Game.cpp 初始化
void Domi::init() {
	DataCenter *DC = DataCenter::get_instance();
	ImageCenter *IC = ImageCenter::get_instance();

	bitmap = IC->get(DomiSetting::Domi_full_img_path[static_cast<int>(state)]);

	// 碰撞箱初始實體位置
	shape.reset(new Circle{
		DC->game_field_width / 2.0, DC->window_height * DomiSetting::start_y_ratio,
		DomiSetting::draw_size / 2.0
	});

	max_HP = HP;
	counter = 0;                                // 子彈冷卻剩餘時間初始設為0
	attack_freq = DomiSetting::normal_attack_freq;
}

// 在 OC.cpp 呼叫
void Domi::update() {
	move();
	update_sprint();
	update_police();
	update_angry();

	// 發射子彈冷卻時間 and 發射子彈
	if(counter) counter--;//冷卻時間還剩，則減少
	else attack();

	update_hurt();
}

bool Domi::Domi_died() const {
	return HP <= 0;
}

// ================= 移動 =================

// WASD 移動，不能走出戰鬥區
void Domi::move() {
	DataCenter *DC = DataCenter::get_instance();

	double dx = 0, dy = 0;
	if(DC->key_state[ALLEGRO_KEY_W]) dy -= 1;
	if(DC->key_state[ALLEGRO_KEY_S]) dy += 1;
	if(DC->key_state[ALLEGRO_KEY_A]) dx -= 1;
	if(DC->key_state[ALLEGRO_KEY_D]) dx += 1;

	//斜走時修正，總距離還是 move_step
	if(dx != 0 && dy != 0) {
		dx *= 0.7071;   // 1/√2 ≈ 0.7071
		dy *= 0.7071;
	}

	// 有在移動就記住面向，沒按方向鍵時閃現會往這裡閃
	if(dx != 0 || dy != 0) {
		face_dx = dx;
		face_dy = dy;
	}

	double x_dif = dx * DomiSetting::move_step;
	double y_dif = dy * DomiSetting::move_step;

	if(shape->center_x() + x_dif <= 0 || shape->center_x() + x_dif >= DC->game_field_width)
		x_dif = 0;
	if(shape->center_y() + y_dif <= 0 || shape->center_y() + y_dif >= DC->window_height)
		y_dif = 0;

	shape->update_center_x(shape->center_x() + x_dif);
	shape->update_center_y(shape->center_y() + y_dif);
}

// ================= 普通攻擊 =================

// 射出子彈，創造新子彈，直直往上飛（-π/2 = 往上）
void Domi::attack() {
	DataCenter *DC = DataCenter::get_instance();
	const Point p(shape->center_x(), shape->center_y());

	DC->DomiBullets.emplace_back(new DomiBullet(
		p, -ALLEGRO_PI / 2, DomiSetting::Domi_bullet_img_path[static_cast<int>(BulletType)],
		DomiSetting::bullet_speed, bullet_dmg, DomiSetting::bullet_fly_dist));//emplace_back是直接從vector尾端放入，不須複製...等多餘動作
	counter = attack_freq;//攻擊冷卻時間
}

// ================= 受傷 / 經驗值 =================

// 被 Aga 子彈打到時（OC 呼叫）：扣血、換成受傷圖
void Domi::get_hit(int dmg) {
	HP -= dmg;
	hurt_count = DomiSetting::hurt_frames;

	if(state == DomiState::DOMI_STYLE_1) change_state(DomiState::DOMI_STYLE_1_HURT);
	else if(state == DomiState::DOMI_STYLE_2) change_state(DomiState::DOMI_STYLE_2_HURT);
	else if(state == DomiState::DOMI_POLICE) change_state(DomiState::DOMI_POLICE_HURT);
}

// 受到傷害效果冷卻時間，時間到變回原本的圖
void Domi::update_hurt() {
	if(hurt_count > 0) {
		hurt_count--;
		return;
	}

	if(state == DomiState::DOMI_STYLE_1_HURT) change_state(DomiState::DOMI_STYLE_1);
	else if(state == DomiState::DOMI_STYLE_2_HURT) change_state(DomiState::DOMI_STYLE_2);
	else if(state == DomiState::DOMI_POLICE_HURT) change_state(DomiState::DOMI_POLICE);
}

// 打中 Boss / 小兵時呼叫：技能中不加，最多加到上限
void Domi::gain_exp() {
	if(police_timer > 0 || angry_timer > 0) return;
	EXP += DomiSetting::exp_per_hit;
	if(EXP > DomiSetting::exp_max) EXP = DomiSetting::exp_max;
}

// ================= 換造型的技能共用 =================

// 換狀態，順便換成那個狀態的圖
void Domi::change_state(DomiState s) {
	state = s;
	bitmap = ImageCenter::get_instance()->get(DomiSetting::Domi_full_img_path[static_cast<int>(state)]);
}

// 記住原本的造型（受傷中也算進去），police 和 angry 都會用到
void Domi::save_base_style() {
	if(state == DomiState::DOMI_STYLE_2 || state == DomiState::DOMI_STYLE_2_HURT)
		base_style = DomiState::DOMI_STYLE_2;
	else
		base_style = DomiState::DOMI_STYLE_1;
}

// ================= 技能 Domi_police（I 鍵）=================

void Domi::update_police() {
	DataCenter *DC = DataCenter::get_instance();

	if(police_cd > 0) police_cd--;                      // 冷卻倒數

	// 剛按下 I，而且沒在用技能、也不在冷卻中 → 發動（生氣中不能用，兩個都會換造型）
	if(DC->key_state[ALLEGRO_KEY_I] && !DC->prev_key_state[ALLEGRO_KEY_I]
	   && police_timer == 0 && police_cd == 0 && angry_timer == 0 && EXP >= DomiSetting::police_cost) {
		start_police();
	}

	// 技能時間倒數，歸零就結束
	if(police_timer > 0) {
		police_timer--;
		if(police_timer == 0) end_police();
	}
}

// 發動技能：換圖、扣經驗值、強化攻擊
void Domi::start_police() {
	DataCenter *DC = DataCenter::get_instance();

	save_base_style();
	EXP -= DomiSetting::police_cost;
	change_state(DomiState::DOMI_POLICE);

	// 強化
	attack_freq = DomiSetting::police_attack_freq;
	bullet_dmg = DomiSetting::police_dmg;
	BulletType = DomiBulletType::ARCHER;
	if(counter > attack_freq) counter = attack_freq;   // 不用等舊的冷卻跑完

	police_timer = DomiSetting::police_duration_sec * DC->FPS;   // 5 秒 = 300 幀

	// 警笛：播一次，播完 SoundCenter 會自動清掉
	SoundCenter::get_instance()->play(DomiSetting::police_sound_path, ALLEGRO_PLAYMODE_ONCE);
}

// 技能結束：變回原本的造型，數值改回來，開始冷卻
void Domi::end_police() {
	DataCenter *DC = DataCenter::get_instance();

	change_state(base_style);

	attack_freq = DomiSetting::normal_attack_freq;
	bullet_dmg = DomiSetting::normal_dmg;
	BulletType = DomiBulletType::POISON;

	police_cd = DomiSetting::police_cooldown_sec * DC->FPS;
}

// ================= 技能 Domi_sprint（SPACE 鍵，閃現）=================

void Domi::update_sprint() {
	DataCenter *DC = DataCenter::get_instance();

	if(sprint_cd > 0) sprint_cd--;

	// 殘影倒數，時間到就清掉
	if(trail_timer > 0) trail_timer--;
	else trail.clear();

	// 剛按下空白鍵，而且不在冷卻中 → 閃現
	if(DC->key_state[ALLEGRO_KEY_SPACE] && !DC->prev_key_state[ALLEGRO_KEY_SPACE] && sprint_cd == 0) {
		flash();
	}
}

// 閃現：這一幀直接瞬移到面向的前方
void Domi::flash() {
	DataCenter *DC = DataCenter::get_instance();

	double sx = shape->center_x(), sy = shape->center_y();   // 起點
	double half = DomiSetting::draw_size / 2.0;               // 半個 Domi 寬，不讓 Domi 有一半在畫面外

	// 終點 = 起點 + 方向 × 距離，再夾在戰鬥區裡面
	double tx = std::clamp(sx + face_dx * DomiSetting::sprint_dist, half, DC->game_field_width - half);
	double ty = std::clamp(sy + face_dy * DomiSetting::sprint_dist, half, DC->window_height - half);

	// 殘影：在起點和終點之間平均放 trail_num 個
	trail.clear();
	for(int i = 0; i < DomiSetting::trail_num; i++) {
		double t = static_cast<double>(i) / DomiSetting::trail_num;   // 0, 0.2, 0.4, 0.6, 0.8
		trail.push_back(Point(sx + (tx - sx) * t, sy + (ty - sy) * t));
	}
	trail_timer = DomiSetting::trail_fade_frames;

	// 瞬移
	shape->update_center_x(tx);
	shape->update_center_y(ty);

	sprint_cd = DomiSetting::sprint_cooldown_sec * DC->FPS;
}

// ================= 技能 Domi_angry（O 鍵，生氣）=================

void Domi::update_angry() {
	DataCenter *DC = DataCenter::get_instance();

	if(angry_cd > 0) angry_cd--;

	// 剛按下 O，沒在生氣、不在冷卻、沒在用 police、經驗值夠 → 發動
	if(DC->key_state[ALLEGRO_KEY_O] && !DC->prev_key_state[ALLEGRO_KEY_O]
	   && angry_timer == 0 && angry_cd == 0 && police_timer == 0 && EXP >= DomiSetting::angry_cost) {
		start_angry();
	}

	// 生氣中：每 angry_ring_freq 幀射一圈，時間到就結束
	if(angry_timer > 0) {
		if(angry_ring_counter > 0) angry_ring_counter--;
		else {
			fire_ring();
			angry_ring_counter = DomiSetting::angry_ring_freq;
		}

		angry_timer--;
		if(angry_timer == 0) end_angry();
	}
}

// 生氣：換圖、扣經驗值、開始計時（無敵靠 invincible() 判斷 angry_timer）
void Domi::start_angry() {
	DataCenter *DC = DataCenter::get_instance();

	save_base_style();
	EXP -= DomiSetting::angry_cost;
	change_state(DomiState::DOMI_ANGRY);

	angry_timer = DomiSetting::angry_duration_sec * DC->FPS;   // 5 秒 = 300 幀
	angry_ring_counter = 0;                                   // 一按下去馬上射第一圈

	// 生氣音效：播一次，播完 SoundCenter 會自動清掉
	SoundCenter::get_instance()->play(DomiSetting::angry_sound_path, ALLEGRO_PLAYMODE_ONCE);
}

// 生氣結束：變回原本的造型，開始冷卻
void Domi::end_angry() {
	DataCenter *DC = DataCenter::get_instance();

	change_state(base_style);
	angry_cd = DomiSetting::angry_cooldown_sec * DC->FPS;
}

// 向四面八方射一圈：360 度切成 angry_ring_num 等份
void Domi::fire_ring() {
	DataCenter *DC = DataCenter::get_instance();
	Point p(shape->center_x(), shape->center_y());
	int n = DomiSetting::angry_ring_num;

	for(int i = 0; i < n; i++) {
		double angle = 2 * ALLEGRO_PI * i / n + angry_spin;
		DC->DomiBullets.emplace_back(new DomiBullet(
			p, angle, DomiSetting::angry_bullet_img_path,
			DomiSetting::angry_bullet_speed, DomiSetting::angry_dmg, DomiSetting::angry_fly_dist));
	}

	// 下一圈整體轉一點，一圈一圈疊起來就像旋轉的漩渦
	angry_spin += DomiSetting::angry_spin_step;
}

// ================= 畫圖 =================

// 只負責顯示，碰撞箱在 init() 設定
void Domi::draw() {
	int bw = al_get_bitmap_width(bitmap);    // 圖的寬（60）
	int bh = al_get_bitmap_height(bitmap);   // 圖的高（60）
	double s = DomiSetting::draw_size;       // Domi 的大小，光圈用
	double cx = shape->center_x(), cy = shape->center_y();

	// 閃現殘影
	if(!trail.empty()) {
		float life = static_cast<float>(trail_timer) / DomiSetting::trail_fade_frames;   // 1 → 0，越來越淡

		// 起點的光圈：越來越大、越來越淡
		const Point &start = trail.front();
		float ring_r = s / 2 + (1 - life) * 30;
		al_draw_circle(start.x, start.y, ring_r, al_map_rgba_f(0.4f * life, 0.7f * life, life, life), 3);

		// 路徑上的殘影：離終點越近越亮，帶一點藍色
		for(size_t i = 0; i < trail.size(); i++) {
			float a = 0.6f * life * (i + 1) / trail.size();
			al_draw_tinted_bitmap(bitmap, al_map_rgba_f(a * 0.6f, a * 0.8f, a, a),
				trail[i].x - bw / 2., trail[i].y - bh / 2., 0);
		}
	}

	// 生氣中：身體周圍一圈會閃爍的紅光
	if(angry_timer > 0) {
		float pulse = 0.5f + 0.5f * std::sin(angry_timer * 0.3f);   // 0 ~ 1 來回
		float a = 0.25f + 0.25f * pulse;
		al_draw_filled_circle(cx, cy, s * 0.8, al_map_rgba_f(a, 0.1f * a, 0, a));
		al_draw_circle(cx, cy, s * 0.8, al_map_rgba_f(1, 0.3f, 0.1f, 1), 2);
	}

	// Domi 本人（最後畫，才會蓋在殘影上面）：從中心往左上退半張圖
	al_draw_bitmap(bitmap, cx - bw / 2., cy - bh / 2., 0);
}
