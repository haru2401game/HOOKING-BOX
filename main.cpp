#include "DxLib.h"
#include <math.h>
#include <vector>

// 画面サイズ
const int SCREEN_WIDTH = 1400;
const int SCREEN_HEIGHT = 780;
// プレイヤーの移動処理（左右の加速）
const float moveAccel = 0.5f;
const float maxSpeed = 3.0f;
const float frictionAir = 0.95f;

const int FADE_IN_TIME = 120;     // フェードイン1秒（60フレーム）
const int WAIT_TIME = 120;       // 表示2秒（任意）
const int FADE_OUT_TIME = 120;    // フェードアウト1秒

// スタッフロールテキスト
const wchar_t* credits[] = {
    L"",L"",L"",L"",L"",L"",L"",L"",L"",L"",
    L"GAME CLEAR",
    L"",
    L"-----システム-----",
    L"長屋 晴太",
    L"",
    L"-----ステージ-----",
    L"長屋 晴太",
    L"岡田 眞和",
    L"",
    L"-----グラフィック-----",
    L"マインクラフト風ロゴジェネレーター様",
    L"",
    L"-----サウンド-----",
    L"効果音ラボ様",
    L"MusMus様",
    L"",
    L"-----テストプレイ-----",
    L"長屋 晴太",
    L"岡田 眞和",
    L"阿部 佑竜",
    L"加藤 瑞月",
    L"本崎 敬仁郎",
    L"藤田 翔夢",
    L"篠田 晄",
    L"",
    L"-----プログラム-----",
    L"長屋 晴太",
    L"",
    L"-----スペシャルサンクス-----",
    L"最後までプレイしてくれたあなた",
    L"",
    L"-----制作-----",
    L"長屋 晴太",
    L"",L"",L"",L"",
    L"Thank you for playing!",
    L"",L"",L"",L"",L"",L"",L"",L"",L"",L"",L"",L"",L"",L"",L"",L"",L"",L"",L"",
    L"",L"",L"",L"",L"",L"",L"",L"",L"",L"",L"",L"",L"",L"",L"",L"",L"",L"",L"",
    L"",L"",L"",L"",L"",L"",L"",L"",L"",L"",L"",

};
const int numCredits = sizeof(credits) / sizeof(credits[0]);
// グローバル変数宣言
bool fullScreen = false;
float clearAnimY = 0.0f;         // Y座標オフセット
float clearAlpha = 255.0f;       // 透明度
bool clearAnimating = true;      // 演出中フラグ
float clearImgScale = 1.0f;      // 拡大率
float clearImgScaleSpeed = 0.005f; // 拡大縮小の速度
int clearImgAlpha = 0;           // 透明度(0〜255)
int clearImgAlphaSpeed = 5;      // 透明度の変化速度
bool clearImgAlphaIncreasing = true; // 透明度増減フラグ
// ステージセレクト挑戦設定
bool stageCleared[10] = {
    true, false, false, false, false,
    false, false, false, false, false
};
int clearTimer = 0;  // ステージクリア演出用

int creditScrollY = SCREEN_HEIGHT;  // スタッフロールの初期Y位置
int creditTimer = 0;
bool endRollBlocksCreated = false;  // エンドロールブロックフラグ
bool goalSoundPlayed = false;  // ステージクリア演出が始まったら true にする

int timer = 0;
int alpha = 0;

static bool clearSEPlayed = false;


// 外部ファイルのグローバル宣言
int titleImg;
int clearImg;
int logoImg;
int jampSound;
int deathSound;
int wireSound;
int selectSound;
int openSound;
int goalSound;
int walkSound;
int titleBGM;
int stageBGM;
int endBGM;

int logoMovie;

// プレイヤー構造体
struct Player {
    float x, y; // プレイヤー座標
    float w, h; // プレイヤーサイズ
    float vx, vy; // プレイヤー移動量
    bool onGround; // 地面チェック(ジャンプ用)
    int direction;  // 1: 右, -1: 左, 0: 停止
    int idleAnimCounter; // 待機中の呼吸アニメ用カウンタ
    int walkAnimCounter;   // 歩行アニメ用カウンタ
    int jumpEffectTimer = 0;  // ジャンプエフェクトの表示時間
    int jumpStartX;   // ジャンプ開始時のX座標
    int jumpStartY;   // ジャンプ開始時のY座標
};

// ブロック構造体
struct Block {
    float x, y;
    float w, h;
};

// エンドロールブロック
struct EndBlock {
    int x, y, w, h;
    bool active;
};

std::vector<EndBlock> endRollBlocks; // エンドロール用のブロック配列

// ゴール地点構造体
struct Goal {
    float x, y;
    float w, h;
};

// ワイヤー構造体
struct Wire {
    bool active;          // 引っ張り処理中
    float targetX, targetY;
    bool triggered;       // すでに発射されたか
    int cooldownTimer;    // クールタイム（0以上の間は発射不可）
    int duration;         // ワイヤーが引っ張り続ける残りフレーム数
    int drawCounter;      // ワイヤーを描画するための延長カウンタ
};

Wire wire = { false, 0, 0, false, 0, 0 };

// ゲームの流れ構造体
enum GameState {
    STATE_LOGO,
    STATE_TITLE,
    STATE_PLAY1,
    STATE_PLAY2,
    STATE_PLAY3,
    STATE_PLAY4,
    STATE_PLAY5,
    STATE_PLAY6,
    STATE_PLAY7,
    STATE_PLAY8,
    STATE_PLAY9,
    STATE_PLAY10,
    STATE_END,
    STATE_STAGE_SELECT,
    STATE_PAUSE,
    STATE_STAGE_CLEAR
};

GameState gameState = STATE_LOGO;
GameState previousGameState;

// マップ構造体
struct Map {
    Block* blocks;     // ブロック配列へのポインタ
    int blockCount;    // ブロックの数
};

// ゴールの位置とサイズ
Goal goal = { SCREEN_WIDTH - 150, SCREEN_HEIGHT - 100, 100, 90 };

////////// ----- マップ設定 ----- //////////

// タイトル
Block title[] = {
    //マップ端の設定
    {-1, -1, SCREEN_WIDTH, 1},
    {-1, SCREEN_HEIGHT - 10, SCREEN_WIDTH, 10},
    {-2, 0, 1, SCREEN_HEIGHT},
    {SCREEN_WIDTH, 0, 1, SCREEN_HEIGHT},

    //マップ内の構造
    {0, 0, 100,100},
    {0, 100, 150,10},
    {SCREEN_WIDTH - 100, 0, 100,100},
    {SCREEN_WIDTH - 150, 100, 150,10},
    {300, 700, 200,20},
    {600, 600, 200,20},
    {900, 700, 200,20}
};

// ステージ1
Block stage1[] = {
    //マップ端の設定
    {-1, -1, SCREEN_WIDTH, 1},
    {-1, SCREEN_HEIGHT - 10, SCREEN_WIDTH, 10},
    {-2, 0, 1, SCREEN_HEIGHT},
    {SCREEN_WIDTH, 0, 1, SCREEN_HEIGHT},

    //マップ内の構造
    {250, 670, 50, 50},
    {400, 570, 50, 50},
    {550, 470, 50, 50},
    {700, 370, 50, 50},
    {850, 270, 50, 50},
    {1000, 170, 50, 50},
    {1150, 70, 50, SCREEN_HEIGHT - 50}
};

