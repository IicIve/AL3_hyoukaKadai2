#include "GameScene.h"
#include "KamataEngine.h"
#include "TitleScene.h"
#include <Windows.h>

using namespace KamataEngine;

enum class Scene {
	kUnknown = 0,
	kTitle,
	kGame,
};

Scene scene = Scene::kUnknown;

GameScene* gameScene = nullptr;
TitleScene* titleScene = nullptr;

void ChangeScene();
void UpdateScene();
void DrawScene();

// Windowsアプリでのエントリーポイント(main関数)
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
	KamataEngine::Initialize(L"LE2B_26_ミヤシタ_ツナグ_チノイロ");

	ImGuiManager* imguiManager = ImGuiManager::GetInstance();

	scene = Scene::kTitle;
	titleScene = new TitleScene();
	titleScene->Initialize();

	/*GameScene* gameScene = new GameScene();
	gameScene->Initialize();*/

	// テクスチャハンドル
	uint32_t textureHandle_ = 0;
	textureHandle_ = TextureManager::Load("uvChecker.png");

	DirectXCommon* dxCommon = DirectXCommon::GetInstance();
	while (true) {
		// エンジンの更新
		if (KamataEngine::Update()) {
			break;
		}

		imguiManager->Begin();

		// ゲームシーンの更新
	    //gameScene->Update();
		//titleScene->Update();
		//シーン切り替え
		ChangeScene();
		//現在シーン更新
		UpdateScene();
		imguiManager->End();
		// 描画開始
		dxCommon->PreDraw();
		// ゲームシーンの描画
		// titleScene->Draw();
		//gameScene->Draw();
		//現在シーンの描画
		DrawScene();
		// 軸表示の描画
		AxisIndicator::GetInstance()->Draw();
		// ImGuiの描画
		imguiManager->Draw();
		// 描画終了
		dxCommon->PostDraw();
	}

	 delete titleScene;
	 titleScene = nullptr;

	 delete gameScene;
	 gameScene = nullptr;

	// エンジンの終了処理
	KamataEngine::Finalize();

	return 0;
}

void ChangeScene() {
	switch (scene) { 
		case Scene::kTitle:
		if (titleScene->IsFinished()) {
			// シーン変更
			scene = Scene::kGame;
			// 旧シーンの解放
			delete titleScene;
			titleScene = nullptr;
			// 新シーンの生成と初期化
			gameScene = new GameScene;
			gameScene->Initialize();
		}
		break;
	    case Scene::kGame:
		    if (gameScene->IsFinished()) {
			    // シーン変更
			    scene = Scene::kTitle;
			    // 旧シーンの解放
			    delete gameScene;
			    gameScene = nullptr;
			    // 新シーンの生成と初期化
			    titleScene = new TitleScene;
			    titleScene->Initialize();
		    }
		    break;
		    break;
	}
}

void UpdateScene() {
	switch (scene) {
	case Scene::kTitle:
		titleScene->Update();
		break;
	case Scene::kGame:
		gameScene->Update();
		break;
	}

}

void DrawScene() {
	switch (scene) {
	case Scene::kTitle:
		titleScene->Draw();
		break;
	case Scene::kGame:
		gameScene->Draw();
		break;
	}

}
