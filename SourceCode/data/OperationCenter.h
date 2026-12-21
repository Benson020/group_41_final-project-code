#ifndef OPERATIONCENTER_H_INCLUDED
#define OPERATIONCENTER_H_INCLUDED

//OC 是用來做所有物件的更新、碰撞判定、畫圖
//DC 是用來放所有物件
class OperationCenter
{
public:
	static OperationCenter *get_instance() {
		static OperationCenter OC;
		return &OC;
	}
	void update();   // 每幀呼叫一次，呼叫下面所有 _update
	void draw();     // 畫子彈、小兵（Domi、Aga 由 Game.cpp 畫）

private:
	OperationCenter() {}

	// ---- 物件自己更新 ----
	void _update_Domi();
	void _update_Aga();
	void _update_AgaSoldier();
	void _update_DomiBullet();
	void _update_AgaBullet();

	// ---- 碰撞：誰被誰的子彈打到 ----
	void _update_Domi_AgaBullet();
	void _update_Aga_DomiBullet();
	void _update_AgaSoldier_DomiBullet();

	// ---- 畫圖 ----
	void _draw_AgaSoldier();
	void _draw_AgaBullet();
	void _draw_DomiBullet();
};

#endif
