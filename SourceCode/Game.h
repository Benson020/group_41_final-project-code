#ifndef GAME_H_INCLUDED
#define GAME_H_INCLUDED

#include <allegro5/allegro.h>
#include <allegro5/allegro_audio.h>
#include "MENU_UI.h"
#include "STYLE_SELECT_UI.h"
#include "END_MENU_UI.h"
#include "BOSS_BAR.h"
#include "SIDE_PANEL.h"
#include "ENDING_CREDITS.h"
#include "Domi.h"

// 跑整個遊戲的主類別：所有流程都經過這裡
class Game
{
public:
	Game(bool testMode = false);
	~Game();
	void execute();      // 主迴圈：處理 allegro 事件，每次 timer 事件呼叫 game_update() + game_draw()

private:
	void game_init();    // 載入圖片、建立 UI、初始化角色
	bool game_update();  // 依照 state 更新，回傳 false 代表要結束遊戲
	void game_draw();    // 依照 state 畫畫面

private:
	// 遊戲流程的狀態，箭頭是會切換到哪裡
	enum class STATE {
		MENU,         // -> START / STYLE_SELECT / END
		STYLE_SELECT, // -> MENU

		// 開場
		START,        // -> LEVEL       開場吼叫

		// 遊戲中
		LEVEL,        // -> PAUSE / TRANSFORM / LOSE / WIN
		PAUSE,        // -> LEVEL / MENU / END
		TRANSFORM,    // -> LEVEL       Aga 變身中（警告標語 → 倒數）

		// 結束
		LOSE,         // -> LOSE_MENU   「你掛了」3 秒
		LOSE_MENU,    // -> MENU / END  結束介面（Aga_win 背景）
		WIN,          // -> CREDITS     「你贏了」3 秒
		CREDITS,      // -> WIN_MENU    通關動畫（片尾圖片往上捲）
		WIN_MENU,     // -> MENU / END  通關介面
		END
	};
	STATE state;

	// ---- allegro ----
	ALLEGRO_DISPLAY *display = nullptr;
	ALLEGRO_TIMER *timer = nullptr;
	ALLEGRO_EVENT_QUEUE *event_queue = nullptr;
	ALLEGRO_EVENT event;

	// ---- 圖片 ----
	ALLEGRO_BITMAP *game_icon = nullptr;
	ALLEGRO_BITMAP *Aga_Background = nullptr;      // 戰鬥背景
	ALLEGRO_BITMAP *crazy_warning_img = nullptr;   // 變身前的警告標語
	ALLEGRO_BITMAP *Aga_win_img = nullptr;         // 「你掛了」畫面（1536x864，直接整張畫）
	ALLEGRO_BITMAP *you_win_img = nullptr;         // 「你贏了」

	// ---- UI ----（先設成 nullptr：測試模式不會建立 UI，解構子 delete nullptr 才安全）
	MENU_UI *menu_ui = nullptr;
	STYLE_SELECT_UI *style_select_ui = nullptr;
	END_MENU_UI *end_menu_ui = nullptr;
	BossBar *boss_bar = nullptr;
	SidePanel *side_panel = nullptr;
	ENDING_CREDITS *ending_credits = nullptr;

	// ---- 流程用的計時器 / 旗標（回到主選單時 reset_game() 會重設）----
	DomiState chosen_style = DomiState::DOMI_STYLE_1;   // 造型選擇選的造型，重新開始時沿用
	bool start_sound_played = false;     // 開場吼叫播過了嗎
	int start_sound_left = 0;            // 開場吼叫還剩幾幀播完
	bool opening_played = false;         // 第一型態開場音樂播過了嗎
	int transform_timer = 0;             // 變身倒數已經過了幾幀
	int end_timer = 0;                   // LOSE / WIN 畫面已經顯示了幾幀
	int play_frames = 0;                 // 花費時間：在 LEVEL 戰鬥了幾幀（暫停、變身動畫不算）

	// ---- 背景音樂 ----
	ALLEGRO_SAMPLE_INSTANCE *bgm = nullptr;   // 現在正在播的背景音樂（nullptr = 沒有）
	int opening_left = 0;                     // 開場音樂還剩幾幀播完（0 = 現在播的是循環配樂）
	void play_bgm(const char *path);          // 換成循環播放的背景音樂
	void play_opening(const char *path);      // 播一次開場音樂，播完自動接戰鬥配樂
	void stop_bgm();                          // 停掉現在的背景音樂
	void update_opening();                    // 每幀呼叫：開場音樂倒數

	// ---- 輔助函式 ----
	void draw_game_background();   // 戰鬥背景
	void draw_game_objects();      // 子彈、小兵、兩個角色、血條、側邊面板
	void draw_transform();         // 變身動畫：警告標語 → 倒數
	void update_end_menu();        // 暫停、結束介面共用的按鈕處理（結束遊戲 / 回到主選單）
	void reset_game();             // 回到主選單前，把整場戰鬥重設回一開始
};

#endif
