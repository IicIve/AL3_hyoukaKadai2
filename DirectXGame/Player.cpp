
#define NOMINMAX
#include "Player.h"
#include "MapChipField.h"
#include "MathFunc.h"
#include <numbers>
#include <algorithm>
#include <cassert>

void Player::Initialize(KamataEngine::Model* model, uint32_t textureHandle, KamataEngine::Camera* camera, Vector3& position) {
	// ① NULLポインタチェック（modelがnullptrでないか確認）
	assert(model);

	// ② 引数として受け取ったデータをメンバ変数に記録する
	model_ = model;
	textureHandle_ = textureHandle;
	camera_ = camera;

	// ③ ワールド変換の初期化
	worldTransform_.Initialize();
	worldTransform_.translation_ = {0.0f, 0.0f, 0.0f};
	worldTransform_.translation_ = position;

	// 必要に応じて位置・回転・スケールの初期設定
	//worldTransform_.translation_ = {0.0f, 0.0f, 0.0f};
	worldTransform_.rotation_.y = std::numbers::pi_v<float> / 2.0f;
	worldTransform_.rotation_ = {0.0f, 0.0f, 0.0f};
	worldTransform_.scale_ = {1.0f, 1.0f, 1.0f};

	velocity_ = {0.0f, 0.0f, 0.0f};
	onGround_ = true;
	isDead_ = false;
}

void Player::MoveInput() {
	// 入力取得
	bool isRight = Input::GetInstance()->PushKey(DIK_RIGHT);
	bool isLeft = Input::GetInstance()->PushKey(DIK_LEFT);
	bool isJump = Input::GetInstance()->PushKey(DIK_UP);

	// 地上での挙動
	if (onGround_) {
		float accel = 0.0f;

		if (isRight) {
			accel = +kAcceleration;
			lrDirection_ = LRDirection::kRight;
		} else if (isLeft) {
			accel = -kAcceleration;
			lrDirection_ = LRDirection::kLeft;
		}

		// 方向転換時は減衰（逆方向への慣性制御）
		if (accel * velocity_.x < 0.0f) {
			velocity_.x *= (1.0f - kAttenuation);
		}

		// 加速度を反映
		velocity_.x += accel;
		velocity_.x = std::clamp(velocity_.x, -kLimitRunSpeed, kLimitRunSpeed);

		// 無入力時は減速
		if (!isRight && !isLeft) {
			velocity_.x *= (1.0f - kAttenuation);
		}

		// ジャンプ入力
		if (isJump) {
			velocity_.y += kJumpAcceleration;
		}
	}
	// 空中での挙動
	else {
		// 重力
		velocity_.y -= kGravityAcceleration;
		velocity_.y = std::max(velocity_.y, -kLimitFallSpeed);

		// （任意）空中での微減速を加えるならここで：
		// velocity_.x *= 0.99f;
	}
}

Vector3 Player::CornerPosition(const Vector3& center, Corner corner) {
	Vector3 offsetTable[kNumCorner] = {
	    {+kWidth, 0,       0}, // 右下
	    {0,       0,       0}, // 左下
	    {+kWidth, kHeight, 0}, // 右上
	    {0,       kHeight, 0}  // 左上
	    /* {+kWidth / 2.0f, -kHeight / 2.0f, 0},
	     {-kWidth / 2.0f, -kHeight / 2.0f, 0},
	     {+kWidth / 2.0f, +kHeight / 2.0f, 0},
	     {-kWidth / 2.0f, +kHeight / 2.0f, 0}*/
	};
	return center + offsetTable[static_cast<uint32_t>(corner)];
}

void Player::MoveByCollisionMapInfo(const CollisionMapInfo& info) {
	worldTransform_.translation_.x += info.moveDelta.x;
	worldTransform_.translation_.y += info.moveDelta.y;
	worldTransform_.translation_.z += info.moveDelta.z;
}

void Player::OnCollisionHit(const CollisionMapInfo& info) {
	if (info.isCeilingHit) {
		DebugText::GetInstance()->ConsolePrintf("hit ceiling\n");
		velocity_.y = 0.0f;
	}
}

