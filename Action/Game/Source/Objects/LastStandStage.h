#pragma once

#include <memory>
#include <vector>

// LastStand（テスト）: 3つのエリアの一本道と、奥の砦の中庭（ボス戦）。
// エリア1 焼けた住宅街 → エリア2 荒れた商店街 → エリア3 工業地帯 → 砦の中庭（真ん中のオレンジの円でボス戦）。
// 部品（Meshy のモデル）は、表 PLACEMENTS のとおりに SetPosition で置く。向きは前もって回したモデルを選んで決める。
// モデルは tools/LastStand/prepare_last_stand.py が書き出す。
class LastStandStage : public IGameObject
{
public:
	bool Start();
	void Render(RenderContext& rc);

	// プレイヤーを置く場所（エリア1の入口、cm）。
	static Vector3 GetPlayerStartPosition();
	// 敵を置く場所（エリア1〜3の道の上に1か所ずつ、cm）。今は場所だけで、敵は置かない。
	static Vector3 GetEnemySpawnPosition(int area);
	static constexpr int ENEMY_AREA_COUNT = 3;
	// ボスを置く場所（中庭の真ん中、cm）。
	static Vector3 GetBossPosition();
	// ステージの真ん中（cm）。スカイキューブを置く。
	static Vector3 GetCenterPosition();

private:
	struct Piece {
		std::unique_ptr<ModelRender> model;
		std::unique_ptr<ModelRender> collision;   // 当たり判定の箱（描かない）
		std::unique_ptr<PhysicsStaticObject> physics;
	};

	std::vector<Piece> m_pieces;
	ModelRender m_ground;
	ModelRender m_collisionModel;     // 地面と見えない壁。当たり判定を作るためだけに読む（描かない）。
	PhysicsStaticObject m_groundPhysics;
};
