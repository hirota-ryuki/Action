# LastStandのステージの手順

作成日: 2026-12-07
対象: ブランチ `test/laststand`
設計: [LastStandのステージの設計](LastStandのステージの設計.md)
経緯: [LastStandのステージの経緯](LastStandのステージの経緯.md)

ボス戦の広間の代わりに、荒れた街の一本道（3つのエリア）と砦の中庭を置くステージ `LastStandStage` を作るまでの手順です。

**出来上がるもの:** 起動すると道の入口から始まり、道の両側に建物が並ぶ3つのエリアを進むと、奥に壁と塔で囲まれた中庭（オレンジの円）があります。建物や車には当たり判定があり、空はステージ全体を覆います。敵は置きません。

**前提:**

- Visual Studio で `Action/Game/Game.sln` を開き、構成は **Debug / x64** でビルドする。
- main から切ったブランチで始める（ボス戦の広間 `BossStage` があり、`Game` がそれを作っている状態）。
- 部品と地面のモデルを、先に作っておく（下の「モデルを用意する」）。

### モデルを用意する

Meshy で作った23種類の部品の FBX（例: `Burnt-House.fbx`）と、テクスチャの zip（例: `Burnt-House-PBR-2K.zip`）を、1つのフォルダ（例: `C:\Users\<名前>\Downloads`）に入れます。リポジトリの一番上で、次を実行します（Blender 5.1。数分かかります）。

```
"C:\Program Files\Blender Foundation\Blender 5.1\blender.exe" -b --factory-startup -P Action/tools/LastStand/prepare_last_stand.py -- "C:\Users\<名前>\Downloads"
```

`Action/Game/Assets/modelData/stage/laststand/` に、部品ごとのフォルダ（向きごとの FBX・当たり判定の箱・テクスチャ）と `ground/`（地面）ができます。どの Meshy のファイルがどの部品になるかは、スクリプトの `PARTS` の表にあります。

**初めて出てくる名前:**

| ジャンル | 名前 | 何のためのもの | 何をするためのもの | どこから来たもの |
|---|---|---|---|---|
| コマンド | `blender.exe` | Blender をウィンドウなしで動かすため | Blender 本体 | 外部の道具（Blender） |
| 引数 | `-b` | 画面を出さずに動かすため | Blender をバックグラウンドで動かす | Blender |
| 引数 | `--factory-startup` | 自分の設定に左右されないようにするため | 初めの設定で起動する | Blender |
| 引数 | `-P` | スクリプトを動かすため | 続けて書いた Python のスクリプトを動かす | Blender |
| 引数 | `--` | スクリプトに値を渡すため | これより後ろを、Blender ではなくスクリプトに渡す | Blender |
| コマンド | `prepare_last_stand.py` | Meshy の部品をゲームで読める形にするため | 部品を整えて4つの向きと当たり判定の箱を書き出し、地面を作る | このリポジトリ（`Action/tools/LastStand/`） |

| 手順 | 足すもの | 確かめ方 |
|---|---|---|
| 1 | 空のステージのクラス `LastStandStage` | ビルドが通る |
| 2 | 地面と、ボス戦の広間との入れ替え | 地面の上にプレイヤーが立つ |
| 3 | 空を大きくする | 道の先まで夜空が続く |
| 4 | 部品を表のとおりに置く | 建物・車・小物・砦が並ぶ |
| 5 | 部品の当たり判定 | 建物や車で止まる |
| 6 | 敵とボスを置く場所 | ビルドが通る |

**読み方:**

- 新しいファイルは、空のクラスから始めて少しずつ足します。
- 足す場所は「〇行目 `その行に書いてあること` の下」で示します。行番号は、それより前の小手順を済ませたときの番号です。
- 枠の左の数字は、足したあとの行番号です。右の枠のコードを、そのまま書きます。書き換えは「前」と「後」の枠を並べます。
- コードの下に、「行・何をしているか」の表、「なぜ」「効果」、「初めて出てくる名前」の表を置きます。名前の表は、このページで初めて出てきたときだけ載せます。
- [前提知識](../../../前提知識.md) で知っているもの（`ModelRender` の `Init`・`SetPosition`・`Draw`、`PhysicsStaticObject` の `CreateFromModel`、`std::string`、`NewGO` など）は、名前の表に載せません。
- 手順4の部品の表は398行あるので、形だけを見せ、全部は折りたたみの中に入れています。

---

## 触るファイルの一覧

| ファイル | 何をするか | 手順 |
|---|---|---|
| [LastStandStage.h](../../../../Game/Source/Objects/LastStandStage.h) | 新しく作る | 1〜6 |
| [LastStandStage.cpp](../../../../Game/Source/Objects/LastStandStage.cpp) | 新しく作る | 1〜6 |
| [Game.h](../../../../Game/Source/Core/Game.h) | 書き換える | 2 |
| [Game.cpp](../../../../Game/Source/Core/Game.cpp) | 書き換える・書き足す | 2・3 |

新しく作るファイルは UTF-8（BOM 付き）で保存します。

---

## 手順1: 空のステージのクラスを作る

ステージを1つのクラス `LastStandStage` にまとめます。まずは何もしない形だけを作り、ビルドが通ることを確かめます。

**この手順で触るファイル:**

| ファイル | 何をするか |
|---|---|
| [LastStandStage.h](../../../../Game/Source/Objects/LastStandStage.h) | 新しく作る |
| [LastStandStage.cpp](../../../../Game/Source/Objects/LastStandStage.cpp) | 新しく作る |

### 1-1. フィルターとファイルを作る

ソリューションエクスプローラーの `Source\Objects` フィルターに、`LastStandStage.h` と `LastStandStage.cpp` を作ります。ファイルの場所は `Action/Game/Source/Objects/` です。

### 1-2. ヘッダーに空のクラスを書く

`IGameObject` を継承し、`Start` と `Render` だけを持つクラスにします。

[LastStandStage.h](../../../../Game/Source/Objects/LastStandStage.h) に、次の14行を書きます（1〜14行目）。

<!-- new: Action/Game/Source/Objects/LastStandStage.h -->
<table class="code-lines"><tr><td>

```cpp
1
2
3
4
5
6
7
8
9
10
11
12
13
14
```

</td><td>

```cpp
#pragma once

// LastStand（テスト）: 3つのエリアの一本道と、奥の砦の中庭（ボス戦）。
// エリア1 焼けた住宅街 → エリア2 荒れた商店街 → エリア3 工業地帯 → 砦の中庭（真ん中のオレンジの円でボス戦）。
// 部品（Meshy のモデル）は、LastStandStage.cpp の表（PART_NAMES・PART_ROTATIONS・PART_POSITIONS）のとおりに SetPosition で置く。向きは前もって回したモデルを選んで決める。
// モデルは tools/LastStand/prepare_last_stand.py が書き出す。
class LastStandStage : public IGameObject
{
public:
	bool Start();
	void Render(RenderContext& rc);

private:
};
```

</td></tr></table>

