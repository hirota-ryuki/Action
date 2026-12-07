#include "stdafx.h"
#include "LastStandStage.h"

namespace
{
	const char* MODEL_DIR = "Assets/modelData/stage/laststand/";
	const char* GROUND_MODEL_PATH = "Assets/modelData/stage/laststand/ground/LastStandGround.fbx";
	const char* COLLISION_MODEL_PATH = "Assets/modelData/stage/laststand/ground/LastStandCollision.fbx";

	// 座標は cm。X が横（道の真ん中が 0、+X が右）、Z が奥（+Z が砦の中庭の方）、Y が上（地面が 0）。
	// 道路は X が ±465、歩道は ±635 まで。建物は歩道の外に2列、外の見えない壁は ±2400。
	// 部品の向きは、前もって回したモデル（_r0・_r90・_r180・_r270）を選んで決める。ゲームでは位置だけ決める。
	//   r0: 正面が +Z（奥）  r90: 正面が +X（右）  r180: 正面が -Z（手前）  r270: 正面が -X（左）
	//   道の左の建物は r90、右の建物は r270 にすると、正面が道を向く。
	struct Placement {
		const char* part;   // 部品の名前（フォルダ名）
		int rotation;       // 前もって回した角度（0・90・180・270）
		Vector3 position;   // 底の真ん中の位置（cm）
	};

