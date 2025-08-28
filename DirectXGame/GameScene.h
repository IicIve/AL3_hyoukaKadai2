#pragma once
#include <KamataEngine.h>
#include <vector>
#include "Player.h"
#include "Enemy.h"
#include "Skydome.h"
#include "MapChipField.h"
#include "CameraController.h"
#include "DeathParticles.h"

using namespace KamataEngine;

//ゲームのフェーズ(型)
enum class Phase {
	kPlay,
	kDeath,
};
//ゲームの現在フェーズ
//Phase gamePhase_;

class GameScene {
private:
	// テクスチャハンドル
	uint32_t textureHandle_ = 0;

	// スプライト
	Sprite* sprite_ = nullptr;

	// プレイヤーの3Dモデル
	KamataEngine::Model* model_ = nullptr;

	// 敵キャラの3Dモデル
	KamataEngine::Model* enemyModel_ = nullptr;

	//パーティクルの3Dモデル
	KamataEngine::Model* particleModel_ = nullptr;
	
	// ブロックの3Dモデル
	KamataEngine::Model* blockModel_ = nullptr;

	//ゴールの3Dモデル
	KamataEngine::Model* GoalModel_ = nullptr;

	//天球の3Dモデル
	KamataEngine::Model* modelSkydome_ = nullptr;

	//ブロック用のワールド変換
	std::vector<std::vector<KamataEngine::WorldTransform*>> worldTransformBlocks_;
	std::vector<std::vector<KamataEngine::WorldTransform*>> worldTransformGoal_;

	// ワールド変換
	WorldTransform worldTransform_;

	//カメラ
	Camera camera_;

	//カメラコントローラ
	CameraController* cameraController_;

	// サウンドデータハンドル
	uint32_t soundDataHandle_ = 0;

	// 音声再生ハンドル
	uint32_t voiceHandle_ = 0;

	// ImGuiで値を入力する変数
	//float inputFloat3[3] = {0.0f, 0.0f, 0.0f};

	// デバッグカメラ
	DebugCamera* debugCamera_ = nullptr;
	bool isDebugCameraActive_ = false;

	//自キャラ
	Player* player_ = nullptr;

	//敵キャラ
	std::list<Enemy*> enemies_;

	//天球
	Skydome* skydome_ = nullptr;

	//マップチップフィールド
	MapChipField* mapChipField_;

	//死亡時パーティクル
	DeathParticles* deathParticles_ = nullptr;

	//gameScene終了フラグ
	bool finished_ = false;

	//クリアテキストの表示フラグ
	bool isClearText_ = false;

	int clearCount = 0;

	//ゲーム開始後1秒間無敵にする為のカウント
	float startTimer_ = 0.0f;

public:
	~GameScene();
	void Initialize();
	void GenerateBlocks();
	void Update();
	void Draw();
	//すべての当たり判定を行う
	void CheckAllCollision();
	//フェーズの切り替え
	void ChangePhase();
	//終了フラグのgetter
	bool IsFinished() const { return finished_; }
};