| 行 | 何をしているか |
|---|---|
| 3 | このクラスが何か（3つのエリアと砦の中庭）を書いておく |
| 5 | 部品の置き方（表のとおりに位置だけ決める）を書いておく |
| 7 | ゲームのオブジェクトとして動かすため、`IGameObject` を継承する |
| 10 | 読み込みと置く処理を書く関数。最初の1回だけ呼ばれる |
| 11 | 描く関数。毎フレーム呼ばれる |

- **なぜ:** ステージで使うものを1つのクラスに集めると、`Game` からは `NewGO` で作るだけで済む。
- **効果:** 次の手順から、このクラスに地面・部品・当たり判定を足していける。

**初めて出てくる名前:**

| ジャンル | 名前 | 何のためのもの | 何をするためのもの | どこから来たもの |
|---|---|---|---|---|
| 型 | `LastStandStage` | ステージ（地面・部品・当たり判定）をまとめるため | 読み込み・置く・描くをする、ゲームのオブジェクト | この手順で作る |

### 1-3. CPP に空の関数を書く



[LastStandStage.cpp](../../../../Game/Source/Objects/LastStandStage.cpp) に、次の11行を書きます（1〜11行目）。

<!-- new: Action/Game/Source/Objects/LastStandStage.cpp -->
<table class="code-lines"><tr><td>

```cpp
1
2
3
4
5
6
7
8
9
10
11
```

</td><td>

```cpp
#include "stdafx.h"
#include "LastStandStage.h"

bool LastStandStage::Start()
{
	return true;
}

void LastStandStage::Render(RenderContext& rc)
{
}
```

</td></tr></table>

| 行 | 何をしているか |
|---|---|
| 6 | `true` を返すと、準備が済んだことになる |

- **なぜ:** 中身を書く前に、空の形でビルドが通ることを確かめておく。
- **効果:** ファイルの作り方やインクルードの間違いを、ここで見つけられる。


**確かめ方:** ビルドが通る（まだ `Game` から使っていないので、画面は変わらない）。

---

## 手順2: 地面を置き、ボス戦の広間と入れ替える

道路・歩道・中庭の地面（`LastStandGround.fbx`）と、地面と見えない壁の当たり判定（`LastStandCollision.fbx`）を読み込みます。`Game` がボス戦の広間の代わりにこのステージを作り、プレイヤーを道の入口に置くようにします。

**この手順で触るファイル:**

| ファイル | 何をするか |
|---|---|
| [LastStandStage.h](../../../../Game/Source/Objects/LastStandStage.h) | 追加（プレイヤーを置く場所を返す関数、地面のメンバー変数） |
| [LastStandStage.cpp](../../../../Game/Source/Objects/LastStandStage.cpp) | 追加（ファイルのパスと位置の値、地面の読み込み・描画） |
| [Game.h](../../../../Game/Source/Core/Game.h) | 書き換え（ボス戦の広間 → LastStandStage） |
| [Game.cpp](../../../../Game/Source/Core/Game.cpp) | 書き換え（ボス戦の広間 → LastStandStage、敵を置かない） |

### 2-1. プレイヤーを置く場所を返す関数を宣言する

`Game` がプレイヤーを置くときに使う、場所を返す関数です。部品を作る前に呼べるよう、`static` にします。

[LastStandStage.h](../../../../Game/Source/Objects/LastStandStage.h) の **12行目**（`void Render(RenderContext& rc);` の下の空の行）の下に、3行足します（13〜15行目になります）。

<!-- add: Action/Game/Source/Objects/LastStandStage.h 13 -->
<table class="code-lines"><tr><td>

```cpp
13
14
15
```

</td><td>

```cpp
	// プレイヤーを置く場所（エリア1の入口、cm）。
	static Vector3 GetPlayerStartPosition();

```

</td></tr></table>

| 行 | 何をしているか |
|---|---|
| 14 | プレイヤーを置く場所を返す。`static` なので、ステージを作る前でも `LastStandStage::GetPlayerStartPosition()` で呼べる |

- **なぜ:** 置く場所はステージが知っているので、ステージに聞く形にする。
- **効果:** `Game` が座標の数字を持たずに済む。

**初めて出てくる名前:**

| ジャンル | 名前 | 何のためのもの | 何をするためのもの | どこから来たもの |
|---|---|---|---|---|
| 関数 | `GetPlayerStartPosition` | プレイヤーを道の入口に置くため | 入口の位置（cm）を返す | この手順で作る |

### 2-2. 地面のメンバー変数を足す



[LastStandStage.h](../../../../Game/Source/Objects/LastStandStage.h) の **16行目** `private:` の下に、3行足します（17〜19行目になります）。

<!-- add: Action/Game/Source/Objects/LastStandStage.h 17 -->
<table class="code-lines"><tr><td>

```cpp
17
18
19
```

</td><td>

```cpp
	ModelRender m_ground;
	ModelRender m_collisionModel;     // 地面と見えない壁。当たり判定を作るためだけに読む（描かない）。
	PhysicsStaticObject m_groundPhysics;
```

</td></tr></table>

| 行 | 何をしているか |
|---|---|
| 17 | 地面の見た目（道路・歩道・横断歩道・中庭） |
| 18 | 当たり判定の形を読むためのモデル。`Render` では描かない |
| 19 | 2 の形から作る当たり判定 |

- **なぜ:** 見た目と当たり判定を別のモデルにすると、当たり判定を単純な箱にできる。
- **効果:** 見えない壁で、プレイヤーがステージの外へ出られなくなる。

**初めて出てくる名前:**

| ジャンル | 名前 | 何のためのもの | 何をするためのもの | どこから来たもの |
|---|---|---|---|---|
| メンバー変数 | `m_ground` | 地面を描くため | 道路・歩道・中庭のモデル | この手順で作る |
| メンバー変数 | `m_collisionModel` | 地面の当たり判定の形を読むため | 地面の板と見えない壁のモデル（描かない） | この手順で作る |
| メンバー変数 | `m_groundPhysics` | 地面と壁に当たるようにするため | `m_collisionModel` の形から作った当たり判定 | この手順で作る |

### 2-3. ファイルのパスと、プレイヤーの位置を書く

このファイルの中だけで使う値は、名前のない `namespace` に入れます。

[LastStandStage.cpp](../../../../Game/Source/Objects/LastStandStage.cpp) の **3行目**（`#include "LastStandStage.h"` の下の空の行）の下に、8行足します（4〜11行目になります）。

<!-- add: Action/Game/Source/Objects/LastStandStage.cpp 4 -->
<table class="code-lines"><tr><td>

```cpp
4
5
6
7
8
9
10
11
```

</td><td>

```cpp
namespace
{
	const char* GROUND_MODEL_PATH = "Assets/modelData/stage/laststand/ground/LastStandGround.fbx";
	const char* COLLISION_MODEL_PATH = "Assets/modelData/stage/laststand/ground/LastStandCollision.fbx";

	const Vector3 PLAYER_START_POSITION = { 0.0f, 100.0f, 200.0f };
}

```

</td></tr></table>

