#include "stdafx.h"
#include "LastStandStage.h"

namespace
{
	const std::string MODEL_DIR = "Assets/modelData/stage/laststand/";
	const char* GROUND_MODEL_PATH = "Assets/modelData/stage/laststand/ground/LastStandGround.fbx";
	const char* COLLISION_MODEL_PATH = "Assets/modelData/stage/laststand/ground/LastStandCollision.fbx";

	// 座標は cm。X が横（道の真ん中が 0、+X が右）、Z が奥（+Z が砦の中庭の方）、Y が上（地面が 0）。
	// 道路は X が ±465、歩道は ±635 まで。建物は歩道の外に2列、外の見えない壁は ±2400。
	// 部品の向きは、前もって回したモデル（_r0・_r90・_r180・_r270）を選んで決める。ゲームでは位置だけ決める。
	//   r0: 正面が +Z（奥）  r90: 正面が +X（右）  r180: 正面が -Z（手前）  r270: 正面が -X（左）
	//   道の左の建物は r90、右の建物は r270 にすると、正面が道を向く。
	// 部品は、次の3つの表の同じ番号の行で1つ（番号 0 の部品は PART_NAMES[0]・PART_ROTATIONS[0]・PART_POSITIONS[0]）。
	// 行の数は LastStandStage::PLACEMENT_COUNT と同じにする（足したり消したりしたら、3つの表とヘッダの数をそろえる）。

	// 部品の名前（フォルダ名）。
	const std::string PART_NAMES[LastStandStage::PLACEMENT_COUNT] = {
		// ---- エリア1: 焼けた住宅街（Z = 0 〜 43m） ----
		"res_house_burnt",
		"res_house_collapsed",
		"res_house_burnt",
		"res_house_collapsed",
		"res_house_collapsed",
		"res_house_burnt",
		"res_house_collapsed",
		"res_house_collapsed",
		"res_house_burnt",
		"res_house_collapsed",
		"res_garage_burnt",
		"res_house_burnt",
		"res_garage_burnt",
		"res_house_collapsed",
		"res_garage_burnt",
		"res_house_burnt",
		"res_garage_burnt",
		"car_sedan",
		"car_pickup",
		"prop_pole",
		"prop_barrel",
		"prop_barrel",
		"prop_barrel",
		"prop_barrel",
		"prop_barrel",
		"prop_barrel",
		"prop_barricade",
		"prop_barricade",
		// ---- エリア2: 荒れた商店街（Z = 43 〜 86m） ----
		"shop_signfallen",
		"shop_window",
		"shop_signfallen",
		"shop_building3f",
		"shop_window",
		"shop_signfallen",
		"shop_window",
		"shop_window",
		"shop_building3f",
		"shop_window",
		"shop_building3f",
		"shop_signfallen",
		"shop_window",
		"shop_window",
		"shop_window",
		"shop_window",
		"car_van",
		"car_sedan",
		"prop_barricade",
		"prop_barricade",
		"prop_barricade",
		"prop_barricade",
		"prop_trash",
		"prop_barricade",
		"prop_barricade",
		"prop_trash",
		"prop_sandbags",
		"prop_sandbags",
		// ---- エリア3: 工業地帯（Z = 86 〜 124m） ----
		"ind_factory",
		"ind_factory",
		"prop_container",
		"prop_container",
		"prop_container",
		"prop_container",
		"prop_container",
		"ind_factory",
		"ind_factory",
		"prop_container",
		"prop_container",
		"prop_container",
		"prop_container",
		"prop_container",
		"car_pickup",
		"car_van",
		"prop_fence",
		"prop_fence",
		"prop_fence",
		"prop_fence",
		"prop_fence",
		"prop_fence",
		"prop_barrel",
		"prop_barrel",
		"prop_barrel",
		"prop_barrel",
		"prop_barrel",
		"prop_barrel",
		"prop_barrel",
		"prop_barrel",
		// ---- 砦の中庭（Z = 128 〜 160m）。ボス戦の場所 ----
		"fortress_gate",
		"fortress_wall",
		"fortress_wall",
		"fortress_wall",
		"fortress_wall",
		"fortress_wall",
		"fortress_wall",
		"fortress_wall",
		"fortress_wall",
		"fortress_wall",
		"fortress_wall",
		"fortress_wall",
		"fortress_wall",
		"fortress_wall",
		"fortress_wall",
		"fortress_wall",
		"fortress_tower",
		"fortress_tower",
		"fortress_tower",
		"fortress_tower",
		"prop_container",
		"prop_container",
		"prop_container",
		"prop_sandbags",
		"prop_sandbags",
		"prop_sandbags",
		"prop_sandbags",
		"prop_sandbags",
		"prop_sandbags",
		"prop_barrel",
		"prop_barrel",
		"prop_barrel",
		"prop_rubble",
		"prop_barricade",
		"prop_barricade",
		"prop_container",
	};

