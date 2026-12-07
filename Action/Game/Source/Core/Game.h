#pragma once

class Player;
class Enemy;
class GameCamera;
class BossStage;
class LastStandStage;
class UIManager;

namespace nsK2Engine {
	class SkyCube;
}

// ゲーム全体を管理するルートオブジェクト。
// ステージ・プレイヤー・敵・カメラ・スカイキューブの生成と破棄を担う。
class Game : public IGameObject
{
public:
	Game();
	~Game();
	bool Start();
	void Update();
	void Render(RenderContext& rc);

private:
	BossStage* m_bossStage = nullptr;   // ボス戦の広間。
	LastStandStage* m_lastStandStage = nullptr;   // 広間の手前の一本道（テスト）。
	Player* m_player = nullptr;
	Enemy* m_enemy = nullptr;
	GameCamera* m_gameCamera = nullptr;
	UIManager* m_uiManager = nullptr;
	nsK2Engine::SkyCube* m_skyCube = nullptr;  // IBLの環境マップ生成も兼ねる。
};
