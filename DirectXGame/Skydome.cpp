#include "Skydome.h"

void Skydome::Initialize(KamataEngine::Model* model, KamataEngine::Camera* camera) {
	// モデル生成（ファイル名やプリミティブ名はプロジェクトに合わせて変更）
	camera_ = camera;
	skydomeModel_ = model;
	// スカイドームの位置・スケール調整（例：大きくしてカメラを包む）
	worldTransform_.Initialize();
	//worldTransform_.scale_ = {0.0f, 0.0f, 0.0f}; // ← ここで大きさを変更
	//worldTransform_.translation_ = {0.0f, 0.0f, 0.0f};  // 必要なら位置も調整
	//worldTransform_.rotation_ = {0.0f, 0.0f, 0.0f};
	// 必要に応じて調整
}

void Skydome::Update() { 
	worldTransform_.TransferMatrix(); 
}

void Skydome::Draw() {
	if (skydomeModel_) {
		skydomeModel_->Draw(worldTransform_, *camera_);
	}
}