| 行 | 何をしているか |
|---|---|
| 4 | 名前のない `namespace`。中に書いた値は、このファイルの中だけで使える |
| 6 | 地面のモデルのパス |
| 7 | 地面と見えない壁の当たり判定のモデルのパス |
| 9 | プレイヤーを置く場所。道の入口（Z = 2m）で、地面より 1m 上から落とす |

- **なぜ:** ほかのファイルの同じ名前の値とぶつからないようにする。
- **効果:** 値を1か所にまとめるので、あとで直しやすい。

**初めて出てくる名前:**

| ジャンル | 名前 | 何のためのもの | 何をするためのもの | どこから来たもの |
|---|---|---|---|---|
| C++ の書き方 | `namespace { }（名前なし）` | このファイルだけで使う値を書くため | 中の名前を、ほかのファイルから見えなくする | C++ の書き方 |
| 値 | `PLAYER_START_POSITION` | プレイヤーを置く場所を1か所に書くため | (0, 100, 200) cm | この手順で作る |

### 2-4. 地面を読み込む



[LastStandStage.cpp](../../../../Game/Source/Objects/LastStandStage.cpp) の **13行目** `{` の下（`return true;` の上）に、8行足します（14〜21行目になります）。

<!-- add: Action/Game/Source/Objects/LastStandStage.cpp 14 -->
<table class="code-lines"><tr><td>

```cpp
14
15
16
17
18
19
20
21
```

</td><td>

```cpp
	m_ground.Init(GROUND_MODEL_PATH, nullptr, 0, enModelUpAxisZ, true);
	m_ground.SetShadowCasterFlag(false);
	m_ground.Update();

	m_collisionModel.Init(COLLISION_MODEL_PATH, nullptr, 0, enModelUpAxisZ, false);
	m_collisionModel.Update();
	m_groundPhysics.CreateFromModel(m_collisionModel.GetModel(), m_collisionModel.GetModel().GetWorldMatrix());
	m_groundPhysics.SetFriction(1.0f);
```

</td></tr></table>

| 行 | 何をしているか |
|---|---|
| 14 | 地面を読む。Blender で作った Z が上のモデルなので `enModelUpAxisZ`。最後の `true` で影を受ける |
| 15 | 地面は平らなので、影を落とさない |
| 16 | 位置（0, 0, 0）を反映する |
| 18 | 当たり判定の形を読む。描かないので影を受けない（`false`） |
| 20 | 読んだ形と、その位置から当たり判定を作る |
| 21 | 滑りにくくする |

- **なぜ:** 地面と当たり判定をここで作っておけば、プレイヤーが落ちずに立てる。
- **効果:** 道の上を歩けるようになり、見えない壁で外へ出られなくなる。

**初めて出てくる名前:**

| ジャンル | 名前 | 何のためのもの | 何をするためのもの | どこから来たもの |
|---|---|---|---|---|
| 値 | `enModelUpAxisZ` | Z が上のモデルを読むため | モデルの上の向きを Z にする（ゲームの Y が上に直る） | k2Engine（エンジン）の [ModelRender.h](../../../../k2Engine/graphics/ModelRender.h) |
| 関数 | `SetShadowCasterFlag` | 影を落とすかを決めるため | `true` で影を落とす、`false` で落とさない | k2Engine（エンジン）の [ModelRender.h](../../../../k2Engine/graphics/ModelRender.h) |
| 関数 | `GetModel` | 当たり判定を作るのに、中のモデルを渡すため | `ModelRender` が持つ `Model` を返す | k2Engine（エンジン）の [ModelRender.h](../../../../k2Engine/graphics/ModelRender.h) |
| 関数 | `GetWorldMatrix` | 当たり判定をモデルと同じ所に作るため | モデルの位置・向き・大きさの行列を返す | k2EngineLow（エンジン）の [Model.h](../../../../k2EngineLow/graphics/Model.h) |
| 関数 | `SetFriction` | 当たり判定の滑りにくさを決めるため | 摩擦の強さ（0〜10）を決める | k2EngineLow（エンジン）の [PhysicsStaticObject.h](../../../../k2EngineLow/physics/PhysicsStaticObject.h) |

### 2-5. 地面を描く



[LastStandStage.cpp](../../../../Game/Source/Objects/LastStandStage.cpp) の **26行目** `{` の下に、1行足します（27行目になります）。

<!-- add: Action/Game/Source/Objects/LastStandStage.cpp 27 -->
<table class="code-lines"><tr><td>

```cpp
27
```

</td><td>

```cpp
	m_ground.Draw(rc);
```

</td></tr></table>

| 行 | 何をしているか |
|---|---|
| 27 | 地面を描く |

- **なぜ:** `Render` で描かないものは画面に出ない。
- **効果:** 地面が見えるようになる。


### 2-6. プレイヤーを置く場所を返す関数を書く



[LastStandStage.cpp](../../../../Game/Source/Objects/LastStandStage.cpp) の **28行目**（ファイルの最後の `}`）の下に、5行足します（29〜33行目になります）。

<!-- add: Action/Game/Source/Objects/LastStandStage.cpp 29 -->
<table class="code-lines"><tr><td>

```cpp
29
30
31
32
33
```

</td><td>

```cpp

Vector3 LastStandStage::GetPlayerStartPosition()
{
	return PLAYER_START_POSITION;
}
```

</td></tr></table>

| 行 | 何をしているか |
|---|---|
| 32 | 1行目〜の `namespace` に書いた値を返す |

- **なぜ:** 宣言した関数の中身を書く。
- **効果:** `Game` から呼べるようになる。


### 2-7. Game.h のボス戦の広間を入れ替える



[Game.h](../../../../Game/Source/Core/Game.h) の **6行目** を書き換えます。

**前:**

<!-- before: Action/Game/Source/Core/Game.h 6 -->
<table class="code-lines"><tr><td>

```cpp
6
```

</td><td>

```cpp
class BossStage;
```

</td></tr></table>

**後:**

<!-- after: Action/Game/Source/Core/Game.h 6 -->
<table class="code-lines"><tr><td>

```cpp
6
```

</td><td>

```cpp
class LastStandStage;
```

</td></tr></table>

| 行 | 何をしているか |
|---|---|
| 6 | `LastStandStage` という型があることだけを知らせる（前方宣言） |

- **なぜ:** ヘッダーではポインターしか持たないので、`#include` せずに済ませる。
- **効果:** `Game.h` を読むファイルが重くならない。


[Game.h](../../../../Game/Source/Core/Game.h) の **25行目** を書き換えます。

**前:**

<!-- before: Action/Game/Source/Core/Game.h 25 -->
<table class="code-lines"><tr><td>

```cpp
25
```

</td><td>

```cpp
	BossStage* m_bossStage = nullptr;   // ボス戦の広間。
```

</td></tr></table>

**後:**

<!-- after: Action/Game/Source/Core/Game.h 25 -->
<table class="code-lines"><tr><td>

```cpp
25
```

</td><td>

```cpp
	LastStandStage* m_lastStandStage = nullptr;   // 一本道と砦の中庭（テスト）。
```

</td></tr></table>

| 行 | 何をしているか |
|---|---|
| 25 | 作ったステージを覚えておく。消すときに使う |

