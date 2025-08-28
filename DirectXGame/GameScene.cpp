#include "GameScene.h"
#include "imgui.h"
#include "MathFunc.h"

// ゲームプレイフェーズから開始
Phase gamePhase_ = Phase::kPlay;

using namespace KamataEngine;

void GameScene::GenerateBlocks() {
	// 要素数
	uint32_t kNumBlockVertical = mapChipField_->GetNumBlockVertical();
	uint32_t kNumBlockHorizontal = mapChipField_->GetNumBlockHorizontal();

	//// 要素数を変更
	worldTransformBlocks_.resize(kNumBlockVertical);
	worldTransformGoal_.resize(kNumBlockVertical);
	//// キューブの生成
	for (uint32_t i = 0; i < kNumBlockVertical; ++i) {
		worldTransformBlocks_[i].resize(kNumBlockHorizontal);
	}
	for (uint32_t i = 0; i < kNumBlockVertical; ++i) {
		worldTransformGoal_[i].resize(kNumBlockHorizontal);
	}

	for (uint32_t i = 0; i < kNumBlockVertical; ++i) {
		for (uint32_t j = 0; j < kNumBlockHorizontal; ++j) {
			if (mapChipField_->GetMapChipTypeByIndex(j, i) == MapChipType::kBlock) {
				WorldTransform* worldTransform = new WorldTransform();
				worldTransform->Initialize();
				worldTransformBlocks_[i][j] = worldTransform;
				worldTransformBlocks_[i][j]->translation_ = mapChipField_->GetMapChipPositionByIndex(j, i);
			} else if (mapChipField_->GetMapChipTypeByIndex(j, i) == MapChipType::kGoal) {
				WorldTransform* worldTransformGoal = new WorldTransform();
				worldTransformGoal->Initialize();
				worldTransformGoal_[i][j] = worldTransformGoal;
				worldTransformGoal_[i][j]->translation_ = mapChipField_->GetMapChipPositionByIndex(j, i);
			} else {
				worldTransformBlocks_[i][j] = nullptr; // 穴
			}
		}
	}
}

void GameScene::Initialize() {
	
	// テクスチャ読み込み
	textureHandle_ = TextureManager::Load("clear.png");

	// サウンドデータ読み込み
	// soundDataHandle_ = Audio::GetInstance()->LoadWave("mokugyo.wav");

	sprite_ = Sprite::Create(textureHandle_, {450, 50});
	model_ = Model::CreateFromOBJ("player", true);
	blockModel_ = Model::CreateFromOBJ("block", true);
	GoalModel_ = Model::CreateFromOBJ("goal", true);
	enemyModel_ = Model::CreateFromOBJ("enemy3", true);
	particleModel_ = Model::CreateFromOBJ("particles", true);
	modelSkydome_ = Model::CreateFromOBJ("tenkyu2", true);

	worldTransform_.Initialize();
	worldTransform_.scale_ = {0.0f, 0.0f, 0.0f};       // ← ここで大きさを変更
	worldTransform_.translation_ = {100.0f, 0.0f, 0.0f}; // 必要なら位置も調整
	worldTransform_.rotation_ = {0.0f, 0.0f, 0.0f};    // 必要なら回転も調整
	camera_.Initialize();

	startTimer_ = 0.0f;

	// 音声再生
	// Audio::GetInstance()->PlayWave(soundDataHandle_);
	// voiceHandle_ = Audio::GetInstance()->PlayWave(soundDataHandle_, true);

	// ライン描画が参照するカメラを指定する(アドレス渡し)
	PrimitiveDrawer::GetInstance()->SetCamera(&camera_);

	// デバッグカメラの生成
	debugCamera_ = new DebugCamera(1280, 720);

	// 軸方向表示を有効にする
	AxisIndicator::GetInstance()->SetVisible(true);
#ifdef _DEBUG
	AxisIndicator::GetInstance()->SetTargetCamera(&debugCamera_->GetCamera());
#endif

	// マップチップフィールドの生成
	mapChipField_ = new MapChipField;
	mapChipField_->LoadMapChipCsv("Resources/maptip.csv");
	GenerateBlocks();

	// 自キャラの生成
	Vector3 playerPosition = {0.0f,0.0f,0.0f};
	player_ = new Player();
	playerPosition = mapChipField_->GetMapChipPositionByIndex(2, 11);
	player_->Initialize(model_, textureHandle_, &camera_, playerPosition);
	player_->setMapChipField(mapChipField_);

	//敵キャラの生成
	Vector3 EnemyPosition = {0.0f, 0.0f, 0.0f};
	for (int32_t i = 0; i < 3; ++i) {
		Enemy* newEnemy = new Enemy();
		EnemyPosition = mapChipField_->GetMapChipPositionByIndex((i + 2) * 8, 18);
		newEnemy->Initialize(enemyModel_, &camera_, EnemyPosition);
		enemies_.push_back(newEnemy);
	}

	// カメラコントローラ-の生成
	cameraController_ = new CameraController;
	cameraController_->Initialize();
	cameraController_->SetTarget(player_);
	cameraController_->SetMovableArea({0.0f, 100.0f, 0.0f, 100.0f});
	cameraController_->Reset();

	//死亡時のパーティクル
	deathParticles_ = new DeathParticles;
	deathParticles_->Initialize(particleModel_, &camera_, playerPosition);

	// 天球の生成
	skydome_ = new Skydome();
	skydome_->Initialize(modelSkydome_, &camera_);

	finished_ = false;
	isClearText_ = false;
	clearCount = 0;
}