void Player::SwitchGroundState(const CollisionMapInfo& info) {
	if (onGround_) {
		// 上昇し始めたら空中状態にする
		if (velocity_.y > 0.0f) {
			onGround_ = false;
		} else {
			// 足元がブロックから離れたら空中状態にする
			bool groundedNow = false;

			// 足元の角を再チェック
			std::array<Vector3, kNumCorner> positionsNew;
			for (uint32_t i = 0; i < positionsNew.size(); ++i) {
				positionsNew[i] = CornerPosition(worldTransform_.translation_ + info.moveDelta, static_cast<Corner>(i));
			}

			// 左下
			IndexSet indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kLeftBottom]);
			MapChipType mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
			if (mapChipType == MapChipType::kBlock) {
				groundedNow = true;
			}

			// 右下
			indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kRightBottom]);
			mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
			if (mapChipType == MapChipType::kBlock) {
				groundedNow = true;
			}

			// ブロックがなければ空中へ
			if (!groundedNow) {
				onGround_ = false;
			}
		}
	} else {
		// 空中 -> 着地
		if (info.isGrounded) {
			onGround_ = true;
			//velocity_.x *= (1.0f - kAttenuationLanding); // 着地減速
			velocity_.y = 0.0f;                          // 垂直速度をリセット
		}
	}
	// if (onGround_) {
	//	if (velocity_.y > 0.0f) {
	//		onGround_ = false;
	//	} else {
	//		// 移動後の四つの角の計算
	//		std::array<Vector3, kNumCorner> positionsNew;
	//		for (uint32_t i = 0; i < positionsNew.size(); ++i) {
	//			positionsNew[i] = CornerPosition(worldTransform_.translation_ + info.moveDelta, static_cast<Corner>(i));
	//		}
	//		MapChipType mapChipType;
	//		bool hit = false;
	//		// 左下点の判定
	//		IndexSet indexSet;
	//		indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kLeftBottom]);
	//		mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
	//		if (mapChipType == MapChipType::kBlock) {
	//			hit = true;
	//		}
	//		// 右下点の判定
	//		indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kRightBottom]);
	//		mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
	//		if (mapChipType == MapChipType::kBlock) {
	//			hit = true;
	//		}
	//		// ブロックにヒットしているか
	//		if (!hit) {
	//			//空中状態に切り替える
	//			onGround_ = false;
	//		}
	//	}

	//} else {
	//	if (info.isGrounded) {
	//		// 着地状態に切り替える
	//		onGround_ = true;
	//		// 着地時にx速度を減衰
	//		velocity_.x *= (1.0f - kAttenuationLanding);
	//		// y速度をゼロにする
	//		velocity_.y = 0.0f;
	//	}
	//}
}

void Player::OnWallHit(const CollisionMapInfo& info) {
	if (info.isWallHit) {
		velocity_.x = 0.0f;
	}
}

void Player::OnCollision(const Enemy* enemy) { 
	(void)enemy;
	isDead_ = true;
	//ジャンプ
	//velocity_.y += 3.0f;
}

Vector3 Player::GetWorldPosition() {
	Vector3 worldPos;

	worldPos.x = worldTransform_.translation_.x;
	worldPos.y = worldTransform_.translation_.y;
	worldPos.z = worldTransform_.translation_.z;

	return worldPos; 
}

AABB Player::GetAABB() {
	AABB aabb;
	Vector3 worldPos = GetWorldPosition();

	aabb.min = {worldPos.x - kWidth / 2.0f, worldPos.y - kHeight / 2.0f, worldPos.z - kWidth / 2.0f};
	aabb.max = {worldPos.x + kWidth / 2.0f, worldPos.y + kHeight / 2.0f, worldPos.z + kWidth / 2.0f};

	return aabb; 
}

