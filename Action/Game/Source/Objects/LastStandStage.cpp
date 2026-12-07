#include "stdafx.h"
#include "LastStandStage.h"
#include "Actor.h"
#include "BossStage.h"

namespace
{
	const char* MODEL_DIR = "Assets/modelData/stage/laststand/";
	const char* GROUND_MODEL_PATH = "Assets/modelData/stage/laststand/ground/LastStandGround.fbx";
	const char* COLLISION_MODEL_PATH = "Assets/modelData/stage/laststand/ground/LastStandCollision.fbx";

	// 座標は cm。X が横（道の真ん中が 0）、Z が奥（+Z がボス戦の広間の方）、Y が上（地面が 0）。
	// 道路は X が ±500、歩道は ±800 まで。建物は歩道の外に、正面を道へ向けて置く。
	// 部品の正面は、回さないと +Z を向く。左の建物は +90°（正面が +X）、右の建物は -90°（正面が -X）。
	constexpr float FACE_RIGHT = 90.0f;    // 道の左に置いて、正面を道（+X）へ
	constexpr float FACE_LEFT = -90.0f;    // 道の右に置いて、正面を道（-X）へ

	struct Placement {
		const char* part;   // 部品の名前（フォルダ名と FBX の名前）
		Vector3 position;   // 底の真ん中の位置（cm）
		float rotationY;    // Y 軸まわりの回転（度）
	};

	const Placement PLACEMENTS[] = {
		// ---- エリア1: 焼けた住宅街（Z = -17700 〜 -12700） ----
		{ "res_house_burnt",     { -1250.0f, 0.0f, -16800.0f }, FACE_RIGHT },
		{ "res_garage_burnt",    { -1200.0f, 0.0f, -15800.0f }, FACE_RIGHT },
		{ "res_house_collapsed", { -1250.0f, 0.0f, -14800.0f }, FACE_RIGHT },
		{ "res_house_burnt",     { -1250.0f, 0.0f, -13600.0f }, FACE_RIGHT },
		{ "res_house_collapsed", {  1250.0f, 0.0f, -16700.0f }, FACE_LEFT },
		{ "res_house_burnt",     {  1250.0f, 0.0f, -15600.0f }, FACE_LEFT },
		{ "res_garage_burnt",    {  1200.0f, 0.0f, -14600.0f }, FACE_LEFT },
		{ "res_house_collapsed", {  1250.0f, 0.0f, -13600.0f }, FACE_LEFT },
		{ "prop_pole",           {   650.0f, 0.0f, -15000.0f }, 90.0f },
		{ "car_sedan",           {  -250.0f, 0.0f, -15800.0f }, 20.0f },
		{ "prop_rubble",         {   300.0f, 0.0f, -14200.0f }, 35.0f },
		{ "prop_trash",          {  -650.0f, 0.0f, -14500.0f }, 90.0f },
		// エリア1と2の境目の扉（バリケード）。今は真ん中を開けておく。
		{ "prop_barricade",      {  -400.0f, 0.0f, -12700.0f }, 0.0f },
		{ "prop_barricade",      {  -700.0f, 0.0f, -12700.0f }, 0.0f },
		{ "prop_barricade",      {   400.0f, 0.0f, -12700.0f }, 0.0f },
		{ "prop_barricade",      {   700.0f, 0.0f, -12700.0f }, 0.0f },

		// ---- エリア2: 荒れた商店街（Z = -12700 〜 -7700） ----
		{ "shop_signfallen",     { -1250.0f, 0.0f, -12000.0f }, FACE_RIGHT },
		{ "shop_building3f",     { -1300.0f, 0.0f, -11000.0f }, FACE_RIGHT },
		{ "shop_window",         { -1200.0f, 0.0f, -10000.0f }, FACE_RIGHT },
		{ "shop_building3f",     { -1300.0f, 0.0f,  -9000.0f }, FACE_RIGHT },
		{ "shop_signfallen",     { -1250.0f, 0.0f,  -8100.0f }, FACE_RIGHT },
		{ "shop_window",         {  1200.0f, 0.0f, -12100.0f }, FACE_LEFT },
		{ "shop_signfallen",     {  1250.0f, 0.0f, -11200.0f }, FACE_LEFT },
		{ "shop_building3f",     {  1300.0f, 0.0f, -10200.0f }, FACE_LEFT },
		{ "shop_window",         {  1200.0f, 0.0f,  -9250.0f }, FACE_LEFT },
		{ "shop_signfallen",     {  1250.0f, 0.0f,  -8400.0f }, FACE_LEFT },
		{ "car_van",             {   300.0f, 0.0f, -10800.0f }, -15.0f },
		{ "prop_trash",          {   650.0f, 0.0f, -11500.0f }, 0.0f },
		{ "prop_trash",          {  -650.0f, 0.0f,  -9600.0f }, 180.0f },
		{ "prop_barricade",      {  -150.0f, 0.0f, -10000.0f }, 30.0f },
		// エリア2と3の境目の扉（土のう）。
		{ "prop_sandbags",       {  -400.0f, 0.0f,  -7700.0f }, 0.0f },
		{ "prop_sandbags",       {  -700.0f, 0.0f,  -7700.0f }, 0.0f },
		{ "prop_sandbags",       {   400.0f, 0.0f,  -7700.0f }, 0.0f },
		{ "prop_sandbags",       {   700.0f, 0.0f,  -7700.0f }, 0.0f },

		// ---- エリア3: 工業地帯（Z = -7700 〜 -2700） ----
		{ "ind_warehouse",       { -1550.0f, 0.0f,  -6400.0f }, FACE_RIGHT },
		{ "ind_watertower",      { -1100.0f, 0.0f,  -5100.0f }, 0.0f },
		{ "ind_factory",         { -1450.0f, 0.0f,  -3800.0f }, FACE_RIGHT },
		{ "ind_factory",         {  1450.0f, 0.0f,  -6700.0f }, FACE_LEFT },
		{ "prop_container",      {  1200.0f, 0.0f,  -5500.0f }, 90.0f },
		{ "prop_container",      {  1200.0f, 260.0f, -5500.0f }, 95.0f },
		{ "ind_warehouse",       {  1550.0f, 0.0f,  -4000.0f }, FACE_LEFT },
		{ "prop_barrel",         {   600.0f, 0.0f,  -6200.0f }, 0.0f },
		{ "prop_barrel",         {   680.0f, 0.0f,  -6130.0f }, 40.0f },
		{ "prop_barrel",         {  -600.0f, 0.0f,  -4500.0f }, 0.0f },
		{ "car_pickup",          {  -200.0f, 0.0f,  -5800.0f }, -25.0f },
		{ "prop_fence",          {   850.0f, 0.0f,  -7000.0f }, 90.0f },
		{ "prop_fence",          {   850.0f, 0.0f,  -4800.0f }, 90.0f },
		{ "prop_rubble",         {   250.0f, 0.0f,  -3600.0f }, 0.0f },

		// ---- 砦（Z = -2750）。門をくぐるとボス戦の広間へ移る ----
		{ "fortress_gate",       {     0.0f, 0.0f,  -2750.0f }, 180.0f },
		{ "fortress_wall",       {  -800.0f, 0.0f,  -2750.0f }, 180.0f },
		{ "fortress_wall",       { -1600.0f, 0.0f,  -2750.0f }, 180.0f },
		{ "fortress_wall",       { -2400.0f, 0.0f,  -2750.0f }, 180.0f },
		{ "fortress_wall",       {   800.0f, 0.0f,  -2750.0f }, 180.0f },
		{ "fortress_wall",       {  1600.0f, 0.0f,  -2750.0f }, 180.0f },
		{ "fortress_wall",       {  2400.0f, 0.0f,  -2750.0f }, 180.0f },
		{ "fortress_tower",      { -2950.0f, 0.0f,  -2750.0f }, 0.0f },
		{ "fortress_tower",      {  2950.0f, 0.0f,  -2750.0f }, 0.0f },
		{ "prop_sandbags",       {  -550.0f, 0.0f,  -3200.0f }, 180.0f },
		{ "prop_sandbags",       {   550.0f, 0.0f,  -3200.0f }, 180.0f },
	};

