#include "MathFunc.h"

using namespace KamataEngine;


KamataEngine::Matrix4x4 AffineMatrix(const KamataEngine::Vector3& scale, const KamataEngine::Vector3& rotate, const KamataEngine::Vector3& translate) { 
	
	// --- 回転成分 ---
	float cosX = cosf(rotate.x), sinX = sinf(rotate.x);
	float cosY = cosf(rotate.y), sinY = sinf(rotate.y);
	float cosZ = cosf(rotate.z), sinZ = sinf(rotate.z);

	Matrix4x4 rotX = {1, 0, 0, 0, 0, cosX, sinX, 0, 0, -sinX, cosX, 0, 0, 0, 0, 1};
	Matrix4x4 rotY = {cosY, 0, -sinY, 0, 0, 1, 0, 0, sinY, 0, cosY, 0, 0, 0, 0, 1};
	Matrix4x4 rotZ = {cosZ, sinZ, 0, 0, -sinZ, cosZ, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};

	// --- 行列の掛け算（Rz * Ry）---
	Matrix4x4 ryz;
	for (int i = 0; i < 4; ++i) {
		for (int j = 0; j < 4; ++j) {
			ryz.m[i][j] = 0;
			for (int k = 0; k < 4; ++k) {
				ryz.m[i][j] += rotZ.m[i][k] * rotY.m[k][j];
			}
		}
	}

	// --- 行列の掛け算（(Rz * Ry) * Rx）---
	Matrix4x4 rotation;
	for (int i = 0; i < 4; ++i) {
		for (int j = 0; j < 4; ++j) {
			rotation.m[i][j] = 0;
			for (int k = 0; k < 4; ++k) {
				rotation.m[i][j] += ryz.m[i][k] * rotX.m[k][j];
			}
		}
	}

	// --- スケーリングを適用 ---
	for (int i = 0; i < 3; ++i) {
		rotation.m[0][i] *= scale.x;
		rotation.m[1][i] *= scale.y;
		rotation.m[2][i] *= scale.z;
	}

	// --- 平行移動を適用 ---
	rotation.m[3][0] = translate.x;
	rotation.m[3][1] = translate.y;
	rotation.m[3][2] = translate.z;
	rotation.m[3][3] = 1.0f;

	// 結果を返す
	return rotation;


}

bool IsCollision(const AABB& a, const AABB& b) {
	return (a.min.x <= b.max.x && a.max.x >= b.min.x) && (a.min.y <= b.max.y && a.max.y >= b.min.y) && (a.min.z <= b.max.z && a.max.z >= b.min.z); 
}
