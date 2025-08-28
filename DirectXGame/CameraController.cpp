
#define NOMINMAX
#include "CameraController.h"
#include "Player.h"

void CameraController::Initialize() {
	camera_.Initialize();
	camera_.translation_ = {0.0f, 5.0f, -15.0f}; // デフォルト位置
	camera_.rotation_ = {0.0f, 0.0f, 0.0f};      // 必要なら初期回転
	camera_.UpdateMatrix();

}

float Lerp(float start, float end, float t) { return start + (end - start) * t; }

void CameraController::Update() { 
	// 追従対象のワールドトランスフォーム参照
	const WorldTransform& targetWorldTransform = target_->GetWorldTransform();
	// 追従対象とオフセットからカメラの目標座標を計算
    targetPosition_.x = targetWorldTransform.translation_.x + targetOffset_.x + target_->GetVelocity().x * kVelocityBias;
	targetPosition_.y = targetWorldTransform.translation_.y + targetOffset_.y + target_->GetVelocity().y * kVelocityBias;
	targetPosition_.z = targetWorldTransform.translation_.z + targetOffset_.z + target_->GetVelocity().z * kVelocityBias;
	//座標補間
	camera_.translation_.x = Lerp(camera_.translation_.x, targetPosition_.x, kInterpolationRate);
	camera_.translation_.y = Lerp(camera_.translation_.y, targetPosition_.y, kInterpolationRate);
	camera_.translation_.z = Lerp(camera_.translation_.z, targetPosition_.z, kInterpolationRate);

	//移動範囲制限
	camera_.translation_.x = std::max(camera_.translation_.x, movableArea_.left);
	camera_.translation_.x = std::min(camera_.translation_.x, movableArea_.right);
	camera_.translation_.y = std::max(camera_.translation_.y, movableArea_.bottom);
	camera_.translation_.y = std::min(camera_.translation_.y, movableArea_.top);
	//行列を更新する
	camera_.UpdateMatrix();
}

void CameraController::Reset() { 
	//追従対象のワールドトランスフォーム参照
	const WorldTransform& targetWorldTransform = target_->GetWorldTransform(); 
	//追従対象とオフセットからカメラの座標を計算
	camera_.translation_.x = targetWorldTransform.translation_.x + targetOffset_.x;
	camera_.translation_.y = targetWorldTransform.translation_.y + targetOffset_.y;
	camera_.translation_.z = targetWorldTransform.translation_.z + targetOffset_.z;

}

float CameraController::Lerp(float start, float end, float t) { return start + (end - start) * t; }