Matrix4x4 Multiply(const Matrix4x4& m1, const Matrix4x4& m2) {
	Matrix4x4 result;

	for (int row = 0; row < 4; ++row) {
		for (int col = 0; col < 4; ++col) {
			result.m[row][col] = 0.0f;
			for (int k = 0; k < 4; ++k) {
				result.m[row][col] += m1.m[row][k] * m2.m[k][col];
			}
		}
	}

	return result;
}

Matrix4x4 MakeAffineMatrix(const Vector3& scale, const Vector3& rotate, const Vector3& translate) {

	Matrix4x4 MakeRotateXMatrix;

	MakeRotateXMatrix.m[0][0] = 1.0f;
	MakeRotateXMatrix.m[0][1] = 0.0f;
	MakeRotateXMatrix.m[0][2] = 0.0f;
	MakeRotateXMatrix.m[0][3] = 0.0f;

	MakeRotateXMatrix.m[1][0] = 0.0f;
	MakeRotateXMatrix.m[1][1] = std::cos(rotate.x);
	MakeRotateXMatrix.m[1][2] = std::sin(rotate.x);
	MakeRotateXMatrix.m[1][3] = 0.0f;

	MakeRotateXMatrix.m[2][0] = 0.0f;
	MakeRotateXMatrix.m[2][1] = -std::sin(rotate.x);
	MakeRotateXMatrix.m[2][2] = std::cos(rotate.x);
	MakeRotateXMatrix.m[2][3] = 0.0f;

	MakeRotateXMatrix.m[3][0] = 0.0f;
	MakeRotateXMatrix.m[3][1] = 0.0f;
	MakeRotateXMatrix.m[3][2] = 0.0f;
	MakeRotateXMatrix.m[3][3] = 1.0f;

	Matrix4x4 MakeRotateYMatrix;

	MakeRotateYMatrix.m[0][0] = std::cos(rotate.y);
	MakeRotateYMatrix.m[0][1] = 0.0f;
	MakeRotateYMatrix.m[0][2] = -std::sin(rotate.y);
	MakeRotateYMatrix.m[0][3] = 0.0f;

	MakeRotateYMatrix.m[1][0] = 0.0f;
	MakeRotateYMatrix.m[1][1] = 1.0f;
	MakeRotateYMatrix.m[1][2] = 0.0f;
	MakeRotateYMatrix.m[1][3] = 0.0f;

	MakeRotateYMatrix.m[2][0] = std::sin(rotate.y);
	MakeRotateYMatrix.m[2][1] = 0.0f;
	MakeRotateYMatrix.m[2][2] = std::cos(rotate.y);
	MakeRotateYMatrix.m[2][3] = 0.0f;

	MakeRotateYMatrix.m[3][0] = 0.0f;
	MakeRotateYMatrix.m[3][1] = 0.0f;
	MakeRotateYMatrix.m[3][2] = 0.0f;
	MakeRotateYMatrix.m[3][3] = 1.0f;

	Matrix4x4 MakeRotateZMatrix;

	MakeRotateZMatrix.m[0][0] = std::cos(rotate.z);
	MakeRotateZMatrix.m[0][1] = std::sin(rotate.z);
	MakeRotateZMatrix.m[0][2] = 0.0f;
	MakeRotateZMatrix.m[0][3] = 0.0f;

	MakeRotateZMatrix.m[1][0] = -std::sin(rotate.z);
	MakeRotateZMatrix.m[1][1] = std::cos(rotate.z);
	MakeRotateZMatrix.m[1][2] = 0.0f;
	MakeRotateZMatrix.m[1][3] = 0.0f;

	MakeRotateZMatrix.m[2][0] = 0.0f;
	MakeRotateZMatrix.m[2][1] = 0.0f;
	MakeRotateZMatrix.m[2][2] = 1.0f;
	MakeRotateZMatrix.m[2][3] = 0.0f;

	MakeRotateZMatrix.m[3][0] = 0.0f;
	MakeRotateZMatrix.m[3][1] = 0.0f;
	MakeRotateZMatrix.m[3][2] = 0.0f;
	MakeRotateZMatrix.m[3][3] = 1.0f;

	Matrix4x4 MakeRotateXYZMatrix = Multiply(MakeRotateXMatrix, Multiply(MakeRotateYMatrix, MakeRotateZMatrix));

	Matrix4x4 result;

	result.m[0][0] = MakeRotateXYZMatrix.m[0][0] * scale.x;
	result.m[0][1] = MakeRotateXYZMatrix.m[0][1] * scale.x;
	result.m[0][2] = MakeRotateXYZMatrix.m[0][2] * scale.x;
	result.m[0][3] = 0.0f;

	result.m[1][0] = MakeRotateXYZMatrix.m[1][0] * scale.y;
	result.m[1][1] = MakeRotateXYZMatrix.m[1][1] * scale.y;
	result.m[1][2] = MakeRotateXYZMatrix.m[1][2] * scale.y;
	result.m[1][3] = 0.0f;

	result.m[2][0] = MakeRotateXYZMatrix.m[2][0] * scale.z;
	result.m[2][1] = MakeRotateXYZMatrix.m[2][1] * scale.z;
	result.m[2][2] = MakeRotateXYZMatrix.m[2][2] * scale.z;
	result.m[2][3] = 0.0f;

	result.m[3][0] = translate.x;
	result.m[3][1] = translate.y;
	result.m[3][2] = translate.z;
	result.m[3][3] = 1.0f;

	return result;
}

