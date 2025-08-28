#pragma once
#include "KamataEngine.h"
#include <array>

class DeathParticles {
private:
	//KamataEngine::WorldTransform worldTransform_;
	KamataEngine::Model* particleModel_ = nullptr;
	uint32_t textureHandle_ = 0u;
	KamataEngine::Camera* camera_ = nullptr;
	//パーティクルの個数
	static inline const uint32_t kNumParticles = 8;
	std::array<KamataEngine::WorldTransform, kNumParticles> worldTransforms_;
	//消滅までの時間
	static inline const float kDuration = 2.0f;
	//移動の速さ
	static inline const float kSpeed = 0.2f;
	//分割した一個分の角度
	static inline const float kAngleUint = 360.0f / kNumParticles;
	//終了フラグ
	bool isFinished_ = false;
	//経過時間カウント
	float counter_ = 0.0f;
	//色変更オブジェクト
	KamataEngine::ObjectColor objectColor_;
	//色の数値
	KamataEngine::Vector4 color_;

public:
	void Initialize(KamataEngine::Model* model, KamataEngine::Camera* camera, const KamataEngine::Vector3& position);
	void Update();
	void Draw();
	bool IsFinished() const { return isFinished_; }
};
