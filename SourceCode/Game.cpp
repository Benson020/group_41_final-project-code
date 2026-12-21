#include "Game.h"
#include "Utils.h"
#include "data/DataCenter.h"
#include "data/OperationCenter.h"
#include "data/SoundCenter.h"
#include "data/ImageCenter.h"
#include "data/FontCenter.h"
#include "Domi.h"
#include "Domi_bullet.h"
#include "Aga.h"
#include "Aga_bullet.h"
#include "Aga_soldier.h"
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_ttf.h>
#include <allegro5/allegro_image.h>
#include <allegro5/allegro_acodec.h>
#include <cstring>
#include <cstdlib>

// fixed settings
namespace GameSetting {
	// ---- 圖片 ----
	constexpr char game_icon_img_path[] = "./assets/image/game_icon.png";
	constexpr char Aga_background_img_path[] = "./assets/image/Aga_Background.png";
	constexpr char crazy_warning_img_path[] = "./assets/image/UI/Aga_crazy_warning.png";   // 「阿嘎要變瘋狗了！」
	constexpr char Aga_win_img_path[] = "./assets/image/Aga_win.png";                      // 「你掛了」畫面
	constexpr char you_win_img_path[] = "./assets/image/you_win.png";

	// ---- 音效 / 音樂 ----
	constexpr char menu_bgm_path[] = "./assets/sound/Game_opening.wav";                       // 主選單、造型選擇
	constexpr char game_start_sound_path[] = "./assets/sound/growl.wav";                      // 開場吼叫
	constexpr char Aga_type_1_opening_path[] = "./assets/sound/Aga_type_1_opening_sound.wav"; // 遇到第一型態
	constexpr char Aga_crazy_opening_path[] = "./assets/sound/Aga_crazy_opening_sound.wav";   // 進入第二型態
	constexpr char background_sound_path[] = "./assets/sound/BackgroundMusic.ogg";            // 戰鬥配樂（開場音樂播完後循環）
	constexpr char win_song_path[] = "./assets/sound/Win_ending_song.wav";                    // 通關音樂

	// ---- 時間 / 畫面 ----
	constexpr double transform_warning_sec = 3.0;     // 變身動畫：先顯示警告標語 3 秒
	constexpr double transform_countdown_sec = 3.0;   //           再倒數 3、2、1
	constexpr double end_screen_sec = 3.0;            // 「你掛了」/「你贏了」顯示幾秒
	constexpr int dim_alpha = 150;                    // 暫停、變身時蓋在遊戲畫面上的黑色遮罩（0 ~ 255，越大越暗）

	// ---- 變身警告標語的進場動畫 ----
	constexpr double warning_enter_sec = 0.25;        // 「碰」一聲砸下來要幾秒
	constexpr double warning_start_scale = 1.6;       // 從幾倍大縮回原尺寸
	constexpr int warning_shake_px = 5;               // 砸完之後每幀亂抖幾個像素
}
using namespace GameSetting;

// ================= 主迴圈 / 初始化 =================

// 處理所有 allegro 事件，把鍵盤滑鼠狀態存進 DataCenter
// 只有 timer 事件才會呼叫 game_update() 和 game_draw()
void Game::execute() {
	DataCenter *DC = DataCenter::get_instance();
	// main game loop
	bool run = true;
	while(run) {
		// process all events here
		al_wait_for_event(event_queue, &event);
		switch(event.type) {
			case ALLEGRO_EVENT_TIMER: {
				run &= game_update();
				game_draw();
				break;
			} case ALLEGRO_EVENT_DISPLAY_CLOSE: { // stop game
				run = false;
				break;
			} case ALLEGRO_EVENT_KEY_DOWN: {
				DC->key_state[event.keyboard.keycode] = true;
				break;
			} case ALLEGRO_EVENT_KEY_UP: {
				DC->key_state[event.keyboard.keycode] = false;
				break;
			} case ALLEGRO_EVENT_MOUSE_AXES: {
				DC->mouse.x = event.mouse.x;
				DC->mouse.y = event.mouse.y;
				break;
			} case ALLEGRO_EVENT_MOUSE_BUTTON_DOWN: {
				DC->mouse_state[event.mouse.button] = true;
				break;
			} case ALLEGRO_EVENT_MOUSE_BUTTON_UP: {
				DC->mouse_state[event.mouse.button] = false;
				break;
			} default: break;
		}
	}
}