// ステージ2
Block stage2[] = {
    //マップ端の設定
    {-1, -1, SCREEN_WIDTH, 1},
    {-1, SCREEN_HEIGHT - 10, SCREEN_WIDTH, 10},
    {-2, 0, 1, SCREEN_HEIGHT},
    {SCREEN_WIDTH, 0, 1, SCREEN_HEIGHT},

    //マップ内の構造
    {300, 500, 100, SCREEN_HEIGHT - 500},
    {300, 0, 150, 400},
    {430, 350, 20, 100},
    {600, 500, 100, SCREEN_HEIGHT - 500},
    {600, 0, 150, 400},
    {730, 350, 20, 100},
    {900, 300, 100, SCREEN_HEIGHT - 300},
    {900, 0, 150, 200},
    {1030, 150, 20, 100}
};

// ステージ3
Block stage3[] = {
    //マップ端の設定
    {-1, -1, SCREEN_WIDTH, 1},
    {-1, SCREEN_HEIGHT - 10, SCREEN_WIDTH, 10},
    {-2, 0, 1, SCREEN_HEIGHT},
    {SCREEN_WIDTH, 0, 1, SCREEN_HEIGHT},

    //マップ内の構造
    {300, 200, 100, SCREEN_HEIGHT - 100},
    {600, 0, 100, 600},
    {900, 200, 100, SCREEN_HEIGHT - 100},
    {1200, 0, 100, 600}
};

// ステージ4
Block stage4[] = {
    //マップ端の設定
    {-1, -1, SCREEN_WIDTH, 1},
    {-1, SCREEN_HEIGHT - 50, 201, 50},
    {1200, SCREEN_HEIGHT - 10, SCREEN_WIDTH - 1200, 10},
    {-2, 0, 1, SCREEN_HEIGHT},
    {SCREEN_WIDTH, 0, 1, SCREEN_HEIGHT},

    //マップ内の構造
    {SCREEN_WIDTH / 2 - 10, 0, 20,20},
    {1190, 200, 20, SCREEN_HEIGHT - 200},
    { 700, 200, SCREEN_WIDTH - 890, 20 }
};

// ステージ5
Block stage5[] = {
    //マップ端の設定
    {-1, -1, SCREEN_WIDTH, 1},
    {-1, SCREEN_HEIGHT - 10, 301, 10},
    {900, SCREEN_HEIGHT - 10, SCREEN_WIDTH - 900, 10},
    {-2, 0, 1, SCREEN_HEIGHT},
    {SCREEN_WIDTH, 0, 1, SCREEN_HEIGHT},

    //マップ内の構造
    {300, 500, 100, SCREEN_HEIGHT - 500},
    {600, 0, 100, 500},
    {800, 650, 100, SCREEN_HEIGHT - 650}
};

// ステージ6
Block stage6[] = {
    //マップ端の設定
    {-1, -1, SCREEN_WIDTH, 1},
    {-1, SCREEN_HEIGHT - 50, 201, 50},
    {1200, SCREEN_HEIGHT - 10, SCREEN_WIDTH - 1200, 10},
    {-2, 0, 1, SCREEN_HEIGHT},
    {SCREEN_WIDTH, 0, 1, SCREEN_HEIGHT},

    //マップ内の構造
    {250, 0, 50, 600},
    {250, 650, 50, SCREEN_HEIGHT - 650},
    {300, 650, 20, 10},
    {750, 0, 50, 400},
    {750, 450, 50, SCREEN_HEIGHT - 450},
    {800, 450, 20, 10},
    {1190, 0, 20, 200},
    {1190, 250, 20, SCREEN_HEIGHT - 250}
};

// ステージ7
Block stage7[] = {
    //マップ端の設定
    {-1, -1, SCREEN_WIDTH, 1},
    {-1, SCREEN_HEIGHT - 10, 301, 10},
    {910, SCREEN_HEIGHT - 10, SCREEN_WIDTH - 910, 10},
    {-2, 0, 1, SCREEN_HEIGHT},
    {SCREEN_WIDTH, 0, 1, SCREEN_HEIGHT},

    //マップ内の構造
    {300, 200, 10, 600},
    {500, 200, 10, 600},
    {700, 200, 10, 600},
    {900, 200, 10, 600}
};

// ステージ8
Block stage8[] = {
    //マップ端の設定
    {-1, -1, SCREEN_WIDTH, 1},
    {-1, SCREEN_HEIGHT - 10, 151, 10},
    {SCREEN_WIDTH - 169, SCREEN_HEIGHT - 10, 169, 10},
    {-2, 0, 1, SCREEN_HEIGHT},
    {SCREEN_WIDTH, 0, 1, SCREEN_HEIGHT},

    //マップ内の構造
    {200, 150, 50, SCREEN_HEIGHT - 150},
    {350, 70, 50, 20},
    {450, 65, 50, 20},
    {550, 60, 50, 20},
    {650, 55, 50, 20},
    {750, 50, 50, 20},
    {850, 45, 50, 20},
    {950, 40, 50, 20},
    {1050, 38, 50, 20},
    {1150, 36, 80, 20},
    
    {SCREEN_WIDTH - 170, 36, 20, SCREEN_HEIGHT - 35}
};

// ステージ9
Block stage9[] = {
    //マップ端の設定
    {-1, -1, SCREEN_WIDTH, 1},
    {-1, SCREEN_HEIGHT - 10, 301, 10},
    {1200, SCREEN_HEIGHT - 10, 200, 10},
    {-2, 0, 1, SCREEN_HEIGHT},
    {SCREEN_WIDTH, 0, 1, SCREEN_HEIGHT},

    //マップ内の構造
    {300, 200, 50, SCREEN_HEIGHT - 200},
    {350, 200, 50, SCREEN_HEIGHT - 300},
    {350, SCREEN_HEIGHT -10, 32, 10},
    {500, -1, 50, 501},
    {550, -1, 50, 351},
    {550, 400, 50, 100},
    {750, 50, 50, SCREEN_HEIGHT - 50},
    {950, 450, 50, SCREEN_HEIGHT - 450},
    {950, 0, 50, 418}

};

// ステージ10
Block stage10[] = {
    //マップ端の設定
    {-1, -1, SCREEN_WIDTH, 1},
    {-1, SCREEN_HEIGHT - 10, 201, 10},
    {1200, SCREEN_HEIGHT - 10, 200, 10},
    {-2, 0, 1, SCREEN_HEIGHT},
    {SCREEN_WIDTH, 0, 1, SCREEN_HEIGHT},

    //マップ内の構造
    {100, 50, 10, 10},{150, 100, 10, 10},{200, 150, 10, 10},{250, 200, 10, 10},{300, 250, 10, 10},
    {350, 300, 10, 10} ,{400, 350, 10, 10},{450, 400, 10, 10} ,{500, 450, 10, 10},
    {600, 500, 10, 60},
    {550, 550, 50, 10},
    
    {900, 0, 100, SCREEN_HEIGHT - 20},
    {900, SCREEN_HEIGHT + 17, 99, 50},
    {1150, 200, 50,SCREEN_HEIGHT - 200},
    {1000, 200, 40, 20},
    {1090, 200, 60, 20}
    
};