	// 前もって回した角度（0・90・180・270）。
	const int PART_ROTATIONS[LastStandStage::PLACEMENT_COUNT] = {
		// ---- エリア1: 焼けた住宅街（Z = 0 〜 43m） ----
		90,
		90,
		90,
		90,
		90,
		90,
		90,
		90,
		270,
		270,
		270,
		270,
		270,
		270,
		270,
		270,
		270,
		270,
		270,
		90,
		90,
		90,
		270,
		0,
		270,
		90,
		0,
		0,
		// ---- エリア2: 荒れた商店街（Z = 43 〜 86m） ----
		90,
		90,
		90,
		90,
		90,
		90,
		90,
		90,
		270,
		270,
		270,
		270,
		270,
		270,
		270,
		270,
		270,
		90,
		0,
		270,
		270,
		90,
		270,
		270,
		90,
		90,
		0,
		0,
		// ---- エリア3: 工業地帯（Z = 86 〜 124m） ----
		90,
		90,
		90,
		90,
		90,
		90,
		90,
		270,
		270,
		270,
		270,
		270,
		270,
		270,
		90,
		270,
		90,
		90,
		90,
		90,
		90,
		90,
		90,
		180,
		180,
		0,
		0,
		90,
		0,
		0,
		// ---- 砦の中庭（Z = 128 〜 160m）。ボス戦の場所 ----
		180,
		180,
		180,
		180,
		180,
		0,
		0,
		0,
		0,
		0,
		270,
		90,
		270,
		90,
		270,
		90,
		0,
		0,
		0,
		0,
		90,
		90,
		90,
		0,
		0,
		180,
		180,
		90,
		270,
		0,
		0,
		0,
		0,
		0,
		0,
		90,
	};

