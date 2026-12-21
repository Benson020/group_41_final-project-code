#include "DataCenter.h"
#include <cstring>
#include "../Domi.h"
#include "../Domi_bullet.h"
#include "../Aga.h"
#include "../Aga_bullet.h"
#include "../Aga_soldier.h"

// fixed settings
namespace DataSetting {
	constexpr double FPS = 60;
	constexpr int window_width = 1536; // 1920*0.8 = 1536
	constexpr int window_height = 864; // 1080*0.8 = 864
	constexpr int side_panel_width = 420;   // 右側面板寬度
}

DataCenter::DataCenter() {
	FPS = DataSetting::FPS;
	window_width = DataSetting::window_width;
	window_height = DataSetting::window_height;
	game_field_width = DataSetting::window_width - DataSetting::side_panel_width;

	memset(key_state, false, sizeof(key_state));
	memset(prev_key_state, false, sizeof(prev_key_state));
	mouse = Point(0, 0);
	memset(mouse_state, false, sizeof(mouse_state));
	memset(prev_mouse_state, false, sizeof(prev_mouse_state));

	// new 兩角色
	Domi_MC = new Domi();
	Aga_ANTAG = new Aga();
}

DataCenter::~DataCenter() {
	delete Domi_MC;
	delete Aga_ANTAG;
	for(DomiBullet *b : DomiBullets) delete b;
	for(AgaBullet *b : AgaBullets) delete b;
	for(AgaSoldier *s : AgaSoldiers) delete s;
}
