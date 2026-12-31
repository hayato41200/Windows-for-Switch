# Windows for Switch

![Windows for Switch](docs/images/social-preview.png)

初代 Nintendo Switch（Tegra210「Erista」）で Windows on ARM を動かすプロジェクトです。
- **対象の本体:** RCM に入れられる未対策の本体だけです。
- **Windows:** Windows 11 Arm64 の 23H2（ビルド 22631）と 22H2（ビルド 22621）で、動作を確かめています。
- **起動のしかた:** hekate から、このリポジトリの EDK2 の UEFI（`bl33.bin`）を起動し、microSD の Windows を起動します。以前の coreboot からの起動も残しています。

このリポジトリは、[imbushuo/NintendoSwitchPkg](https://github.com/imbushuo/NintendoSwitchPkg)（EDK2 のプラットフォームパッケージ）の続きとして作っています。元の履歴は、そのまま残しています。このリポジトリで足したものは次のとおりです。

- USB、電源、画面などを Windows に引き渡すための UEFI の変更
- hekate から起動するための UEFI（`bl33.bin`）と、その設定画面
- 立ち上げの記録

Windows のドライバー、コントロールセンター（SwitchCenter）、SD を作る道具（SwitchPatcher）は、[Windows-for-Switch-Drivers](https://github.com/hayato41200/Windows-for-Switch-Drivers) にあります。

**専用サイト: <https://hayato41200.github.io/Windows-for-Switch/ja/>**（導入ガイド、対応機種、困ったとき）

English: [README.md](README.md)

> **注意:** 実験的なものです。検証の足りない電源・クロック・画面の処理を、実機で動かします。eMMC には一切書き込みませんが、自己責任で使ってください。CPU のプロファイルを標準より上げると VDD_CPU の電圧も上がるので、これも自己責任でお願いします。

## 使い始めるには

手順は[導入ガイド](https://hayato41200.github.io/Windows-for-Switch/ja/install)に順番に書いています。

いちばん簡単なのは、[Windows-for-Switch-Drivers のリリース](https://github.com/hayato41200/Windows-for-Switch-Drivers/releases)にある **SwitchPatcher**（PC 用）を使う方法です。SD に次のものをまとめて入れられます。

- Windows 11 Arm64 のイメージ（各自で用意したもの）
- ドライバー、テスト署名の設定、コントロールセンター
- hekate の起動項目と、この UEFI（`bl33.bin`。リリースに付いているもの）
- 各自で用意したファームウェア（USB、Wi-Fi、Bluetooth、GPU）

そのあとは、hekate のメニューから「Windows (SwitchWOA)」を選んで起動します。ドライバーと UEFI は、コントロールセンターから更新（OTA）できます。

## 動いているもの

| 機能 | 実現方法 |
|---|---|
| microSD からデスクトップまで起動 | hekate → BL31 → UEFI（`bl33.bin`、R4xxH）→ SD 上の Windows Boot Manager。以前の経路は RCM → coreboot → UEFI |
| [UEFI の設定画面](https://hayato41200.github.io/Windows-for-Switch/ja/uefi-settings)（タッチとボタンで操作） | R453H から。ロゴが出ている間に音量 + ボタンで開く。本体の状態、起動するもの、画面の向き、明るさ、Windows の起動、hekate に戻る、電源を切る。R456H から、Devices（機器）、Battery（電池）、Log（記録）のページもある。R457H から、向き、明るさ、表示モードは再起動しても残る |
| Windows の再起動とシャットダウン | `switchpwrbtn.sys`。再起動すると hekate を通って Windows に戻り、シャットダウンすると電源が切れる。1.0.4.0 から、高速スタートアップを切っておき、シャットダウンで確実に電源が切れる |
| USB ホスト（HS/FS）: ハブ、キーボード、マウス、ストレージ、RTL8153 の有線 LAN | UEFI が XUSB を起動したまま引き渡し、Windows 標準の `USBXHCI` が動かす。R389 から、XUSB を起動できたときだけ DSDT の XHC0 を Windows に見せる |
| Windows の起動後の USB-C の抜き差し（機器なら 5V を出す・止める。充電器付きのハブなら充電 + ホスト） | UEFI R378 が、何もつながっていなくても XUSB を起動する。`switchbattery.sys` が BM92T を見張る |
| USB-C PD のハブを通した充電 | UEFI: BM92T をシンクにし、BQ24193 を充電モードにして、DR_SWAP でホストになる |
| 起動時の CPU 1020 MHz、Windows 上で 614〜1766 MHz を選べる。画面を消すと 614 MHz に下げる | UEFI（PLLX + MAX77621）+ `switchcpu.sys` + コントロールセンター |
| ファン（温度による自動制御と、コントロールセンターからの手動制御。68 ℃ 以上では手動でも 100%） | UEFI + `switchfan.sys` |
| 画面の明るさ。Windows が画面を消すとバックライトも消える | UEFI R376（PWM0、R389 で PWM のクロックの選び方も直した）+ `switchfan.sys` + コントロールセンター |
| 内蔵の画面（WDDM の表示ドライバー、回転） | UEFI R408（DSDT の DISP）+ `switchdisplay.sys` |
| GPU で画面を描く（実験的、初期状態はオフ） | UEFI R447H 以降（DSDT の GPU0 と割り込み）+ `switchgpu.sys` + `switchdisplay.sys`。GPU のファームウェア（linux-firmware の `nvidia/gm20b`）は各自で用意する。コントロールセンターの「画面」でオンにする。GPU を 10 秒使わないと電源を切る |
| GPU モード: デスクトップ全体、Direct3D 9・10・11、OpenGL、Vulkan のアプリ（ARM64、x64、32 ビット）を GPU で描く（実験的、初期状態はオフ）。Direct3D 9・10 は、テスト用のプログラムでだけ確認 | `switchdisplay.sys` 1.13.74 以降 + `switchgpu.sys` 0.23.22 以降（DXVK と Mesa の NVK・Zink は画面のドライバーに入っている） |
| Joy-Con: レールでもワイヤレスでも、左右で 1 つの XInput コントローラーになる。振動あり | `switchjoy.sys` 0.6.3 以降 + コントロールセンター 0.19.0 以降。左のワイヤレスはまだ試していない |
| 音量ボタン | DSDT の `ACPI0011` + GPIO ドライバー + Windows 標準の `hidinterrupt`。R389 から debounce 20 ms で、1回押すと1段だけ変わる |
| 電源ボタン（画面オフ、ロック） | `switchpwrbtn.sys`（MAX77620 の EN0） |
| バッテリー残量、AC、充電中の表示 | `switchbattery.sys`（MAX17050 + BQ24193） |
| タッチパネル（マルチタッチ、長押し） | UEFI が FTM4 の電源を入れる + `switchtouch.sys` |
| 画面の自動回転 | UEFI R379（SPI4 と I2C2 のクロック、DSDT の SENS）+ `switchsensor.sys`（LSM6DS3H）+ コントロールセンター。明るさセンサーは、この本体では見つからない |
| Bluetooth（キーボード、オーディオ） | UEFI R390（チップの電源、DSDT の BTH0）+ `switchbt.sys` + Windows 標準の BthMini。ファームウェアのパッチ `BCM4356A3.hcd` は各自で用意する。電波は機器にかなり近づけないと届かない |
| Wi-Fi: WPA2-Personal で接続、DHCP、インターネット接続。再起動後の自動接続 | UEFI R404/R405（PCIe port 1、BCM4356、DSDT の WLN0）+ `switchwlan.sys`。ファームウェア `brcmfmac4356(A3)-pcie.bin/.txt` は各自で用意（動作確認済み 7.35.252.108）。速さは fast.com で下り約 55 Mbit/s・上り約 39 Mbit/s |
| 音声: スピーカーと 3.5 mm のヘッドホン端子（ヘッドホンを抜き差しすると自動で切り替わる） | UEFI R402（APE のクロック、ADMA/ADMAIF/XBAR/I2S1、コーデック ALC5639、DSDT の AUD0）と R403（ヘッドホンの経路、ジャックのスイッチ PV6）、hekate から起動するときは R445H 以降（音のパッドを 1.8 V にする）+ `switchaudio.sys`（PortCls の WaveRT、48 kHz・16 ビット・ステレオ） |
| USB-C の DisplayPort Alt Mode でテレビに映す（DP Alt に対応した USB-C ハブ、または USB-C → HDMI アダプター。電源の有無はどちらでもよい）。テレビが対応していれば 1920x1080、そうでなければ 1280x720。Windows に入ってからの抜き差しにも対応 | UEFI R424〜R444H（BM92T で DP Alt Mode、DPAUX1、SOR1 のリンクトレーニング、DC-B と PLLD2、SOR1 のパッドの電源 LDO8、EDID からの解像度、Switch が電気を送る側でも DP Alt）+ `switchbattery.sys` + `switchdisplay.sys`。経緯は `docs/dp-alt-plan-ja.md` |
| テレビを 2 つ目の画面として使う（拡張・複製・テレビだけ） | `switchdisplay.sys` 1.7.0 以降。設定の「ディスプレイ」で選ぶ |
| テレビからの音声 | `switchaudio.sys` 1.1 以降 + `switchdisplay.sys` 1.6 以降。サウンドの出力で「Digital Output」を選ぶ（テレビをつないでいるときだけ出る） |
| 画面を消している間もタイマーが時間どおりに動く | UEFI R448H（ACPI の GTDT に Always-on Capability）。これより前は、画面を消すと待ち時間が電源ボタンを押すまで戻らないことがあった |
| 再起動しても時計が合っている | `switchrtc.sys` が MAX77620 の RTC を読み、最後の時刻同期で覚えたずれを足す。RTC には書き込まないので、Horizon の時計には影響しない |

**まだできないこと:**
- スリープの続き。今は、画面を消すと CPU のクロックを下げるところまで。CPU を深く休ませること（`_LPI`）と、本当のスタンバイ（モダンスタンバイ）はまだ。「休止状態」を選ぶと、休止ファイルを書いたあと起動し直して復帰する（電源は切れたままにならない）。
- Direct3D 12 と、Direct3D 8 以前のアプリを GPU で描くこと。Steam の画面とブラウザーも、まだ CPU で描く。
- テレビ出力で足りないところ:
  - Nintendo 純正のドックでの確認（市販のハブとアダプターで確認した）。
  - 1920x1080 より大きい解像度（今のリンク、2 レーン・2.7 Gbps では 4K は送れない）。
- Joy-Con のジャイロ
- 音声で足りないところ:
  - スピーカーとヘッドホンは、Windows では1つの出力（「スピーカー」）で、音量も共通。ヘッドホンを差す前に音量を下げておく。
  - コーデックの音量は固定（スピーカー -18 dB、ヘッドホン -24 dB）。
  - マイクは無い。

## 動作を確かめた OS

- Windows 11 Arm64 23H2（ビルド 22631）
- Windows 11 Arm64 22H2（ビルド 22621）

Windows のイメージとライセンスは、各自で用意してください。このリポジトリには、Windows は含まれていません。

## どの版の UEFI を使うか

- **今使う版は R457H（hekate から起動する版）です。** [Windows-for-Switch-Drivers のリリース](https://github.com/hayato41200/Windows-for-Switch-Drivers/releases)に `bl33-R457H.bin` として付いています。SwitchPatcher が SD に入れ、コントロールセンターから更新できます。
  - R447H: DSDT の GPU0 に、GPU の割り込み（stall: SPI 157、nonstall: SPI 158）を足した。
  - R448H: ACPI の GTDT に Always-on Capability を足した（画面を消している間もタイマーで CPU が起きる）。
  - R449H: TV のアダプターを挿したまま再起動すると UEFI で止まる問題を直した。このときは UEFI の USB を始めないので、UEFI の画面で USB のキーボードや USB メモリは使えない。
  - R450H: 起動中に、ログの代わりに横向きのロゴを出す（音量 - でログを表示）。
  - R451H: 45 秒待たずに、機器の準備ができたらすぐ Windows を起動する。
  - R453H: タッチの起動メニューを、設定画面（音量 +）に置き換えた。
  - R456H: 設定画面に Devices、Battery、Log のページを足した。電池を外したあとは、残量を電圧から求め、分からない値は出さない。
  - R457H: 設定画面で変えた向き、明るさ、表示モードを、ESP の `SWOAUEFI.CFG` に保存する（`Drivers/SdMmcDxe/SettingsFile.c`）。ファイルは Windows が作り、UEFI は SD のほかの場所には書き込まない。
  - 名前の最後の「H」は、hekate から起動する版の印です。R411 までの内容をもとに、`-D SWITCH_HEKATE=1` でビルドしています。版ごとの変更は `Tools/uefi/package-R457H.sh` の先頭に書いています。
- coreboot から起動する版の最後は R411 です（`docs/ja/uefi-revisions/`）。今は hekate の版だけを更新しています。

## フォルダーの構成

| 場所 | 内容 |
|---|---|
| `AcpiTables/`、`Drivers/`、`Library/`、`NintendoSwitch.dsc/.fdf` | EDK2 のパッケージ。`Drivers/UsbPowerAuditDxe` が本体の立ち上げを行う。USB/XUSB、PD と充電、DP Alt Mode、CPU のクロック、ファン、バックライト、タッチの電源を担当する。 |
| `Application/` | 設定画面（SwitchMenuApp）。 |
| `Firmware/` | XUSB のファームウェアを置く場所。リポジトリには入っていない（README を参照）。 |
| `patches/edk2/` | edk2 の `XhciDxe` の修正。非コヒーレントな DMA バッファを write-combine で確保する。 |
| `patches/coreboot/` | [imbushuo/Coreboot](https://github.com/imbushuo/Coreboot) を、今のツールでビルドするための修正（coreboot から起動するとき）。 |
| `Tools/uefi/package-R*.sh` | 試験済みのイメージを作ったスクリプト（パスは元の環境のもの）。今使う版は `package-R457H.sh`。 |
| `Tools/Bl33/` | hekate から起動するときに、UEFI の FD の前に付ける小さな入口。 |
| `Tools/rcm-mac/` | macOS から shofel2 でペイロードを送る手順（coreboot から起動するとき）。 |
| `windows/` | Windows を用意するときの道具（ログインの修正、ドライバーの棚卸し）。ドライバー本体は [Windows-for-Switch-Drivers](https://github.com/hayato41200/Windows-for-Switch-Drivers) にある。 |
| `website/` | [専用サイト](https://hayato41200.github.io/Windows-for-Switch/ja/)のソース（VitePress）。 |
| `docs/` | DP Alt Mode などの計画と記録。`docs/ja/uefi-revisions/` は、UEFI の試験イメージごとの説明と、実機での結果。 |

## UEFI のビルド

1. edk2 の `edk2-stable202102` を取ってきて、`patches/edk2/*.patch` を当てる（`patch -p1`）。
2. このリポジトリを `edk2/NintendoSwitchPkg` に置く。
3. `NintendoSwitchPkg/NintendoSwitch.dsc` を、AARCH64・GCC5 でビルドする。hekate から起動する版は `-D SWITCH_HEKATE=1` を付ける。
4. **hekate から起動するとき:** `Tools/make-bl33.py` で、`TEGRA210_EFI.fd` の前に `Tools/Bl33` の入口を付けて `bl33.bin` を作る。正確なコマンドは `Tools/uefi/package-R457H.sh` にある。
   - SD の ESP に、`switchroot/switchwoa/bl33.bin` と `switchroot/switchwoa/bl31.bin` を置く。`bl31.bin`（ARM Trusted Firmware）は配布しないので、各自で用意する。
   - hekate の `bootloader/hekate_ipl.ini` に、`l4t=1`、`boot_prefixes=switchroot/switchwoa/`、`id=SWOAHKT` の項目を足す。SwitchPatcher がこれを自動で行う。
5. **coreboot から起動するとき:** `TEGRA210_EFI.fd` を ELF のペイロードに包んで、coreboot の ROM に `fallback/payload` として入れる。
   - coreboot の ROM は、imbushuo/Coreboot に `patches/coreboot` を当ててビルドしたもの。
   - 正確なコマンドは `Tools/uefi/package-R411.sh` にある（`objcopy` + `FvWrapper.ld` + `cbfstool`）。
   - Switch を RCM にして、shofel2 で ROM を送る。Linux からは `shofel2.py cbfs.bin coreboot.rom`、macOS からは `Tools/rcm-mac/` を参照。
6. XUSB（USB ホスト）のファームウェアを、SD の ESP の一番上に `tegra21x_xusb_firmware` という名前で置く（`Firmware/README.md` を参照）。
   - UEFI は、起動のたびにここから読む。無いと USB が動かない。
   - 自分だけで使うビルドなら、`-D EMBED_XUSB_FIRMWARE=TRUE` で埋め込むこともできる。

## 配布しているもの・していないもの

- **配布している:** hekate から起動する UEFI（`bl33-R4xxH.bin`）。[Windows-for-Switch-Drivers のリリース](https://github.com/hayato41200/Windows-for-Switch-Drivers/releases)に付けています。NVIDIA のファームウェアは入っていません。
- **配布していない:**
  - coreboot の ROM（coreboot + UEFI）。coreboot の部分には、本体由来のメモリの調整データ（`nx_abca2_0_3.bin`、`tegra_mtc_table_*.bin`）が入り、再配布できないためです。上の手順で、各自でビルドしてください。
  - `bl31.bin`（ARM Trusted Firmware）。
  - NVIDIA のファームウェア（XUSB、GPU）、Wi-Fi と Bluetooth のファームウェア。linux-firmware の `LICENCE.nvidia` では、再配布はオープンソースの OS で使う場合に限られます。各自で用意したものを SD に置きます（SwitchPatcher かコントロールセンターで入れられます）。
  - Windows。

## Windows のドライバーの入れ方

ドライバー、導入キット、コントロールセンター（SwitchCenter）、SwitchPatcher は、[Windows-for-Switch-Drivers](https://github.com/hayato41200/Windows-for-Switch-Drivers) にあります。
SwitchPatcher を使うと、SD にまとめて入れられます。手で入れる手順も、そちらの README にあります。入れたあとは、コントロールセンターからドライバーと UEFI を更新（OTA）できます。

## クレジット

- [imbushuo](https://github.com/imbushuo): NintendoSwitchPkg と、Switch 用の coreboot
- [CTCaer / Hekate](https://github.com/CTCaer/hekate) と Switchroot（L4T）: 起動の経路と、ファン、タッチパネル、バックライト、PMIC、充電 IC のレジスタの手順
- Linux カーネルの Tegra 向けドライバーとデバイスツリー（CPU の CVB 表など）
- fail0verflow: shofel2
- Claude: このGithubリポジトリの管理やREADMEの作成

## ライセンス

GPL-2.0 です。NintendoSwitchPkg と同じで、`LICENSE` を参照してください。立ち上げのコードの一部は、Hekate と Linux（どちらも GPL-2.0）の手順に従っています。