- **なぜ:** `NewGO` で作ったものは、あとで `DeleteGO` で消す。
- **効果:** ゲームを終えるときにステージも消える。

**初めて出てくる名前:**

| ジャンル | 名前 | 何のためのもの | 何をするためのもの | どこから来たもの |
|---|---|---|---|---|
| メンバー変数 | `m_lastStandStage` | 作ったステージを消すため | `NewGO` で作ったステージのポインター | この手順で作る |

### 2-8. Game.cpp のボス戦の広間を入れ替える

インクルード・消す所・作る所の3か所を書き換えます。テストなので、敵（黒騎士）も置かないようにします（もとの `BossStage::GetEnemyStartPosition()` も使えなくなるため）。

[Game.cpp](../../../../Game/Source/Core/Game.cpp) の **7行目** を書き換えます。

**前:**

<!-- before: Action/Game/Source/Core/Game.cpp 7 -->
<table class="code-lines"><tr><td>

```cpp
7
```

</td><td>

```cpp
#include "BossStage.h"
```

</td></tr></table>

**後:**

<!-- after: Action/Game/Source/Core/Game.cpp 7 -->
<table class="code-lines"><tr><td>

```cpp
7
```

</td><td>

```cpp
#include "LastStandStage.h"
```

</td></tr></table>

| 行 | 何をしているか |
|---|---|
| 7 | `LastStandStage` の中身を使うので読み込む |

- **なぜ:** `NewGO` や `GetPlayerStartPosition` を使うには、クラスの中身が要る。
- **効果:** このファイルから `LastStandStage` を使えるようになる。


[Game.cpp](../../../../Game/Source/Core/Game.cpp) の **33行目** を書き換えます。

**前:**

<!-- before: Action/Game/Source/Core/Game.cpp 33 -->
<table class="code-lines"><tr><td>

```cpp
33
```

</td><td>

```cpp
	DeleteGO(m_bossStage);
```

</td></tr></table>

**後:**

<!-- after: Action/Game/Source/Core/Game.cpp 33 -->
<table class="code-lines"><tr><td>

```cpp
33
```

</td><td>

```cpp
	DeleteGO(m_lastStandStage);
```

</td></tr></table>

| 行 | 何をしているか |
|---|---|
| 33 | ゲームを終えるときに、ステージを消す |

- **なぜ:** 作ったものは自分で消す。
- **効果:** ステージの消し忘れがなくなる。


[Game.cpp](../../../../Game/Source/Core/Game.cpp) の **65〜69行目** を書き換えます。

**前:**

<!-- before: Action/Game/Source/Core/Game.cpp 65 -->
<table class="code-lines"><tr><td>

```cpp
65
66
67
68
69
```

</td><td>

```cpp
	m_bossStage = NewGO<BossStage>(0, "bossStage");
	m_player = NewGO<Player>(1, "player");
	m_player->SetPosition(BossStage::GetPlayerStartPosition());
	m_enemy = NewGO<Enemy>(1, "enemy");
	m_enemy->SetPosition(BossStage::GetEnemyStartPosition());
```

</td></tr></table>

**後:**

<!-- after: Action/Game/Source/Core/Game.cpp 65 -->
<table class="code-lines"><tr><td>

```cpp
65
66
67
68
69
```

</td><td>

```cpp
	// LastStand（テスト）: 一本道の入口から始め、奥の砦の中庭でボスと戦う。ボス戦の広間は使わない。
	m_lastStandStage = NewGO<LastStandStage>(0, "lastStandStage");
	m_player = NewGO<Player>(1, "player");
	m_player->SetPosition(LastStandStage::GetPlayerStartPosition());
	// テストのブランチでは敵（黒騎士）を置かない。
```

</td></tr></table>

| 行 | 何をしているか |
|---|---|
| 66 | ステージを作る。優先度 0 なので、キャラクターより先に `Start` が呼ばれる |
| 67 | プレイヤーを作る（もとからある（変えない）） |
| 68 | プレイヤーを道の入口に置く |
| 69 | 敵を作っていた2行を消し、置かない理由を書いておく |

- **なぜ:** ボス戦の広間の代わりに、このステージを作る。
- **効果:** 起動すると、道の入口から始まる。


**確かめ方:** ビルドして起動すると、道路・歩道・横断歩道・中庭の地面の上に、プレイヤーが立っている。まだ建物はない。

---

## 手順3: 空を大きくする

スカイキューブ（空の箱）は、はじめは原点のまわりの小さな箱で、長い一本道の先では箱の外が見えてしまいます。ステージの真ん中に置いて大きくし、カメラの描く距離も伸ばします。

**この手順で触るファイル:**

| ファイル | 何をするか |
|---|---|
| [LastStandStage.h](../../../../Game/Source/Objects/LastStandStage.h) | 追加（ステージの真ん中を返す関数） |
| [LastStandStage.cpp](../../../../Game/Source/Objects/LastStandStage.cpp) | 追加（真ん中の位置の値と関数） |
| [Game.cpp](../../../../Game/Source/Core/Game.cpp) | 追加・書き換え（空の位置と大きさ、カメラの描く距離） |

### 3-1. ステージの真ん中を返す関数を宣言する



[LastStandStage.h](../../../../Game/Source/Objects/LastStandStage.h) の **14行目** `static Vector3 GetPlayerStartPosition();` の下に、2行足します（15〜16行目になります）。

<!-- add: Action/Game/Source/Objects/LastStandStage.h 15 -->
<table class="code-lines"><tr><td>

```cpp
15
16
```

</td><td>

```cpp
	// ステージの真ん中（cm）。スカイキューブを置く。
	static Vector3 GetCenterPosition();
```

</td></tr></table>

| 行 | 何をしているか |
|---|---|
| 16 | ステージの真ん中の位置を返す |

- **なぜ:** 空の箱をステージの真ん中に置くため。
- **効果:** `Game` が座標の数字を持たずに済む。

**初めて出てくる名前:**

| ジャンル | 名前 | 何のためのもの | 何をするためのもの | どこから来たもの |
|---|---|---|---|---|
| 関数 | `GetCenterPosition` | 空の箱をステージの真ん中に置くため | 真ん中の位置（cm）を返す | この手順で作る |

[LastStandStage.cpp](../../../../Game/Source/Objects/LastStandStage.cpp) の **9行目** `const Vector3 PLAYER_START_POSITION = { 0.0f, 100.0f, 200.0f };` の下に、1行足します（10行目になります）。

<!-- add: Action/Game/Source/Objects/LastStandStage.cpp 10 -->
<table class="code-lines"><tr><td>

```cpp
10
```

</td><td>

```cpp
	const Vector3 CENTER_POSITION = { 0.0f, 0.0f, 7800.0f };    // 道の入口（Z = -400）から中庭の奥（Z = 16000）までの真ん中
```

</td></tr></table>

| 行 | 何をしているか |
|---|---|
| 10 | ステージの真ん中。道の入口（-4m）と中庭の奥（160m）の間 |

- **なぜ:** 値を1か所にまとめる。
- **効果:** あとで道の長さを変えても、ここを直すだけで済む。

