
#include "Enemy.h"
#include "MathFunc.h"
#include <numbers>
#include <cassert>

using namespace KamataEngine;

void Enemy::Initialize(KamataEngine::Model* model, KamataEngine::Camera* camera, KamataEngine::Vector3 position) {
	// ① NULLポインタチェック（modelがnullptrでないか確認）
	assert(model);

	// ② 引数として受け取ったデータをメンバ変数に記録する
	enemyModel_ = model;
	camera_ = camera;

	// ③ ワールド変換の初期化
	worldTransform_.Initialize();
	worldTransform_.translation_ = {0.0f, 0.0f, 0.0f};
	worldTransform_.translation_ = position;

	// 必要に応じて位置・回転・スケールの初期設定
	/*worldTransform_.translation_ = {100.0f, 100.0f, 100.0f};*/
	worldTransform_.rotation_.y = std::numbers::pi_v<float> / 2.0f;
	worldTransform_.rotation_ = {0.0f, 0.0f, 0.0f};
	worldTransform_.scale_ = {1.0f, 1.0f, 1.0f};

	walkTimer_ = 0.0f;

}

void Enemy::Update() { 
	walkTimer_ += 1.0f / 60.0f;
	float param = std::sin(walkTimer_ * 3.14159265f * 2.0f);
	//float degree = kWalkMotionAngleStart + kWalkMotionAngleEnd * (param + 1.0f) / 2.0f;
	float degree = kWalkMotionAngleStart + (kWalkMotionAngleEnd - kWalkMotionAngleStart) * param;
	worldTransform_.rotation_.z = degree * (3.14159265f / 180.0f);


	worldTransform_.translation_.x += velocity_.x;

	Matrix4x4 affineMatrix = AffineMatrix(worldTransform_.scale_, worldTransform_.rotation_, worldTransform_.translation_);
	worldTransform_.matWorld_ = affineMatrix;
	worldTransform_.TransferMatrix();
}

void Enemy::Draw() {
	assert(enemyModel_);
	assert(camera_);
	enemyModel_->Draw(worldTransform_, *camera_);
}

void Enemy::OnCollision(const Player* player) { (void)player; }

Vector3 Enemy::GetEnemyWorldPosition() { 
	Vector3 worldPos;

	worldPos.x = worldTransform_.translation_.x;
	worldPos.y = worldTransform_.translation_.y;
	worldPos.z = worldTransform_.translation_.z;

	return worldPos; 

}

AABB Enemy::GetAABB() { 
		AABB aabb;
		Vector3 worldPos = GetEnemyWorldPosition();

		aabb.min = {worldPos.x - kWidth / 2.0f, worldPos.y - kHeight / 2.0f, worldPos.z - kWidth / 2.0f};
		aabb.max = {worldPos.x + kWidth / 2.0f, worldPos.y + kHeight / 2.0f, worldPos.z + kWidth / 2.0f};

		return aabb;
}
