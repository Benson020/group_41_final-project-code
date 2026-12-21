#include "Aga.h"
#include "Domi.h"
#include "Aga_bullet.h"
#include "Aga_soldier.h"
#include "data/DataCenter.h"// 存放全遊戲共用資料的管理員
#include "data/ImageCenter.h"
#include "data/SoundCenter.h"
#include "shapes/Circle.h"
#include <cmath>
#include <cstdlib>

// namespace 設定都放在.h 檔

// ================= 初始化 / 每幀更新 =================

// 在Game.cpp 初始化
void Aga::init() {
	DataCenter *DC = DataCenter::get_instance();
	ImageCenter *IC = ImageCenter::get_instance();

	max_HP = HP;          // 一開始的血量就是滿血

	// 拿到阿嘎的圖片
	bitmap = IC->get(AgaSetting::Aga_full_img_path[static_cast<int>(state)]);

	// 碰撞箱
	shape.reset(new Circle{
		DC->game_field_width / 2.0, DC->window_height * AgaSetting::start_y_ratio,
		al_get_bitmap_width(bitmap) / 2.0
	});
}

// 在 OC.cpp 的 _update_Aga() 呼叫
void Aga::update() {
	if(phase == 2) run_move_timeline();   // 第二型態才會動（要在 run_timeline 前面，兩個才會看到同一個 frame）
	run_timeline();                       // 照出招表出招
	update_hurt();
}

bool Aga::Aga_died() const {
	return HP <= 0;
}

// 變身成第二型態：換圖、補血、出招表從頭開始、清掉場上的子彈
void Aga::enter_crazy() {
	DataCenter *DC = DataCenter::get_instance();

	phase = 2;
	change_state(AgaState::AGA_CRAZY);
	HP = AgaSetting::crazy_HP;
	max_HP = AgaSetting::crazy_HP;
	hurt_count = 0;

	// 出招表從頭開始（換成 crazy_timeline）
	frame = 0;
	next_event = 0;
	skill_active = false;

	// 移動表從頭開始
	next_move = 0;
	moving = false;

	// 清掉第一型態留在場上的子彈，不然一回到 LEVEL 就可能被打到
	for(AgaBullet *b : DC->AgaBullets) delete b;
	DC->AgaBullets.clear();
}

// ================= 受傷 =================

// 換狀態，順便換成那個狀態的圖
void Aga::change_state(AgaState s) {
	state = s;
	bitmap = ImageCenter::get_instance()->get(AgaSetting::Aga_full_img_path[static_cast<int>(state)]);
}

// 被 Domi 子彈打到時（OC 呼叫）：扣血、換成受傷圖
void Aga::get_hit(int dmg) {
	HP -= dmg;
	hurt_count = AgaSetting::hurt_frames;
	change_state(phase == 1 ? AgaState::DEFAULT_AGA_HURT : AgaState::AGA_CRAZY_HURT);
}

// 受到傷害效果冷卻時間，時間到變回原本的圖
void Aga::update_hurt() {
	if(hurt_count > 0) {
		hurt_count--;
		return;
	}

	if(state == AgaState::DEFAULT_AGA_HURT) change_state(AgaState::DEFAULT_AGA);
	else if(state == AgaState::AGA_CRAZY_HURT) change_state(AgaState::AGA_CRAZY);
}

// ================= 出招表 =================

// 每幀呼叫一次：看時間決定現在要出哪一招
void Aga::run_timeline() {
	DataCenter *DC = DataCenter::get_instance();
	const std::vector<SkillEvent> &timeline = (phase == 1) ? AgaSetting::timeline : AgaSetting::crazy_timeline;
	double timeline_length = (phase == 1) ? AgaSetting::timeline_length_sec : AgaSetting::crazy_timeline_length_sec;
	double now = frame / DC->FPS;// 幀換秒

	//時間到開始下一招
	if(next_event < timeline.size() && now >= timeline[next_event].start_sec) {
		current = timeline[next_event];
		skill_active = true;
		skill_frame = 0;
		next_event++;
	}

	//出招中，每 interval 幀射一次；時間到就收招
	if(skill_active) {
		if(skill_frame % current.interval == 0) use_skill(current.skill);
		skill_frame++;
		if(skill_frame >= current.duration_sec * DC->FPS) skill_active = false;
	}

	frame++;

	//一輪結束後從頭再來
	if(frame >= timeline_length * DC->FPS) {
		frame = 0;
		next_event = 0;
		skill_active = false;
		next_move = 0;      // 移動表也從頭
	}
}

//招式名稱 → 實際呼叫哪個函式、用什麼參數
void Aga::use_skill(AgaSkill skill) {
	switch(skill) {
		case AgaSkill::FAN:     fire_fan(AgaSetting::fan_num, AgaSetting::fan_spread_deg);          break;
		case AgaSkill::SPIRAL:  fire_spiral(AgaSetting::spiral_num, AgaSetting::spiral_spread_deg); break;
		case AgaSkill::RANDOM8: fire_random(AgaSetting::random_num);                                break;
		case AgaSkill::SUMMON:  summon_soldiers();                                                  break;   //空站位補小兵
	}
	SoundCenter::get_instance()->play(AgaSetting::attack_sound_path, ALLEGRO_PLAYMODE_ONCE);
}

// ================= 移動表 =================

