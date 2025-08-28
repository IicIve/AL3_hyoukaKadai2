#pragma once
#include "KamataEngine.h"
#include "Player.h"
#include "MathFunc.h"

class Player;

class Enemy {
private:
	KamataEngine::WorldTransform worldTransform_;
	KamataEngine::Model* enemyModel_ = nullptr;
	KamataEngine::Camera* camera_ = nullptr;
	KamataEngine::Vector3 velocity_ = {-0.02f, 0.0f, 0.0f};
	static inline const float kWidth = 0.8f;
	static inline const float kHeight = 0.8f;
	//最初の角度
	static inline const float kWalkMotionAngleStart = 0.0f;
	//最後の角度
	static inline const float kWalkMotionAngleEnd = 16.0f;
	//アニメーションの周期
	static inline const float kWalkMotionTime = 2.0f;
	//経過時間
	float walkTimer_ = 0.0f;


	public:
	void Initialize(KamataEngine::Model* model, KamataEngine::Camera* camera, KamataEngine::Vector3 position);
	void Update();
	void Draw();
	void OnCollision(const Player* player);
	Vector3 GetEnemyWorldPosition();
	AABB GetAABB();

};
