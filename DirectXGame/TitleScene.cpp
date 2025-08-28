#include "TitleScene.h"
#include "Fade.h"
#include "MathFunc.h"


using namespace KamataEngine;

void TitleScene::Initialize() { 
	fade_ = new Fade();
	fade_->Initialize();
	fade_->Start(Status::FadeIn, 7.0f);
	titleModel_ = Model::CreateFromOBJ("title", true);
	modelSkydome_ = Model::CreateFromOBJ("tenkyu2", true);
	// テクスチャ読み込み
	pressSpace = TextureManager::Load("pressSpace.png");
	sprite_ = Sprite::Create(pressSpace, {520, 450});
	worldTransform_.Initialize();
	worldTransform_.scale_ = {1.0f, 1.0f, 1.0f};       // ← ここで大きさを変更
	worldTransform_.translation_ = {-10.0f, -4.0f, 0.0f}; // 必要なら位置も調整
	worldTransform_.rotation_ = {0.0f, 5.2f, 0.0f};    // 必要なら回転も調整
	camera_.Initialize();

		// 天球の生成
	skydome_ = new Skydome();
	skydome_->Initialize(modelSkydome_, &camera_);
}

void TitleScene::Update() { 
	//switch (phase_) {
	//case ScenePhase::kFadeIn:
	//	fade_->Start(Status::FadeIn, 3.0f);
	//	fade_->Update();
	//	if (fade_->IsFinished()) {
	//		phase_ = ScenePhase::kMain;
	//	}
	//	break;

	//case ScenePhase::kMain:
	//	// メインの処理
	//	if (Input::GetInstance()->PushKey(DIK_SPACE)) {
	//		fade_->Start(Status::FadeOut, 3.0f); // 3秒かけてフェードアウト
	//		phase_ = ScenePhase::kFadeOut;
	//	}
	//	break;

	//case ScenePhase::kFadeOut:
	//	fade_->Update();
	//	if (fade_->IsFinished()) {
	//		finished_ = true; // シーン終了フラグ
	//	}
	//	break;
	//}
	//フェードの更新
	fade_->Update();

	Matrix4x4 affineMatrix = AffineMatrix(worldTransform_.scale_, worldTransform_.rotation_, worldTransform_.translation_);
	worldTransform_.matWorld_ = affineMatrix;
	// 定数バッファに転送
	worldTransform_.TransferMatrix();

	if (Input::GetInstance()->PushKey(DIK_SPACE)) {
		finished_ = true;
	}

}

void TitleScene::Draw() {
	
	// DirectXCommonインスタンスの取得
	DirectXCommon* dxCommon = DirectXCommon::GetInstance();
	// 3Dモデル描画前処理
	Model::PreDraw(dxCommon->GetCommandList());

	// 3Dモデル描画
	titleModel_->Draw(worldTransform_, camera_);
	// 天球の描画
	skydome_->Draw();
	
	// 3Dモデル描画後処理
	Model::PostDraw();

	// フェードの描画
	fade_->Draw();

	// スプライト描画前処理
	Sprite::PreDraw(dxCommon->GetCommandList());

	sprite_->Draw();

	// スプライト描画後処理
	Sprite::PostDraw();

}

TitleScene::~TitleScene() { delete fade_; }
