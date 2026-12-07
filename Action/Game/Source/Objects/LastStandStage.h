#pragma once

#include <memory>
#include <vector>

class Actor;

// LastStand（テスト）: ボス戦の広間の手前にある、4エリアの一本道。
// エリア1 焼けた住宅街 → エリア2 荒れた商店街 → エリア3 工業地帯 → 砦の門をくぐるとボス戦の広間（エリア4）へ移る。
// 部品（Meshy のモデル）は、表 PLACEMENTS のとおりに1つずつ位置と Y 軸の回転を決めて置く。
// モデルは tools/LastStand/prepare_last_stand.py が書き出す。
class LastStandStage : public IGameObject
{
public:
	bool Start();
	void Update();
	void Render(RenderContext& rc);

	// 門をくぐったら広間に移すキャラクター（プレイヤー）。
	void SetPlayer(Actor* player) { m_player = player; }

	// プレイヤーを置く場所（エリア1の入口、cm）。
	static Vector3 GetPlayerStartPosition();
	// 敵を置く場所（エリア1〜3の道の上に1か所ずつ、cm）。今は場所だけで、敵は置かない。
	static Vector3 GetEnemySpawnPosition(int area);
	static constexpr int ENEMY_AREA_COUNT = 3;

private:
	struct Piece {
		std::unique_ptr<ModelRender> model;
		std::unique_ptr<PhysicsStaticObject> physics;
	};

	std::vector<Piece> m_pieces;
	ModelRender m_ground;
	ModelRender m_collisionModel;     // 地面と見えない壁。当たり判定を作るためだけに読む（描かない）。
	PhysicsStaticObject m_groundPhysics;
	Actor* m_player = nullptr;
};