// 初始化 allegro 和各種 addon，只建一個 timer，整個遊戲照同一個節奏更新
Game::Game(bool testMode) {
	DataCenter *DC = DataCenter::get_instance();
	GAME_ASSERT(al_init(), "failed to initialize allegro.");

	// initialize allegro addons(字型、圖片、音效...)
	bool addon_init = true;
	addon_init &= al_init_primitives_addon();
	addon_init &= al_init_font_addon();
	addon_init &= al_init_ttf_addon();
	addon_init &= al_init_image_addon();
	addon_init &= al_init_acodec_addon();
	GAME_ASSERT(addon_init, "failed to initialize allegro addons.");

	if(testMode) {
		timer = nullptr;
		event_queue = nullptr;
		display = nullptr;
		debug_log("Game initialized in test mode.\n");
		return;
	}

	// initialize events
	bool event_init = true;
	event_init &= al_install_keyboard();
	event_init &= al_install_mouse();
	event_init &= al_install_audio();
	GAME_ASSERT(event_init, "failed to initialize allegro events.");

	// initialize game body
	GAME_ASSERT(
		timer = al_create_timer(1.0 / DC->FPS),
		"failed to create timer.");
	GAME_ASSERT(
		event_queue = al_create_event_queue(),
		"failed to create event queue.");
	GAME_ASSERT(
		//display 是遊戲視窗物件
		display = al_create_display(DC->window_width, DC->window_height),
		"failed to create display.");

	debug_log("Game initialized.\n");
	game_init();
}

Game::~Game() {
	if(display) al_destroy_display(display);
	if(timer) al_destroy_timer(timer);
	if(event_queue) al_destroy_event_queue(event_queue);
	delete menu_ui;
	delete style_select_ui;
	delete end_menu_ui;
	delete ending_credits;
	delete side_panel;
	delete boss_bar;
}

// 初始化整個遊戲
// 在 Game::Game() 呼叫
void Game::game_init() {
	DataCenter *DC = DataCenter::get_instance();
	SoundCenter *SC = SoundCenter::get_instance();
	ImageCenter *IC = ImageCenter::get_instance();
	FontCenter *FC = FontCenter::get_instance();

	// 圖片
	game_icon = IC->get(game_icon_img_path);
	Aga_Background = IC->get(Aga_background_img_path);
	crazy_warning_img = IC->get(crazy_warning_img_path);
	Aga_win_img = IC->get(Aga_win_img_path);
	you_win_img = IC->get(you_win_img_path);

	// set window icon（display 在 Game::Game() 建立）
	// 設定視窗左上角和工作列上的圖示
	al_set_display_icon(display, game_icon);

	// register events to event_queue
	al_register_event_source(event_queue, al_get_display_event_source(display));
	al_register_event_source(event_queue, al_get_keyboard_event_source());
	al_register_event_source(event_queue, al_get_mouse_event_source());
	al_register_event_source(event_queue, al_get_timer_event_source(timer));

	// init sound / font setting
	SC->init();
	FC->init();

	// UI
	menu_ui = new MENU_UI();
	menu_ui->init();
	style_select_ui = new STYLE_SELECT_UI();
	style_select_ui->init();
	end_menu_ui = new END_MENU_UI();
	end_menu_ui->init();
	ending_credits = new ENDING_CREDITS();
	ending_credits->init();
	side_panel = new SidePanel();

	// 角色
	DC->Domi_MC->init();
	DC->Aga_ANTAG->init();
	boss_bar = new BossBar();
	boss_bar->init(DC->Aga_ANTAG->HP);

	// game start
	debug_log("Game state: change to MENU\n");
	state = STATE::MENU;
	al_start_timer(timer);
}

// ================= 每幀更新 =================