void GameScene::Update() {
	switch (gamePhase_) { 
		case Phase::kPlay:
	    //ゲームプレイフェーズ
		Vector2 position = sprite_->GetPosition();
		/*position.x += 2.0f;
		position.y += 1.0f;*/
		sprite_->SetPosition(position);

		if (Input::GetInstance()->TriggerKey(DIK_SPACE)) {
			// 音声停止
			// Audio::GetInstance()->StopWave(voiceHandle_);
		}

		skydome_->Update();
		player_->Update();
		for (Enemy* newEnemy : enemies_) {
			newEnemy->Update();
		}
		/*if (deathParticles_) {
			deathParticles_->Update();
		}*/

		cameraController_->Update();
		camera_.translation_ = cameraController_->GetCamera().translation_;

		//ブロック配置
		for (std::vector<WorldTransform*>& worldTransformBlockLine : worldTransformBlocks_) {
			for (WorldTransform* worldTransformBlock : worldTransformBlockLine) {
				if (!worldTransformBlock)
					continue;

				worldTransformBlock->scale_ = {1.0f, 1.0f, 1.0f};    // 等倍スケール
				worldTransformBlock->rotation_ = {0.0f, 0.0f, 0.0f}; // 無回転
				// worldTransformBlock->translation_ = {0.0f, 0.0f, 0.0f};  // 配列生成時の位置
				Matrix4x4 affineMatrix = MakeAffineMatrix(worldTransformBlock->scale_, worldTransformBlock->rotation_, worldTransformBlock->translation_);

				// アフィン変換行列の合成
				worldTransformBlock->matWorld_ = affineMatrix;

				// 定数バッファに転送
				worldTransformBlock->TransferMatrix();
			}
		}
		//ゴール配置
		for (std::vector<WorldTransform*>& worldTransformBlockLine : worldTransformGoal_) {
			for (WorldTransform* worldTransformGoal : worldTransformBlockLine) {
				if (!worldTransformGoal)
					continue;

				worldTransformGoal->scale_ = {1.0f, 1.0f, 1.0f};    // 等倍スケール
				worldTransformGoal->rotation_ = {0.0f, 1.0f, 0.0f}; // 無回転
				// worldTransformBlock->translation_ = {0.0f, 0.0f, 0.0f};  // 配列生成時の位置
				Matrix4x4 affineMatrix = MakeAffineMatrix(worldTransformGoal->scale_, worldTransformGoal->rotation_, worldTransformGoal->translation_);

				// アフィン変換行列の合成
				worldTransformGoal->matWorld_ = affineMatrix;

				// 定数バッファに転送
				worldTransformGoal->TransferMatrix();
			}
		}

		/*if (startTimer_ <= 300.0f) {
			startTimer_ += 1.0f;
		}*/
		CheckAllCollision();

		
		if (player_->GetWorldPosition().x >= 98.0f && player_->GetWorldPosition().y >= 20.0f) {
			isClearText_ = true;
		}
		if (isClearText_) {

			if (clearCount <= 120) {
				clearCount++;
			}
		}
		if (clearCount >= 120) {
			finished_ = true;
		}

		if (player_->IsDead()) {
			startTimer_ = 1.0f;
		} else {
			startTimer_ = 0.0f;
		}

			if (player_->IsDead()) {
			    gamePhase_ = Phase::kDeath;
				//自キャラの座標を取得
			    const Vector3& deathParticlesPosition = player_->GetWorldPosition();
			    if (deathParticles_) {
				    deathParticles_->Initialize(particleModel_, &camera_, deathParticlesPosition);
				    deathParticles_->Update();
			    }
			}

		break;
	    case Phase::kDeath:
			//デス演出フェーズ
		    skydome_->Update();
		    for (Enemy* newEnemy : enemies_) {
			    newEnemy->Update();
		    }
		    deathParticles_->Update();

			for (std::vector<WorldTransform*>& worldTransformBlockLine : worldTransformBlocks_) {
			    for (WorldTransform* worldTransformBlock : worldTransformBlockLine) {
				    if (!worldTransformBlock)
					    continue;

				    worldTransformBlock->scale_ = {1.0f, 1.0f, 1.0f};    // 等倍スケール
				    worldTransformBlock->rotation_ = {0.0f, 0.0f, 0.0f}; // 無回転
				    // worldTransformBlock->translation_ = {0.0f, 0.0f, 0.0f};  // 配列生成時の位置
				    Matrix4x4 affineMatrix = MakeAffineMatrix(worldTransformBlock->scale_, worldTransformBlock->rotation_, worldTransformBlock->translation_);

				    // アフィン変換行列の合成
				    worldTransformBlock->matWorld_ = affineMatrix;

				    // 定数バッファに転送
				    worldTransformBlock->TransferMatrix();
			    }
		    }

			if (deathParticles_ && deathParticles_->IsFinished()) {
			    finished_ = true;
			}

		break;
	}

	//Vector2 position = sprite_->GetPosition();
	//position.x += 2.0f;
	//position.y += 1.0f;
	//sprite_->SetPosition(position);

	//if (Input::GetInstance()->TriggerKey(DIK_SPACE)) {
	//	// 音声停止
	//	// Audio::GetInstance()->StopWave(voiceHandle_);
	//}

	//skydome_->Update();
	//player_->Update();
	//for (Enemy* newEnemy : enemies_) {
	//	newEnemy->Update();
	//}
	//if (deathParticles_) {
	//	deathParticles_->Update();
	//}

	//cameraController_->Update();
	//camera_.translation_ = cameraController_->GetCamera().translation_;

	//for (std::vector<WorldTransform*>& worldTransformBlockLine : worldTransformBlocks_) {
	//	for (WorldTransform* worldTransformBlock : worldTransformBlockLine) {
	//		if (!worldTransformBlock)
	//			continue;

	//		worldTransformBlock->scale_ = {1.0f, 1.0f, 1.0f};    // 等倍スケール
	//		worldTransformBlock->rotation_ = {0.0f, 0.0f, 0.0f}; // 無回転
	//		// worldTransformBlock->translation_ = {0.0f, 0.0f, 0.0f};  // 配列生成時の位置
	//		Matrix4x4 affineMatrix = MakeAffineMatrix(worldTransformBlock->scale_, worldTransformBlock->rotation_, worldTransformBlock->translation_);

	//		// アフィン変換行列の合成
	//		worldTransformBlock->matWorld_ = affineMatrix;

	//		// 定数バッファに転送
	//		worldTransformBlock->TransferMatrix();
	//	}
	//}

	//CheckAllCollision();

	if (isDebugCameraActive_) {
		debugCamera_->Update();
		camera_.matView = debugCamera_->GetCamera().matView;
		camera_.matProjection = debugCamera_->GetCamera().matProjection;
		camera_.TransferMatrix();
	} else {
		camera_.UpdateMatrix();
	}

#ifdef _DEBUG
	// デモウィンドウの表示を有効化
	ImGui::ShowDemoWindow();
	ImGui::Begin("Debug1");
	// デバッグテキストの表示
	ImGui::Text("startTimer: %.1f", startTimer_);
	// ImGui::Text("Miyashita Tsunagu %d.%d.%d", 2005, 11, 20);
	// ImGui::InputFloat3("InputFloat3", inputFloat3);
	ImGui::End();

	// デバッグカメラ
	if (Input::GetInstance()->TriggerKey(DIK_Q)) {
		isDebugCameraActive_ = !isDebugCameraActive_;
	} else {
		isDebugCameraActive_ = isDebugCameraActive_;
	}

	/*if (isDebugCameraActive_) {
		debugCamera_->Update();
		camera_.matView = debugCamera_->GetCamera().matView;
		camera_.matProjection = debugCamera_->GetCamera().matProjection;
		camera_.TransferMatrix();
	} else {
		camera_.UpdateMatrix();
	}*/

#endif
}