// エンディング
Block end[] = {
    //地面の設定
    {-1, SCREEN_HEIGHT - 10, SCREEN_WIDTH, 10},
    {-2, 0, 1, SCREEN_HEIGHT},
    {SCREEN_WIDTH, 0, 1, SCREEN_HEIGHT}
};


bool reachedGoal = false;  // ゴール到達フラグ

Map titleMap = { title, sizeof(title) / sizeof(Block) };
Map stage1Map = { stage1, sizeof(stage1) / sizeof(Block) };
Map stage2Map = { stage2, sizeof(stage2) / sizeof(Block) };
Map stage3Map = { stage3, sizeof(stage3) / sizeof(Block) };
Map stage4Map = { stage4, sizeof(stage4) / sizeof(Block) };
Map stage5Map = { stage5, sizeof(stage5) / sizeof(Block) };
Map stage6Map = { stage6, sizeof(stage6) / sizeof(Block) };
Map stage7Map = { stage7, sizeof(stage7) / sizeof(Block) };
Map stage8Map = { stage8, sizeof(stage8) / sizeof(Block) };
Map stage9Map = { stage9, sizeof(stage9) / sizeof(Block) };
Map stage10Map = { stage10, sizeof(stage10) / sizeof(Block) };
Map endMap = { end, sizeof(end) / sizeof(Block) };

Map* currentMap = &titleMap;  // マップ初期化(タイトル)


////////// ----- 関数メニュー ----- //////////

void CreateEndRollBlocks(int scrollY, int numCredits, const wchar_t* credits[], int fontHandle)
{
    endRollBlocks.clear(); // 前のブロックをクリア

    for (int i = 0; i < numCredits; ++i) {
        // 空文字列ならスキップ
        if (wcslen(credits[i]) == 0) {
            // 空白行には空の非アクティブブロックを追加（またはスキップしてもよい）
            endRollBlocks.push_back({ 0, scrollY + i * 40, 0, 0, false });
            continue;
        }

        // ブロックの情報を追加（文字列がある行のみ）
        EndBlock b;
        b.x = SCREEN_WIDTH / 3;   // DrawStringと同じXに揃える
        b.y = scrollY + i * 40;
        b.w = GetDrawStringWidthToHandle(credits[i], wcslen(credits[i]), fontHandle);               // 横幅（適宜調整）
        b.h = 40;                 // 高さ（1行分）
        b.active = true;

        endRollBlocks.push_back(b);
    }
}



// フルスクリーン変更
void ScreenChange(bool fullScreen)
{
    ChangeWindowMode(fullScreen);
}
// プレイヤー＆ワイヤーのリセット
void Reset(Player& player)
{
    // プレイヤー初期化（リセット）
    player.x = 100;
    player.y = 600;
    player.vx = 0;
    player.vy = 0;
    player.direction = 1;
    player.onGround = false;
    player.idleAnimCounter = 0;

    // ワイヤーリセット
    wire.active = false;
    wire.triggered = false;
    wire.cooldownTimer = 0;
    wire.duration = 0;
    wire.drawCounter = 0;
}

// プレイヤーの移動処理＆重力
void UpdatePlayerMovement(Player& player)
{
    const float moveAccel = 0.5f;
    const float maxSpeed = 3.0f;
    const float frictionAir = 0.95f;

    bool isWalking = false;

    if (CheckHitKey(KEY_INPUT_LEFT) || CheckHitKey(KEY_INPUT_A)) {
        player.vx -= moveAccel;
        if (player.vx < -maxSpeed) player.vx = -maxSpeed;
        player.direction = -1;  // 左に移動中
        isWalking = true;
    }
    else if (CheckHitKey(KEY_INPUT_RIGHT) || CheckHitKey(KEY_INPUT_D)) {
        player.vx += moveAccel;
        if (player.vx > maxSpeed) player.vx = maxSpeed;
        player.direction = 1;  // 右に移動中
        isWalking = true;
    }
    else {
        if (!player.onGround) {
            player.vx *= frictionAir;
            if (fabs(player.vx) < 0.1f) {
                player.vx = 0;
            }
        }
        else {
            player.vx = 0;
        }
    }

    if ((CheckHitKey(KEY_INPUT_LEFT) || CheckHitKey(KEY_INPUT_A)) ||
        (CheckHitKey(KEY_INPUT_RIGHT) || CheckHitKey(KEY_INPUT_D))) {
        // 歩いている状態なのでカウンタ増加
        player.walkAnimCounter++;
    }
    else {
        player.walkAnimCounter = 0;  // 歩いてない時はリセット
    }

    // ジャンプ
    if ((CheckHitKey(KEY_INPUT_SPACE) || CheckHitKey(KEY_INPUT_UP)) || CheckHitKey(KEY_INPUT_W)) {
        if (player.onGround) {
            player.vy = -5;
            player.onGround = false;
            StopSoundMem(jampSound);
            PlaySoundMem(jampSound, DX_PLAYTYPE_BACK);
            // ジャンプエフェクトの開始
            if (player.jumpEffectTimer == 0) {
                player.jumpStartX = player.x;  // ジャンプ開始時のX座標を保存
                player.jumpStartY = player.y;  // ジャンプ開始時のY座標を保存
                player.jumpEffectTimer = 10;  // エフェクトを表示秒数
            }
        }
    }

    // 画面の下に出た場合、スタート地点にリセット
    if (player.y > SCREEN_HEIGHT) {
        StopSoundMem(deathSound);
        PlaySoundMem(deathSound, DX_PLAYTYPE_BACK);
        Reset(player);
    }

    // 重力
    player.vy += 0.1f;

    // 呼吸アニメのカウンタ更新
    if (fabs(player.vx) < 0.1f && player.onGround) {
        player.idleAnimCounter++;
    }
    else {
        player.idleAnimCounter = 0;  // 動いたら止める
    }
    // 歩行音の再生制御
    const bool isActuallyMoving = fabs(player.vx) > 0.5f;  // 速度が十分あるとき
    if (isActuallyMoving && player.onGround && CheckSoundMem(walkSound) == 0) {
        PlaySoundMem(walkSound, DX_PLAYTYPE_LOOP, TRUE);
    }
    else if ((!isActuallyMoving || !player.onGround) && CheckSoundMem(walkSound) == 1) {
        StopSoundMem(walkSound);
    }
}

// ワイヤーが打てる場所かを確認する関数
bool CheckHitWireTarget(float mouseX, float mouseY, const Block* ground, int blockCount, Player& player) {
    for (int i = 0; i < blockCount; i++) {
        // 白い四角（ブロック）内に位置があるかを確認
        if (mouseX >= ground[i].x && mouseX <= ground[i].x + ground[i].w &&
            mouseY >= ground[i].y && mouseY <= ground[i].y + ground[i].h) 
        {
            int mousepointX, mousepointY;

            GetMousePoint(&mousepointX, &mousepointY);

            float px = player.x + player.w / 2;
            float py = player.y + player.h / 2;
            float dx = mouseX - px;
            float dy = mouseY - py;
            float distance = sqrtf(dx * dx + dy * dy);
            const float maxWireDistance = 800.0f;
            if (distance <= maxWireDistance)
            {
                if (wire.cooldownTimer == 0)
                {
                    return true;  // ワイヤーを打てる場所
                }
            }
        }
    }
    return false;  // ワイヤーを打てない場所
}

