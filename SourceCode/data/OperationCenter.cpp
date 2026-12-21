#include "OperationCenter.h"
#include "DataCenter.h"
#include "../Domi.h"
#include "../Aga.h"
#include "../Aga_bullet.h"
#include "../Domi_bullet.h"
#include "../Aga_soldier.h"

//OC 是用來做所有物件的更新
//DC 是用來放所有物件

void OperationCenter::update() {
	// 子彈先飛
	_update_DomiBullet();
	_update_AgaBullet();

	// 再判斷有沒有打到
	_update_Domi_AgaBullet();
	_update_Aga_DomiBullet();
	_update_AgaSoldier_DomiBullet();

	// 最後角色自己更新（移動、出招、造新子彈）
	_update_Domi();
	_update_Aga();
	_update_AgaSoldier();
}

// ================= 物件自己更新 =================

void OperationCenter::_update_Domi() {
	DataCenter::get_instance()->Domi_MC->update();
}

void OperationCenter::_update_Aga() {
	DataCenter::get_instance()->Aga_ANTAG->update();
}

// 嘎家軍：每個小兵自己更新（進場、開砲），死掉的刪除
void OperationCenter::_update_AgaSoldier() {
	std::vector<AgaSoldier*> &AgaSoldiers = DataCenter::get_instance()->AgaSoldiers;
	for(AgaSoldier *s : AgaSoldiers)
		s->update();

	for(size_t i = 0; i < AgaSoldiers.size(); ++i) {
		if(AgaSoldiers[i]->died()) {
			delete AgaSoldiers[i];
			AgaSoldiers.erase(AgaSoldiers.begin() + i);
			--i;
		}
	}
}

// 更新 DomiBullet 的移動、把飛太遠的bullet刪除。
// 造子彈被包在_update_Domi()裡
void OperationCenter::_update_DomiBullet() {
	std::vector<DomiBullet*> &DomiBullets = DataCenter::get_instance()->DomiBullets;
	for(DomiBullet *b : DomiBullets)
		b->update();

	// fly_dist 用完 = 子彈壽命結束
	for(size_t i = 0; i < DomiBullets.size(); ++i) {
		if(DomiBullets[i]->get_fly_dist() <= 0) {
			delete DomiBullets[i];
			DomiBullets.erase(DomiBullets.begin() + i);
			--i;
		}
	}
}

// 更新 AgaBullet 的移動、把飛太遠的bullet刪除。
// 造子彈被包在_update_Aga()、_update_AgaSoldier()裡
void OperationCenter::_update_AgaBullet() {
	std::vector<AgaBullet*> &AgaBullets = DataCenter::get_instance()->AgaBullets;
	for(AgaBullet *b : AgaBullets)
		b->update();

	// fly_dist 用完 = 子彈壽命結束
	for(size_t i = 0; i < AgaBullets.size(); ++i) {
		if(AgaBullets[i]->get_fly_dist() <= 0) {
			delete AgaBullets[i];
			AgaBullets.erase(AgaBullets.begin() + i);
			--i;
		}
	}
}

// ================= 碰撞 =================

// Domi 被 AgaBullet 打到：扣血變紅，子彈消失
void OperationCenter::_update_Domi_AgaBullet() {
	DataCenter *DC = DataCenter::get_instance();
	Domi *Domi_MC = DC->Domi_MC;
	std::vector<AgaBullet*> &AgaBullets = DC->AgaBullets;
	if(Domi_MC->Domi_died()) return;
	if(Domi_MC->invincible()) return;   // 生氣中無敵：子彈直接穿過去

	for(size_t j = 0; j < AgaBullets.size(); ++j) {
		if(Domi_MC->shape->overlap(*(AgaBullets[j]->shape))) {
			Domi_MC->get_hit(AgaBullets[j]->get_dmg());

			delete AgaBullets[j];
			AgaBullets.erase(AgaBullets.begin() + j);
			--j;
		}
	}
}

// Aga 被 DomiBullet 打到：扣血變紅、Domi 加經驗，子彈消失
void OperationCenter::_update_Aga_DomiBullet() {
	DataCenter *DC = DataCenter::get_instance();
	Aga *Aga_ANTAG = DC->Aga_ANTAG;
	std::vector<DomiBullet*> &DomiBullets = DC->DomiBullets;
	if(Aga_ANTAG->Aga_died()) return;

	for(size_t j = 0; j < DomiBullets.size(); ++j) {
		if(Aga_ANTAG->shape->overlap(*(DomiBullets[j]->shape))) {
			Aga_ANTAG->get_hit(DomiBullets[j]->get_dmg());
			DC->Domi_MC->gain_exp();

			delete DomiBullets[j];
			DomiBullets.erase(DomiBullets.begin() + j);
			--j;
		}
	}
}

// 小兵被 DomiBullet 打到：扣血變紅、Domi 加經驗，子彈消失
void OperationCenter::_update_AgaSoldier_DomiBullet() {
	DataCenter *DC = DataCenter::get_instance();
	std::vector<AgaSoldier*> &AgaSoldiers = DC->AgaSoldiers;
	std::vector<DomiBullet*> &DomiBullets = DC->DomiBullets;

	for(AgaSoldier *s : AgaSoldiers) {
		for(size_t j = 0; j < DomiBullets.size(); ++j) {
			if(s->died()) break;   // 這隻已經死了，剩下的子彈留給別人
			if(s->shape->overlap(*(DomiBullets[j]->shape))) {
				s->get_hit(DomiBullets[j]->get_dmg());
				DC->Domi_MC->gain_exp();

				delete DomiBullets[j];
				DomiBullets.erase(DomiBullets.begin() + j);
				--j;
			}
		}
	}
}

// ================= 畫圖 =================

void OperationCenter::draw() {
	_draw_AgaSoldier();
	_draw_AgaBullet();
	_draw_DomiBullet();
}

void OperationCenter::_draw_AgaSoldier() {
	for(AgaSoldier *s : DataCenter::get_instance()->AgaSoldiers)
		s->draw();
}

void OperationCenter::_draw_AgaBullet() {
	for(AgaBullet *b : DataCenter::get_instance()->AgaBullets)
		b->draw();
}

void OperationCenter::_draw_DomiBullet() {
	for(DomiBullet *b : DataCenter::get_instance()->DomiBullets)
		b->draw();
}
