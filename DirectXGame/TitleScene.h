#pragma once
#include "KamataEngine.h"
#include "Fade.h"
#include "Skydome.h"

//シーンのフェーズ
enum class ScenePhase {
	kFadeIn, // フェードイン
	kMain,// メイン部
	kFadeOut, // フェードアウト
};

class TitleScene {
private:
	bool finished_ = false;
	Fade* fade_ = nullptr;
	ScenePhase phase_ = ScenePhase::kFadeIn;
	// タイトル文字の3Dモデル
	KamataEngine::Model* titleModel_ = nullptr;
	// 天球の3Dモデル
	KamataEngine::Model* modelSkydome_ = nullptr;
	// 天球
	Skydome* skydome_ = nullptr;
	// ワールド変換
	KamataEngine::WorldTransform worldTransform_;
	// カメラ
	KamataEngine::Camera camera_;
	// テクスチャハンドル
	uint32_t pressSpace = 0;
	KamataEngine::Sprite* sprite_ = nullptr;

	public:
	~TitleScene();
	void Initialize();
	void Update();
	void Draw();
	bool IsFinished() const { return finished_; }
};