// プレイヤー判定
void ResolveCollision(Player& player, const Block& block)
{
    if (player.vy > 0 && player.y + player.h <= block.y + player.vy) {
        player.y = block.y - player.h;
        player.vy = 0;
        player.onGround = true;
        player.jumpStartX = 0;
        player.jumpStartY = 0;
    }
    else if (player.vy < 0 && player.y >= block.y + block.h + player.vy) {
        player.y = block.y + block.h;
        player.vy = 0;
    }
    else if (player.vx > 0 && player.x + player.w <= block.x + player.vx) {
        player.x = block.x - player.w;
        player.vx = 0;
    }
    else if (player.vx < 0 && player.x >= block.x + block.w + player.vx) {
        player.x = block.x + block.w;
        player.vx = 0;
    }
}

// エンドロールテキストとプレイヤーの当たり判定
void ResolveCollision(Player& player, const EndBlock& block)
{
    if (player.vy > 0 && player.y + player.h <= block.y + player.vy) {
        player.y = block.y - player.h;
        player.vy = 0;
        player.onGround = true;
        player.jumpStartX = 0;
        player.jumpStartY = 0;
    }
    else if (player.vy < 0 && player.y >= block.y + block.h + player.vy) {
        player.y = block.y + block.h;
        player.vy = 0;
    }
    else if (player.vx > 0 && player.x + player.w <= block.x + player.vx) {
        player.x = block.x - player.w;
        player.vx = 0;
    }
    else if (player.vx < 0 && player.x >= block.x + block.w + player.vx) {
        player.x = block.x + block.w;
        player.vx = 0;
    }
}


// ワイヤー処理
void UpdateWire(Player& player, Wire& wire, const Block* blocks, int blockCount)
{
    if ((GetMouseInput() & MOUSE_INPUT_LEFT) && !wire.triggered && wire.cooldownTimer <= 0) {
        int mouseX, mouseY;
        GetMousePoint(&mouseX, &mouseY);

        float px = player.x + player.w / 2;
        float py = player.y + player.h / 2;
        float dx = mouseX - px;
        float dy = mouseY - py;
        float distance = sqrtf(dx * dx + dy * dy);
        const float maxWireDistance = 800.0f;

        if (distance <= maxWireDistance && CheckHitWireTarget((float)mouseX, (float)mouseY, blocks, blockCount, player)) {
            wire.targetX = (float)mouseX;
            wire.targetY = (float)mouseY;
            wire.active = true;
            wire.triggered = true;
            wire.cooldownTimer = 180;
            wire.duration = 10; 
            wire.drawCounter = 20;
            StopSoundMem(wireSound);
            PlaySoundMem(wireSound, DX_PLAYTYPE_BACK);
        }
    }

    if (wire.cooldownTimer > 0) {
        wire.cooldownTimer--;
    }

    if (wire.active) {
        float dx = wire.targetX - (player.x + player.w / 2);
        float dy = wire.targetY - (player.y + player.h / 2);
        float dist = sqrtf(dx * dx + dy * dy);

        if (dist > 1.0f) {
            dx /= dist;
            dy /= dist;
            const float pullStrength = 1.0f;
            const float yDamping = 1.0f;

            player.vx += dx * pullStrength;
            player.vy += dy * pullStrength * yDamping;

            const float maxSpeed = 10.0f;
            if (player.vx < -(maxSpeed * 2)) player.vx = -(maxSpeed * 2);
            if (player.vx > (maxSpeed * 2)) player.vx = (maxSpeed * 2);
            if (player.vy < -maxSpeed) player.vy = -maxSpeed;
            if (player.vy > maxSpeed) player.vy = maxSpeed;
        }

        wire.duration--;
        if (wire.duration <= 0) {
            wire.active = false;
            wire.triggered = false;
        }
    }
}

// 当たり判定
static bool CheckCollision(const Player& p, const Block& b) {
    return (p.x < b.x + b.w && p.x + p.w > b.x &&
        p.y < b.y + b.h && p.y + p.h > b.y);
}
// 当たり判定(エンドロール)
static bool CheckCollision(const Player& p, const EndBlock& b) {
    return (p.x < b.x + b.w && p.x + p.w > b.x &&
        p.y < b.y + b.h && p.y + p.h > b.y);
}


// ゴール地点との衝突判定
bool CheckGoalCollision(const Player& p, const Goal& g) {
    return (p.x < g.x + g.w && p.x + p.w > g.x &&
        p.y < g.y + g.h && p.y + p.h > g.y);
}

// プレイヤーの移動処理とワイヤー処理、当たり判定
void UpdateStage(Player& player, Wire& wire, const Map& currentMap)
{
    int blockCount = currentMap.blockCount;

    // プレイヤー移動処理
    UpdatePlayerMovement(player);
    // ワイヤー処理
    UpdateWire(player, wire, currentMap.blocks, blockCount);

    // 位置更新
    player.x += player.vx;
    player.y += player.vy;

    // 地面フラグ初期化
    player.onGround = false;

    // 通常ブロックとの当たり判定
    for (int i = 0; i < blockCount; i++) {
        if (CheckCollision(player, currentMap.blocks[i])) {
            ResolveCollision(player, currentMap.blocks[i]);
        }
    }

    // エンドロールブロックとの当たり判定
    for (int i = 0; i < (int)endRollBlocks.size(); i++) {
        if (!endRollBlocks[i].active) continue;

        // EndBlock → Block に一時変換
        Block b = {
            (float)endRollBlocks[i].x,
            (float)endRollBlocks[i].y,
            (float)endRollBlocks[i].w,
            (float)endRollBlocks[i].h
        };

        if (CheckCollision(player, b)) {
            // 通常の「上から着地」処理
            if (player.vy > 0 && player.y + player.h <= b.y + player.vy) {
                player.y = b.y - player.h;
                player.vy = 0;
                player.onGround = true;
            }
            // スクロールで押し上げられて埋まるケース
            else if (player.vy >= 0 && player.y + player.h > b.y && player.y < b.y) {
                player.y = b.y - player.h;
                player.vy = 0;
                player.onGround = true;
            }
            // 下からぶつかった場合
            else if (player.vy < 0 && player.y < b.y + b.h && player.y + player.h > b.y + b.h) {
                // プレイヤーの頭がブロックの底にぶつかったと判断して位置調整
                player.y = b.y + b.h;
                player.vy = 0;
            }
            // 右からぶつかった場合
            else if (player.vx < 0 && player.x < b.x + b.w && player.x + player.w > b.x + b.w) {
                // プレイヤーの左側がブロックの右側にぶつかったと判断して位置調整
                player.x = b.x + b.w + 1;
                player.vx = 0;
            }
            // 左からぶつかった場合
            else if (player.vx > 0 && player.x + player.w > b.x && player.x < b.x) {
                // プレイヤーの右側がブロックの左側にぶつかったと判断して位置調整
                player.x = b.x - player.w - 1;
                player.vx = 0;
            }
        }
    }
}



////////// ----- 描画処理関数 ----- //////////

