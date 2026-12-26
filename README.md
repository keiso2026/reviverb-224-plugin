# ReviVerb 224 ― デジタルリバーブ

JUCE 8 で作った、1970年代後半の初期デジタルリバーブを目指したエフェクトプラグインです。ReviVerb シリーズの1つです。

## このプラグインについて

- **名前**: ReviVerb 224（メーカー名: keiso、プラグインコード: RV24）
- **形式**: VST3 と AU（Audio Unit）の両方をビルドします（＋ Standalone）
- **対応チャンネル**: モノラル入力／ステレオ入力対応、出力はステレオ
- **動作環境**: macOS 10.13（High Sierra）以降（Intel Mac）／ macOS 11（Big Sur）以降（Apple Silicon Mac）。ユニバーサルバイナリです。最低バージョンはビルド設定で 10.13 に固定しています（`CMAKE_OSX_DEPLOYMENT_TARGET=10.13`）

## 特徴

看板はタンク内の **コーラス状モジュレーション** です。1978年の初期デジタルリバーブらしく、内部の帯域は約15 kHzに制限され、尾はやや暗く、ゆっくりうねります。

- **Program**: Small Hall / Large Hall / Vocal Plate / Room の4種。タンクのチューニング（サイズ・拡散・モジュレーション量）だけが切り替わります
- **Chorus**: モジュレーションの深さ。0 % でモジュレーションなしになります
- **ユーザープリセット（v1.1〜）**: 現在の設定に名前を付けて保存できます（Preset メニューの「Save Current as User Preset...」）。保存したものはメニューに「User: 名前」と表示され、削除もメニューからできます。実ファイルはユーザーアプリデータ内の `keiso/ReviVerb 224/User Presets` に JSON で保存されます
- **A/B比較（v1.1〜）**: 画面上部の A / B ボタンで2つの設定を切り替えて比べられます。編集中の設定は選んでいる側に自動で保持され、A/B の内容は DAW のプロジェクト保存にも残ります。v1.2 からは A と B の間の「>」ボタンで A の内容を B へコピーできます（有効な側も今の音も変わりません）
- **パラメーター変更の滑らかさ（v1.1〜）**: Pre-Delay は遅延時間を滑らかに動かす方式をやめ、2つのタップのクロスフェードで切り替えるため、速く動かしてもピッチが揺れません。他のパラメーターの追従も 120ms に伸ばし、Program 切り替えには短いウェットフェードが入ります
- プレートリバーブ（Simple Plate）のような「最初から密度が高く前に出る」音ではなく、初期はやや疎で尾が動く質感を目指しています

## 商標について

本プラグインは、1970年代後半のクラシックなデジタルリバーブに着想を得た**独自の作品**です。元の実機メーカーと提携・公認の関係はなく、そのメーカーの製品でもありません。製品名・画面には元のメーカー名・製品名を使っていません。

## パラメーター

全パラメーターとも DAW からオートメーションできます。

| パラメーター | 範囲 | 初期値 | 説明 |
|---|---|---|---|
| Program | Small Hall / Large Hall / Vocal Plate / Room | Small Hall | タンクのチューニングが切り替わります |
| Decay | 0.3〜12.0 秒（対数） | 2.5 秒 | メインコントロール。画面に秒数を数値表示 |
| Pre-Delay | 0〜250 ms | 20 ms | リバーブが始まるまでの遅れ |
| Bass Decay | 0.5〜2.0 倍 | 1.0 倍 | 低域だけの残響時間の倍率 |
| Damping | 2〜16 kHz | 7 kHz | 尾の高域の減衰の速さ（暗さ） |
| Diffusion | 0〜100 % | 70 % | 低いと粒立ちが残ります |
| Chorus | 0〜100 % | 35 % | タンク内モジュレーションの深さ。0でなし |
| Low Cut | 20〜500 Hz | 80 Hz | 入力側のローカット |
| High Cut | 4〜20 kHz | 12 kHz | ウェット側のハイカット |
| Width | 0〜100 % | 100 % | 残響のステレオ幅 |
| Mix | 0〜100 % | 100 % | ドライ／ウェットのバランス。センドで使う前提の初期値です。インサートで使うときは下げてください |
| Output | -24〜+12 dB | 0 dB | 最終音量 |
| ON/OFF | ON / OFF | ON | 切り替えは約40msのクロスフェードで、バイパス中もリバーブ回路は回り続けます |
| Preset | 下表の13種 | Init | 選んだときにだけ Program を含む各パラメーターへ反映されます |

