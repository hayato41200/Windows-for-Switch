# ドライバーの仕組み

Switch の部品には、Windows 用のドライバーがありません。ほとんどを、このプロジェクトで作っています。

## 部品とドライバー

| 部品 | チップ | ドライバー |
|---|---|---|
| GPIO（ボタンなどの信号線） | Tegra X1 | `tegra210gpio` |
| I2C（チップ同士をつなぐ線） | Tegra X1 | `tegra210i2c` |
| 画面とテレビ | Tegra X1 | `switchdisplay` |
| GPU | Tegra X1（GM20B） | `switchgpu` |
| CPU のクロック | Tegra X1、MAX77621 | `switchcpu` |
| microSD | Tegra X1 | `nvtsdhc` |
| タッチ | STM FTM4 | `switchtouch` |
| 電池、充電、USB-C | MAX17050、BQ24193、BM92T | `switchbattery` |
| ファン、画面の明るさ | TMP451（温度計） | `switchfan` |
| 電源ボタン | MAX77620 | `switchpwrbtn` |
| 時計 | MAX77620 | `switchrtc` |
| 傾きのセンサー | LSM6DS3H | `switchsensor` |
| 音 | ALC5639 | `switchaudio` |
| Wi-Fi | BCM4356 | `switchwlan` |
| Bluetooth | BCM4356 | `switchbt` |
| Joy-Con | – | `switchjoy` |
| USB、音量ボタン | – | Windows の標準のもの |

ソースは [drivers フォルダー](https://github.com/hayato41200/Windows-for-Switch-Drivers/tree/main/drivers)にあります。

## 土台になる 2 つ

`tegra210gpio` と `tegra210i2c` は、ほかのドライバーの土台です。たとえばタッチは、こう動きます。

1. 指が触れると、タッチのチップが GPIO の信号線で知らせる。
2. `tegra210gpio` が、それを `switchtouch` に伝える。
3. `switchtouch` が、`tegra210i2c` を通して指の位置を読む。
4. 普通のタッチパネルの形にして、Windows に渡す。

最後に「普通の形」にするところが大事です。Windows やアプリは、Switch だと知らないまま動きます。電池は普通のノート PC の電池、Joy-Con は Xbox のコントローラー（XInput）として見えます。

## 少し変わっているもの

### 時計

元の Switch の OS が使っている時計は、書き換えません。Windows の時刻との差だけを覚えて、起動のときに足します。

### Wi-Fi

Wi-Fi のチップは PCIe という線でつながっていますが、Windows の標準の PCIe ドライバーでは見つけられません。UEFI が先に接続しておき、`switchwlan` がチップと直接やり取りします。

### USB-C

1 つの端子で、充電、USB 機器、テレビを切り替えます。`switchbattery` が、何がつながったかを見て切り替えます。テレビにつながると `switchdisplay` に知らせ、もう 1 つの画面として出します。

### Joy-Con

レールの Joy-Con とは、シリアル通信でやり取りします。やり方は [hekate](https://github.com/CTCaer/hekate) のものを移植しました。

一緒に入るサービス `switchjoysvc` が、レールに付けた Joy-Con を Bluetooth に登録します。そのため、外しても同じコントローラーとして使えます。

### CPU とファン

`switchcpu` は、CPU のクロックを変えます。自動にすると、負荷を見て上げ下げします。上げるときは電圧を先に上げ、下げるときは電圧を後で下げます。`switchfan` は、温度を見てファンの速さを決めます。手動にしていても、68 ℃ 以上では全開にします。

## 別に用意するファームウェア

Wi-Fi、Bluetooth、USB、GPU の部品は、中で小さなプログラム（ファームウェア）が動きます。電源を入れるたびに、外から渡す必要があります。

権利の都合で配布できないので、[導入ガイド](../install.md)の方法で用意してもらっています。USB の分だけは UEFI が、ほかは Windows のドライバーが渡します。

## テストモードが必要な理由

Windows は普通、Microsoft の署名があるドライバーしか読み込みません。このプロジェクトのドライバーはテスト用の署名なので、Windows をテストモードにして使います。画面の隅の「テスト モード」の文字は、このためです。

## 次に読む

- [起動の流れ](./boot.md)
- [GPU で画面が出るまで](./gpu.md)
