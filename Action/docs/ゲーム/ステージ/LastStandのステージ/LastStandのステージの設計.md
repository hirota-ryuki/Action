# LastStandのステージの設計

作成日: 2026-12-07
対象: ブランチ `test/laststand`（テスト。main には入れない）。[LastStandStage.h](../../../../Game/Source/Objects/LastStandStage.h)・[LastStandStage.cpp](../../../../Game/Source/Objects/LastStandStage.cpp)、モデルを作るスクリプト [prepare_last_stand.py](../../../../tools/LastStand/prepare_last_stand.py)
経緯: [LastStandのステージの経緯](LastStandのステージの経緯.md)
手順: [LastStandのステージの手順](LastStandのステージの手順.md)

荒れた街の一本道を3つのエリアに分けて進み、奥の砦の中庭でボスと戦うステージです。Meshy で作った部品（建物・車・小物・砦）を、表のとおりに並べます。

- **部品は位置だけ決めて置く。** 向きは、Blender で前もって回したモデル（0°・90°・180°・270°の4つ）を選んで決める。ゲームでは `SetPosition` だけを使う。
- **当たり判定は、部品を囲むすき間のない箱。** 見た目の形は使わない。
- **初めて読む人向けに書く。** 構造体・`std::vector`・`std::unique_ptr` を使わず、数を決めた配列と、同じ番号の3つの表で書く。

**用語:**

| 用語 | 何のことか |
|---|---|
| 部品 | Meshy で作った、1つずつのモデル（焼けた家・コンテナ・砦の壁など23種類） |
| 前もって回したモデル | 1つの部品を Y 軸まわりに 0°・90°・180°・270° 回して書き出した4つの FBX（`〇〇_r90.fbx` など） |
| 当たり判定の箱 | 部品のまわりを囲む箱だけのモデル（`〇〇_r90_col.fbx`）。描かず、当たり判定を作るためだけに読む |
| スカイキューブ | 空の絵を内側に貼った大きな箱。カメラのまわりに空を描く |

![上から見た並び（Blender で確かめたもの）](画像/LastStandのステージ_1_上から見た並び.jpg)

---

## 1. 全体像

```
            +Z（奥）  単位は m。X が横（道の真ん中が 0、+X が画面の右）
  Z = 128〜160  ┌─塔──── 壁 ────塔─┐  砦の中庭。真ん中のオレンジの円（Z = 144）でボス戦
                │  土のう  ◎  コンテナ │
                └─塔── 壁 ─門─ 壁 ──塔─┘
  Z =  86〜124  工場・給水塔 │道│ 工場・コンテナ        エリア3: 工業地帯
  Z =  43〜 86  店・雑居ビル │道│ 店・雑居ビル          エリア2: 荒れた商店街
  Z =   0〜 43  焼けた家     │道│ 焼けた家・ガレージ    エリア1: 焼けた住宅街
                         プレイヤー（Z = 2）
            X = -24      -6.35 0 6.35        24
```

- 道路は X が ±4.65m、歩道は ±6.35m まで。建物は歩道の外に2列に並び、手前の列は正面を道へ向ける。
- エリアの境目（Z = 4・43・86・124）の道に横断歩道を引く。境目の扉（バリケード・土のう）は、真ん中を開けてある。
- 外へ出ないように、X = ±24m と道の入口・中庭の奥に見えない壁を置く。

| ファイル（`Assets/modelData/stage/laststand/`） | 中身 | ゲームでの扱い |
|---|---|---|
| `〇〇/〇〇_r0.fbx`〜`_r270.fbx` | 部品の見た目（向きごとに4つ） | 影を落とし、影を受ける |
| `〇〇/〇〇_r0_col.fbx`〜`_r270_col.fbx` | 部品を囲む箱 | 描かない。当たり判定にだけ使う |
| `ground/LastStandGround.fbx` | 道路・歩道・空き地・横断歩道・中庭 | 影を受ける（落とさない） |
| `ground/LastStandCollision.fbx` | 地面の板と見えない壁 | 描かない。当たり判定にだけ使う |

---

## 2. 実装方法

### モデル（prepare_last_stand.py）

Blender をウィンドウなしで動かして作る。Meshy から落としたままの FBX と、テクスチャの zip を読む。

| 段 | 何をするか |
|---|---|
| 部品を整える | メッシュを1つにまとめ、原点を底の真ん中にそろえる。zip の色・法線・粗さ・金属度から、エンジンが読む `_albedo`・`_spec`（R = 金属度、A = つや）・`_normal` を作る（2048） |
| 回す | 部品を 0°・90°・180°・270° 回して、4つの FBX に書き出す。Blender の Z 軸まわりの回転は、ゲームの Y 軸まわりの回転と同じ向き |
| 箱を作る | 部品の大きさの箱を、同じ角度で回して `_col.fbx` に書き出す。砦の門だけは、通り道（幅 5.2m・高さ 4.3m）を空けて、柱2本と上の梁にする |
| 地面 | 道路・歩道・空き地・横断歩道・中庭の板を作り、繰り返して貼るテクスチャ（中庭は1枚の絵にオレンジの円）を作る |

