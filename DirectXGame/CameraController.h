#pragma once 
#include <KamataEngine.h>
#include "Player.h"

class Player;
using namespace KamataEngine;

struct Rect {
	float left = 0.0f;
	float right = 1.0f;
	float bottom = 0.0f;
	float top = 1.0f;
};

class CameraController {
private:
	// カメラ
	Camera camera_;
	Player* target_ = nullptr;
	Vector3 targetOffset_ = {0, 0, -45.0f};
	Rect movableArea_ = {0, 100, 0, 100};
	//カメラの目標座標
	Vector3 targetPosition_;
	//座標補間割合
	static inline const float kInterpolationRate = 0.1f;
	//速度掛け率
	static inline const float kVelocityBias = 16.0f;
	//追従対象の各方向へのカメラ移動範囲
	static inline const Rect marginArea_ = {0.0f, 100.0f, 0.0f, 100.0f};
	


public:
	void Initialize();
	void Update();
	void Reset();
	float Lerp(float start, float end, float t);
	void SetTarget(Player* target) { target_ = target; }
	void SetMovableArea(const Rect& area) { movableArea_ = area; }
	 Camera& GetCamera()  { return camera_; }
};