void GameScene::Draw() {

	// DirectXCommonインスタンスの取得
	DirectXCommon* dxCommon = DirectXCommon::GetInstance();

	// 3Dモデル描画前処理
	Model::PreDraw(dxCommon->GetCommandList());

	// 3Dモデル描画
	// model_->Draw(worldTransform_, camera_, textureHandle_);
	// model_->Draw(worldTransform_, debugCamera_->GetCamera(), textureHandle_);
	for (std::vector<WorldTransform*>& worldTransformBlockLine : worldTransformBlocks_) {
		for (WorldTransform* worldTransformBlock : worldTransformBlockLine) {
			if (!worldTransformBlock)
				continue;
			blockModel_->Draw(*worldTransformBlock, camera_);
			
		}
	}
	//GoalModel_->Draw( camera_);
	for (std::vector<WorldTransform*>& worldTransformBlockLine : worldTransformGoal_) {
		for (WorldTransform* worldTransformGoal : worldTransformBlockLine) {
			if (!worldTransformGoal)
				continue;
			GoalModel_->Draw(*worldTransformGoal, camera_);
		}
	}
	// 天球の描画
	skydome_->Draw();
	// プレイヤーの描画
	player_->Draw();
	// 敵キャラの描画
	for (Enemy* newEnemy : enemies_) {
		newEnemy->Draw();
	}

	if (deathParticles_) {
		deathParticles_->Draw();
	}

	// 3Dモデル描画後処理
	Model::PostDraw();

	// スプライト描画前処理
	Sprite::PreDraw(dxCommon->GetCommandList());

	if (isClearText_) {
		sprite_->Draw();
	}

	// スプライト描画後処理
	Sprite::PostDraw();
}

