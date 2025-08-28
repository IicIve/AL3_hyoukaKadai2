#pragma once
#include "KamataEngine.h"

enum class Status {
	None,
	FadeIn,
	FadeOut,
};

class Fade {
private:
	KamataEngine::Sprite* sprite_ = nullptr;
	// テクスチャハンドル
	uint32_t textureHandle_ = 0;
	//現在のフェードの状態
	Status status_ = Status::FadeIn;
	//フェードの持続時間
	float duration_ = 0.0f;
	//経過時間カウンター
	float counter_ = 0.0f;


	public:
	void Initialize();
	void Update();
	void Draw();
	void Start(Status status, float duration);
	void Stop();
	bool IsFinished() const;
};