// 各種物件的update
// 讀輸入、判斷點了哪個按鈕、決定要不要換狀態
bool Game::game_update() {
	DataCenter *DC = DataCenter::get_instance();
	OperationCenter *OC = OperationCenter::get_instance();
	SoundCenter *SC = SoundCenter::get_instance();

	switch(state) {
		case STATE::MENU: {
			if(bgm == nullptr) play_bgm(menu_bgm_path);   // 沒在播就開始播；從造型選擇回來會繼續播，不會重頭

			int select = menu_ui->update();   // -1 代表 HALT，不用做事

			if(select == static_cast<int>(MENU_BUTTON_TYPE::START_GAME)) {
				state = STATE::START;
			}
			else if(select == static_cast<int>(MENU_BUTTON_TYPE::STYLE_SELECT)) {
				state = STATE::STYLE_SELECT;
			}
			else if(select == static_cast<int>(MENU_BUTTON_TYPE::END_GAME)) {
				state = STATE::END;
			}
			break;

		} case STATE::STYLE_SELECT: {
			if(bgm == nullptr) play_bgm(menu_bgm_path);

			int select = style_select_ui->update();   // -1 代表 HALT，不用做事

			if(select == static_cast<int>(STYLE_SELECT_BUTTON_TYPE::MENU)) {
				state = STATE::MENU;
			}
			else if(select == static_cast<int>(STYLE_SELECT_BUTTON_TYPE::STYLE_1)
			     || select == static_cast<int>(STYLE_SELECT_BUTTON_TYPE::STYLE_2)) {
				chosen_style = (select == static_cast<int>(STYLE_SELECT_BUTTON_TYPE::STYLE_1))
					? DomiState::DOMI_STYLE_1 : DomiState::DOMI_STYLE_2;
				DC->Domi_MC->state = chosen_style;
				DC->Domi_MC->init();   // 依照新的 state 重新載入圖片和碰撞箱
				state = STATE::MENU;
			}
			break;

		} case STATE::START: {
			if(!start_sound_played) {
				stop_bgm();   // 離開選單，停掉選單音樂
				ALLEGRO_SAMPLE_INSTANCE *growl = SC->play(game_start_sound_path, ALLEGRO_PLAYMODE_ONCE);
				// 用幀數算什麼時候播完，不一直拿指標去問：播完後 SoundCenter 會刪掉它，再問就會用到已刪除的東西
				start_sound_left = al_get_sample_instance_time(growl) * DC->FPS;
				start_sound_played = true;
			}

			if(start_sound_left > 0) start_sound_left--;
			else {
				debug_log("<Game> state: change to LEVEL\n");
				state = STATE::LEVEL;
			}
			break;

		} case STATE::LEVEL: {
			if(!opening_played) {
				play_opening(Aga_type_1_opening_path);   // 遇到第一型態：播開場音樂，播完接戰鬥配樂
				opening_played = true;
			}
			update_opening();

			// 「剛按下的那一瞬間」
			if(DC->key_state[ALLEGRO_KEY_ESCAPE] && !DC->prev_key_state[ALLEGRO_KEY_ESCAPE]) {
				if(bgm) SC->toggle_playing(bgm);   // 暫停現在播的音樂（開場或配樂都一樣）
				debug_log("<Game> state: change to PAUSE\n");
				state = STATE::PAUSE;
			}

			if(DC->Domi_MC->Domi_died()) {               // 掛了
				debug_log("<Game> state: change to LOSE\n");
				end_timer = 0;
				stop_bgm();                              // 音樂停掉，安靜地顯示「你掛了」
				state = STATE::LOSE;
			}
			else if(DC->Aga_ANTAG->Aga_died()) {
				if(DC->Aga_ANTAG->phase == 1) {          // 第一型態被打倒，變身
					debug_log("<Game> state: change to TRANSFORM\n");
					transform_timer = 0;
					play_opening(Aga_crazy_opening_path);    // 進入第二型態：從倒數開始就播 crazy 開場音樂
					state = STATE::TRANSFORM;
				}
				else {                                   // crazy 被打倒，贏了
					debug_log("<Game> state: change to WIN\n");
					end_timer = 0;
					play_bgm(win_song_path);                 // 通關音樂（29 秒），一路播到通關介面
					state = STATE::WIN;
				}
			}
			break;

		} case STATE::PAUSE: {         // 再按一次 ESC 繼續；或點按鈕回到主選單 / 結束遊戲
			if(DC->key_state[ALLEGRO_KEY_ESCAPE] && !DC->prev_key_state[ALLEGRO_KEY_ESCAPE]) {
				if(bgm) SC->toggle_playing(bgm);
				debug_log("<Game> state: change to LEVEL\n");
				state = STATE::LEVEL;
			}
			else update_end_menu();
			break;

		} case STATE::TRANSFORM: {
			update_opening();
			transform_timer++;
			if(transform_timer >= (transform_warning_sec + transform_countdown_sec) * DC->FPS) {   // 警告 3 秒 + 倒數 3 秒都跑完了
				DC->Aga_ANTAG->enter_crazy();        // 真正變身
				debug_log("<Game> state: change to LEVEL\n");
				state = STATE::LEVEL;                // 回到戰鬥
			}
			break;

		} case STATE::LOSE: {          // 「你掛了」3 秒 → 結束介面
			end_timer++;
			if(end_timer >= end_screen_sec * DC->FPS) {
				debug_log("<Game> state: change to LOSE_MENU\n");
				state = STATE::LOSE_MENU;
			}
			break;

		} case STATE::WIN: {           // 「你贏了」3 秒 → 通關動畫
			end_timer++;
			if(end_timer >= end_screen_sec * DC->FPS) {
				debug_log("<Game> state: change to CREDITS\n");
				ending_credits->start();
				state = STATE::CREDITS;
			}
			break;

		} case STATE::CREDITS: {       // 片尾圖片往上捲，捲完（或按 Enter / 點滑鼠跳過）→ 通關介面
			if(ending_credits->update()) {
				debug_log("<Game> state: change to WIN_MENU\n");
				state = STATE::WIN_MENU;
			}
			break;

		} case STATE::LOSE_MENU:
		  case STATE::WIN_MENU: {      // 兩個結束介面的按鈕一樣，只有背景不同(在 game_draw() 有差別)
			update_end_menu();
			break;

		} case STATE::END: {
			return false;
		}
	}

	// 戰鬥中才更新物件
	if(state == STATE::LEVEL) {
		play_frames++;   // 花費時間
		OC->update();
		boss_bar->update(DC->Aga_ANTAG->HP, DC->Aga_ANTAG->max_HP);
	}

	SC->update();

	// 這一幀的狀態變成下一幀的「上一幀狀態」
	memcpy(DC->prev_key_state, DC->key_state, sizeof(DC->key_state));
	memcpy(DC->prev_mouse_state, DC->mouse_state, sizeof(DC->mouse_state));
	return true;
}

