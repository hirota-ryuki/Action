#pragma once

#include <string>

// LastStand（テスト）: 3つのエリアの一本道と、奥の砦の中庭（ボス戦）。
// エリア1 焼けた住宅街 → エリア2 荒れた商店街 → エリア3 工業地帯 → 砦の中庭（真ん中のオレンジの円でボス戦）。
// 部品（Meshy のモデル）は、LastStandStage.cpp の表（PART_NAMES・PART_ROTATIONS・PART_POSITIONS）のとおりに SetPosition で置く。向きは前もって回したモデルを選んで決める。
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
	// 置く部品の数（LastStandStage.cpp の PART_NAMES・PART_ROTATIONS・PART_POSITIONS の行の数）。
	static constexpr int PLACEMENT_COUNT = 122;
	// ボスを置く場所（中庭の真ん中、cm）。
	static Vector3 GetBossPosition();
	// ステージの真ん中（cm）。スカイキューブを置く。
	static Vector3 GetCenterPosition();

private:
	ModelRender m_models[PLACEMENT_COUNT];            // 部品の見た目。表（PART_NAMES など）と同じ番号。
	ModelRender m_collisionModels[PLACEMENT_COUNT];   // 部品の当たり判定の箱（描かない）。
	PhysicsStaticObject m_physics[PLACEMENT_COUNT];   // 箱から作った当たり判定。
	ModelRender m_ground;
	ModelRender m_collisionModel;     // 地面と見えない壁。当たり判定を作るためだけに読む（描かない）。
	PhysicsStaticObject m_groundPhysics;
};