void GameScene::CheckAllCollision() {
	#pragma region //自キャラと敵キャラの当たり判定
	AABB aabb1, aabb2;
	//自キャラの座標
	aabb1 = player_->GetAABB();
	//自キャラと敵キャラ全ての当たり判定
	for (Enemy* newEnemy : enemies_) {
		aabb2 = newEnemy->GetAABB();
		//AABBどうしの当たり判定
		//if (startTimer_ >= 300.0f) {
			if (IsCollision(aabb1, aabb2)) {
				// 自キャラの衝突関数を呼び出す
				player_->OnCollision(newEnemy);
				newEnemy->OnCollision(player_);
			}
		//}
	}

	#pragma endregion

}

void GameScene::ChangePhase() {
	switch (gamePhase_) {
	case Phase::kPlay:

		break;
	case Phase::kDeath:
		break;
	}
}

GameScene::~GameScene() {
	if (sprite_) {
		delete sprite_;
		sprite_ = nullptr;
	}

	if (model_) {
		delete model_;
		model_ = nullptr;
	}

	for (std::vector<WorldTransform*>& worldTransformBlockLine : worldTransformBlocks_) {
		for (WorldTransform* worldTransformBlock : worldTransformBlockLine) {
			delete worldTransformBlock;
		}
	}
	worldTransformBlocks_.clear();

	for (std::vector<WorldTransform*>& worldTransformBlockLine : worldTransformGoal_) {
		for (WorldTransform* worldTransformGoal : worldTransformBlockLine) {
			delete worldTransformGoal;
		}
	}
	worldTransformGoal_.clear();

	for (Enemy* enemy : enemies_) {
		delete enemy;
	}
	enemies_.clear();

	if (deathParticles_) {
		delete deathParticles_;
		deathParticles_ = nullptr;
	}

	delete blockModel_;
	delete debugCamera_;
	delete player_;
	delete modelSkydome_;
	delete skydome_;
	delete mapChipField_;
}

