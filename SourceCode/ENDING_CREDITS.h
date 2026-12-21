#ifndef ENDING_CREDITS_H_INCLUDED
#define ENDING_CREDITS_H_INCLUDED

#include <allegro5/bitmap.h>
#include <vector>
#include <string>

// 通關動畫：像電影片尾一樣，圖片一張一張從下面往上捲，最後「THE END」停在畫面中間
namespace CreditsSetting {
	// 照這個順序往上捲，想換順序、加減圖片改這裡就好
	// 圖片已經縮好（寬 720 以內、高 405 以內），程式直接照原尺寸畫
	const std::vector<std::string> img_paths = {
		"./assets/image/ending_anime/Domi_breakfast.png",
		"./assets/image/ending_anime/Domi_walk_bell_prize.png",
		"./assets/image/ending_anime/Domi_hatake.png",
		"./assets/image/ending_anime/Domi_froggy.png",
		"./assets/image/ending_anime/Domi_ching_fang.png",
		"./assets/image/ending_anime/Domi_sexhar.png",
		"./assets/image/ending_anime/Domi_bath.png",
		"./assets/image/ending_anime/Domi_sa.png",
	};

	constexpr double gap = 90;          // 圖跟圖之間的距離
	constexpr double end_gap = 200;     // 最後一張圖到「THE END」的距離
	constexpr double roll_sec = 23.0;   // 從開始捲到「THE END」停在中間要幾秒
	constexpr double hold_sec = 3.0;    // 「THE END」停住後再等幾秒才結束
}

class ENDING_CREDITS
{
public:
	void init();       // 載入圖片、算好每張圖的位置（遊戲開始時呼叫一次）
	void start();      // 從頭開始捲
	bool update();     // 每幀呼叫，回傳 true = 播完了
	void draw();
	void draw_the_end(double center_y);   // 畫「THE END」，結束介面也會用

private:
	struct Item {
		ALLEGRO_BITMAP *bitmap;
		double w, h;     // 圖的大小
		double offset;   // 這張圖的上緣，距離整條捲軸頂端多遠
	};
	std::vector<Item> items;
	double end_offset = 0;    // 「THE END」中心距離捲軸頂端多遠
	double stop_scroll = 0;   // 捲到多少就停（「THE END」剛好在畫面中間）
	double speed = 0;         // 每幀捲幾個像素

	double scroll = 0;        // 現在捲了幾個像素
	int hold_frame = 0;       // 停住後過了幾幀
};

#endif