## プリセット（Preset）

| Preset | 変更される値 | 想定 |
|---|---|---|
| Init | Program=Small Hall、全パラメーターを初期値にリセット |  |
| Vocal Hall | Program=Small Hall / Decay 2.8 秒 / Chorus 40 % | ボーカル用のホール |
| 80s Plate | Program=Vocal Plate / Decay 3.5 秒 / High Cut 10 kHz | 80年代風プレート |
| Small Room | Program=Room / Decay 0.8 秒 | 小さな部屋 |
| Long Hall | Program=Large Hall / Decay 6.0 秒 / Bass Decay 1.4 倍 | 長いホール |
| Concert Hall B | Program=Small Hall / Decay 2.0 秒 / Bass Decay 1.50 倍 / Damping 4.4 kHz / Diffusion 33 % / Pre-Delay 24 ms | 実機 P1 のデフォルト値から写像（v1.2〜） |
| Concert Hall A | Program=Small Hall / Decay 2.0 秒 / Bass Decay 1.50 倍 / Damping 6.6 kHz / Diffusion 44 % / Pre-Delay 24 ms | 実機 P6（Bより明るい）から写像 |
| Large Hall B | Program=Large Hall / Decay 2.6 秒 / Bass Decay 1.31 倍 / Damping 4.0 kHz / Diffusion 2 % / Pre-Delay 24 ms | 実機 P3 から写像 |
| Vocal Plate | Program=Vocal Plate / Decay 2.2 秒 / Damping 10.9 kHz / Diffusion 6 % / Pre-Delay 0 ms | 実機 P2 から写像 |
| Percussion Plate | Program=Vocal Plate / Decay 2.2 秒 / Damping 10.9 kHz / Diffusion 59 % / Pre-Delay 0 ms | 実機 P5（ドラム向け）から写像 |
| Acoustic Chamber | Program=Room / Decay 2.2 秒 / Bass Decay 1.27 倍 / Damping 6.6 kHz / Diffusion 50 % / Pre-Delay 25 ms / Width 0 % | 実機 P4 から写像（Diffusion は実機固定で非公開のため本プラグイン側の選択、Width 0 は実機のモノラル出力を表現） |
| Room A | Program=Room / Decay 1.8 秒 / Damping 4.4 kHz / Diffusion 38 % / Pre-Delay 24 ms | 実機 P7 から写像 |
| Constant Density Plate | Program=Vocal Plate / Decay 1.8 秒 / Damping 10.9 kHz / Diffusion 59 % / Pre-Delay 5 ms | 実機 P8 から写像 |

- v1.2 で追加した8種は、実機（最終ファーム v4.4）の各プログラムについて 公開されているプラグインのマニュアルに掲載されているデフォルト値（Bass/Mid 残響時間・Treble Decay・Diffusion・Pre-Delay）を、本プラグインのパラメーターに写像したものです。実機のプログラムは個別のアルゴリズムですが、本プラグインのタンクは4種しかないため、複数の実機プログラムが同じ Program を共有し、値の違いで表現しています。名前付きの実機ファクトリープリセットの完全な値は公開されていないため、「実機プリセットの再現」ではなく「実機プログラムのデフォルト値の写像」です。詳しくは SPEC.md の11章をご覧ください。
- Init 以外のプリセットは Mix を変更しません（センド使用時の 100 % がそのまま維持されます）。

- Preset を選んだ後は各ノブは自由に動かせます。別の Preset に切り替えたときにだけ値が再設定されます。
- ユーザープリセットと A/B には、Preset の選択そのものは含まれません（Program を含む他の全パラメーターが対象です）。
- プロジェクトを読み込んだときに、保存されていたノブ位置がプリセットで上書きされることはありません。

