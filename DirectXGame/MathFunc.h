#pragma once
#include "KamataEngine.h"

struct AABB {
	KamataEngine::Vector3 min; // 各軸の最小値
	KamataEngine::Vector3 max; // 各軸の最大値
};

KamataEngine::Matrix4x4 AffineMatrix(const KamataEngine::Vector3& scale, const KamataEngine::Vector3& rotate, const KamataEngine::Vector3& translate);

bool IsCollision(const AABB& a, const AABB& b);

class MathFunc {
public:
};
