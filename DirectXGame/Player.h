
#pragma once
#include "CameraController.h"
#include "KamataEngine.h"
#include "MathFunc.h"

class MapChipField;
class Enemy;
using namespace KamataEngine;

enum class LRDirection {
	kRight,
	kLeft,
};

enum Corner { kRightBottom, kLeftBottom, kRightTop, kLeftTop, kNumCorner };

struct CollisionMapInfo {
	bool isCeilingHit = false; // 天井に衝突しているか
	bool isGrounded = false;   // 地面に接地しているか
	bool isWallHit = false;    // 壁に接触しているか
	Vector3 moveDelta;         // 今フレームの移動量
};

//struct AABB {
//	Vector3 min; // 各軸の最小値
//	Vector3 max; // 各軸の最大値
//};

inline Vector3 operator+(const Vector3& a, const Vector3& b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }

class Player {
private:
	WorldTransform worldTransform_;
	Model* model_ = nullptr;
	uint32_t textureHandle_ = 0u;
	Camera* camera_ = nullptr;
	Vector3 velocity_ = {};
	static inline const float kAcceleration = 0.1f;
	static inline const float kAttenuation = 0.1f;
	static inline const float kLimitRunSpeed = 0.7f;
	LRDirection lrDirection_ = LRDirection::kRight;
	float turnFirstRotationY_ = 0.0f;
	float turnTimer_ = 0.0f;
	static inline const float kTimeTurn = 0.3f;
	bool onGround_ = true;
	static inline const float kGravityAcceleration = 0.1f;
	static inline const float kLimitFallSpeed = 5.0f;
	static inline const float kJumpAcceleration = 1.7f;
	MapChipField* mapChipField_ = nullptr;
	static inline const float kWidth = 0.8f;
	static inline const float kHeight = 0.8f;
	static inline const float kBlank = 10.0f;
	static inline const float kAttenuationLanding = 1.0f;
	//デスフラグ
	bool isDead_ = false;

public:
	void Initialize(KamataEngine::Model* model, uint32_t textureHandle, Camera* camera, Vector3& position);
	void Update();
	void Draw();
	void MoveInput();
	void CheckMapTopCollision(CollisionMapInfo& info);
	void CheckMapBottomCollision(CollisionMapInfo& info);
	void CheckMapSideCollision(CollisionMapInfo& info);
	void CheckMapCollision(CollisionMapInfo& info);
	Vector3 CornerPosition(const Vector3& center, Corner corner);
	void MoveByCollisionMapInfo(const CollisionMapInfo& info);
	void OnCollisionHit(const CollisionMapInfo& info);
	void SwitchGroundState(const CollisionMapInfo& info);
	void OnWallHit(const CollisionMapInfo& info);
	//衝突判定
	void OnCollision(const Enemy* enemy);
	void setMapChipField(MapChipField* mapChipField) { mapChipField_ = mapChipField; }
	const Vector3& GetVelocity() const { return velocity_; }
	Vector3 GetWorldPosition();
	WorldTransform& GetWorldTransform() { return worldTransform_; }
	AABB GetAABB();
	bool IsDead() const { return isDead_; }
};


//#include "KamataEngine.h"
//#include "CameraController.h"
//
//class MapChipField;
//using namespace KamataEngine;
//
//enum class LRDirection { 
//	kRight,
//	kLeft,
//};
//
//enum Corner {
//	kRightBottom,
//	kLeftBottom,
//	kRightTop,
//	kLeftTop,
//	kNumCorner
//};
//
//struct CollisionMapInfo {
//	bool isCeilingHit = false; // 天井に衝突しているか
//	bool isGrounded = false;   // 地面に接地しているか
//	bool isWallHit = false;    // 壁に接触しているか
//	Vector3 moveDelta;         // 今フレームの移動量
//};
//
//inline Vector3 operator+(const Vector3& a, const Vector3& b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
//
//class Player {
//private:
//	WorldTransform worldTransform_;
//	Model* model_ = nullptr;
//	uint32_t textureHandle_ = 0u;
//	Camera* camera_ = nullptr;
//	Vector3 velocity_ = {};
//	static inline const float kAcceleration = 0.1f;
//	static inline const float kAttenuation = 0.1f;
//	static inline const float kLimitRunSpeed = 1.5f;
//	LRDirection lrDirection_ = LRDirection::kRight;
//	float turnFirstRotationY_ = 0.0f;
//	float turnTimer_ = 0.0f;
//	static inline const float kTimeTurn = 0.3f;
//	bool onGround_ = true;
//	static inline const float kGravityAcceleration = 0.1f;
//	static inline const float kLimitFallSpeed = 5.0f;
//	static inline const float kJumpAcceleration = 2.0f;
//	//マップチップフィールドへの参照
//	MapChipField* mapChipField_ = nullptr;
//	//キャラクターの当たり判定サイズ
//	static inline const float kWidth = 0.8f;
//	static inline const float kHeight = 0.8f;
//	static inline const float kBlank = 10.0f;
//	//着地時の速度減衰率
//	static inline const float kAttenuationLanding = 1.0f;
//
//
//public:
//	void Initialize(KamataEngine::Model* model, uint32_t textureHandle, Camera* camera, Vector3& position);
//	void Update();
//	void Draw();
//	//移動入力
//	void MoveInput();
//	//マップ衝突判定
//	void CheckMapTopCollision(CollisionMapInfo& info);
//	void CheckMapBottomCollision(CollisionMapInfo& info);
//	void CheckMapSideCollision(CollisionMapInfo& info);
//	void CheckMapCollision(CollisionMapInfo& info);
//	//角の座標計算
//	Vector3 CornerPosition(const Vector3& center, Corner corner);
//	//判定結果を反映して移動させる
//	void MoveByCollisionMapInfo(const CollisionMapInfo& info);
//	//天井に接触している場合の処理
//	void OnCollisionHit(const CollisionMapInfo& info);
//	//接地状態の切替処理
//	void SwitchGroundState(const CollisionMapInfo& info);
//	//壁に接触している場合の処理
//	void OnWallHit(const CollisionMapInfo& info);
//
//	void setMapChipField(MapChipField* mapChipField) { mapChipField_ = mapChipField; }
//	const Vector3& GetVelocity() const { return velocity_; }
//	WorldTransform& GetWorldTransform() { return worldTransform_; }
//};