void Player::CheckMapTopCollision(CollisionMapInfo& info) {
	if (info.moveDelta.y <= 0) {
		return;
	}
	// 移動後の四つの角の計算
	std::array<Vector3, kNumCorner> positionsNew;
	for (uint32_t i = 0; i < positionsNew.size(); ++i) {
		positionsNew[i] = CornerPosition(worldTransform_.translation_ + info.moveDelta, static_cast<Corner>(i));
	}

	MapChipType mapChipType;
	bool hit = false;
	// 左上点の判定
	IndexSet indexSet;
	indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kLeftTop]);
	mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
	if (mapChipType == MapChipType::kBlock) {
		hit = true;
	}
	// 右上点の判定
	indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kRightTop]);
	mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
	if (mapChipType == MapChipType::kBlock) {
		hit = true;
	}
	// ブロックにヒットしているか
	if (hit) {
		// めり込みを排除する方向に移動量を設定
		indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kLeftTop]);
		// めり込み先ブロックの範囲矩形
		MapRect rect = mapChipField_->GetRectByIndex(indexSet.xIndex, indexSet.yIndex);
		info.moveDelta.y = std::max(0.0f, rect.bottom - positionsNew[kRightTop].y + kBlank);
		// 天井に当たったことを記録
		info.isCeilingHit = true;
	}
}

void Player::CheckMapBottomCollision(CollisionMapInfo& info) {
	if (info.moveDelta.y >= 0) {
		return;
	}

	// 移動後の四つの角の計算
	std::array<Vector3, kNumCorner> positionsNew;
	for (uint32_t i = 0; i < positionsNew.size(); ++i) {
		positionsNew[i] = CornerPosition(worldTransform_.translation_ + info.moveDelta, static_cast<Corner>(i));
	}

	MapChipType mapChipType;
	bool hit = false;
	// 左下点の判定
	IndexSet indexSet;
	indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kLeftBottom]);
	mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
	if (mapChipType == MapChipType::kBlock) {
		hit = true;
	}
	// 右下点の判定
	indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kRightBottom]);
	mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
	if (mapChipType == MapChipType::kBlock) {
		hit = true;
	}
	// ブロックにヒットしているか
	if (hit) {
		// めり込みを排除する方向に移動量を設定
		indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kLeftBottom]);
		// めり込み先ブロックの範囲矩形
		MapRect rect = mapChipField_->GetRectByIndex(indexSet.xIndex, indexSet.yIndex);
		info.moveDelta.y = std::min(0.0f, rect.top - positionsNew[kRightBottom].y - kBlank);
		// 天井に当たったことを記録
		info.isGrounded = true;
	}
}

void Player::CheckMapSideCollision(CollisionMapInfo& info) {

	// 横方向の移動がない場合はスキップ
	if (info.moveDelta.x == 0.0f) {
		return;
	}

	// 移動後の四つの角を計算
	std::array<Vector3, kNumCorner> positionsNew;
	for (uint32_t i = 0; i < positionsNew.size(); ++i) {
		positionsNew[i] = CornerPosition(worldTransform_.translation_ + info.moveDelta, static_cast<Corner>(i));
	}

	MapChipType mapChipType;
	bool hit = false;

	if (info.moveDelta.x > 0) {
		// 右方向に移動 → 右上と右下で判定
		IndexSet indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kRightTop]);
		mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
		if (mapChipType == MapChipType::kBlock) {
			hit = true;
		}

		indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kRightBottom]);
		mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
		if (mapChipType == MapChipType::kBlock) {
			hit = true;
		}

		if (hit) {
			// めり込みを排除（右側の壁に押し戻す）
			IndexSet indexSetFix = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kRightTop]);
			MapRect rect = mapChipField_->GetRectByIndex(indexSetFix.xIndex, indexSetFix.yIndex);

			// プレイヤーの右側が壁の左端に揃うように修正
			info.moveDelta.x = std::min(0.0f, rect.left - positionsNew[kRightTop].x - kBlank);

			// 壁に接触したことを記録
			info.isWallHit = true;
		}
	} else if (info.moveDelta.x < 0) {
		// 左方向に移動 → 左上と左下で判定
		IndexSet indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kLeftTop]);
		mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
		if (mapChipType == MapChipType::kBlock) {
			hit = true;
		}

		indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kLeftBottom]);
		mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
		if (mapChipType == MapChipType::kBlock) {
			hit = true;
		}

		if (hit) {
			// めり込みを排除（左側の壁に押し戻す）
			IndexSet indexSetFix = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kLeftTop]);
			MapRect rect = mapChipField_->GetRectByIndex(indexSetFix.xIndex, indexSetFix.yIndex);

			// プレイヤーの左側が壁の右端に揃うように修正
			info.moveDelta.x = std::max(0.0f, rect.right - positionsNew[kLeftTop].x + kBlank);

			// 壁に接触したことを記録
			info.isWallHit = true;
		}
	}
}