	const Placement PLACEMENTS[] = {
		// ---- エリア1: 焼けた住宅街（Z = 0 〜 43m） ----
		{ "res_house_burnt",  90, {  -1075.0f,    0.0f,    506.2f } },
		{ "res_house_collapsed",  90, {  -1075.0f,    0.0f,   1490.4f } },
		{ "res_house_burnt",  90, {  -1075.0f,    0.0f,   2442.6f } },
		{ "res_house_collapsed",  90, {  -1075.0f,    0.0f,   3448.2f } },
		{ "res_house_collapsed",  90, {  -1950.0f,    0.0f,    557.7f } },
		{ "res_house_burnt",  90, {  -1950.0f,    0.0f,   1541.3f } },
		{ "res_house_collapsed",  90, {  -1950.0f,    0.0f,   2530.2f } },
		{ "res_house_collapsed",  90, {  -1950.0f,    0.0f,   3516.3f } },
		{ "res_house_burnt", 270, {   1075.0f,    0.0f,    532.2f } },
		{ "res_house_collapsed", 270, {   1075.0f,    0.0f,   1533.2f } },
		{ "res_garage_burnt", 270, {   1025.0f,    0.0f,   2390.0f } },
		{ "res_house_burnt", 270, {   1075.0f,    0.0f,   3249.5f } },
		{ "res_garage_burnt", 270, {   2000.0f,    0.0f,    441.6f } },
		{ "res_house_collapsed", 270, {   1950.0f,    0.0f,   1267.7f } },
		{ "res_garage_burnt", 270, {   2000.0f,    0.0f,   2098.4f } },
		{ "res_house_burnt", 270, {   1950.0f,    0.0f,   2888.1f } },
		{ "res_garage_burnt", 270, {   2000.0f,    0.0f,   3674.1f } },
		{ "car_sedan", 270, {    250.0f,    0.0f,   2770.0f } },
		{ "car_pickup", 270, {    200.0f,    0.0f,   1950.0f } },
		{ "prop_pole",  90, {    560.0f,    0.0f,   2000.0f } },
		{ "prop_barrel",  90, {   -590.0f,    0.0f,   1130.0f } },
		{ "prop_barrel",  90, {   -570.0f,    0.0f,   2120.0f } },
		{ "prop_barrel", 270, {    570.0f,    0.0f,   2810.0f } },
		{ "prop_barrel",   0, {    530.0f,    0.0f,   2980.0f } },
		{ "prop_barrel", 270, {   -560.0f,    0.0f,   3630.0f } },
		{ "prop_barrel",  90, {   -590.0f,    0.0f,   3080.0f } },
		{ "prop_barricade",   0, {   -330.0f,    0.0f,   4100.0f } },
		{ "prop_barricade",   0, {    330.0f,    0.0f,   4100.0f } },
		// ---- エリア2: 荒れた商店街（Z = 43 〜 86m） ----
		{ "shop_signfallen",  90, {  -1075.0f,    0.0f,   4833.2f } },
		{ "shop_window",  90, {  -1025.0f,    0.0f,   5739.4f } },
		{ "shop_signfallen",  90, {  -1075.0f,    0.0f,   6688.2f } },
		{ "shop_building3f",  90, {  -1125.0f,    0.0f,   7678.8f } },
		{ "shop_window",  90, {  -2000.0f,    0.0f,   4813.9f } },
		{ "shop_signfallen",  90, {  -1950.0f,    0.0f,   5706.3f } },
		{ "shop_window",  90, {  -2000.0f,    0.0f,   6591.7f } },
		{ "shop_window",  90, {  -2000.0f,    0.0f,   7470.3f } },
		{ "shop_building3f", 270, {   1125.0f,    0.0f,   4932.1f } },
		{ "shop_window", 270, {   1025.0f,    0.0f,   5918.5f } },
		{ "shop_building3f", 270, {   1125.0f,    0.0f,   6942.1f } },
		{ "shop_signfallen", 270, {   1075.0f,    0.0f,   7886.8f } },
		{ "shop_window", 270, {   2000.0f,    0.0f,   4858.4f } },
		{ "shop_window", 270, {   2000.0f,    0.0f,   5717.0f } },
		{ "shop_window", 270, {   2000.0f,    0.0f,   6570.9f } },
		{ "shop_window", 270, {   2000.0f,    0.0f,   7465.6f } },
		{ "car_van", 270, {   -280.0f,    0.0f,   8000.0f } },
		{ "car_sedan",  90, {   -260.0f,    0.0f,   5150.0f } },
		{ "prop_barricade",   0, {   -100.0f,    0.0f,   6200.0f } },
		{ "prop_barricade", 270, {    500.0f,    0.0f,   5990.0f } },
		{ "prop_barricade", 270, {   -570.0f,    0.0f,   5360.0f } },
		{ "prop_barricade",  90, {   -530.0f,    0.0f,   6930.0f } },
		{ "prop_trash", 270, {   -520.0f,    0.0f,   4900.0f } },
		{ "prop_barricade", 270, {   -530.0f,    0.0f,   7680.0f } },
		{ "prop_barricade",  90, {   -520.0f,    0.0f,   5920.0f } },
		{ "prop_trash",  90, {    510.0f,    0.0f,   6350.0f } },
		{ "prop_sandbags",   0, {   -330.0f,    0.0f,   8400.0f } },
		{ "prop_sandbags",   0, {    330.0f,    0.0f,   8400.0f } },
		// ---- エリア3: 工業地帯（Z = 86 〜 124m） ----
		{ "ind_factory",  90, {  -1275.0f,    0.0f,   9521.0f } },
		{ "ind_factory",  90, {  -1275.0f,    0.0f,  11167.9f } },
		{ "prop_container",  90, {  -2230.0f,    0.0f,   9147.3f } },
		{ "prop_container",  90, {  -2230.0f,    0.0f,   9875.7f } },
		{ "prop_container",  90, {  -2230.0f,    0.0f,  10527.9f } },
		{ "prop_container",  90, {  -2230.0f,    0.0f,  11215.3f } },
		{ "prop_container",  90, {  -2230.0f,    0.0f,  11865.9f } },
		{ "ind_factory", 270, {   1275.0f,    0.0f,   9549.2f } },
		{ "ind_factory", 270, {   1275.0f,    0.0f,  11266.1f } },
		{ "prop_container", 270, {   2230.0f,    0.0f,   9031.9f } },
		{ "prop_container", 270, {   2230.0f,    0.0f,   9674.7f } },
		{ "prop_container", 270, {   2230.0f,    0.0f,  10373.3f } },
		{ "prop_container", 270, {   2230.0f,    0.0f,  11085.0f } },
		{ "prop_container", 270, {   2230.0f,    0.0f,  11742.4f } },
		{ "car_pickup",  90, {   -270.0f,    0.0f,  10980.0f } },
		{ "car_van", 270, {    200.0f,    0.0f,   9390.0f } },
		{ "prop_fence",  90, {   -620.0f,    0.0f,   9200.0f } },
		{ "prop_fence",  90, {    620.0f,    0.0f,   9600.0f } },
		{ "prop_fence",  90, {   -620.0f,    0.0f,  10400.0f } },
		{ "prop_fence",  90, {    620.0f,    0.0f,  10800.0f } },
		{ "prop_fence",  90, {   -620.0f,    0.0f,  11600.0f } },
		{ "prop_fence",  90, {    620.0f,    0.0f,  12000.0f } },
		{ "prop_barrel",  90, {    580.0f,    0.0f,  10480.0f } },
		{ "prop_barrel", 180, {    530.0f,    0.0f,  11790.0f } },
		{ "prop_barrel", 180, {    490.0f,    0.0f,  11390.0f } },
		{ "prop_barrel",   0, {   -500.0f,    0.0f,  11510.0f } },
		{ "prop_barrel",   0, {    530.0f,    0.0f,   9630.0f } },
		{ "prop_barrel",  90, {    540.0f,    0.0f,  11630.0f } },
		{ "prop_barrel",   0, {   -500.0f,    0.0f,   9620.0f } },
		{ "prop_barrel",   0, {   -590.0f,    0.0f,  10780.0f } },
		// ---- 砦の中庭（Z = 128 〜 160m）。ボス戦の場所 ----
		{ "fortress_gate", 180, {      0.0f,    0.0f,  12880.0f } },
		{ "fortress_wall", 180, {   -800.0f,    0.0f,  12880.0f } },
		{ "fortress_wall", 180, {    800.0f,    0.0f,  12880.0f } },
		{ "fortress_wall", 180, {  -1600.0f,    0.0f,  12880.0f } },
		{ "fortress_wall", 180, {   1600.0f,    0.0f,  12880.0f } },
		{ "fortress_wall",   0, {      0.0f,    0.0f,  15920.0f } },
		{ "fortress_wall",   0, {   -800.0f,    0.0f,  15920.0f } },
		{ "fortress_wall",   0, {    800.0f,    0.0f,  15920.0f } },
		{ "fortress_wall",   0, {  -1600.0f,    0.0f,  15920.0f } },
		{ "fortress_wall",   0, {   1600.0f,    0.0f,  15920.0f } },
		{ "fortress_wall", 270, {  -2220.0f,    0.0f,  13600.0f } },
		{ "fortress_wall",  90, {   2220.0f,    0.0f,  13600.0f } },
		{ "fortress_wall", 270, {  -2220.0f,    0.0f,  14400.0f } },
		{ "fortress_wall",  90, {   2220.0f,    0.0f,  14400.0f } },
		{ "fortress_wall", 270, {  -2220.0f,    0.0f,  15200.0f } },
		{ "fortress_wall",  90, {   2220.0f,    0.0f,  15200.0f } },
		{ "fortress_tower",   0, {  -2200.0f,    0.0f,  13000.0f } },
		{ "fortress_tower",   0, {  -2200.0f,    0.0f,  15800.0f } },
		{ "fortress_tower",   0, {   2200.0f,    0.0f,  13000.0f } },
		{ "fortress_tower",   0, {   2200.0f,    0.0f,  15800.0f } },
		{ "prop_container",  90, {  -1750.0f,    0.0f,  14000.0f } },
		{ "prop_container",  90, {  -1750.0f,    0.0f,  14800.0f } },
		{ "prop_container",  90, {   1750.0f,    0.0f,  14100.0f } },
		{ "prop_sandbags",   0, {   -900.0f,    0.0f,  13600.0f } },
		{ "prop_sandbags",   0, {    900.0f,    0.0f,  13600.0f } },
		{ "prop_sandbags", 180, {  -1000.0f,    0.0f,  15200.0f } },
		{ "prop_sandbags", 180, {   1000.0f,    0.0f,  15200.0f } },
		{ "prop_sandbags",  90, {  -1200.0f,    0.0f,  14400.0f } },
		{ "prop_sandbags", 270, {   1200.0f,    0.0f,  14400.0f } },
		{ "prop_barrel",   0, {   1600.0f,    0.0f,  15400.0f } },
		{ "prop_barrel",   0, {   1680.0f,    0.0f,  15440.0f } },
		{ "prop_barrel",   0, {   1560.0f,    0.0f,  15520.0f } },
		{ "prop_rubble",   0, {  -1600.0f,    0.0f,  15500.0f } },
		{ "prop_barricade",   0, {    500.0f,    0.0f,  13150.0f } },
		{ "prop_barricade",   0, {   -500.0f,    0.0f,  13150.0f } },
		{ "prop_container",  90, {   1750.0f,  260.0f,  14100.0f } },
	};