// ================= 畫面 =================

// 每個 state 自己決定要畫什麼，畫完統一 flip
void Game::game_draw() {
	DataCenter *DC = DataCenter::get_instance();
	FontCenter *FC = FontCenter::get_instance();

	// Flush the screen first.
	// 一開始先畫灰色背景
	al_clear_to_color(al_map_rgb(100, 100, 100));

	switch(state) {
		case STATE::MENU: {
			// 選單的背景、按鈕、hover 效果都交給 MENU_UI 自己畫
			menu_ui->draw();
			break;

		} case STATE::STYLE_SELECT: {
			style_select_ui->draw();
			break;

		} case STATE::START: {
			// 播開場音效的期間，只畫背景
			draw_game_background();
			break;

		} case STATE::LEVEL: {
			draw_game_background();
			draw_game_objects();
			break;

		} case STATE::PAUSE: {
			// 先畫出遊戲畫面（定格），再蓋一層暗色遮罩、文字和按鈕
			draw_game_background();
			draw_game_objects();
			al_draw_filled_rectangle(
				0, 0, DC->window_width, DC->window_height,
				al_map_rgba(0, 0, 0, dim_alpha));
			al_draw_text(
				FC->caviar_dreams[FontSize::LARGE], al_map_rgb(255, 255, 255),
				DC->window_width / 2., DC->window_height / 2. - 80,
				ALLEGRO_ALIGN_CENTRE, "GAME PAUSED");
			al_draw_text(
				FC->caviar_dreams[FontSize::MEDIUM], al_map_rgb(200, 200, 200),
				DC->window_width / 2., DC->window_height / 2.,
				ALLEGRO_ALIGN_CENTRE, "Press ESC to resume");
			end_menu_ui->draw();   // 回到主選單 / 結束遊戲（跟結束介面同一組按鈕）
			break;

		} case STATE::TRANSFORM: {
			draw_transform();
			break;

		} case STATE::LOSE: {
			// 「你掛了」畫面：圖片已經是視窗大小，直接整張放上去
			al_draw_bitmap(Aga_win_img, 0, 0, 0);
			break;

		} case STATE::LOSE_MENU: {
			// 一樣的畫面，再加上按鈕
			al_draw_bitmap(Aga_win_img, 0, 0, 0);
			end_menu_ui->draw();
			break;

		} case STATE::WIN: {
			draw_game_background();
			draw_game_objects();
			al_draw_bitmap(you_win_img, 0, 0, 0);
			break;

		} case STATE::CREDITS: {
			ending_credits->draw();   // 黑底 + 圖片往上捲
			break;

		} case STATE::WIN_MENU: {
			// 停在片尾最後的畫面「THE END」，下面加上通關時間和按鈕
			al_clear_to_color(al_map_rgb(0, 0, 0));
			double end_y = DC->window_height / 2. - 80;
			ending_credits->draw_the_end(end_y);

			// 通關時間：play_frames 在離開 LEVEL 後就停了，所以就是打完 Aga 花的時間
			int total_sec = static_cast<int>(play_frames / DC->FPS);
			al_draw_textf(
				FC->caviar_dreams[FontSize::LARGE], al_map_rgb(255, 210, 60),
				DC->window_width / 2., end_y + 150,
				ALLEGRO_ALIGN_CENTRE, "Clear Time  %02d:%02d", total_sec / 60, total_sec % 60);

			end_menu_ui->draw();
			break;

		} case STATE::END: {
			break;
		}
	}
	al_flip_display();
}

