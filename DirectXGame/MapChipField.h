#pragma once
#include <KamataEngine.h>
#include <vector>

using namespace KamataEngine;

enum class MapChipType {
	kBlank,
	kBlock,
	kGoal,
};

struct MapChipData {
	MapChipType type;
	std::vector<std::vector<MapChipData>> data;
};

struct IndexSet {
	uint32_t xIndex;
	uint32_t yIndex;
};

struct MapRect {
	float left;
	float right;
	float bottom;
	float top;
};

class MapChipField {
	static inline const float kBlockWidth = 2.0f;
	static inline const float kBlockHeight = 2.0f;
	static inline const uint32_t kNumBlockVertical = 20;
	static inline const uint32_t kNumBlockHorizontal = 100;

private:
	//std::vector<std::vector<MapChipData>> mapChipData_;

public:
	void ResetMapChipData();
	void LoadMapChipCsv(const std::string& filePath);
	MapChipType GetMapChipTypeByIndex(uint32_t xIndex, uint32_t yIndex);
	Vector3 GetMapChipPositionByIndex(uint32_t xIndex, uint32_t yIndex);
	uint32_t GetNumBlockVertical();
	uint32_t GetNumBlockHorizontal();
	IndexSet GetMapChipIndexSetByPosition(const Vector3& position);
	MapRect GetRectByIndex(uint32_t xIndex, uint32_t yIndex);
	MapChipData mapChipData_;
};
