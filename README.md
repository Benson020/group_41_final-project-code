## 資料夾結構

```
group_41_final_project/
├── README.md          ← 本檔案
├── SourceCode/        ← 遊戲原始碼、素材、makefile（在這裡編譯）
│   ├── makefile
│   ├── Main.cpp, Game.cpp, Domi.cpp, Aga.cpp ...
│   ├── data/  shapes/  algif5/
│   ├── assets/        ← 圖片、音效、字型
│   ├── game.exe       ← 已編譯好的 Windows 執行檔
│   └── *.dll          ← 執行所需的 Allegro / MinGW 函式庫
├── MinGW/             ← 課程提供的 g++ 編譯器（Windows）
└── allegro/           ← 課程提供的 Allegro 5 函式庫（Windows）
```

`SourceCode/makefile` 在 Windows 會使用相對路徑 `../MinGW` 與 `../allegro`，所以請保持上面的資料夾結構，不要把 SourceCode 單獨移出來。

---

## 執行（Windows）

Terminal 進入 SourceCode 打 .\game.exe

---

## 如何編譯

### Windows（使用專案附的 MinGW，不需另外安裝任何東西）

開啟 **PowerShell**，在解壓縮後的 `group_41_final_project` 資料夾內執行：

```powershell
$env:Path = "$PWD\MinGW\bin;" + $env:Path
cd SourceCode
make release
.\game.exe
```

若使用 **cmd**：

```bat
set PATH=%CD%\MinGW\bin;%PATH%
cd SourceCode
make release
game.exe
```

- `make release`：編譯，產生 `game.exe`。
- `make clean`：刪除 `game.exe`。

### macOS / Linux

需先自行安裝 Allegro 5（≤ 5.2.11）與 `pkg-config`：

- macOS：`brew install allegro pkg-config`，或執行 `SourceCode/macOS_allegro_install.sh`
- Ubuntu / Debian：`sudo apt install liballegro5-dev pkg-config`

接著：

```bash
cd SourceCode
make release
./game
```

如果 Allegro 不是裝在 `/usr/local`，可以指定路徑，例如 Homebrew（Apple Silicon）：

```bash
make release ALLEGRO_LIB_PATH=/opt/homebrew/lib \
             ALLEGRO_PKGCONFIG_PATH=/opt/homebrew/lib/pkgconfig \
             ALLEGRO_INCLUDE_PATH=/opt/homebrew/include
```

---

## 操作方式

| 按鍵 | 功能 |
|---|---|
| `W` `A` `S` `D` | 移動 |
| （自動） | 普通攻擊，子彈固定朝上發射 |
| `Space` | 閃現（有冷卻時間） |
| `I` | 技能「日文警察」：一段時間內射速變快（消耗經驗值） |
| `O` | 技能「生氣」：向四面八方發射子彈（消耗經驗值） |
| `Esc` | 暫停 / 繼續遊戲 |
| `Enter` 或滑鼠左鍵 | 跳過片尾動畫 |
| 滑鼠 | 點選選單按鈕（開始遊戲、造型選擇、回主選單、結束遊戲） |

擊中敵人可以獲得經驗值。右側欄顯示血量、經驗值、技能冷卻和花費時間，Boss 血條在畫面上方。

---