**初めて出てくる名前:**

| ジャンル | 名前 | 何のためのもの | 何をするためのもの | どこから来たもの |
|---|---|---|---|---|
| 値 | `CENTER_POSITION` | 空の箱を置く場所を1か所に書くため | (0, 0, 7800) cm | この手順で作る |

[LastStandStage.cpp](../../../../Game/Source/Objects/LastStandStage.cpp) の **34行目**（ファイルの最後の `}`）の下に、5行足します（35〜39行目になります）。

<!-- add: Action/Game/Source/Objects/LastStandStage.cpp 35 -->
<table class="code-lines"><tr><td>

```cpp
35
36
37
38
39
```

</td><td>

```cpp

Vector3 LastStandStage::GetCenterPosition()
{
	return CENTER_POSITION;
}
```

</td></tr></table>


- **なぜ:** 宣言した関数の中身を書く。
- **効果:** `Game` から呼べるようになる。


### 3-2. 空の大きさの値を足す



[Game.cpp](../../../../Game/Source/Core/Game.cpp) の **21行目** `constexpr float BOSS_SCENE_MIDDLE_GRAY = 0.05f;` の下に、2行足します（22〜23行目になります）。

<!-- add: Action/Game/Source/Core/Game.cpp 22 -->
<table class="code-lines"><tr><td>

```cpp
22
23
```

</td><td>

```cpp
	// スカイキューブの大きさ（エンジンの初めの値は 1000）。
	constexpr float LAST_STAND_SKY_SCALE = 20000.0f;
```

</td></tr></table>

| 行 | 何をしているか |
|---|---|
| 23 | 空の箱の大きさ。初めの値の 20倍で、長さ 160m の一本道がまるごと入る |

- **なぜ:** 数字をそのまま書かず、名前を付けておく。
- **効果:** 大きさを変えたいときに、ここだけ直せばよい。

**初めて出てくる名前:**

| ジャンル | 名前 | 何のためのもの | 何をするためのもの | どこから来たもの |
|---|---|---|---|---|
| 値 | `LAST_STAND_SKY_SCALE` | 空の箱の大きさを決めるため | 20000（エンジンの初めの値は 1000） | この手順で作る |

### 3-3. カメラの描く距離を伸ばす



[Game.cpp](../../../../Game/Source/Core/Game.cpp) の **64行目** を書き換えます。

**前:**

<!-- before: Action/Game/Source/Core/Game.cpp 64 -->
<table class="code-lines"><tr><td>

```cpp
64
```

</td><td>

```cpp
	g_camera3D->SetFar(40000.0f);
```

</td></tr></table>

**後:**

<!-- after: Action/Game/Source/Core/Game.cpp 64 -->
<table class="code-lines"><tr><td>

```cpp
64
```

</td><td>

```cpp
	g_camera3D->SetFar(80000.0f);   // 大きくしたスカイキューブ（LAST_STAND_SKY_SCALE）の奥まで描く
```

</td></tr></table>

| 行 | 何をしているか |
|---|---|
| 64 | カメラが描く一番遠い距離を 400m から 800m にする |

- **なぜ:** 大きくした空の箱の角は 400m より遠くにあり、描かれずに黒く抜ける。
- **効果:** 空の箱の奥まで描かれる。


### 3-4. 空の箱を真ん中に置いて大きくする



[Game.cpp](../../../../Game/Source/Core/Game.cpp) の **79行目** `m_skyCube->SetLuminance(BOSS_SKY_LUMINANCE);` の下に、3行足します（80〜82行目になります）。

<!-- add: Action/Game/Source/Core/Game.cpp 80 -->
<table class="code-lines"><tr><td>

```cpp
80
81
82
```

</td><td>

```cpp
	// 一本道（長さ約 160m）がまるごと入るよう、ステージの真ん中に置いて大きくする。
	m_skyCube->SetPosition(LastStandStage::GetCenterPosition());
	m_skyCube->SetScale(LAST_STAND_SKY_SCALE);
```

</td></tr></table>

| 行 | 何をしているか |
|---|---|
| 81 | 空の箱をステージの真ん中に置く |
| 82 | 空の箱を大きくする |

- **なぜ:** 空の箱が小さいと、道の先で箱の外（何もない所）が見える。
- **効果:** どこから見ても、空がステージ全体を覆う。

**初めて出てくる名前:**

| ジャンル | 名前 | 何のためのもの | 何をするためのもの | どこから来たもの |
|---|---|---|---|---|
| 関数 | `SkyCube::SetPosition` | 空の箱を置く場所を決めるため | 空の箱の真ん中の位置を決める | k2Engine（エンジン）の [SkyCube.h](../../../../k2Engine/nature/SkyCube.h) |
| 関数 | `SkyCube::SetScale` | 空の箱の大きさを決めるため | 空の箱の大きさを決める（初めは 1000） | k2Engine（エンジン）の [SkyCube.h](../../../../k2Engine/nature/SkyCube.h) |

**確かめ方:** ビルドして起動すると、道の先まで夜空が続き、空の箱の端が見えない。

---

## 手順4: 部品を表のとおりに置く

Meshy の部品（建物・車・小物・砦）を、3つの表（名前・回した角度・位置）のとおりに置きます。向きは、前もって回したモデル（`_r0`・`_r90`・`_r180`・`_r270`）を選んで決めるので、ゲームでは `SetPosition` だけで置けます。

**この手順で触るファイル:**

| ファイル | 何をするか |
|---|---|
| [LastStandStage.h](../../../../Game/Source/Objects/LastStandStage.h) | 追加（部品の数、部品のモデルの配列） |
| [LastStandStage.cpp](../../../../Game/Source/Objects/LastStandStage.cpp) | 追加（3つの表、部品を読み込んで置く・描く処理） |

### 4-1. 部品の数を決める

配列の大きさに使うので、ヘッダーに書きます。

[LastStandStage.h](../../../../Game/Source/Objects/LastStandStage.h) の **14行目** `static Vector3 GetPlayerStartPosition();` の下に、2行足します（15〜16行目になります）。

<!-- add: Action/Game/Source/Objects/LastStandStage.h 15 -->
<table class="code-lines"><tr><td>

```cpp
15
16
```

</td><td>

```cpp
	// 置く部品の数（LastStandStage.cpp の PART_NAMES・PART_ROTATIONS・PART_POSITIONS の行の数）。
	static constexpr int PLACEMENT_COUNT = 122;
```

</td></tr></table>

| 行 | 何をしているか |
|---|---|
| 16 | 置く部品の数。表の行の数と同じにする |

- **なぜ:** 配列の大きさは、コンパイルのときに決まっている数で書く。
- **効果:** 部品の数だけのモデルを、配列で持てるようになる。

**初めて出てくる名前:**

| ジャンル | 名前 | 何のためのもの | 何をするためのもの | どこから来たもの |
|---|---|---|---|---|
| 値 | `PLACEMENT_COUNT` | 部品の数を1か所に書くため | 122（表の行の数） | この手順で作る |