// 每幀呼叫一次：看時間決定現在要往哪裡移動
void Aga::run_move_timeline() {
	DataCenter *DC = DataCenter::get_instance();
	const std::vector<MoveEvent> &moves = AgaSetting::crazy_moves;
	double now = frame / DC->FPS;

	// 時間到，開始下一段移動：記下現在的位置當起點
	if(next_move < moves.size() && now >= moves[next_move].start_sec) {
		cur_move = moves[next_move];
		moving = true;
		move_frame = 0;
		move_from_x = shape->center_x();
		move_from_y = shape->center_y();
		next_move++;
	}

	if(moving) {
		move_frame++;

		// t：這段移動進行到幾成（0 → 1）
		double total = cur_move.duration_sec * DC->FPS;
		double t = (total <= 0) ? 1 : move_frame / total;
		if(t >= 1) {
			t = 1;
			moving = false;
		}

		// 緩入緩出：一開始慢、中間快、最後慢
		double s = t * t * (3 - 2 * t);

		// 目的地：比例換成像素
		double tx = cur_move.x_ratio * DC->game_field_width;
		double ty = cur_move.y_ratio * DC->window_height;

		// 起點和目的地之間，走到第 s 成的位置
		shape->update_center_x(move_from_x + (tx - move_from_x) * s);
		shape->update_center_y(move_from_y + (ty - move_from_y) * s);
	}
}

// ================= 發射工具 =================
// 這邊會創造子彈

// 往指定角度射一顆直線彈
void Aga::shoot(double angle) {
	DataCenter *DC = DataCenter::get_instance();
	Point p(shape->center_x(), shape->center_y());
	DC->AgaBullets.emplace_back(new AgaBullet(
		p, angle, AgaSetting::bullet_img_path,
		AgaSetting::bullet_speed, AgaSetting::bullet_dmg, AgaSetting::bullet_fly_dist));
}

// 射一顆曲線彈，落點是 target
void Aga::shoot_curve(double angle, const Point &target) {
	DataCenter *DC = DataCenter::get_instance();
	Point p(shape->center_x(), shape->center_y());
	DC->AgaBullets.emplace_back(new AgaBullet(
		p, target, angle, AgaSetting::bullet_img_path,
		AgaSetting::curve_bullet_speed, AgaSetting::curve_bullet_dmg, AgaSetting::bullet_fly_dist));
}

// return Aga 指向 Domi 的角度
double Aga::angle_to_Domi() {
	Domi *Domi_MC = DataCenter::get_instance()->Domi_MC;
	double dx = Domi_MC->shape->center_x() - shape->center_x();
	double dy = Domi_MC->shape->center_y() - shape->center_y();
	return atan2(dy, dx);
}

// ================= 招式 =================
// 招式會呼叫shoot()、shoot_curve()來製造子彈

// 扇形：中間那顆瞄準 Domi，其他往兩邊散開
void Aga::fire_fan(int n, double spread_deg) {
	double base = angle_to_Domi();
	double spread = spread_deg * ALLEGRO_PI / 180;   // 度 → 弧度
	for(int i = 0; i < n; i++)
		shoot(base + (i - (n - 1) / 2.0) * spread);
}

// 曲線齊發：各角度射出，全部繞弧線落在「現在 Domi 站的位置」
void Aga::fire_spiral(int n, double spread_deg) {
	Domi *Domi_MC = DataCenter::get_instance()->Domi_MC;
	Point target(Domi_MC->shape->center_x(), Domi_MC->shape->center_y());  //先記下 Domi 現在的位置
	double base = angle_to_Domi();
	double spread = spread_deg * ALLEGRO_PI / 180;
	for(int i = 0; i < n; i++)
		shoot_curve(base + (i - (n - 1) / 2.0) * spread, target);
}

// 隨機：n 顆子彈各自往 0 ~ 360 度之間的隨機角度
void Aga::fire_random(int n) {
	for(int i = 0; i < n; i++) {
		double angle = rand() / static_cast<double>(RAND_MAX) * 2 * ALLEGRO_PI;
		shoot(angle);
	}
}

// 召喚嘎家軍：每個站位如果沒有活著的小兵，就從 Aga 身上派一隻過去
void Aga::summon_soldiers() {
	DataCenter *DC = DataCenter::get_instance();
	Point from(shape->center_x(), shape->center_y());

	for(size_t i = 0; i < AgaSetting::soldier_spots.size(); i++) {
		// 這個站位已經有人了嗎？
		bool taken = false;
		for(AgaSoldier *s : DC->AgaSoldiers)
			if(s->get_spot() == static_cast<int>(i)) taken = true;
		if(taken) continue;

		// 比例換成像素
		const Point &r = AgaSetting::soldier_spots[i];
		Point to(r.x * DC->game_field_width, r.y * DC->window_height);
		DC->AgaSoldiers.emplace_back(new AgaSoldier(from, to, i));
	}
}

// ================= 畫圖 =================

// 只負責顯示，碰撞箱在 init() 的 shape.reset() 設定
void Aga::draw() {
	// 畫的起始座標是圖片左上角，所以要從中心往左上退半張圖
	al_draw_bitmap(bitmap, shape->center_x() - al_get_bitmap_width(bitmap) / 2,
		shape->center_y() - al_get_bitmap_height(bitmap) / 2, 0); //flip = 0 表示不翻轉
}