// 畫遊戲正式開始時場景的背景
void Game::draw_game_background() {
	al_draw_bitmap(Aga_Background, 0, 0, 0);
}

// 畫子彈、兩個角色、血條和側邊面板
void Game::draw_game_objects() {
	DataCenter *DC = DataCenter::get_instance();

	OperationCenter::get_instance()->draw();
	DC->Domi_MC->draw();
	DC->Aga_ANTAG->draw();

	boss_bar->draw(DC->Aga_ANTAG->phase == 1 ? "Aga" : "Aga, the Crazy");
	side_panel->draw(play_frames);
}

// 變身動畫：遊戲畫面定格 + 暗色遮罩，前 3 秒警告標語，後 3 秒倒數
void Game::draw_transform() {
	DataCenter *DC = DataCenter::get_instance();
	FontCenter *FC = FontCenter::get_instance();

	draw_game_background();
	draw_game_objects();
	al_draw_filled_rectangle(
		0, 0, DC->window_width, DC->window_height,
		al_map_rgba(0, 0, 0, dim_alpha));

	double warning_frames = transform_warning_sec * DC->FPS;

	if(transform_timer < warning_frames) {
		// ---- 前 3 秒：警告標語「碰」一聲砸到畫面上，然後一直抖 ----
		// t：進場動畫進行到幾成（0.25 秒內從 0 到 1）
		double t = transform_timer / (warning_enter_sec * DC->FPS);
		if(t > 1) t = 1;
		double s = t * t * (3 - 2 * t);           // 緩入緩出
		double scale = warning_start_scale + (1 - warning_start_scale) * s;   // 從 1.6 倍縮到 1 倍
		float a = t;                              // 同時淡入

		// 進場完之後每幀隨機偏移幾個像素，看起來在發抖
		double ox = 0, oy = 0;
		if(t >= 1) {
			ox = rand() % (warning_shake_px * 2 + 1) - warning_shake_px;   // -5 ~ 5
			oy = rand() % (warning_shake_px * 2 + 1) - warning_shake_px;
		}

		int iw = al_get_bitmap_width(crazy_warning_img);
		int ih = al_get_bitmap_height(crazy_warning_img);
		double w = iw * scale, h = ih * scale;
		al_draw_tinted_scaled_bitmap(
			crazy_warning_img, al_map_rgba_f(a, a, a, a),
			0, 0, iw, ih,
			DC->window_width / 2. - w / 2 + ox, DC->window_height / 2. - h / 2 + oy, w, h, 0);
	}
	else {
		// ---- 後 3 秒：倒數 3、2、1 ----
		int sec_left = transform_countdown_sec - static_cast<int>((transform_timer - warning_frames) / DC->FPS);
		al_draw_textf(
			FC->caviar_dreams[FontSize::XLARGE], al_map_rgb(255, 60, 60),
			DC->window_width / 2., DC->window_height / 2. - 80,
			ALLEGRO_ALIGN_CENTRE, "%d", sec_left);
	}
}