void DrawPlayer(Player& player) {
    float breathingOffset = 0.0f;
    float walkOffsetX = 0.0f;
    float walkOffsetY = 0.0f;
    float slowFactor = 0.1f;  // 小さくするとゆっくりになる

    if (player.onGround) {
        if (fabs(player.vx) < 0.1f) {
            // 歩いていない → 呼吸のみ
            breathingOffset = (sinf(player.idleAnimCounter * 0.05f) * 0.5f + 0.5f) * 2.0f;
        }
        else {
            // 歩いている → 足踏みアニメ（X,Yに振動）
            walkOffsetX = sinf(player.walkAnimCounter * slowFactor) * 2.0f;
            walkOffsetY = fabs(sinf(player.walkAnimCounter * slowFactor)) * 3.0f;
        }
    }

    // プレイヤーの描画位置に歩行オフセットを追加
    int drawX = (int)(player.x + walkOffsetX);
    int drawY = (int)(player.y + breathingOffset + walkOffsetY);
    int drawH = player.h;

    // 目の描画位置も調整
    int eyeWidth = 4;
    int eyeHeight = 8;
    if (wire.drawCounter > 0) {
        drawH -= 4;
        drawY += 4;
        eyeWidth = 8;
        eyeHeight = 4;
    }

    int eyeOffsetX = 10;
    int eyeOffsetY = 8;
    int eyeX = drawX + player.w / 2 + (player.direction < 0 ? -eyeOffsetX : eyeOffsetX);
    int eyeY = drawY + drawH / 2 - eyeOffsetY;

    // プレイヤー本体
    DrawBox(drawX, drawY, drawX + player.w, drawY + drawH, GetColor(255, 255, 255), TRUE);

    // 目
    DrawBox(eyeX - eyeWidth / 2, eyeY - eyeHeight / 2,
        eyeX + eyeWidth / 2, eyeY + eyeHeight / 2, GetColor(0, 0, 0), TRUE);

    // ジャンプエフェクト
    if (player.jumpEffectTimer > 0) {
        player.jumpEffectTimer--;
        for (int i = 0; i < 5; i++) {
            int x = player.jumpStartX + rand() % 37 - 5;
            int y = player.jumpStartY + player.h + rand() % 10 - 5;
            DrawCircle(x, y, 3, GetColor(200, 200, 200), true);
        }
        player.jumpEffectTimer = 0;
    }
}

// ステージの描画
void DrawBlocks(const Block* blocks, int blockCount) {
    for (int i = 0; i < blockCount; i++) {
        DrawBox((int)blocks[i].x, (int)blocks[i].y,
            (int)(blocks[i].x + blocks[i].w),
            (int)(blocks[i].y + blocks[i].h),
            GetColor(255, 255, 255), TRUE);
    }
}

// ゴールの描画
void DrawGoal(const Goal& goal) {
    DrawBox((int)goal.x, (int)goal.y,
        (int)(goal.x + goal.w),
        (int)(goal.y + goal.h),
        GetColor(255, 255, 0), TRUE);
}

// ワイヤーの描画
void DrawWire(const Player& player, Wire& wire) {  // 引数を Wire& に変更
    // durationが0より大きければ描画処理
    if (wire.duration > 0 || wire.drawCounter > 0) {
        // durationが終了した場合でも、drawCounterが残っていればワイヤーを描画する
        if (wire.duration <= 0) {
            // 描画カウンタが残っている場合
            wire.drawCounter--; // 描画フレームを減少
        }

        // ワイヤーを描画
        DrawLine((int)(player.x + player.w / 2), (int)(player.y + player.h / 2),
            (int)wire.targetX, (int)wire.targetY,GetColor(0, 255, 0));
    }
}

// カーソル描画
void DrawMouseCursorIndicator(const Block* ground, int blockCount, Player& player) {
    int mouseX, mouseY;
    GetMousePoint(&mouseX, &mouseY);

    // ワイヤーを打てるかどうかをチェック
    bool canShootWire = CheckHitWireTarget((float)mouseX, (float)mouseY, ground, blockCount, player);

    // 色を決定（打てるなら緑、打てないなら赤）
    int color = canShootWire ? GetColor(0, 255, 0) : GetColor(255, 0, 0);

    // マウス位置に円を描画
    DrawCircle(mouseX, mouseY, 5, color, TRUE);
}


// クールタイム描画
void DrawCooldown(Player& player, const Wire& wire) {
    if (wire.cooldownTimer > 0) {
        float cooldownSec = wire.cooldownTimer / 60.0f;

        // プレイヤーの四角内に収めるため、表示位置をプレイヤーの中央に調整
        int x = (int)(player.x + player.w / 2) - 12;  // プレイヤーの中心に近い位置に表示
        int y = (int)(player.y + player.h / 2) - 40;  // プレイヤーの中央に少し上に表示

        // 数字のみを少数第1位まで表示（数字が中央に収まるように調整）
        DrawFormatString(x, y, GetColor(255, 0, 0), L"%.1f", cooldownSec);
    }
}

// ステージの描画処理
void DrawStage(const Map* currentMap, Player& player, Wire& wire, const Goal& goal)
{
    int blockCount = currentMap->blockCount;
    // 描画
    DrawBlocks(currentMap->blocks, blockCount);  // ブロック
    if (gameState != STATE_END)
    {
        DrawGoal(goal);                              // ゴール
        DrawWire(player, wire);
    }
    if (gameState != STATE_STAGE_CLEAR) // クリア画面では表示しない
    {
        DrawPlayer(player);                      // プレイヤー
        DrawCooldown(player, wire);              // クールタイム
    }
    
    DrawMouseCursorIndicator(currentMap->blocks, blockCount, player);// カーソル
}

// ----- ステージ処理諸々関数 ----- //
void PlayStage(int stageNum, Player& player, Wire& wire, Map& currentMap, Goal& goal)
{
    UpdateStage(player, wire, currentMap);

    DrawStage(&currentMap, player, wire, goal);
    wchar_t stageStr[20];
    if (gameState != STATE_END)
    {
        swprintf(stageStr, 20, L"ステージ %d", stageNum);
        DrawString(10, 10, stageStr, GetColor(255, 255, 0));
        DrawString(10, 30, L"ポーズ: P", GetColor(255, 255, 0));

        if (CheckHitKey(KEY_INPUT_P)) {
            previousGameState = gameState;
            gameState = STATE_PAUSE;
        }

        if (CheckGoalCollision(player, goal) && gameState != STATE_END) {
            if (stageNum < 10) {
                stageCleared[stageNum] = true; // 次のステージ解放
            }
            StopSoundMem(walkSound);  // ゴール時に歩行音を止める
            clearTimer = 180; // 2秒演出
            gameState = STATE_STAGE_CLEAR;
        }
    }
}