void Player::CheckMapCollision(CollisionMapInfo& info) {
	// X軸の移動だけで仮想的に移動した infoX を作る
	CollisionMapInfo infoX = info;
	infoX.moveDelta.y = 0.0f;
	CheckMapSideCollision(infoX);
	OnWallHit(infoX);

	// 実際の info に反映（Xだけ）
	info.moveDelta.x = infoX.moveDelta.x;

	// Y軸の移動だけで仮想的に移動した infoY を作る
	CollisionMapInfo infoY = info;
	infoY.moveDelta.x = 0.0f;
	CheckMapTopCollision(infoY);
	CheckMapBottomCollision(infoY);
	SwitchGroundState(infoY);
	OnCollisionHit(infoY);

	// 実際の info に反映（Yだけ）
	info.moveDelta.y = infoY.moveDelta.y;
	info.isGrounded = infoY.isGrounded;
	info.isCeilingHit = infoY.isCeilingHit;
}

void Player::Update() {

	MoveInput();

	// 衝突情報を初期化
	CollisionMapInfo collisionMapInfo;
	// 移動量に速度の値をコピー
	collisionMapInfo.moveDelta = velocity_;
	// マップ衝突チェック
	CheckMapCollision(collisionMapInfo);
	OnCollisionHit(collisionMapInfo);

	bool landing = false;
	if (velocity_.y < 0) {
		if (worldTransform_.translation_.y <= 0.0f) {
			landing = true;
		}
	}

	if (onGround_) {
		if (velocity_.y > 0.0f) {
			onGround_ = false;
		}
	} else {
		if (landing) {
			// worldTransform_.translation_.y = 2.0f;
			velocity_.x *= (1.0f - kAttenuation);
			velocity_.y = 0.0f;
			onGround_ = true;
		}
	}

	float destinationRotatonYTable[] = {std::numbers::pi_v<float> / 2.0f, std::numbers::pi_v<float> * 3.0f / 2.0f};
	float destinationRotationY = destinationRotatonYTable[static_cast<uint32_t>(lrDirection_)];
	worldTransform_.rotation_.y = destinationRotationY;

	worldTransform_.translation_.x += velocity_.x;
	worldTransform_.translation_.y += velocity_.y;
	Matrix4x4 affineMatrix = AffineMatrix(worldTransform_.scale_, worldTransform_.rotation_, worldTransform_.translation_);
	worldTransform_.matWorld_ = affineMatrix;
	// 定数バッファに転送
	worldTransform_.TransferMatrix();
}

void Player::Draw() {
	assert(model_);
	assert(camera_);
	model_->Draw(worldTransform_, *camera_);
}