## ライセンス（Licence）

Copyright (C) 2026 keiso

本プロジェクトは **GNU Affero General Public License v3.0（AGPL-3.0）** の下で公開されています。全文はリポジトリ直下の `LICENSE` ファイルをご覧ください。

- 本プロジェクトは JUCE 8 を使用しており、その使用形態は JUCE の AGPLv3 オープンソースライセンスです。
- 本プラグインに対応するソースコード（Corresponding Source）は、このリポジトリそのものです。

## ビルドの仕組み

このプロジェクトを GitHub に置くと、`.github/workflows/build-mac.yml` により GitHub の Mac（macos-15-intel ランナー、ユニバーサルバイナリ）が自動でビルドします。JUCE 本体はビルド時に自動でダウンロードされます。ワークフローには、ビルド後に `vtool` で最低 macOS バージョン（minos）を Intel／Apple Silicon 別に確認し、読めなかった場合（空欄・解析不能）も含めて上限（Intel 10.13／Apple Silicon 11.0）を超えたら失敗させるステップが含まれています。

## 手順

### 1. Actions でビルドを実行する

- ファイルをアップロード（main ブランチへの push）すると自動でビルドが始まります
- 手動実行は、リポジトリの **Actions** タブ →「Build macOS plugin」→「Run workflow」
- 緑色のチェックマークが付けば成功です

### 2. 成果物をダウンロードする

1. Actions タブで完了した実行（run）を開きます
2. ページ下部の **Artifacts** から `ReviVerb224-macOS` をダウンロードします（要GitHubログイン）
3. zip を展開すると、中に次の2つが入っています
   - `ReviVerb 224.vst3`
   - `ReviVerb 224.component`

### 3. Mac にインストールする

| ファイル | コピー先 |
|---|---|
| `ReviVerb 224.vst3` | `~/Library/Audio/Plug-Ins/VST3/` |
| `ReviVerb 224.component` | `~/Library/Audio/Plug-Ins/Components/` |

すでに古い版が入っている場合は、先に古い版を削除してからコピーしてください。

### 4. 隔離属性を外す（未署名ビルドのため必要）

ターミナルで次の2行を実行してください。

```sh
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"ReviVerb 224.vst3"
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/"ReviVerb 224.component"
```


#### 毎回コマンドを入力しなくて済む方法（Automator のフォルダアクション）

一度設定しておくと、プラグインをコピー先フォルダへ入れた時点で隔離属性が自動で外れるので、上のコマンドを毎回入力しなくて済みます。

1. Automator を起動し、新規書類で「フォルダアクション」を選びます
2. 画面上部で、対象フォルダに `~/Library/Audio/Plug-Ins/VST3` を指定します
3. 左側のライブラリから「シェルスクリプトを実行」を右側へドラッグします
4. シェルは `/bin/bash`、**入力の引き渡し方法は「引数として」に変更**します（「stdinへ」のままだとファイル名が渡らず、動きません）
5. スクリプト欄に次を貼り付けます

```sh
for f in "$@"
do
    case "$f" in
        *.vst3|*.component)
            xattr -dr com.apple.quarantine "$f"
            ;;
    esac
done
```

6. 名前を付けて保存します（例：`VST3検疫解除`）
7. AU（`.component`）も使う場合は、対象フォルダを `~/Library/Audio/Plug-Ins/Components` にした同じフォルダアクションをもう1つ作ります

注意：このフォルダへ入れた `.vst3` / `.component` は、出所を問わず自動で隔離属性が外れます。自分でビルドしたものや、信頼できる入手先のものだけを入れてください。DAW で認識されないときは、上のコマンドを手動で実行してください。

### 5. DAW で確認する

1. Studio One などの DAW を起動します（起動時にスキャンされます）。すでに起動していた場合はプラグインの再スキャンを実行してください
2. エフェクト一覧に **ReviVerb 224**（keiso 製）が表示されれば成功です
3. Program の切り替え、Decay／Damping／Chorus の効き、ON/OFF でプチノイズが出ないかを確認してください