int WINAPI WinMain(
    _In_ HINSTANCE hInstance,
    _In_opt_ HINSTANCE hPrevInstance,
    _In_ LPSTR lpCmdLine,
    _In_ int nCmdShow)
{
    // 画面やタイトルの設定
    SetGraphMode(SCREEN_WIDTH, SCREEN_HEIGHT, 32);
    SetMainWindowText(L"HOOKING_BOX");
    if (DxLib_Init() == -1) return -1;

    Player player = { 100, 600, 32, 32, 0, 0, false };

    // タイトルロゴ
    titleImg = LoadGraph(L"タイトル.png");  // 画像を読み込む
    if (titleImg == -1) {
        MessageBox(NULL, L"背景画像の読み込みに失敗しました。", L"エラー", MB_OK);
        return -1;
    }
    // ステージクリアロゴ
    clearImg = LoadGraph(L"ステージクリア.png");  // 画像を読み込む
    if (clearImg == -1) {
        MessageBox(NULL, L"背景画像の読み込みに失敗しました。", L"エラー", MB_OK);
        return -1;
    }
    // ロゴ画像
    logoImg = LoadGraph(L"LOGO.png");  // 画像を読み込む
    if (logoImg == -1) {
        MessageBox(NULL, L"背景画像の読み込みに失敗しました。", L"エラー", MB_OK);
        return -1;
    }
    // SEの取得
    jampSound = LoadSoundMem(L"ジャンプ.mp3");
    if (jampSound == -1) {
        MessageBox(NULL, L"サウンドの読み込みに失敗しました", L"エラー", MB_OK);
        return -1;
    }
    deathSound = LoadSoundMem(L"デス.mp3");
    if (deathSound == -1) {
        MessageBox(NULL, L"サウンドの読み込みに失敗しました", L"エラー", MB_OK);
        return -1;
    }
    wireSound = LoadSoundMem(L"ワイヤー.mp3");
    if (deathSound == -1) {
        MessageBox(NULL, L"サウンドの読み込みに失敗しました", L"エラー", MB_OK);
        return -1;
    }
    selectSound = LoadSoundMem(L"ステージセレクト.mp3");
    if (selectSound == -1) {
        MessageBox(NULL, L"サウンドの読み込みに失敗しました", L"エラー", MB_OK);
        return -1;
    }
    openSound = LoadSoundMem(L"オープン.mp3");
    if (openSound == -1) {
        MessageBox(NULL, L"サウンドの読み込みに失敗しました", L"エラー", MB_OK);
        return -1;
    }
    goalSound = LoadSoundMem(L"ゴール.mp3");
    if (goalSound == -1) {
        MessageBox(NULL, L"サウンドの読み込みに失敗しました", L"エラー", MB_OK);
        return -1;
    }
    walkSound = LoadSoundMem(L"歩く.mp3");
    if (walkSound == -1) {
        MessageBox(NULL, L"サウンドの読み込みに失敗しました", L"エラー", MB_OK);
        return -1;
    }
    titleBGM = LoadSoundMem(L"タイトル.mp3");
    if (titleBGM == -1) {
        MessageBox(NULL, L"サウンドの読み込みに失敗しました", L"エラー", MB_OK);
        return -1;
    }
    stageBGM = LoadSoundMem(L"ステージ.mp3");
    if (stageBGM == -1) {
        MessageBox(NULL, L"サウンドの読み込みに失敗しました", L"エラー", MB_OK);
        return -1;
    }
    endBGM = LoadSoundMem(L"エンディング.mp3");
    if (endBGM == -1) {
        MessageBox(NULL, L"サウンドの読み込みに失敗しました", L"エラー", MB_OK);
        return -1;
    }

    int stageSelectionIndex = 0;  // 選択中のステージ
    int stageSelectInputCooldown = 0;  // ステージ選択入力のクールタイム

    // --- ゲーム開始 --- //
    while (ScreenFlip() == 0 && ProcessMessage() == 0 && ClearDrawScreen() == 0 && CheckHitKey(KEY_INPUT_ESCAPE) == 0)
    {
        // --- ゲームロゴ --- //
        if (gameState == STATE_LOGO)
        {
            timer++;
            // フェードイン
            if (timer < FADE_IN_TIME) {
                alpha = 255 * timer / FADE_IN_TIME;
            }
            // 待機
            else if (timer < FADE_IN_TIME + WAIT_TIME) {
                alpha = 255;
            }
            // フェードアウト
            else if (timer < FADE_IN_TIME + WAIT_TIME + FADE_OUT_TIME) {
                int t = timer - (FADE_IN_TIME + WAIT_TIME);
                alpha = 255 - (255 * t / FADE_OUT_TIME);
            }
            SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
            DrawGraph(400, 100, logoImg, TRUE);
            SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
            // ロゴ終了 → タイトルへ
            if (timer >= FADE_IN_TIME + WAIT_TIME + FADE_OUT_TIME) {
                timer = 0;
                gameState = STATE_TITLE;
            }
        }
        // --- ポーズ画面 --- //
        if (gameState == STATE_PAUSE)
        {
            DrawBox(SCREEN_WIDTH / 3, SCREEN_HEIGHT / 3, 950, 600, GetColor(255, 255, 255), false);
            DrawString(SCREEN_WIDTH / 2 - 20, SCREEN_HEIGHT / 2 - 30, L"PAUSE", GetColor(255, 255, 0));
            DrawString(SCREEN_WIDTH / 2 - 200, SCREEN_HEIGHT / 2, L"R: リスタート   T: タイトルに戻る   B: 戻る", GetColor(255, 255, 255));
            DrawString(SCREEN_WIDTH / 2 - 100, SCREEN_HEIGHT / 2 + 50, L"F: フルスクリーン切り替え", GetColor(255, 255, 255));

            if (CheckHitKey(KEY_INPUT_R)) { // ステージリスタート
                Reset(player);
                gameState = previousGameState;
            }
            else if (CheckHitKey(KEY_INPUT_T)) { //タイトルに戻る
                gameState = STATE_TITLE;
                currentMap = &titleMap;
                Reset(player);
            }
            else if (CheckHitKey(KEY_INPUT_B)) { //ポーズ画面を閉じる
                gameState = previousGameState;
            }
            else if (CheckHitKey(KEY_INPUT_F)) // Fキーでフルスクリーンのオンオフ切り替え
            {
                if (fullScreen == false)
                {
                    fullScreen = true;
                    ScreenChange(fullScreen);
                    WaitTimer(180);
                }
                else
                {
                    fullScreen = false;
                    ScreenChange(fullScreen);
                    WaitTimer(180);
                 }
            }
            clearImg = LoadGraph(L"ステージクリア.png");  // 画像を読み込む
        }

        // --- タイトル画面 --- //
        if (gameState == STATE_TITLE)
        {
            StopSoundMem(stageBGM);
            StopSoundMem(endBGM); 
            if (CheckSoundMem(titleBGM) == 0) {
                PlaySoundMem(titleBGM, DX_PLAYTYPE_LOOP, TRUE);
            }


            UpdateStage(player, wire, *currentMap);

            // Sキーが押されたらステージセレクト
            if (CheckHitKey(KEY_INPUT_S)) {
                StopSoundMem(openSound);
                PlaySoundMem(openSound, DX_PLAYTYPE_BACK);
                gameState = STATE_STAGE_SELECT;
            }

            // Pキーが押されたらポーズ画面
            if (CheckHitKey(KEY_INPUT_P)) {
                StopSoundMem(openSound);
                PlaySoundMem(openSound, DX_PLAYTYPE_BACK);
                previousGameState = gameState;
                gameState = STATE_PAUSE;
            }

            // Qキーが押されたらゲームスタート
            if (CheckHitKey(KEY_INPUT_Q)) {
                StopSoundMem(titleBGM);
                gameState = STATE_PLAY1;
                currentMap = &stage1Map; // マップをステージ1に切り替え
                Reset(player);
            }

            // デバッグ用エンドロール
            if (CheckHitKey(KEY_INPUT_E)) {
                gameState = STATE_END;
                currentMap = &endMap; // マップをステージ1に切り替え
                Reset(player);
            }
            // ステージ描画
            DrawStage(currentMap, player, wire, goal);
            // タイトル描画
            DrawGraph(SCREEN_WIDTH / 2 - 320, 0, titleImg, TRUE);
            DrawString(SCREEN_WIDTH - 300, SCREEN_HEIGHT / 2 + 50, L"[S] キーを押してステージセレクト", GetColor(0, 255, 255));
            DrawString(SCREEN_WIDTH / 2 - 120, SCREEN_HEIGHT / 2, L"[Q] キーを押してゲームスタート！", GetColor(255, 255, 0));
            DrawString(SCREEN_WIDTH - 200, SCREEN_HEIGHT - 150, L"ゴールを目指す ↓", GetColor(255, 255, 0));
            // 操作説明
            DrawString(SCREEN_WIDTH - 1400, SCREEN_HEIGHT - 450, L"======== 操作説明 ========", GetColor(0, 255, 255));
            DrawString(SCREEN_WIDTH - 1400, SCREEN_HEIGHT - 400, L"ジャンプ: [W] または [UP] または [SPACE]", GetColor(0, 255, 255));
            DrawString(SCREEN_WIDTH - 1400, SCREEN_HEIGHT - 350, L"左: [A] または [LEFT]", GetColor(0, 255, 255));
            DrawString(SCREEN_WIDTH - 1400, SCREEN_HEIGHT - 300, L"右: [D] または [RIGHT]", GetColor(0, 255, 255));
            DrawString(SCREEN_WIDTH - 1400, SCREEN_HEIGHT - 250, L"ワイヤー: 左クリック", GetColor(0, 255, 255));
            DrawString(SCREEN_WIDTH - 1400, SCREEN_HEIGHT - 200, L"==========================", GetColor(0, 255, 255));
        }

        // --- ステージ選択画面 --- //
        if (gameState == STATE_STAGE_SELECT)
        {
            const int stageCount = 10;      // ステージ数
            const int stagesPerRow = 5;     // 1行に表示するステージ数
            const int stageRows = 3;        // 最大行数

            // クールタイム更新
            if (stageSelectInputCooldown > 0) {
                stageSelectInputCooldown--;
            }

            // ← / → 入力（クールタイムつき）
            if (stageSelectInputCooldown == 0) {
                if (CheckHitKey(KEY_INPUT_LEFT)) {
                    do {
                        stageSelectionIndex = (stageSelectionIndex - 1 + stageCount) % stageCount;
                    } while (!stageCleared[stageSelectionIndex]);
                    stageSelectInputCooldown = 20;
                    StopSoundMem(selectSound);
                    PlaySoundMem(selectSound, DX_PLAYTYPE_BACK);
                }
                if (CheckHitKey(KEY_INPUT_RIGHT)) {
                    do {
                        stageSelectionIndex = (stageSelectionIndex + 1) % stageCount;
                    } while (!stageCleared[stageSelectionIndex]);
                    stageSelectInputCooldown = 20;
                    StopSoundMem(selectSound);
                    PlaySoundMem(selectSound, DX_PLAYTYPE_BACK);
                }
            }

            // Enterキーで決定
            if (CheckHitKey(KEY_INPUT_RETURN)) {
                StopSoundMem(titleBGM);
                if (stageCleared[stageSelectionIndex]) {
                    switch (stageSelectionIndex) {
                    case 0: gameState = STATE_PLAY1; currentMap = &stage1Map; break;
                    case 1: gameState = STATE_PLAY2; currentMap = &stage2Map; break;
                    case 2: gameState = STATE_PLAY3; currentMap = &stage3Map; break;
                    case 3: gameState = STATE_PLAY4; currentMap = &stage4Map; break;
                    case 4: gameState = STATE_PLAY5; currentMap = &stage5Map; break;
                    case 5: gameState = STATE_PLAY6; currentMap = &stage6Map; break;
                    case 6: gameState = STATE_PLAY7; currentMap = &stage7Map; break;
                    case 7: gameState = STATE_PLAY8; currentMap = &stage8Map; break;
                    case 8: gameState = STATE_PLAY9; currentMap = &stage9Map; break;
                    case 9: gameState = STATE_PLAY10; currentMap = &stage10Map; break;
                    }
                    Reset(player);
                }
            }

            // 背景描画やステージイメージなど（必要に応じて）
            DrawString(SCREEN_WIDTH / 2 - 70, 300, L"STAGE SELECT", GetColor(255, 255, 0));

            const wchar_t* stageNames[] = {
                L"STAGE 1", L"STAGE 2", L"STAGE 3", L"STAGE 4", L"STAGE 5",
                L"STAGE 6", L"STAGE 7", L"STAGE 8", L"STAGE 9", L"STAGE 10"
            };

            // ステージを行ごとに表示
            for (int i = 0; i < stageCount; i++) {
                // 行と列を計算
                int row = i / stagesPerRow;  // 行（0行目、1行目）
                int col = i % stagesPerRow;  // 列（1行目の0列目、1列目、2列目…）

                // 表示位置の計算
                int x = SCREEN_WIDTH / 2 - 300 + col * 120;  // 横方向に並べる
                int y = SCREEN_HEIGHT / 2 + row * 60;       // 縦方向に行をずらす

                // ステージの色を選択
                int color;
                if (!stageCleared[i]) {
                    color = GetColor(100, 100, 100);  // 選択不可（グレー）
                }
                else if (i == stageSelectionIndex) {
                    color = GetColor(255, 0, 0);      // 選択中（赤）
                }
                else {
                    color = GetColor(255, 255, 255);  // 通常（白）
                }

                // ステージのボックスと名前の描画
                DrawBox(x - 10, y - 10, x + 110, y + 40, color, FALSE);
                DrawString(x, y, stageNames[i], color);
            }

            DrawString(SCREEN_WIDTH / 2 - 140, SCREEN_HEIGHT - 80, L"← → で選択 / Enterで決定 / Bで戻る", GetColor(255, 255, 255));

            // Bでタイトルに戻る
            if (CheckHitKey(KEY_INPUT_B)) {
                gameState = STATE_TITLE;
            }
        }

        // ----- ステージプレイ中 ----- //
        if (gameState >= STATE_PLAY1 && gameState <= STATE_PLAY10)
        {
            StopSoundMem(titleBGM);
            StopSoundMem(endBGM);
            if (CheckSoundMem(stageBGM) == 0) {
                PlaySoundMem(stageBGM, DX_PLAYTYPE_LOOP, TRUE);
            }
            int stageNum = gameState - STATE_PLAY1 + 1;  // 1～15のステージ番号に変換
            PlayStage(stageNum, player, wire, *currentMap, goal);
            if (stageNum == 2)
            {
                DrawString(SCREEN_WIDTH - 1300, SCREEN_HEIGHT - 350, L"マウスクリックでワイヤーが使えるよ！", GetColor(0, 255, 255));
                DrawString(SCREEN_WIDTH - 610, SCREEN_HEIGHT - 550, L"ワイヤーを使って大ジャンプ！", GetColor(0, 255, 255));
            }
            if (stageNum == 3)
            {
                DrawString(SCREEN_WIDTH - 1300, SCREEN_HEIGHT - 700, L"ジャンプ中にワイヤーを使うと...？", GetColor(0, 255, 255));

            }
        }

        // ----- エンディング ----- //
        if (gameState == STATE_END)
        {
            StopSoundMem(titleBGM);
            StopSoundMem(stageBGM);
            if (CheckSoundMem(endBGM) == 0) {
                PlaySoundMem(endBGM, DX_PLAYTYPE_LOOP, TRUE);
            }
            if (!endRollBlocksCreated) {
                int font = CreateFontToHandle(L"ＭＳ ゴシック", 24, 1); // 必要に応じて設定
                CreateEndRollBlocks(creditScrollY, numCredits, credits,font);
                endRollBlocksCreated = true;
            }
            // プレイ後処理
            int stageNum = gameState - STATE_PLAY1 + 1;
            PlayStage(stageNum, player, wire, *currentMap, goal);

            int startY = creditScrollY / 2;

            // ブロックのY座標を更新して描画
            for (int i = 0; i < (int)endRollBlocks.size(); i++) {
                endRollBlocks[i].y = startY + i * 40;
            }

            // スクロール描画
            
            for (int i = 0; i < numCredits; i++) {
                DrawString(SCREEN_WIDTH / 3, startY + i * 40, credits[i], GetColor(0, 255, 255));
            }

            // スクロール速度調整
            creditScrollY -= 1; // スクロール速度

            // スタッフロールがすべて上に消えたらタイトルへ戻る
            if (creditScrollY + numCredits * 40 < 0) {
                gameState = STATE_TITLE;
                currentMap = &titleMap;
                Reset(player);
                creditScrollY = SCREEN_HEIGHT; // 次の表示のためにリセット

                endRollBlocksCreated = false;
            }
        }


        // ----- ステージクリア ----- // (毎ステージ呼ばれる)
        if (gameState == STATE_STAGE_CLEAR) {
            if (!clearSEPlayed) {
                PlaySoundMem(goalSound, DX_PLAYTYPE_BACK);
                clearSEPlayed = true;
            }
            // 透明度フェードイン・アウトのループ
            if (clearImgAlphaIncreasing) {
                clearImgAlpha += clearImgAlphaSpeed;
                if (clearImgAlpha >= 255) {
                    clearImgAlpha = 255;
                    clearImgAlphaIncreasing = false;
                }
            }
            else {
                    clearImgAlpha -= clearImgAlphaSpeed;
                if (clearImgAlpha <= 100) {  // 100ぐらいまで戻すイメージ
                    clearImgAlpha = 100;
                    clearImgAlphaIncreasing = true;
                }
            }

            // 拡大縮小のループ
            clearImgScale += clearImgScaleSpeed;
            if (clearImgScale > 1.1f || clearImgScale < 0.9f) {
                clearImgScaleSpeed = -clearImgScaleSpeed;
            }

            // アニメーション中の処理
            if (clearAnimating) {
                clearAnimY -= 1.0f;               // 少しずつ上に浮かぶ
                clearAlpha -= 5.0f;               // 徐々に透明に
                if (clearAlpha <= 0.0f) {
                    clearAlpha = 0.0f;
                    clearAnimating = false;       // アニメーション終了
                }
            }
            DrawStage(currentMap, player, wire, goal);
            // プレイヤー描画（浮かびながら透明化）
            SetDrawBlendMode(DX_BLENDMODE_ALPHA, (int)clearAlpha);
            DrawBox(player.x, player.y + (int)clearAnimY,
                player.x + player.w, player.y + player.h + (int)clearAnimY,
                GetColor(255, 255, 255), TRUE);
            // clearImg描画（拡大縮小＆透明度）
            int w_org, h_org;
            GetGraphSize(clearImg, &w_org, &h_org);

            int w = (int)(w_org * clearImgScale);
            int h = (int)(h_org * clearImgScale);
            int x = SCREEN_WIDTH / 2 - w / 2;
            int y = SCREEN_HEIGHT / 2 - h / 2;

            SetDrawBlendMode(DX_BLENDMODE_ALPHA, clearImgAlpha);
            DrawExtendGraph(x, y, x + w, y + h, clearImg, TRUE);
            SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);


            clearTimer--;
            if (clearTimer <= 0) {
                // アニメーション変数の初期化
                clearAnimY = 0.0f;         // Y座標オフセット
                clearAlpha = 255.0f;       // 透明度
                clearAnimating = true;     // 演出中フラグ
                clearAnimY = 0.0f;
                clearAlpha = 255.0f;
                clearAnimating = true;
                clearImgScale = 1.0f;
                clearImgScaleSpeed = 0.005f;
                clearImgAlpha = 0;
                clearImgAlphaIncreasing = true;

                // 次のステージへ
                if (gameState == STATE_STAGE_CLEAR) {
                    if (currentMap == &stage1Map) {
                        gameState = STATE_PLAY2;
                        currentMap = &stage2Map;
                    }
                    else if (currentMap == &stage2Map) {
                        gameState = STATE_PLAY3;
                        currentMap = &stage3Map;
                    }
                    else if (currentMap == &stage3Map) {
                        gameState = STATE_PLAY4;
                        currentMap = &stage4Map;
                    }
                    else if (currentMap == &stage4Map) {
                        gameState = STATE_PLAY5;
                        currentMap = &stage5Map;
                    }
                    else if (currentMap == &stage5Map) {
                        gameState = STATE_PLAY6;
                        currentMap = &stage6Map;
                    }
                    else if (currentMap == &stage6Map) {
                        gameState = STATE_PLAY7;
                        currentMap = &stage7Map;
                    }
                    else if (currentMap == &stage7Map) {
                        gameState = STATE_PLAY8;
                        currentMap = &stage8Map;
                    }
                    else if (currentMap == &stage8Map) {
                        gameState = STATE_PLAY9;
                        currentMap = &stage9Map;
                    }
                    else if (currentMap == &stage9Map) {
                        gameState = STATE_PLAY10;
                        currentMap = &stage10Map;
                    }
                    else if (currentMap == &stage10Map) {
                        gameState = STATE_END;
                        currentMap = &endMap;
                    }
                    else if (currentMap == &endMap) {
                        gameState = STATE_TITLE;
                        currentMap = &titleMap;
                    }
                    clearSEPlayed = false;
                    Reset(player);  // プレイヤーリセット
                }
            }
        }
    }
    DeleteGraph(titleImg);
    DeleteGraph(clearImg);
    DeleteSoundMem(jampSound);
    DeleteSoundMem(deathSound);
    DeleteSoundMem(wireSound);
    DeleteSoundMem(selectSound);
    DeleteSoundMem(openSound);
    DeleteSoundMem(goalSound);
    DeleteSoundMem(walkSound);
    DeleteSoundMem(titleBGM);
    DeleteSoundMem(stageBGM);
    DeleteSoundMem(endBGM);
    DxLib_End();
    return 0;
}