	const Vector3 PLAYER_START_POSITION = { 0.0f, 100.0f, -17200.0f };
	const Vector3 ENEMY_SPAWN_POSITIONS[LastStandStage::ENEMY_AREA_COUNT] = {
		{ 0.0f, 0.0f, -14000.0f },   // エリア1
		{ 0.0f, 0.0f,  -9000.0f },   // エリア2
		{ 0.0f, 0.0f,  -4500.0f },   // エリア3
	};

	// 門の通り道（この箱にプレイヤーが入ったら、ボス戦の広間へ移す）。
	constexpr float GATE_HALF_WIDTH = 250.0f;
	// 門の奥（Z = -2650）から広間の入口の壁（Z = -2400）までの間。広間の中（Z > -2400）では移さない。
	constexpr float GATE_ENTER_Z = -2600.0f;
	constexpr float GATE_EXIT_Z = -2400.0f;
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
		snprintf(path, sizeof(path), "%s%s/%s.fbx", MODEL_DIR, placement.part, placement.part);

		Piece piece;
		piece.model = std::make_unique<ModelRender>();
		piece.model->Init(path, nullptr, 0, enModelUpAxisZ, true);
		piece.model->SetShadowCasterFlag(true);
		Quaternion rotation;
		rotation.SetRotationDegY(placement.rotationY);
		piece.model->SetPosition(placement.position);
		piece.model->SetRotation(rotation);
		piece.model->Update();

		// 当たり判定は見た目と同じ形（テストなので単純な形にはしない）。
		piece.physics = std::make_unique<PhysicsStaticObject>();
		piece.physics->CreateFromModel(piece.model->GetModel(), piece.model->GetModel().GetWorldMatrix());
		piece.physics->SetFriction(1.0f);
		m_pieces.push_back(std::move(piece));
	}
	return true;
}

void LastStandStage::Update()
{
	if (m_player == nullptr) {
		return;
	}
	// 砦の門をくぐったら、ボス戦の広間の入口へ移す。
	const Vector3& position = m_player->GetPosition();
	if (position.z > GATE_ENTER_Z && position.z < GATE_EXIT_Z && fabsf(position.x) < GATE_HALF_WIDTH) {
		m_player->SetPosition(BossStage::GetPlayerStartPosition());
	}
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