	// 底の真ん中の位置（cm）。
	const Vector3 PART_POSITIONS[LastStandStage::PLACEMENT_COUNT] = {
		// ---- エリア1: 焼けた住宅街（Z = 0 〜 43m） ----
		{ -1075.0f, 0.0f, 506.2f },
		{ -1075.0f, 0.0f, 1490.4f },
		{ -1075.0f, 0.0f, 2442.6f },
		{ -1075.0f, 0.0f, 3448.2f },
		{ -1950.0f, 0.0f, 557.7f },
		{ -1950.0f, 0.0f, 1541.3f },
		{ -1950.0f, 0.0f, 2530.2f },
		{ -1950.0f, 0.0f, 3516.3f },
		{ 1075.0f, 0.0f, 532.2f },
		{ 1075.0f, 0.0f, 1533.2f },
		{ 1025.0f, 0.0f, 2390.0f },
		{ 1075.0f, 0.0f, 3249.5f },
		{ 2000.0f, 0.0f, 441.6f },
		{ 1950.0f, 0.0f, 1267.7f },
		{ 2000.0f, 0.0f, 2098.4f },
		{ 1950.0f, 0.0f, 2888.1f },
		{ 2000.0f, 0.0f, 3674.1f },
		{ 250.0f, 0.0f, 2770.0f },
		{ 200.0f, 0.0f, 1950.0f },
		{ 560.0f, 0.0f, 2000.0f },
		{ -590.0f, 0.0f, 1130.0f },
		{ -570.0f, 0.0f, 2120.0f },
		{ 570.0f, 0.0f, 2810.0f },
		{ 530.0f, 0.0f, 2980.0f },
		{ -560.0f, 0.0f, 3630.0f },
		{ -590.0f, 0.0f, 3080.0f },
		{ -330.0f, 0.0f, 4100.0f },
		{ 330.0f, 0.0f, 4100.0f },
		// ---- エリア2: 荒れた商店街（Z = 43 〜 86m） ----
		{ -1075.0f, 0.0f, 4833.2f },
		{ -1025.0f, 0.0f, 5739.4f },
		{ -1075.0f, 0.0f, 6688.2f },
		{ -1125.0f, 0.0f, 7678.8f },
		{ -2000.0f, 0.0f, 4813.9f },
		{ -1950.0f, 0.0f, 5706.3f },
		{ -2000.0f, 0.0f, 6591.7f },
		{ -2000.0f, 0.0f, 7470.3f },
		{ 1125.0f, 0.0f, 4932.1f },
		{ 1025.0f, 0.0f, 5918.5f },
		{ 1125.0f, 0.0f, 6942.1f },
		{ 1075.0f, 0.0f, 7886.8f },
		{ 2000.0f, 0.0f, 4858.4f },
		{ 2000.0f, 0.0f, 5717.0f },
		{ 2000.0f, 0.0f, 6570.9f },
		{ 2000.0f, 0.0f, 7465.6f },
		{ -280.0f, 0.0f, 8000.0f },
		{ -260.0f, 0.0f, 5150.0f },
		{ -100.0f, 0.0f, 6200.0f },
		{ 500.0f, 0.0f, 5990.0f },
		{ -570.0f, 0.0f, 5360.0f },
		{ -530.0f, 0.0f, 6930.0f },
		{ -520.0f, 0.0f, 4900.0f },
		{ -530.0f, 0.0f, 7680.0f },
		{ -520.0f, 0.0f, 5920.0f },
		{ 510.0f, 0.0f, 6350.0f },
		{ -330.0f, 0.0f, 8400.0f },
		{ 330.0f, 0.0f, 8400.0f },
		// ---- エリア3: 工業地帯（Z = 86 〜 124m） ----
		{ -1275.0f, 0.0f, 9521.0f },
		{ -1275.0f, 0.0f, 11167.9f },
		{ -2230.0f, 0.0f, 9147.3f },
		{ -2230.0f, 0.0f, 9875.7f },
		{ -2230.0f, 0.0f, 10527.9f },
		{ -2230.0f, 0.0f, 11215.3f },
		{ -2230.0f, 0.0f, 11865.9f },
		{ 1275.0f, 0.0f, 9549.2f },
		{ 1275.0f, 0.0f, 11266.1f },
		{ 2230.0f, 0.0f, 9031.9f },
		{ 2230.0f, 0.0f, 9674.7f },
		{ 2230.0f, 0.0f, 10373.3f },
		{ 2230.0f, 0.0f, 11085.0f },
		{ 2230.0f, 0.0f, 11742.4f },
		{ -270.0f, 0.0f, 10980.0f },
		{ 200.0f, 0.0f, 9390.0f },
		{ -620.0f, 0.0f, 9200.0f },
		{ 620.0f, 0.0f, 9600.0f },
		{ -620.0f, 0.0f, 10400.0f },
		{ 620.0f, 0.0f, 10800.0f },
		{ -620.0f, 0.0f, 11600.0f },
		{ 620.0f, 0.0f, 12000.0f },
		{ 580.0f, 0.0f, 10480.0f },
		{ 530.0f, 0.0f, 11790.0f },
		{ 490.0f, 0.0f, 11390.0f },
		{ -500.0f, 0.0f, 11510.0f },
		{ 530.0f, 0.0f, 9630.0f },
		{ 540.0f, 0.0f, 11630.0f },
		{ -500.0f, 0.0f, 9620.0f },
		{ -590.0f, 0.0f, 10780.0f },
		// ---- 砦の中庭（Z = 128 〜 160m）。ボス戦の場所 ----
		{ 0.0f, 0.0f, 12880.0f },
		{ -800.0f, 0.0f, 12880.0f },
		{ 800.0f, 0.0f, 12880.0f },
		{ -1600.0f, 0.0f, 12880.0f },
		{ 1600.0f, 0.0f, 12880.0f },
		{ 0.0f, 0.0f, 15920.0f },
		{ -800.0f, 0.0f, 15920.0f },
		{ 800.0f, 0.0f, 15920.0f },
		{ -1600.0f, 0.0f, 15920.0f },
		{ 1600.0f, 0.0f, 15920.0f },
		{ -2220.0f, 0.0f, 13600.0f },
		{ 2220.0f, 0.0f, 13600.0f },
		{ -2220.0f, 0.0f, 14400.0f },
		{ 2220.0f, 0.0f, 14400.0f },
		{ -2220.0f, 0.0f, 15200.0f },
		{ 2220.0f, 0.0f, 15200.0f },
		{ -2200.0f, 0.0f, 13000.0f },
		{ -2200.0f, 0.0f, 15800.0f },
		{ 2200.0f, 0.0f, 13000.0f },
		{ 2200.0f, 0.0f, 15800.0f },
		{ -1750.0f, 0.0f, 14000.0f },
		{ -1750.0f, 0.0f, 14800.0f },
		{ 1750.0f, 0.0f, 14100.0f },
		{ -900.0f, 0.0f, 13600.0f },
		{ 900.0f, 0.0f, 13600.0f },
		{ -1000.0f, 0.0f, 15200.0f },
		{ 1000.0f, 0.0f, 15200.0f },
		{ -1200.0f, 0.0f, 14400.0f },
		{ 1200.0f, 0.0f, 14400.0f },
		{ 1600.0f, 0.0f, 15400.0f },
		{ 1680.0f, 0.0f, 15440.0f },
		{ 1560.0f, 0.0f, 15520.0f },
		{ -1600.0f, 0.0f, 15500.0f },
		{ 500.0f, 0.0f, 13150.0f },
		{ -500.0f, 0.0f, 13150.0f },
		{ 1750.0f, 260.0f, 14100.0f },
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

	for (int i = 0; i < PLACEMENT_COUNT; i++) {
		// 例: Assets/modelData/stage/laststand/res_house_burnt/res_house_burnt_r90.fbx
		std::string name = MODEL_DIR + PART_NAMES[i] + "/" + PART_NAMES[i] + "_r" + std::to_string(PART_ROTATIONS[i]);
		std::string modelPath = name + ".fbx";
		std::string collisionPath = name + "_col.fbx";

		m_models[i].Init(modelPath.c_str(), nullptr, 0, enModelUpAxisZ, true);
		m_models[i].SetShadowCasterFlag(true);
		m_models[i].SetPosition(PART_POSITIONS[i]);
		m_models[i].Update();

		// 当たり判定は、部品を囲むすき間のない箱（_col。描かない）。見た目の形は窓や壊れた所に穴があり、すり抜けるため。
		m_collisionModels[i].Init(collisionPath.c_str(), nullptr, 0, enModelUpAxisZ, false);
		m_collisionModels[i].SetPosition(PART_POSITIONS[i]);
		m_collisionModels[i].Update();
		m_physics[i].CreateFromModel(m_collisionModels[i].GetModel(), m_collisionModels[i].GetModel().GetWorldMatrix());
		m_physics[i].SetFriction(1.0f);
	}
	return true;
}

void LastStandStage::Render(RenderContext& rc)
{
	m_ground.Draw(rc);
	for (int i = 0; i < PLACEMENT_COUNT; i++) {
		m_models[i].Draw(rc);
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
