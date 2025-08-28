#include "MapChipField.h"
#include <fstream>
#include <map>
#include <sstream>
#include <cassert>

namespace {

std::map<std::string, MapChipType> mapChipTable = {
    {"0", MapChipType::kBlank},
    {"1", MapChipType::kBlock},
    {"2", MapChipType::kGoal},
};

}

void MapChipField::ResetMapChipData() {
	mapChipData_.data.clear();
	mapChipData_.data.resize(kNumBlockVertical);
	for (std::vector<MapChipData>& mapChipDataLine : mapChipData_.data) {
		mapChipDataLine.resize(kNumBlockHorizontal);
	}
}

void MapChipField::LoadMapChipCsv(const std::string& filePath) {
	ResetMapChipData();

	std::ifstream file;
	file.open(filePath);
	assert(file.is_open());

	std::stringstream mapChipCsv;
	mapChipCsv << file.rdbuf();
	file.close();

	for (uint32_t i = 0; i < kNumBlockVertical; ++i) {
		std::string line;
		getline(mapChipCsv, line);
		std::istringstream line_stream(line);

		for (uint32_t j = 0; j < kNumBlockHorizontal; ++j) {
			std::string word;
			getline(line_stream, word, ',');
			if (mapChipTable.contains(word)) {
				mapChipData_.data[i][j].type = mapChipTable[word];
			}
		}
	}
}

MapChipType MapChipField::GetMapChipTypeByIndex(uint32_t xIndex, uint32_t yIndex) {
	if (xIndex >= kNumBlockHorizontal || yIndex >= kNumBlockVertical) {
		return MapChipType::kBlank;
	}

	return mapChipData_.data[yIndex][xIndex].type;
}

Vector3 MapChipField::GetMapChipPositionByIndex(uint32_t xIndex, uint32_t yIndex) { return Vector3(kBlockWidth * xIndex, kBlockHeight * (kNumBlockVertical - 1 - yIndex), 0); }

uint32_t MapChipField::GetNumBlockVertical() { return kNumBlockVertical; }

uint32_t MapChipField::GetNumBlockHorizontal() { return kNumBlockHorizontal; }

IndexSet MapChipField::GetMapChipIndexSetByPosition(const Vector3& position) {
	IndexSet indexSet = {};
	indexSet.xIndex = static_cast<uint32_t>(position.x / kBlockWidth);

	float y = kNumBlockVertical * kBlockHeight - position.y;
	if (y < 0.0f)
		y = 0.0f;
	indexSet.yIndex = static_cast<uint32_t>(y / kBlockHeight);

	return indexSet;
}

MapRect MapChipField::GetRectByIndex(uint32_t xIndex, uint32_t yIndex) {
	Vector3 center = GetMapChipPositionByIndex(xIndex, yIndex);

	MapRect rect;
	rect.left = center.x - kBlockWidth / 2.0f;
	rect.right = center.x + kBlockWidth / 2.0f;
	rect.bottom = center.y - kBlockHeight / 2.0f;
	rect.top = center.y + kBlockHeight / 2.0f;
	return rect;
}

//void MapChipField::ResetMapChipData() {
//	mapChipData_.data.clear();
//	mapChipData_.data.resize(kNumBlockVertical);
//	for (std::vector<MapChipData>& mapChipDataLine : mapChipData_.data) {
//		mapChipDataLine.resize(kNumBlockHorizontal);
//	}
//}
//
//void MapChipField::LoadMapChipCsv(const std::string& filePath) {
//	ResetMapChipData();
//
//	std::ifstream file;
//	file.open(filePath);
//	assert(file.is_open());
//
//	std::stringstream mapChipCsv;
//	mapChipCsv << file.rdbuf();
//	file.close();
//
//	for (uint32_t i = 0; i < kNumBlockVertical; ++i) {
//		std::string line;
//		getline(mapChipCsv, line);
//		std::istringstream line_stream(line);
//
//		for (uint32_t j = 0; j < kNumBlockHorizontal; ++j) {
//			std::string word;
//			if (line.find(',') != std::string::npos) {
//				// カンマ区切り
//				getline(line_stream, word, ',');
//			} else {
//				// 区切りなし
//				if (j < line.size()) {
//					word = line.substr(j, 1);
//				} else {
//					word = "0";
//				}
//			}
//			mapChipData_.data[i][j].type = mapChipTable.contains(word) ? mapChipTable[word] : MapChipType::kBlank;
//		}
//	}
//}
//
//MapChipType MapChipField::GetMapChipTypeByIndex(uint32_t xIndex, uint32_t yIndex) {
//	if (xIndex < 0 || kNumBlockHorizontal - 1 < xIndex) {
//		return MapChipType::kBlank;
//	}
//	if (yIndex < 0 || kNumBlockVertical - 1 < yIndex) {
//		return MapChipType::kBlank;
//	}
//
//	return mapChipData_.data[yIndex][xIndex].type;
//}
//
//Vector3 MapChipField::GetMapChipPositionByIndex(uint32_t xIndex, uint32_t yIndex) { 
//	return Vector3(kBlockWidth * xIndex, kBlockHeight * (kNumBlockVertical - 1 - yIndex), 0); 
//}
//
//uint32_t MapChipField::GetNumBlockVertical() { return kNumBlockVertical; }
//
//uint32_t MapChipField::GetNumBlockHorizontal() { return kNumBlockHorizontal; }
//
//IndexSet MapChipField::GetMapChipIndexSetByPosition(const Vector3& position) {
//	IndexSet indexSet = {};
//	indexSet.xIndex = static_cast<uint32_t>((position.x + kBlockWidth / 2.0f) / kBlockWidth);
//	indexSet.yIndex = static_cast<uint32_t>((position.y + kBlockHeight / 2.0f) / kBlockHeight);
//	return indexSet; 
//}
//
//MapRect MapChipField::GetRectByIndex(uint32_t xIndex, uint32_t yIndex) { 
//	Vector3 center = GetMapChipPositionByIndex(xIndex, yIndex);
//
//	MapRect rect;
//	rect.left = center.x - kBlockWidth / 2.0f;
//	rect.right = center.x + kBlockWidth / 2.0f;
//	rect.bottom = center.y - kBlockHeight / 2.0f;
//	rect.top = center.y + kBlockHeight / 2.0f;
//	return rect; 
//
//}