//void Player::Initialize(KamataEngine::Model* model, uint32_t textureHandle, KamataEngine::Camera* camera, Vector3& position) {
//	// ① NULLポインタチェック（modelがnullptrでないか確認）
//	assert(model);
//
//	// ② 引数として受け取ったデータをメンバ変数に記録する
//	model_ = model;
//	textureHandle_ = textureHandle;
//	camera_ = camera;
//
//	// ③ ワールド変換の初期化
//	worldTransform_.Initialize();
//	worldTransform_.translation_ = position;
//
//	// 必要に応じて位置・回転・スケールの初期設定
//	//worldTransform_.translation_ = {100.0f, 100.0f, 100.0f};
//	worldTransform_.rotation_.y = std::numbers::pi_v<float> / 2.0f;
//	worldTransform_.rotation_ = {0.0f, 0.0f, 0.0f};
//	worldTransform_.scale_ = {1.0f, 1.0f, 1.0f};
//}
//
//Matrix4x4 AffineMatrix(const Vector3& scale, const Vector3& rotate, const Vector3& translate) {
//
//	// --- 回転成分 ---
//	float cosX = cosf(rotate.x), sinX = sinf(rotate.x);
//	float cosY = cosf(rotate.y), sinY = sinf(rotate.y);
//	float cosZ = cosf(rotate.z), sinZ = sinf(rotate.z);
//
//	Matrix4x4 rotX = {1, 0, 0, 0, 0, cosX, sinX, 0, 0, -sinX, cosX, 0, 0, 0, 0, 1};
//	Matrix4x4 rotY = {cosY, 0, -sinY, 0, 0, 1, 0, 0, sinY, 0, cosY, 0, 0, 0, 0, 1};
//	Matrix4x4 rotZ = {cosZ, sinZ, 0, 0, -sinZ, cosZ, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
//
//	// --- 行列の掛け算（Rz * Ry）---
//	Matrix4x4 ryz;
//	for (int i = 0; i < 4; ++i) {
//		for (int j = 0; j < 4; ++j) {
//			ryz.m[i][j] = 0;
//			for (int k = 0; k < 4; ++k) {
//				ryz.m[i][j] += rotZ.m[i][k] * rotY.m[k][j];
//			}
//		}
//	}
//
//	// --- 行列の掛け算（(Rz * Ry) * Rx）---
//	Matrix4x4 rotation;
//	for (int i = 0; i < 4; ++i) {
//		for (int j = 0; j < 4; ++j) {
//			rotation.m[i][j] = 0;
//			for (int k = 0; k < 4; ++k) {
//				rotation.m[i][j] += ryz.m[i][k] * rotX.m[k][j];
//			}
//		}
//	}
//
//	// --- スケーリングを適用 ---
//	for (int i = 0; i < 3; ++i) {
//		rotation.m[0][i] *= scale.x;
//		rotation.m[1][i] *= scale.y;
//		rotation.m[2][i] *= scale.z;
//	}
//
//	// --- 平行移動を適用 ---
//	rotation.m[3][0] = translate.x;
//	rotation.m[3][1] = translate.y;
//	rotation.m[3][2] = translate.z;
//	rotation.m[3][3] = 1.0f;
//
//	// 結果を返す
//	return rotation;
//}
//
//void Player::MoveInput() {
//	if (onGround_) {
//		if (Input::GetInstance()->PushKey(DIK_RIGHT) || Input::GetInstance()->PushKey(DIK_LEFT)) {
//			Vector3 acceleration = {};
//			if (Input::GetInstance()->PushKey(DIK_RIGHT)) {
//				if (velocity_.x < 0.0f) {
//					velocity_.x *= (1.0f - kAttenuation);
//				}
//				if (lrDirection_ != LRDirection::kRight) {
//					lrDirection_ = LRDirection::kRight;
//				}
//				acceleration.x += kAcceleration;
//			} else if (Input::GetInstance()->PushKey(DIK_LEFT)) {
//				if (velocity_.x > 0.0f) {
//					velocity_.x *= (1.0f - kAttenuation);
//				}
//				if (lrDirection_ != LRDirection::kLeft) {
//					lrDirection_ = LRDirection::kLeft;
//				}
//				acceleration.x -= kAcceleration;
//			}
//
//			velocity_.x += acceleration.x;
//			velocity_.x = std::clamp(velocity_.x, -kLimitRunSpeed, kLimitRunSpeed);
//		} else {
//			velocity_.x *= (1.0f - kAttenuation);
//		}
//
//		if (Input::GetInstance()->PushKey(DIK_UP)) {
//			velocity_.y += kJumpAcceleration;
//		}
//	} else {
//		velocity_.y += -kGravityAcceleration;
//		velocity_.y = std::max(velocity_.y, -kLimitFallSpeed);
//	}
//}
//
//Vector3 Player::CornerPosition(const Vector3& center, Corner corner) {
//	Vector3 offsetTable[kNumCorner] = {
//	    {+kWidth, 0,       0}, // 右下
//	    {0,       0,       0}, // 左下
//	    {+kWidth, kHeight, 0}, // 右上
//	    {0,       kHeight, 0}  // 左上
//	   /* {+kWidth / 2.0f, -kHeight / 2.0f, 0},
//        {-kWidth / 2.0f, -kHeight / 2.0f, 0},
//        {+kWidth / 2.0f, +kHeight / 2.0f, 0},
//        {-kWidth / 2.0f, +kHeight / 2.0f, 0}*/
//    };
//	return center + offsetTable[static_cast<uint32_t>(corner)];
//}
//
//void Player::MoveByCollisionMapInfo(const CollisionMapInfo& info) { 
//	worldTransform_.translation_.x += info.moveDelta.x; 
//	worldTransform_.translation_.y += info.moveDelta.y; 
//	worldTransform_.translation_.z += info.moveDelta.z;
//}
//
//void Player::OnCollisionHit(const CollisionMapInfo& info) { 
//	if (info.isCeilingHit) {
//		DebugText::GetInstance()->ConsolePrintf("hit ceiling\n");
//		velocity_.y = 0.0f;
//	}
//
//}
//
//void Player::SwitchGroundState(const CollisionMapInfo& info) {
//	if (onGround_) {
//		// 上昇し始めたら空中状態にする
//		if (velocity_.y > 0.0f) {
//			onGround_ = false;
//		} else {
//			// 足元がブロックから離れたら空中状態にする
//			bool groundedNow = false;
//
//			// 足元の角を再チェック
//			std::array<Vector3, kNumCorner> positionsNew;
//			for (uint32_t i = 0; i < positionsNew.size(); ++i) {
//				positionsNew[i] = CornerPosition(worldTransform_.translation_ + info.moveDelta, static_cast<Corner>(i));
//			}
//
//			// 左下
//			IndexSet indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kLeftBottom]);
//			MapChipType mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
//			if (mapChipType == MapChipType::kBlock) {
//				groundedNow = true;
//			}
//
//			// 右下
//			indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kRightBottom]);
//			mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
//			if (mapChipType == MapChipType::kBlock) {
//				groundedNow = true;
//			}
//
//			// ブロックがなければ空中へ
//			if (!groundedNow) {
//				onGround_ = false;
//			}
//		}
//	} else {
//		// 空中 -> 着地
//		if (info.isGrounded) {
//			onGround_ = true;
//			velocity_.x *= (1.0f - kAttenuationLanding); // 着地減速
//			velocity_.y = 0.0f;                          // 垂直速度をリセット
//		}
//	}
//	//if (onGround_) {
//	//	if (velocity_.y > 0.0f) {
//	//		onGround_ = false;
//	//	} else {
//	//		// 移動後の四つの角の計算
//	//		std::array<Vector3, kNumCorner> positionsNew;
//	//		for (uint32_t i = 0; i < positionsNew.size(); ++i) {
//	//			positionsNew[i] = CornerPosition(worldTransform_.translation_ + info.moveDelta, static_cast<Corner>(i));
//	//		}
//	//		MapChipType mapChipType;
//	//		bool hit = false;
//	//		// 左下点の判定
//	//		IndexSet indexSet;
//	//		indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kLeftBottom]);
//	//		mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
//	//		if (mapChipType == MapChipType::kBlock) {
//	//			hit = true;
//	//		}
//	//		// 右下点の判定
//	//		indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kRightBottom]);
//	//		mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
//	//		if (mapChipType == MapChipType::kBlock) {
//	//			hit = true;
//	//		}
//	//		// ブロックにヒットしているか
//	//		if (!hit) {
//	//			//空中状態に切り替える
//	//			onGround_ = false;
//	//		}
//	//	}
//
//	//} else {
//	//	if (info.isGrounded) {
//	//		// 着地状態に切り替える
//	//		onGround_ = true;
//	//		// 着地時にx速度を減衰
//	//		velocity_.x *= (1.0f - kAttenuationLanding);
//	//		// y速度をゼロにする
//	//		velocity_.y = 0.0f;
//	//	}
//	//}
//
//}
//
//void Player::OnWallHit(const CollisionMapInfo& info) {
//	if (info.isWallHit) {
//		velocity_.x *= (1.0f - 2.0f);
//	}
//}
//	
//void Player::CheckMapTopCollision(CollisionMapInfo& info) {
//	if (info.moveDelta.y <= 0) {
//		return;
//	}
//	// 移動後の四つの角の計算
//	std::array<Vector3, kNumCorner> positionsNew;
//	for (uint32_t i = 0; i < positionsNew.size(); ++i) {
//		positionsNew[i] = CornerPosition(worldTransform_.translation_ + info.moveDelta, static_cast<Corner>(i));
//	}
//
//	MapChipType mapChipType;
//	bool hit = false;
//	// 左上点の判定
//	IndexSet indexSet;
//	indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kLeftTop]);
//	mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
//	if (mapChipType == MapChipType::kBlock) {
//		hit = true;
//	}
//	// 右上点の判定
//	indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kRightTop]);
//	mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
//	if (mapChipType == MapChipType::kBlock) {
//		hit = true;
//	}
//	// ブロックにヒットしているか
//	if (hit) {
//		// めり込みを排除する方向に移動量を設定
//		indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kLeftTop]);
//		// めり込み先ブロックの範囲矩形
//		MapRect rect = mapChipField_->GetRectByIndex(indexSet.xIndex, indexSet.yIndex);
//		info.moveDelta.y = std::max(0.0f, rect.bottom - positionsNew[kRightTop].y + kBlank);
//		// 天井に当たったことを記録
//		info.isCeilingHit = true;
//	}
//}
//
//void Player::CheckMapBottomCollision(CollisionMapInfo& info) {
//	if (info.moveDelta.y >= 0) {
//		return;
//	}
//
//	// 移動後の四つの角の計算
//	std::array<Vector3, kNumCorner> positionsNew;
//	for (uint32_t i = 0; i < positionsNew.size(); ++i) {
//		positionsNew[i] = CornerPosition(worldTransform_.translation_ + info.moveDelta, static_cast<Corner>(i));
//	}
//
//	MapChipType mapChipType;
//	bool hit = false;
//	// 左下点の判定
//	IndexSet indexSet;
//	indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kLeftBottom]);
//	mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
//	if (mapChipType == MapChipType::kBlock) {
//		hit = true;
//	}
//	// 右下点の判定
//	indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kRightBottom]);
//	mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
//	if (mapChipType == MapChipType::kBlock) {
//		hit = true;
//	}
//	// ブロックにヒットしているか
//	if (hit) {
//		// めり込みを排除する方向に移動量を設定
//		indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kLeftBottom]);
//		// めり込み先ブロックの範囲矩形
//		MapRect rect = mapChipField_->GetRectByIndex(indexSet.xIndex, indexSet.yIndex);
//		info.moveDelta.y = std::min(0.0f, rect.top - positionsNew[kRightBottom].y - kBlank);
//		// 天井に当たったことを記録
//		info.isGrounded = true;
//	}
//
//}
//
//void Player::CheckMapSideCollision(CollisionMapInfo& info) {
//
//	// 横方向の移動がない場合はスキップ
//	if (info.moveDelta.x == 0.0f) {
//		return;
//	}
//
//	// 移動後の四つの角を計算
//	std::array<Vector3, kNumCorner> positionsNew;
//	for (uint32_t i = 0; i < positionsNew.size(); ++i) {
//		positionsNew[i] = CornerPosition(worldTransform_.translation_ + info.moveDelta, static_cast<Corner>(i));
//	}
//
//	MapChipType mapChipType;
//	bool hit = false;
//
//	if (info.moveDelta.x > 0) {
//		// 右方向に移動 → 右上と右下で判定
//		IndexSet indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kRightTop]);
//		mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
//		if (mapChipType == MapChipType::kBlock) {
//			hit = true;
//		}
//
//		indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kRightBottom]);
//		mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
//		if (mapChipType == MapChipType::kBlock) {
//			hit = true;
//		}
//
//		if (hit) {
//			// めり込みを排除（右側の壁に押し戻す）
//			IndexSet indexSetFix = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kRightTop]);
//			MapRect rect = mapChipField_->GetRectByIndex(indexSetFix.xIndex, indexSetFix.yIndex);
//
//			// プレイヤーの右側が壁の左端に揃うように修正
//			info.moveDelta.x = std::min(0.0f, rect.left - positionsNew[kRightTop].x - kBlank);
//
//			// 壁に接触したことを記録
//			info.isWallHit = true;
//		}
//	} else if (info.moveDelta.x < 0) {
//		// 左方向に移動 → 左上と左下で判定
//		IndexSet indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kLeftTop]);
//		mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
//		if (mapChipType == MapChipType::kBlock) {
//			hit = true;
//		}
//
//		indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kLeftBottom]);
//		mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
//		if (mapChipType == MapChipType::kBlock) {
//			hit = true;
//		}
//
//		if (hit) {
//			// めり込みを排除（左側の壁に押し戻す）
//			IndexSet indexSetFix = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kLeftTop]);
//			MapRect rect = mapChipField_->GetRectByIndex(indexSetFix.xIndex, indexSetFix.yIndex);
//
//			// プレイヤーの左側が壁の右端に揃うように修正
//			info.moveDelta.x = std::max(0.0f, rect.right - positionsNew[kLeftTop].x + kBlank);
//
//			// 壁に接触したことを記録
//			info.isWallHit = true;
//		}
//	}
//
//}
//
//void Player::CheckMapCollision(CollisionMapInfo& info) { 
//	CheckMapTopCollision(info);
//	CheckMapBottomCollision(info);
//	SwitchGroundState(info);
//	CheckMapSideCollision(info);
//	OnWallHit(info);
//}
//
//void Player::Update() {
//
//	MoveInput();
//
//	//衝突情報を初期化
//	CollisionMapInfo collisionMapInfo;
//	//移動量に速度の値をコピー
//	collisionMapInfo.moveDelta = velocity_;
//	//マップ衝突チェック
//	CheckMapCollision(collisionMapInfo);
//	OnCollisionHit(collisionMapInfo);
//
//	bool landing = false;
//	if (velocity_.y < 0) {
//		if (worldTransform_.translation_.y <= 0.0f) {
//			landing = true;
//		}
//	}
//
//	if (onGround_) {
//		if (velocity_.y > 0.0f) {
//			onGround_ = false;
//		}
//	} else {
//		if (landing) {
//			//worldTransform_.translation_.y = 2.0f;
//			velocity_.x *= (1.0f - kAttenuation);
//			velocity_.y = 0.0f;
//			onGround_ = true;
//		}
//	}
//
//	float destinationRotatonYTable[] = {
//	    std::numbers::pi_v<float> / 2.0f, 
//		std::numbers::pi_v<float> * 3.0f / 2.0f
//	};
//	float destinationRotationY = destinationRotatonYTable[static_cast<uint32_t>(lrDirection_)];
//	worldTransform_.rotation_.y = destinationRotationY;
//
//	worldTransform_.translation_.x += velocity_.x;
//	worldTransform_.translation_.y += velocity_.y;
//	Matrix4x4 affineMatrix = AffineMatrix(worldTransform_.scale_, worldTransform_.rotation_, worldTransform_.translation_);
//	worldTransform_.matWorld_ = affineMatrix;
//	// 定数バッファに転送
//	worldTransform_.TransferMatrix(); 
//}
//
//void Player::Draw() {
//	assert(model_);
//	assert(camera_);
//	model_->Draw(worldTransform_, *camera_, textureHandle_);
//}