## プロジェクト構成

```
.
├── CMakeLists.txt            ビルド設定（JUCE 8.0.10 を自動取得、最低macOS 10.13）
├── LICENSE                   AGPL-3.0 全文
├── SPEC.md                   確定仕様書（v1.0＋v1.1／v1.2追加）
├── Source/
│   ├── Verb224Reverb.h         リバーブ本体（DSP：モジュレーション付きタンク）
│   ├── ParameterSnapshot.h     ユーザープリセット／A/B用のスナップショットとファイル保存
│   ├── PluginProcessor.h/.cpp  パラメーター／プリセット／入出力処理
│   └── PluginEditor.h/.cpp     画面（ロータリー11個＋LCD風Program/Preset表示＋A/Bボタン＋ON/OFF＋バージョン表示）
├── Test/
│   └── TestMain.cpp            DSPサニティテスト（任意ビルド、製品には含まれません）
└── .github/workflows/
    └── build-mac.yml         GitHub Actions の自動ビルド設定（minos確認ステップ付き）
```

## 修正履歴

### v1.3.0（2026-12-26、ソース実装・未ビルド）

- 画面デザインを刷新しました。ReviVerb 480 と同じ雰囲気（暗いパネル＋LCD風のProgram/Preset表示＋値アーク付きノブ＋大文字表記）で、アクセント色は480の緑と違う青です。ウィンドウは 720×420 になりました
- ノブ配置を変更：上段5個（Decay / Diffusion / Chorus / Width / Pre-Delay）、下段6個（Bass Decay / Damping / Low Cut / High Cut / Mix / Output）
- Program の選択も Preset と同じ LCD 表示枠＋メニュー方式になりました。音・パラメーター・保存形式は変更していないので、既存のDAWプロジェクトやユーザープリセットはそのまま読み込めます

### v1.2.0（2026-12-26）

- ファクトリープリセットを5種から13種に増やしました。追加の8種（Concert Hall B / Concert Hall A / Large Hall B / Vocal Plate / Percussion Plate / Acoustic Chamber / Room A / Constant Density Plate）は、実機のプログラム（最終ファーム v4.4）について公開されているデフォルト値を本プラグインのパラメーターへ写像したものです
- A/B比較に「A→B コピーボタン」を追加しました（A/Bボタンの間の「>」ボタン。有効な側と今の音は変えずに、A の内容を B へ複製します）
- Preset メニューをボタン＋自前メニュー方式に変更し、表示中のプリセットをもう一度選んでも再適用されるようにしました（ノブを動かした後に同じプリセットを選び直すと元の値に戻ります）。ユーザープリセットも同じメニュー内に統合されています
- 製品名の変更に合わせて、成果物名を `ReviVerb224-macOS` に変更しました

### 製品名の変更（2026-12-03、バージョンは v1.1.0 のまま・ソースのみ）

- シリーズ名を「Retro Verb」から「ReviVerb」に変更（同名に近い既存製品があるため）。本製品も「Retro Verb 224」から **ReviVerb 224** に改名しました
- プラグインコード（RV24）とバンドル ID は変更していないので、DAW での認識はこれまで通りです
- ユーザープリセットの保存先も `keiso/ReviVerb 224/User Presets` に変更しました（旧フォルダからの移行処理はありません）

### v1.1.0（2026-12-03実装、v1.2.0に同梱）

- ユーザープリセット保存機能を追加（Preset メニュー内に「User: ○○」と区別して表示、保存／削除つき）
- A/B比較機能を追加（編集中の設定を A/B 両スロットに自動保持しボタン1つで切替、DAW プロジェクト保存にも残る）
- パラメーターを速く動かしたときの音の乱れを修正：Pre-Delay は2タップ・クロスフェード化（90ms）、他のパラメーターのスムージングを 120ms に延長、Program 切替に 50ms＋50ms のウェットフェードを追加

### v1.0.0（2026-12-03）初版