[LastStandStage.h](../../../../Game/Source/Objects/LastStandStage.h) の **20行目** `private:` の下に、1行足します（21行目になります）。

<!-- add: Action/Game/Source/Objects/LastStandStage.h 21 -->
<table class="code-lines"><tr><td>

```cpp
21
```

</td><td>

```cpp
	ModelRender m_models[PLACEMENT_COUNT];            // 部品の見た目。表（PART_NAMES など）と同じ番号。
```

</td></tr></table>

| 行 | 何をしているか |
|---|---|
| 21 | 部品の見た目を、部品の数だけ並べた配列。0番の部品は `m_models[0]` |

- **なぜ:** 1つずつ変数を作らず、番号で扱う。
- **効果:** 表と同じ番号で、読み込みと描画をループで書ける。

**初めて出てくる名前:**

| ジャンル | 名前 | 何のためのもの | 何をするためのもの | どこから来たもの |
|---|---|---|---|---|
| メンバー変数 | `m_models` | 部品を描くため | 部品の見た目のモデルの配列 | この手順で作る |

### 4-2. 部品のフォルダと、3つの表を書く

`std::string` を使うので、ヘッダーに `<string>` を読み込みます。表は、同じ番号の行で部品が1つになります（0番の部品は `PART_NAMES[0]`・`PART_ROTATIONS[0]`・`PART_POSITIONS[0]`）。

[LastStandStage.h](../../../../Game/Source/Objects/LastStandStage.h) の **2行目**（`#pragma once` の下の空の行）の下に、2行足します（3〜4行目になります）。

<!-- add: Action/Game/Source/Objects/LastStandStage.h 3 -->
<table class="code-lines"><tr><td>

```cpp
3
4
```

</td><td>

```cpp
#include <string>

```

</td></tr></table>

| 行 | 何をしているか |
|---|---|
| 3 | `std::string` を使えるようにする |

- **なぜ:** 表の部品の名前と、パスをつなぐのに使う。
- **効果:** `std::string` の配列が書ける。


[LastStandStage.cpp](../../../../Game/Source/Objects/LastStandStage.cpp) の **5行目** `{`（`namespace` の下）の下に、1行足します（6行目になります）。

<!-- add: Action/Game/Source/Objects/LastStandStage.cpp 6 -->
<table class="code-lines"><tr><td>

```cpp
6
```

</td><td>

```cpp
	const std::string MODEL_DIR = "Assets/modelData/stage/laststand/";
```

</td></tr></table>

| 行 | 何をしているか |
|---|---|
| 6 | 部品のフォルダが入っているフォルダ |

- **なぜ:** パスの共通の所を1か所にまとめる。
- **効果:** フォルダを移しても、ここだけ直せばよい。

**初めて出てくる名前:**

| ジャンル | 名前 | 何のためのもの | 何をするためのもの | どこから来たもの |
|---|---|---|---|---|
| 値 | `MODEL_DIR` | 部品のパスを作るため | 部品のフォルダが並ぶフォルダのパス | この手順で作る |

[LastStandStage.cpp](../../../../Game/Source/Objects/LastStandStage.cpp) の **9行目**（`COLLISION_MODEL_PATH` の下の空の行）の下に、表のコメントと3つの表を足します（10〜407行目になります）。表は 398行あるので、形を下に抜き出し、全部は折りたたみの中に入れます。

<!-- excerpt -->
<table class="code-lines"><tr><td>

```cpp
10
11
12
13
14
15
16
17
18
19
20
21
22
```

</td><td>

```cpp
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
		// ……（エリア1 の残り・エリア2・エリア3・砦の中庭）
```

</td></tr></table>

<details><summary>足す行を全部見る（398行）</summary>

<!-- add: Action/Game/Source/Objects/LastStandStage.cpp 10 -->
<table class="code-lines"><tr><td>

```cpp
10
11
12
13
14
15
16
17
18
19
20
21
22
23
24
25
26
27
28
29
30
31
32
33
34
35
36
37
38
39
40
41
42
43
44
45
46
47
48
49
50
51
52
53
54
55
56
57
58
59
60
61
62
63
64
65
66
67
68
69
70
71
72
73
74
75
76
77
78
79
80
81
82
83
84
85
86
87
88
89
90
91
92
93
94
95
96
97
98
99
100
101
102
103
104
105
106
107
108
109
110
111
112
113
114
115
116
117
118
119
120
121
122
123
124
125
126
127
128
129
130
131
132
133
134
135
136
137
138
139
140
141
142
143
144
145
146
147
148
149
150
151
152
153
154
155
156
157
158
159
160
161
162
163
164
165
166
167
168
169
170
171
172
173
174
175
176
177
178
179
180
181
182
183
184
185
186
187
188
189
190
191
192
193
194
195
196
197
198
199
200
201
202
203
204
205
206
207
208
209
210
211
212
213
214
215
216
217
218
219
220
221
222
223
224
225
226
227
228
229
230
231
232
233
234
235
236
237
238
239
240
241
242
243
244
245
246
247
248
249
250
251
252
253
254
255
256
257
258
259
260
261
262
263
264
265
266
267
268
269
270
271
272
273
274
275
276
277
278
279
280
281
282
283
284
285
286
287
288
289
290
291
292
293
294
295
296
297
298
299
300
301
302
303
304
305
306
307
308
309
310
311
312
313
314
315
316
317
318
319
320
321
322
323
324
325
326
327
328
329
330
331
332
333
334
335
336
337
338
339
340
341
342
343
344
345
346
347
348
349
350
351
352
353
354
355
356
357
358
359
360
361
362
363
364
365
366
367
368
369
370
371
372
373
374
375
376
377
378
379
380
381
382
383
384
385
386
387
388
389
390
391
392
393
394
395
396
397
398
399
400
401
402
403
404
405
406
407
```

</td><td>

```cpp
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

```

</td></tr></table>

</details>

| 行 | 何をしているか |
|---|---|
| 10〜14 | 座標の向きと、回した角度の意味。90 は正面が +X（画面の右）、270 は正面が -X（画面の左）を向く |
| 15〜16 | 3つの表の読み方。同じ番号の行で部品が1つ |
| 19 | 部品の名前の表。名前は部品のフォルダの名前と同じ |
| （続き） | `PART_ROTATIONS` は回した角度（0・90・180・270）、`PART_POSITIONS` は部品の底の真ん中の位置（cm）。エリアごとのコメントは、3つの表とも同じ所に入れてある |

- **なぜ:** 1つの部品を3つの表に分けると、構造体を使わずに書ける。
- **効果:** 部品を足すときは、3つの表の同じ場所に1行ずつ足し、`PLACEMENT_COUNT` を1つ増やせばよい。

**初めて出てくる名前:**

| ジャンル | 名前 | 何のためのもの | 何をするためのもの | どこから来たもの |
|---|---|---|---|---|
| 値 | `PART_NAMES` | 部品のモデルを選ぶため | 部品の名前（フォルダ名）の配列 | この手順で作る |
| 値 | `PART_ROTATIONS` | 部品の向きを選ぶため | 前もって回した角度（0・90・180・270）の配列 | この手順で作る |
| 値 | `PART_POSITIONS` | 部品を置く場所を決めるため | 部品の底の真ん中の位置（cm）の配列 | この手順で作る |

