
#define NOMINMAX
#include "DeathParticles.h"
#include "MathFunc.h"
#include <numbers>
#include <algorithm>
#include <cassert>

using namespace KamataEngine;

void DeathParticles::Initialize(KamataEngine::Model* model, KamataEngine::Camera* camera, const KamataEngine::Vector3& position) {
	// ① NULLポインタチェック（modelがnullptrでないか確認）
	assert(model);

	// ② 引数として受け取ったデータをメンバ変数に記録する
	particleModel_ = model;
	camera_ = camera;
	objectColor_.Initialize();
	color_ = {1.0f, 1.0f, 1.0f, 1.0f};

	// ③ ワールド変換の初期化
	for (WorldTransform& worldTransform : worldTransforms_) {
		worldTransform.Initialize();
		worldTransform.translation_ = position;
	
	}

	// 必要に応じて位置・回転・スケールの初期設定
	// worldTransform_.translation_ = {100.0f, 100.0f, 100.0f};
	/*worldTransform_.rotation_.y = std::numbers::pi_v<float> / 2.0f;
	worldTransform_.rotation_ = {0.0f, 0.0f, 0.0f};
	worldTransform_.scale_ = {1.0f, 1.0f, 1.0f};*/


}

Matrix4x4 MakeRotateZMatrix(float angle) {
	Matrix4x4 result = {};
	float cosA = cosf(angle);
	float sinA = sinf(angle);

	result.m[0][0] = cosA;
	result.m[0][1] = sinA;
	result.m[1][0] = -sinA;
	result.m[1][1] = cosA;
	result.m[2][2] = 1.0f;
	result.m[3][3] = 1.0f;

	return result;
}

Vector3 Transform(const Vector3& vector, const Matrix4x4& matrix) {
	Vector3 result;

	result.x = vector.x * matrix.m[0][0] + vector.y * matrix.m[1][0] + vector.z * matrix.m[2][0] + 1.0f * matrix.m[3][0];
	result.y = vector.x * matrix.m[0][1] + vector.y * matrix.m[1][1] + vector.z * matrix.m[2][1] + 1.0f * matrix.m[3][1];
	result.z = vector.x * matrix.m[0][2] + vector.y * matrix.m[1][2] + vector.z * matrix.m[2][2] + 1.0f * matrix.m[3][2];
	float w = vector.x * matrix.m[0][3] + vector.y * matrix.m[1][3] + vector.z * matrix.m[2][3] + 1.0f * matrix.m[3][3];

	assert(w != 0.0f);
	result.x /= w;
	result.y /= w;
	result.z /= w;

	return result;
}

void DeathParticles::Update() {
	if (isFinished_) {
		return;
	}

	counter_ += 1.0f / 60.0f;
	if (counter_ >= kDuration) {
		counter_ = kDuration;
		isFinished_ = true;
	}

	color_.w = std::clamp(counter_, 0.0f, 1.0f);
	//色変更オブジェクトに色の数値を設定する
	objectColor_.SetColor(color_);

	for (uint32_t i = 0; i < kNumParticles; ++i) {
		//基本の速度ベクトル
		Vector3 velocity = {kSpeed, 0, 0};
		//回転角を計算
		float angle = kAngleUint * i;
		//Z軸まわりの回転行列
		Matrix4x4 matrixRotation = MakeRotateZMatrix(angle);
		//基本ベクトルを回転させて速度ベクトルをえる
		velocity = Transform(velocity, matrixRotation);
		//移動処理
		worldTransforms_[i].translation_.x += velocity.x;
		worldTransforms_[i].translation_.y += velocity.y;
		worldTransforms_[i].translation_.z += velocity.z;

	
	}

	for (WorldTransform& worldTransform : worldTransforms_) {
		Matrix4x4 affineMatrix = AffineMatrix(worldTransform.scale_, worldTransform.rotation_, worldTransform.translation_);
		worldTransform.matWorld_ = affineMatrix;
		worldTransform.TransferMatrix();
	}
}

void DeathParticles::Draw() {
	if (isFinished_) {
		return;
	}

	for (WorldTransform& worldTransform : worldTransforms_) {
		assert(particleModel_);
		assert(camera_);
		particleModel_->Draw(worldTransform, *camera_, &objectColor_);
	}
}