// ================= 重新開始 =================

// 暫停畫面、兩個結束介面共用：點「結束遊戲」→ END，點「回到主選單」→ 重設後回 MENU
void Game::update_end_menu() {
	int select = end_menu_ui->update();

	if(select == static_cast<int>(END_MENU_BUTTON_TYPE::END_GAME)) {
		debug_log("<Game> state: change to END\n");
		state = STATE::END;
	}
	else if(select == static_cast<int>(END_MENU_BUTTON_TYPE::BACK_TO_MENU)) {
		reset_game();
		debug_log("<Game> state: change to MENU\n");
		state = STATE::MENU;
	}
}

// 回到主選單前，把整場戰鬥重設回一開始
void Game::reset_game() {
	DataCenter *DC = DataCenter::get_instance();

	// 場上的子彈、小兵全部清掉
	for(DomiBullet *b : DC->DomiBullets) delete b;
	DC->DomiBullets.clear();
	for(AgaBullet *b : DC->AgaBullets) delete b;
	DC->AgaBullets.clear();
	for(AgaSoldier *s : DC->AgaSoldiers) delete s;
	DC->AgaSoldiers.clear();

	// Domi、Aga 直接換一隻新的：血量、經驗值、技能冷卻、型態等等全部回到預設值
	// 比一個一個變數改回來安全，不會漏掉
	delete DC->Domi_MC;
	DC->Domi_MC = new Domi();
	DC->Domi_MC->state = chosen_style;   // 沿用造型選擇選的造型
	DC->Domi_MC->init();

	delete DC->Aga_ANTAG;
	DC->Aga_ANTAG = new Aga();
	DC->Aga_ANTAG->init();

	boss_bar->init(DC->Aga_ANTAG->HP);

	// 開場音效、音樂要能再播一次，花費時間歸零
	start_sound_played = false;
	opening_played = false;
	play_frames = 0;

	// 停掉通關音樂，回到 MENU 時會自動播選單音樂
	stop_bgm();
}

// ================= 背景音樂 =================

// 換成循環播放的背景音樂
void Game::play_bgm(const char *path) {
	stop_bgm();
	bgm = SoundCenter::get_instance()->play(path, ALLEGRO_PLAYMODE_LOOP);
	opening_left = 0;
}

// 播一次開場音樂，播完由 update_opening() 接上戰鬥配樂
// 也是用 LOOP 模式播：SoundCenter 會自動刪掉播完的 ONCE 音效，到時候 bgm 會變成指向已刪除的東西
// 所以改成自己用幀數算什麼時候播完，時間到再主動停掉
void Game::play_opening(const char *path) {
	DataCenter *DC = DataCenter::get_instance();
	play_bgm(path);
	opening_left = al_get_sample_instance_time(bgm) * DC->FPS;   // 音樂長度（秒）換成幀
}

// 停掉現在的背景音樂
// 先改成 ONCE 模式再停，SoundCenter::update() 才會把它當成「播完了」自動刪掉（LOOP 模式的不會被刪）
void Game::stop_bgm() {
	if(bgm == nullptr) return;
	al_set_sample_instance_playmode(bgm, ALLEGRO_PLAYMODE_ONCE);
	al_stop_sample_instance(bgm);
	bgm = nullptr;
}

// 每幀呼叫（只在 LEVEL、TRANSFORM 呼叫，所以暫停時不會倒數）
void Game::update_opening() {
	//play_opening 在 play_opening(歌)設定
	if(opening_left == 0) return;   // 現在播的不是開場音樂
	opening_left--;
	if(opening_left == 0) play_bgm(background_sound_path);   // 開場播完，接戰鬥配樂
}