### 4-3. 部品を読み込んで置く



[LastStandStage.cpp](../../../../Game/Source/Objects/LastStandStage.cpp) の **421行目** `m_groundPhysics.SetFriction(1.0f);` の下に、11行足します（422〜432行目になります）。

<!-- add: Action/Game/Source/Objects/LastStandStage.cpp 422 -->
<table class="code-lines"><tr><td>

```cpp
422
423
424
425
426
427
428
429
430
431
432
```

</td><td>

```cpp

	for (int i = 0; i < PLACEMENT_COUNT; i++) {
		// 例: Assets/modelData/stage/laststand/res_house_burnt/res_house_burnt_r90.fbx
		std::string name = MODEL_DIR + PART_NAMES[i] + "/" + PART_NAMES[i] + "_r" + std::to_string(PART_ROTATIONS[i]);
		std::string modelPath = name + ".fbx";

		m_models[i].Init(modelPath.c_str(), nullptr, 0, enModelUpAxisZ, true);
		m_models[i].SetShadowCasterFlag(true);
		m_models[i].SetPosition(PART_POSITIONS[i]);
		m_models[i].Update();
	}
```

</td></tr></table>

| 行 | 何をしているか |
|---|---|
| 423 | 部品の数だけ繰り返す。`i` が表の番号 |
| 425 | フォルダと名前と角度をつなぎ、拡張子の前までのパスを作る（例: `…/res_house_burnt/res_house_burnt_r90`） |
| 426 | 見た目のモデルのパス |
| 428 | モデルを読む。`c_str()` で、`Init` が受け取れる形の文字列にして渡す |
| 429 | 建物は影を落とす |
| 430 | 表の位置に置く |
| 431 | 置いた位置を反映する |

- **なぜ:** 向きはモデルの方で決まっているので、位置だけ決めればよい。
- **効果:** 表に書いた部品が、全部ステージに並ぶ。

**初めて出てくる名前:**

| ジャンル | 名前 | 何のためのもの | 何をするためのもの | どこから来たもの |
|---|---|---|---|---|
| 関数 | `std::to_string` | 角度の数をパスの文字列につなぐため | 数を文字列にする（`90` → `"90"`） | C++ の標準ライブラリ（`<string>`。LastStandStage.h で読み込み済み） |
| 関数 | `c_str` | `std::string` を `Init` に渡すため | 中身を `const char*` の形で返す | C++ の標準ライブラリ（`std::string` の関数） |

### 4-4. 部品を描く



[LastStandStage.cpp](../../../../Game/Source/Objects/LastStandStage.cpp) の **438行目** `m_ground.Draw(rc);` の下に、3行足します（439〜441行目になります）。

<!-- add: Action/Game/Source/Objects/LastStandStage.cpp 439 -->
<table class="code-lines"><tr><td>

```cpp
439
440
441
```

</td><td>

```cpp
	for (int i = 0; i < PLACEMENT_COUNT; i++) {
		m_models[i].Draw(rc);
	}
```

</td></tr></table>

| 行 | 何をしているか |
|---|---|
| 440 | 部品を1つずつ描く |

- **なぜ:** 読み込んだだけでは画面に出ない。
- **効果:** 部品が見えるようになる。


**確かめ方:** ビルドして起動すると、道の両側に建物が並び、道に車や小物があり、奥が壁と塔で囲まれた中庭になっている。まだ建物を通り抜けられる（当たり判定は手順5）。

---

## 手順5: 部品に当たり判定を付ける

部品ごとに、まわりを囲むすき間のない箱（`_col.fbx`）を読み込んで当たり判定を作ります。見た目の形をそのまま使うと、窓や壊れた所の穴からすり抜けるためです。門の箱だけは、通り道を空けてあります。

**この手順で触るファイル:**

| ファイル | 何をするか |
|---|---|
| [LastStandStage.h](../../../../Game/Source/Objects/LastStandStage.h) | 追加（当たり判定の配列） |
| [LastStandStage.cpp](../../../../Game/Source/Objects/LastStandStage.cpp) | 追加（箱のパスと、当たり判定を作る処理） |

### 5-1. 当たり判定の配列を足す



[LastStandStage.h](../../../../Game/Source/Objects/LastStandStage.h) の **23行目** `ModelRender m_models[PLACEMENT_COUNT];            // 部品の見た目。表（PART_NAMES など）と同じ番号。` の下に、2行足します（24〜25行目になります）。

<!-- add: Action/Game/Source/Objects/LastStandStage.h 24 -->
<table class="code-lines"><tr><td>

```cpp
24
25
```

</td><td>

```cpp
	ModelRender m_collisionModels[PLACEMENT_COUNT];   // 部品の当たり判定の箱（描かない）。
	PhysicsStaticObject m_physics[PLACEMENT_COUNT];   // 箱から作った当たり判定。
```

</td></tr></table>

| 行 | 何をしているか |
|---|---|
| 24 | 当たり判定の形（箱）を読むためのモデル。描かない |
| 25 | 1 の形から作る当たり判定 |

- **なぜ:** 見た目と同じ番号で、当たり判定も配列で持つ。
- **効果:** 部品と当たり判定が、同じ `i` で対応する。

**初めて出てくる名前:**

| ジャンル | 名前 | 何のためのもの | 何をするためのもの | どこから来たもの |
|---|---|---|---|---|
| メンバー変数 | `m_collisionModels` | 当たり判定の形を読むため | 部品を囲む箱のモデルの配列（描かない） | この手順で作る |
| メンバー変数 | `m_physics` | 部品に当たるようにするため | 箱から作った当たり判定の配列 | この手順で作る |

### 5-2. 箱のパスを作る



[LastStandStage.cpp](../../../../Game/Source/Objects/LastStandStage.cpp) の **426行目** `std::string modelPath = name + ".fbx";` の下に、1行足します（427行目になります）。

<!-- add: Action/Game/Source/Objects/LastStandStage.cpp 427 -->
<table class="code-lines"><tr><td>

```cpp
427
```

</td><td>

```cpp
		std::string collisionPath = name + "_col.fbx";
```

</td></tr></table>

| 行 | 何をしているか |
|---|---|
| 427 | 当たり判定の箱のパス（例: `…/res_house_burnt_r90_col.fbx`） |

- **なぜ:** 見た目のパスと同じ名前に `_col` を付けて作る。
- **効果:** 向きも見た目と同じ箱が選ばれる。


### 5-3. 箱から当たり判定を作る



[LastStandStage.cpp](../../../../Game/Source/Objects/LastStandStage.cpp) の **432行目** `m_models[i].Update();` の下に、7行足します（433〜439行目になります）。

<!-- add: Action/Game/Source/Objects/LastStandStage.cpp 433 -->
<table class="code-lines"><tr><td>

```cpp
433
434
435
436
437
438
439
```

</td><td>

