# GPU で画面が出るまで

Switch の GPU は、NVIDIA の **GM20B** です。PC の GeForce GTX 900 シリーズと同じ Maxwell 世代ですが、Windows Arm64 用のドライバーはありません。

このページは、**GPU モード**（実験的、初期状態はオフ）の話です。

## 最初は CPU で描く

GPU モードがオフのとき、画面の絵は CPU が描きます。Windows には、GPU がないときに CPU で描く仕組み（WARP）があるので、それでも普通に動きます。遅いだけです。

`switchdisplay` は、できた絵を画面に送ります。「GPU で画面を描く」だけをオンにすると、この転送を GPU が手伝います。

## GPU モードで通る道

GPU モードでは、デスクトップの絵がこの順番で画面まで届きます。

| 順 | 動くもの | すること |
|---|---|---|
| 1 | Windows（DWM） | ウィンドウを重ねて、1 枚のデスクトップにする。Direct3D 11 で命令を出す |
| 2 | `swrumd.dll` | Windows からの Direct3D の命令を受け取り、DXVK に渡す |
| 3 | DXVK | Direct3D の命令を、Vulkan の命令に直す |
| 4 | NVK（Mesa） | Vulkan の命令を、GM20B が分かる命令に直す |
| 5 | `switchgpu.sys` | GPU の電源、メモリー、命令の順番を管理して、GPU に渡す |
| 6 | GM20B | 描く |
| 7 | `switchdisplay.sys` | できた絵を画面用のメモリーに置き、表示を切り替える |

[DXVK](https://github.com/doitsujin/dxvk) と [NVK](https://docs.mesa3d.org/drivers/nvk.html) は、Linux のゲームでも使われているオープンソースです。命令を GPU 用に直す一番大きな部分は、この 2 つに任せています。

このプロジェクトで作ったのは、Windows とつなぐ `swrumd.dll`、GPU を動かす `switchgpu.sys`、画面に出す `switchdisplay.sys` です。NVK にも、Windows と `switchgpu` で動かすための修正を入れています。

Vulkan のアプリは、3 までを飛ばして NVK から始まります。OpenGL のアプリは、[Zink](https://docs.mesa3d.org/drivers/zink.html)（これも Mesa の一部）が Vulkan の命令に直してから、NVK に進みます。

## GPU を起こす

Windows が GPU に命令を送れるようになるまでに、`switchgpu` はこれだけのことをします。

1. GPU の電源とクロックを入れる。
2. GPU の中の小さなプロセッサーに、ファームウェアを順番に読み込ませる。署名の確認があるので、NVIDIA の作ったファイルがそのまま要る。
3. GPU の初期状態を 1 回作って、保存しておく。
4. 命令を送るための通り道（チャネル）を作る。

ここまでできて最初に描けたのは、64×64 ドットの 1 色の四角でした。

使わないときは電源を切ります。

## 止まったときの守り

実験的な機能なので、失敗しても戻れるようにしてあります。

- **GPU が返事をしなくなったとき:** ドライバーが数秒で気付き、GPU を動かし直す
- **GPU モードで起動できなかったとき:** 起動から 90 秒動き続けるまでは「まだ成功していない」と記録しておく。その前に止まったら、次の起動で元の表示に戻る

## 今できること、できないこと {#apis}

| 描くもの | どこで描くか |
|---|---|
| デスクトップ、エクスプローラー | GPU |
| Direct3D 11 のアプリやゲーム | GPU。ベンチとゲームで確認 |
| OpenGL のアプリ（4.5 まで） | GPU。テスト用のプログラムと CrystalMark Retro で確認 |
| Vulkan のアプリ（1.3 まで） | GPU。テスト用のプログラムと、PPSSPP で動かした PSP のゲーム 3 本で確認 |
| Direct3D 9・10 のアプリ | GPU。テスト用のプログラムでだけ確認 |
| Steam の画面、Edge などのブラウザー | CPU |
| Direct3D 12、Direct3D 8 以前 | GPU では動かない |

Arm64、x64、32 ビットのアプリが対象で、それぞれ専用の部品を用意しています。Direct3D 11 は drivers-2026.12.29 から、ほかは drivers-2026.12.30 から GPU で描いています。

動かないアプリがあれば、アプリの名前、種類（Arm64、x64、32 ビット）、起きたこと、ドライバーのバージョンを書いて、[報告](https://github.com/hayato41200/Windows-for-Switch-Drivers/issues)してもらえると助かります。

分かっている問題: 細かい図形を 1 枚ずつ大量に描く古い作りの OpenGL アプリは、とても遅くなります。

### 試したゲーム {#games}

| ゲーム | 結果 |
|---|---|
| Among Us（x64） | 練習モードで約 21 fps |
| Human: Fall Flat（32 ビット） | 画質を下げたタイトル画面で約 18 fps |
| osu! | メニューと選曲画面を確認。プレイ中はまだ |
| SHRED A BILLION | 正しく表示できるが、約 3 fps で遊べない |

#### PPSSPP で動かした PSP のゲーム {#ppsspp}

ARM64 版の [PPSSPP](https://www.ppsspp.org/) 2.0.1 で、描画方法を Vulkan、解像度を 1 倍にして試しました。

| ゲーム | 結果 |
|---|---|
| ファイナルファンタジー II | ムービー、タイトル、戦闘で全速（60 fps） |
| モンスターハンターポータブル 2nd G | 村の中で全速（30 fps）。狩りの場面はまだ測っていない |
| グランツーリスモ | レース中は全速の約 65 %。フレームスキップを入れると、ほぼ全速になる（描くのは約 30 fps） |

PPSSPP は ARM64 版がおすすめです。PSP のホーム画面では、ARM64 版は全速、x64 版は全速の 50〜90 % ほどでした。

### メモリーが足りないとき {#memory}

メモリーが足りないゲームでは、大きなテクスチャの解像度を自動で下げます。

## ソース

- [switchgpu](https://github.com/hayato41200/Windows-for-Switch-Drivers/tree/main/drivers/SwitchGpu): GPU のドライバー
- [switchdisplay](https://github.com/hayato41200/Windows-for-Switch-Drivers/tree/main/drivers/SwitchDisplay): 画面のドライバー
- [swrumd](https://github.com/hayato41200/Windows-for-Switch-Drivers/tree/main/drivers/SwitchRender/umd): Direct3D の受け口
- [mesa](https://github.com/hayato41200/Windows-for-Switch-Drivers/tree/main/mesa): NVK への修正とビルドの手順