	const Vector3 PLAYER_START_POSITION = { 0.0f, 100.0f, 200.0f };
	const Vector3 ENEMY_SPAWN_POSITIONS[LastStandStage::ENEMY_AREA_COUNT] = {
		{ 0.0f, 0.0f,  2500.0f },   // エリア1
		{ 0.0f, 0.0f,  6500.0f },   // エリア2
		{ 0.0f, 0.0f, 10500.0f },   // エリア3
	};
	const Vector3 BOSS_POSITION = { 0.0f, 100.0f, 14400.0f };   // 中庭の真ん中（オレンジの円）
	const Vector3 CENTER_POSITION = { 0.0f, 0.0f, 7800.0f };    // 道の入口（Z = -400）から中庭の奥（Z = 16000）までの真ん中
}

bool LastStandStage::Start()
{
	m_ground.Init(GROUND_MODEL_PATH, nullptr, 0, enModelUpAxisZ, true);
	m_ground.SetShadowCasterFlag(false);
	m_ground.Update();

	m_collisionModel.Init(COLLISION_MODEL_PATH, nullptr, 0, enModelUpAxisZ, false);
	m_collisionModel.Update();
	m_groundPhysics.CreateFromModel(m_collisionModel.GetModel(), m_collisionModel.GetModel().GetWorldMatrix());
	m_groundPhysics.SetFriction(1.0f);

	for (const auto& placement : PLACEMENTS) {
		char path[256];
		snprintf(path, sizeof(path), "%s%s/%s_r%d.fbx", MODEL_DIR, placement.part, placement.part, placement.rotation);

		Piece piece;
		piece.model = std::make_unique<ModelRender>();
		piece.model->Init(path, nullptr, 0, enModelUpAxisZ, true);
		piece.model->SetShadowCasterFlag(true);
		piece.model->SetPosition(placement.position);
		piece.model->Update();

		// 当たり判定は、部品を囲むすき間のない箱（_col。描かない）。見た目の形は窓や壊れた所に穴があり、すり抜けるため。
		snprintf(path, sizeof(path), "%s%s/%s_r%d_col.fbx", MODEL_DIR, placement.part, placement.part, placement.rotation);
		piece.collision = std::make_unique<ModelRender>();
		piece.collision->Init(path, nullptr, 0, enModelUpAxisZ, false);
		piece.collision->SetPosition(placement.position);
		piece.collision->Update();
		piece.physics = std::make_unique<PhysicsStaticObject>();
		piece.physics->CreateFromModel(piece.collision->GetModel(), piece.collision->GetModel().GetWorldMatrix());
		piece.physics->SetFriction(1.0f);
		m_pieces.push_back(std::move(piece));
	}
	return true;
}

void LastStandStage::Render(RenderContext& rc)
{
	m_ground.Draw(rc);
	for (auto& piece : m_pieces) {
		piece.model->Draw(rc);
	}
}

Vector3 LastStandStage::GetPlayerStartPosition()
{
	return PLAYER_START_POSITION;
}

Vector3 LastStandStage::GetEnemySpawnPosition(int area)
{
	return ENEMY_SPAWN_POSITIONS[area];
}

Vector3 LastStandStage::GetBossPosition()
{
	return BOSS_POSITION;
}

Vector3 LastStandStage::GetCenterPosition()
{
	return CENTER_POSITION;
}