```cpp

		// 当たり判定は、部品を囲むすき間のない箱（_col。描かない）。見た目の形は窓や壊れた所に穴があり、すり抜けるため。
		m_collisionModels[i].Init(collisionPath.c_str(), nullptr, 0, enModelUpAxisZ, false);
		m_collisionModels[i].SetPosition(PART_POSITIONS[i]);
		m_collisionModels[i].Update();
		m_physics[i].CreateFromModel(m_collisionModels[i].GetModel(), m_collisionModels[i].GetModel().GetWorldMatrix());
		m_physics[i].SetFriction(1.0f);
```

</td></tr></table>

| 行 | 何をしているか |
|---|---|
| 435 | 箱を読む。描かないので影を受けない（`false`） |
| 436 | 見た目と同じ位置に置く |
| 438 | 箱の形と位置から当たり判定を作る |
| 439 | 滑りにくくする |

- **なぜ:** すき間のない箱なら、窓や穴からすり抜けない。
- **効果:** 建物・車・小物・砦の壁を通り抜けられなくなる。門は通り道だけ通れる。


**確かめ方:** ビルドして起動し、建物や車に向かって歩くと止まる。砦の門は通れる。

---

## 手順6: 敵とボスを置く場所を用意する

敵（エリア1〜3に1体ずつ）とボス（中庭の真ん中）を置く場所を返す関数を足します。このテストでは敵を置かないので、場所を用意するだけです。

**この手順で触るファイル:**

| ファイル | 何をするか |
|---|---|
| [LastStandStage.h](../../../../Game/Source/Objects/LastStandStage.h) | 追加（敵・ボスの場所を返す関数） |
| [LastStandStage.cpp](../../../../Game/Source/Objects/LastStandStage.cpp) | 追加（場所の値と関数） |

### 6-1. 関数を宣言する



[LastStandStage.h](../../../../Game/Source/Objects/LastStandStage.h) の **16行目** `static Vector3 GetPlayerStartPosition();` の下に、3行足します（17〜19行目になります）。

<!-- add: Action/Game/Source/Objects/LastStandStage.h 17 -->
<table class="code-lines"><tr><td>

```cpp
17
18
19
```

</td><td>

```cpp
	// 敵を置く場所（エリア1〜3の道の上に1か所ずつ、cm）。今は場所だけで、敵は置かない。
	static Vector3 GetEnemySpawnPosition(int area);
	static constexpr int ENEMY_AREA_COUNT = 3;
```

</td></tr></table>

| 行 | 何をしているか |
|---|---|
| 18 | `area`（0〜2）番目のエリアの、敵を置く場所を返す |
| 19 | 敵を置くエリアの数 |

- **なぜ:** 敵を作るときに、ステージに場所を聞けるようにする。
- **効果:** 敵を組み込むときに、座標を探さずに済む。

**初めて出てくる名前:**

| ジャンル | 名前 | 何のためのもの | 何をするためのもの | どこから来たもの |
|---|---|---|---|---|
| 関数 | `GetEnemySpawnPosition` | エリアごとの敵を置くため | エリアの番号（0〜2）を受け取り、場所（cm）を返す | この手順で作る |
| 値 | `ENEMY_AREA_COUNT` | 敵を置くエリアの数を1か所に書くため | 3 | この手順で作る |

[LastStandStage.h](../../../../Game/Source/Objects/LastStandStage.h) の **21行目** `static constexpr int PLACEMENT_COUNT = 122;` の下に、2行足します（22〜23行目になります）。

<!-- add: Action/Game/Source/Objects/LastStandStage.h 22 -->
<table class="code-lines"><tr><td>

```cpp
22
23
```

</td><td>

```cpp
	// ボスを置く場所（中庭の真ん中、cm）。
	static Vector3 GetBossPosition();
```

</td></tr></table>

| 行 | 何をしているか |
|---|---|
| 23 | ボスを置く場所を返す |

- **なぜ:** ボスを作るときに、ステージに場所を聞けるようにする。
- **効果:** ボスを中庭のオレンジの円に置ける。

**初めて出てくる名前:**

| ジャンル | 名前 | 何のためのもの | 何をするためのもの | どこから来たもの |
|---|---|---|---|---|
| 関数 | `GetBossPosition` | ボスを中庭に置くため | 中庭の真ん中（cm）を返す | この手順で作る |

### 6-2. 場所の値を書く



[LastStandStage.cpp](../../../../Game/Source/Objects/LastStandStage.cpp) の **408行目** `const Vector3 PLAYER_START_POSITION = { 0.0f, 100.0f, 200.0f };` の下に、6行足します（409〜414行目になります）。

<!-- add: Action/Game/Source/Objects/LastStandStage.cpp 409 -->
<table class="code-lines"><tr><td>

```cpp
409
410
411
412
413
414
```

</td><td>

```cpp
	const Vector3 ENEMY_SPAWN_POSITIONS[LastStandStage::ENEMY_AREA_COUNT] = {
		{ 0.0f, 0.0f,  2500.0f },   // エリア1
		{ 0.0f, 0.0f,  6500.0f },   // エリア2
		{ 0.0f, 0.0f, 10500.0f },   // エリア3
	};
	const Vector3 BOSS_POSITION = { 0.0f, 100.0f, 14400.0f };   // 中庭の真ん中（オレンジの円）
```

</td></tr></table>

| 行 | 何をしているか |
|---|---|
| 409 | 敵を置く場所の配列。エリアの数だけ |
| 410 | エリア1 の道の真ん中（Z = 25m） |
| 414 | ボスを置く場所。中庭の真ん中（Z = 144m） |

- **なぜ:** 場所を1か所にまとめる。
- **効果:** あとで場所を変えるときに、ここだけ直せばよい。

**初めて出てくる名前:**

| ジャンル | 名前 | 何のためのもの | 何をするためのもの | どこから来たもの |
|---|---|---|---|---|
| 値 | `ENEMY_SPAWN_POSITIONS` | エリアごとの敵の場所を書くため | 3か所の位置（cm）の配列 | この手順で作る |
| 値 | `BOSS_POSITION` | ボスの場所を書くため | (0, 100, 14400) cm | この手順で作る |

### 6-3. 関数の中身を書く



[LastStandStage.cpp](../../../../Game/Source/Objects/LastStandStage.cpp) の **461行目**（`GetPlayerStartPosition` の `}`）の下に、10行足します（462〜471行目になります）。

<!-- add: Action/Game/Source/Objects/LastStandStage.cpp 462 -->
<table class="code-lines"><tr><td>

```cpp
462
463
464
465
466
467
468
469
470
471
```

</td><td>

```cpp

Vector3 LastStandStage::GetEnemySpawnPosition(int area)
{
	return ENEMY_SPAWN_POSITIONS[area];
}

Vector3 LastStandStage::GetBossPosition()
{
	return BOSS_POSITION;
}
```

</td></tr></table>

| 行 | 何をしているか |
|---|---|
| 465 | `area` 番目の場所を返す |
| 470 | ボスの場所を返す |

- **なぜ:** 宣言した関数の中身を書く。
- **効果:** ほかのクラスから呼べるようになる。


**確かめ方:** ビルドが通る（画面は手順5と同じ）。