//void GameScene::GenerateBlocks() {
//	// 要素数
//	uint32_t kNumBlockVertical = mapChipField_->GetNumBlockVertical();
//	uint32_t kNumBlockHorizontal = mapChipField_->GetNumBlockHorizontal();
//
//	//// 要素数を変更
//	worldTransformBlocks_.resize(kNumBlockVertical);
//	//// キューブの生成
//	for (uint32_t i = 0; i < kNumBlockVertical; ++i) {
//		worldTransformBlocks_[i].resize(kNumBlockHorizontal);
//	}
//
//	for (uint32_t i = 0; i < kNumBlockVertical; ++i) {
//		for (uint32_t j = 0; j < kNumBlockHorizontal; ++j) {
//			if (mapChipField_->GetMapChipTypeByIndex(j, i) == MapChipType::kBlock) {
//				WorldTransform* worldTransform = new WorldTransform();
//				worldTransform->Initialize();
//				worldTransformBlocks_[i][j] = worldTransform;
//				worldTransformBlocks_[i][j]->translation_ = mapChipField_->GetMapChipPositionByIndex(j, i);
//			} else {
//				worldTransformBlocks_[i][j] = nullptr; // 穴
//			}
//		}
//	}
// 
//}
//
//void GameScene::Initialize() {
//	// テクスチャ読み込み
//	textureHandle_ = TextureManager::Load("uvChecker.png");
//
//	// サウンドデータ読み込み
//	// soundDataHandle_ = Audio::GetInstance()->LoadWave("mokugyo.wav");
//
//	sprite_ = Sprite::Create(textureHandle_, {100, 50});
//	model_ = Model::Create();
//	blockModel_ = Model::Create();
//	modelSkydome_ = Model::CreateFromOBJ("tenkyu2", true);
//
//	worldTransform_.Initialize();
//	worldTransform_.scale_ = {0.0f, 0.0f, 0.0f}; // ← ここで大きさを変更
//	worldTransform_.translation_ = {0.0f, 0.0f, 0.0f}; // 必要なら位置も調整
//	worldTransform_.rotation_ = {0.0f, 0.0f, 0.0f};    // 必要なら回転も調整
//	camera_.Initialize();
//
//	// 音声再生
//	// Audio::GetInstance()->PlayWave(soundDataHandle_);
//	// voiceHandle_ = Audio::GetInstance()->PlayWave(soundDataHandle_, true);
//
//	// ライン描画が参照するカメラを指定する(アドレス渡し)
//	PrimitiveDrawer::GetInstance()->SetCamera(&camera_);
//
//	// デバッグカメラの生成
//	debugCamera_ = new DebugCamera(1280, 720);
//
//	// 軸方向表示を有効にする
//	AxisIndicator::GetInstance()->SetVisible(true);
//	AxisIndicator::GetInstance()->SetTargetCamera(&debugCamera_->GetCamera());
//
//	// マップチップフィールドの生成
//	mapChipField_ = new MapChipField;
//	mapChipField_->LoadMapChipCsv("Resources/maptip.csv");
//	GenerateBlocks();
//
//	// 自キャラの生成
//	Vector3 playerPosition = mapChipField_->GetMapChipPositionByIndex(0, 11);
//	player_ = new Player();
//	player_->Initialize(model_, textureHandle_, &camera_, playerPosition);
//	player_->setMapChipField(mapChipField_);
//
//	//カメラコントローラ-の生成
//	cameraController_ = new CameraController;
//	cameraController_->Initialize();
//	cameraController_->SetTarget(player_);
//	cameraController_->SetMovableArea({0.0f, 100.0f, 0.0f, 0.0f});
//	cameraController_->Reset();
//
//	//天球の生成
//	skydome_ = new Skydome();
//	skydome_->Initialize(modelSkydome_ ,&camera_);
//
//}
//
//Matrix4x4 Multiply(const Matrix4x4& m1, const Matrix4x4& m2) {
//	Matrix4x4 result;
//
//	for (int row = 0; row < 4; ++row) {
//		for (int col = 0; col < 4; ++col) {
//			result.m[row][col] = 0.0f;
//			for (int k = 0; k < 4; ++k) {
//				result.m[row][col] += m1.m[row][k] * m2.m[k][col];
//			}
//		}
//	}
//
//	return result;
//}
//
//Matrix4x4 MakeAffineMatrix(const Vector3& scale, const Vector3& rotate, const Vector3& translate) {
//
//	Matrix4x4 MakeRotateXMatrix;
//
//	MakeRotateXMatrix.m[0][0] = 1.0f;
//	MakeRotateXMatrix.m[0][1] = 0.0f;
//	MakeRotateXMatrix.m[0][2] = 0.0f;
//	MakeRotateXMatrix.m[0][3] = 0.0f;
//
//	MakeRotateXMatrix.m[1][0] = 0.0f;
//	MakeRotateXMatrix.m[1][1] = std::cos(rotate.x);
//	MakeRotateXMatrix.m[1][2] = std::sin(rotate.x);
//	MakeRotateXMatrix.m[1][3] = 0.0f;
//
//	MakeRotateXMatrix.m[2][0] = 0.0f;
//	MakeRotateXMatrix.m[2][1] = -std::sin(rotate.x);
//	MakeRotateXMatrix.m[2][2] = std::cos(rotate.x);
//	MakeRotateXMatrix.m[2][3] = 0.0f;
//
//	MakeRotateXMatrix.m[3][0] = 0.0f;
//	MakeRotateXMatrix.m[3][1] = 0.0f;
//	MakeRotateXMatrix.m[3][2] = 0.0f;
//	MakeRotateXMatrix.m[3][3] = 1.0f;
//
//	Matrix4x4 MakeRotateYMatrix;
//
//	MakeRotateYMatrix.m[0][0] = std::cos(rotate.y);
//	MakeRotateYMatrix.m[0][1] = 0.0f;
//	MakeRotateYMatrix.m[0][2] = -std::sin(rotate.y);
//	MakeRotateYMatrix.m[0][3] = 0.0f;
//
//	MakeRotateYMatrix.m[1][0] = 0.0f;
//	MakeRotateYMatrix.m[1][1] = 1.0f;
//	MakeRotateYMatrix.m[1][2] = 0.0f;
//	MakeRotateYMatrix.m[1][3] = 0.0f;
//
//	MakeRotateYMatrix.m[2][0] = std::sin(rotate.y);
//	MakeRotateYMatrix.m[2][1] = 0.0f;
//	MakeRotateYMatrix.m[2][2] = std::cos(rotate.y);
//	MakeRotateYMatrix.m[2][3] = 0.0f;
//
//	MakeRotateYMatrix.m[3][0] = 0.0f;
//	MakeRotateYMatrix.m[3][1] = 0.0f;
//	MakeRotateYMatrix.m[3][2] = 0.0f;
//	MakeRotateYMatrix.m[3][3] = 1.0f;
//
//	Matrix4x4 MakeRotateZMatrix;
//
//	MakeRotateZMatrix.m[0][0] = std::cos(rotate.z);
//	MakeRotateZMatrix.m[0][1] = std::sin(rotate.z);
//	MakeRotateZMatrix.m[0][2] = 0.0f;
//	MakeRotateZMatrix.m[0][3] = 0.0f;
//
//	MakeRotateZMatrix.m[1][0] = -std::sin(rotate.z);
//	MakeRotateZMatrix.m[1][1] = std::cos(rotate.z);
//	MakeRotateZMatrix.m[1][2] = 0.0f;
//	MakeRotateZMatrix.m[1][3] = 0.0f;
//
//	MakeRotateZMatrix.m[2][0] = 0.0f;
//	MakeRotateZMatrix.m[2][1] = 0.0f;
//	MakeRotateZMatrix.m[2][2] = 1.0f;
//	MakeRotateZMatrix.m[2][3] = 0.0f;
//
//	MakeRotateZMatrix.m[3][0] = 0.0f;
//	MakeRotateZMatrix.m[3][1] = 0.0f;
//	MakeRotateZMatrix.m[3][2] = 0.0f;
//	MakeRotateZMatrix.m[3][3] = 1.0f;
//
//	Matrix4x4 MakeRotateXYZMatrix = Multiply(MakeRotateXMatrix, Multiply(MakeRotateYMatrix, MakeRotateZMatrix));
//
//	Matrix4x4 result;
//
//	result.m[0][0] = MakeRotateXYZMatrix.m[0][0] * scale.x;
//	result.m[0][1] = MakeRotateXYZMatrix.m[0][1] * scale.x;
//	result.m[0][2] = MakeRotateXYZMatrix.m[0][2] * scale.x;
//	result.m[0][3] = 0.0f;
//
//	result.m[1][0] = MakeRotateXYZMatrix.m[1][0] * scale.y;
//	result.m[1][1] = MakeRotateXYZMatrix.m[1][1] * scale.y;
//	result.m[1][2] = MakeRotateXYZMatrix.m[1][2] * scale.y;
//	result.m[1][3] = 0.0f;
//
//	result.m[2][0] = MakeRotateXYZMatrix.m[2][0] * scale.z;
//	result.m[2][1] = MakeRotateXYZMatrix.m[2][1] * scale.z;
//	result.m[2][2] = MakeRotateXYZMatrix.m[2][2] * scale.z;
//	result.m[2][3] = 0.0f;
//
//	result.m[3][0] = translate.x;
//	result.m[3][1] = translate.y;
//	result.m[3][2] = translate.z;
//	result.m[3][3] = 1.0f;
//
//	return result;
//}
//
//void GameScene::Update() {
//	Vector2 position = sprite_->GetPosition();
//	position.x += 2.0f;
//	position.y += 1.0f;
//	sprite_->SetPosition(position);
//
//	if (Input::GetInstance()->TriggerKey(DIK_SPACE)) {
//		// 音声停止
//		// Audio::GetInstance()->StopWave(voiceHandle_);
//	}
//
//	skydome_->Update();
//	player_->Update();
//	cameraController_->Update();
//	camera_.translation_ = cameraController_->GetCamera().translation_;
//
//	for (std::vector<WorldTransform*>& worldTransformBlockLine : worldTransformBlocks_) {
//		for (WorldTransform* worldTransformBlock : worldTransformBlockLine) {
//			if (!worldTransformBlock)
//				continue;
//
//			worldTransformBlock->scale_ = {1.0f, 1.0f, 1.0f};    // 等倍スケール
//			worldTransformBlock->rotation_ = {0.0f, 0.0f, 0.0f}; // 無回転
//			// worldTransformBlock->translation_ = {0.0f, 0.0f, 0.0f};  // 配列生成時の位置
//			Matrix4x4 affineMatrix = MakeAffineMatrix(worldTransformBlock->scale_, worldTransformBlock->rotation_, worldTransformBlock->translation_);
//
//			// アフィン変換行列の合成
//			worldTransformBlock->matWorld_ = affineMatrix;
//
//			// 定数バッファに転送
//			worldTransformBlock->TransferMatrix();
//		}
//	}
//
//#ifdef _DEBUG
//	// デモウィンドウの表示を有効化
//	ImGui::ShowDemoWindow();
//	ImGui::Begin("Debug1");
//	// デバッグテキストの表示
//	//ImGui::Text("Miyashita Tsunagu %d.%d.%d", 2005, 11, 20);
//	//ImGui::InputFloat3("InputFloat3", inputFloat3);
//	ImGui::End();
//
//	//デバッグカメラ
//	if (Input::GetInstance()->TriggerKey(DIK_Q)) {
//		isDebugCameraActive_ = !isDebugCameraActive_;
//	} else {
//		isDebugCameraActive_ = isDebugCameraActive_;
//	}
//
//	if (isDebugCameraActive_) {
//		debugCamera_->Update();
//		camera_.matView = debugCamera_->GetCamera().matView;
//		camera_.matProjection = debugCamera_->GetCamera().matProjection;
//		camera_.TransferMatrix();
//	} else {
//		camera_.UpdateMatrix();
//	}
//
//#endif
//}
//
//void GameScene::Draw() {
//
//	// DirectXCommonインスタンスの取得
//	DirectXCommon* dxCommon = DirectXCommon::GetInstance();
//
//	// スプライト描画前処理
//	// Sprite::PreDraw(dxCommon->GetCommandList());
//
//	// sprite_->Draw();
//
//	// スプライト描画後処理
//	// Sprite::PostDraw();
//
//	// 3Dモデル描画前処理
//	Model::PreDraw(dxCommon->GetCommandList());
//
//	// 3Dモデル描画
//	//model_->Draw(worldTransform_, camera_, textureHandle_);
//	//model_->Draw(worldTransform_, debugCamera_->GetCamera(), textureHandle_);
//	for (std::vector<WorldTransform*>& worldTransformBlockLine : worldTransformBlocks_) {
//		for (WorldTransform* worldTransformBlock : worldTransformBlockLine) {
//			if (!worldTransformBlock)
//				continue;
//			blockModel_->Draw(*worldTransformBlock, camera_);
//		}
//	}
//	//天球の描画
//	skydome_->Draw();
//	//プレイヤーの描画
//	player_->Draw();
//
//	// 3Dモデル描画後処理
//	Model::PostDraw();
//}
//
//GameScene::~GameScene() {
//	if (sprite_) {
//		delete sprite_;
//		sprite_ = nullptr;
//	}
//
//	if (model_) {
//		delete model_;
//		model_ = nullptr;
//	}
//
//	for (std::vector<WorldTransform*>& worldTransformBlockLine : worldTransformBlocks_) {
//		for (WorldTransform* worldTransformBlock : worldTransformBlockLine) {
//			delete worldTransformBlock;
//		}
//	}
//	worldTransformBlocks_.clear();
//	delete blockModel_;
//	delete debugCamera_;
//	delete player_;
//	delete modelSkydome_;
//	delete skydome_;
//	delete mapChipField_;
//}