### 置き方（LastStandStage）

部品1つを、3つの表の同じ番号の行で表す。

```cpp
const std::string PART_NAMES[LastStandStage::PLACEMENT_COUNT] = { "res_house_burnt", ... };   // 部品の名前
const int PART_ROTATIONS[LastStandStage::PLACEMENT_COUNT] = { 90, ... };                     // 回した角度
const Vector3 PART_POSITIONS[LastStandStage::PLACEMENT_COUNT] = { { -1075.0f, 0.0f, 506.2f }, ... };  // 底の真ん中（cm）
```

`Start()` で、番号 `i` ごとにパスを作り、見た目と箱を読んで同じ位置に置く。

```cpp
std::string name = MODEL_DIR + PART_NAMES[i] + "/" + PART_NAMES[i] + "_r" + std::to_string(PART_ROTATIONS[i]);
m_models[i].Init((name + ".fbx").c_str() …);          // 見た目
m_models[i].SetPosition(PART_POSITIONS[i]);
m_collisionModels[i].Init((name + "_col.fbx").c_str() …);   // 箱（描かない）
m_physics[i].CreateFromModel(m_collisionModels[i].GetModel(), …);
```

| 名前 | 何をするものか | どこから来たもの |
|---|---|---|
| `std::to_string` | 数を文字列にする（`90` → `"90"`） | C++ の標準ライブラリ（`<string>`） |
| `c_str` | `std::string` の中身を `const char*` で返す | C++ の標準ライブラリ |
| `enModelUpAxisZ` | Z が上のモデルを読む指定 | k2Engine（エンジン）の [ModelRender.h](../../../../k2Engine/graphics/ModelRender.h) |
| `GetModel` | `ModelRender` が持つ `Model` を返す | 同上 |

見た目・箱・当たり判定は、数（`PLACEMENT_COUNT`）を決めた配列で持ち、表と同じ番号で対応させる。

### 空

スカイキューブを `GetCenterPosition()`（Z = 78m）に置き、大きさを `LAST_STAND_SKY_SCALE` にする（`Game.cpp`）。大きくした箱の角まで描くよう、カメラの描く距離（`SetFar`）を 800m にする。

---

## 3. 使い方

- **部品を動かす:** `PART_POSITIONS` の数字を変えてビルドする。
- **部品を足す・消す:** 3つの表の同じ場所に1行ずつ足し（消し）、`LastStandStage.h` の `PLACEMENT_COUNT` をそろえる。向きは、道の左の建物が 90、右の建物が 270。
- **モデルを作り直す:** Meshy の FBX と zip を1つのフォルダに入れて、次を実行する（Blender 5.1）。

  ```
  blender -b --factory-startup -P Action/tools/LastStand/prepare_last_stand.py -- <Meshy のファイルのフォルダ>
  ```

---

## 4. 調整用の数値

| 値 | ファイル | 今の値 | 何か |
|---|---|---|---|
| `PLACEMENT_COUNT` | LastStandStage.h | 122 | 置く部品の数 |
| `PLAYER_START_POSITION` | LastStandStage.cpp | (0, 100, 200) cm | プレイヤーを置く場所 |
| `ENEMY_SPAWN_POSITIONS` | LastStandStage.cpp | Z = 2500・6500・10500 cm | エリア1〜3の敵の場所（今は使っていない） |
| `BOSS_POSITION` | LastStandStage.cpp | (0, 100, 14400) cm | ボスの場所（中庭の真ん中） |
| `CENTER_POSITION` | LastStandStage.cpp | (0, 0, 7800) cm | スカイキューブを置く場所 |
| `LAST_STAND_SKY_SCALE` | Game.cpp | 20000 | スカイキューブの大きさ（初めは 1000） |
| `GATE_PASSAGE_HALF`・`GATE_PASSAGE_HEIGHT` | prepare_last_stand.py | 2.6m・4.3m | 門の当たり判定の通り道 |

---

## 5. 決めたこと

- **回転はモデルの方で済ませる。** ゲームでは `SetPosition` だけで置けるようにし、`Quaternion` を使わずに済ませた。角度は 90° ごとの4つに限られる。
- **当たり判定は箱にする。** Meshy の形は窓や壊れた所に穴があり、見た目の形のままではすり抜けた。
- **モデルとテクスチャ（約1GB）はコミットしない。** スクリプトで作り直せる。
- **敵（黒騎士）は置かない。** ボス戦の広間も使わない（テストのため）。

---

## 6. 既知の課題

- 光は、ボス戦の広間の青い月明かりのまま。街は全体に青っぽく暗い。
- 箱の当たり判定なので、窓や入口のくぼみ・車のへこみでは、見た目より手前で止まる。
- 表は、置ける所を探して詰めていくスクリプトで作った。そのスクリプトはリポジトリに入れていない。

---

## 関連するページ

- [ボス戦の広間の設計](../ボス戦の広間/ボス戦の広間の設計.md): Meshy の部品を Blender で1つに組み立てる、もう1つのステージの作り方
