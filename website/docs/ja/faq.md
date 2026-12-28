# 困ったとき・よくある質問

## 導入の前

### V2 や Lite、有機 EL で動きますか？

動きません。チップが違います。くわしくは[対応機種](./compatibility.md)へ。

### 本体のデータは消えますか？

このプロジェクトは、本体の eMMC には書き込みません。消えるのは、SwitchPatcher で選んだ microSD の中身です。

### PC のゲームは遊べますか？

動くものもありますが、速さはまだ期待しないでください。多くのゲームは、GPU ではなく CPU で描いています。

### 元の OS に戻せますか？

戻せます。Windows の SD を抜いて、普通に起動してください。

### emuMMC と同じ SD に入れられますか？

今はできません。SwitchPatcher の「新しい SD に Windows を入れる」は、カード全体を使います。SD を分けてください。

### Windows やファームウェアはもらえますか？

配布していません。各自で用意してください。Issue などで求められてもお渡しできません。

## 起動できない

### hekate のメニューに Windows (SwitchWOA) が出ない

SwitchPatcher の「hekate」のステップで「hekate から起動できるようにする」をオンにして、もう一度 SD に入れてください。今の Windows を残すときは、「入っている Windows にパッチを当てる」を選びます。

### ブルースクリーンの Stop code が `0xD` で始まる

SD を読めていません。`0xD0000FF0` なら、SD を使うための起動ファイルが動いていない可能性があります。SwitchPatcher でパッチを当て直してください。

それ以外の `0xD1…` や `0xD2…` は、画面の写真と一緒に知らせてください。[コードの読み方](https://github.com/hayato41200/Windows-for-Switch-Drivers/blob/main/README-ja.md#ブルースクリーンのストップコード)もあります。

### Windows が起動しないので hekate に戻りたい

Switch の起動中に音量 + を押し続けると、UEFI のメニューが開きます。「hekate に戻る」か「電源を切る」を選んでください。

### GPU モードにしたら起動しなくなった

もう一度起動してください。次の起動で、自動的に元の表示に戻ります。

## 使っていて困った

### USB が動かない

`tegra21x_xusb_firmware` が SD に入っているか確かめてください。UEFI が、起動のたびにこのファイルを読みます。SwitchPatcher の「ファームウェア」から入れられます。

テレビにつないで起動したときは、UEFI の画面では USB を使えません。Windows では使えます。

### Wi-Fi や Bluetooth が出てこない

ファームウェアが入っていない可能性があります。SwitchCenter の「ドライバー」のページから入れられます。

### Bluetooth がすぐ切れる

今は、電波がとても近くまでしか届きません。原因を調べています。機器を本体のすぐ近くに置いてください。

### Joy-Con を元の Switch で使えなくなった

Windows でペアリングした Joy-Con は、元の Switch の OS で、レールに一度つけ直してください。

### ゲームで Joy-Con の入力が二重になる

ワイヤレスの Joy-Con は、Windows に別のゲームパッド（Wireless Gamepad）としても見えます。ゲームの設定で、XInput のコントローラーだけを選んでください。

### テレビに映らない

DisplayPort Alt Mode に対応した USB-C のハブかアダプターが必要です。Nintendo 純正のドックでは、まだ確認していません。

### ゲームが遅い

多くのゲームは、まだ CPU で描いています。GPU で描けるのは、今のところデスクトップと、Arm64 の Vulkan のアプリです。

### タスクマネージャーに GPU が出ない

今の画面ドライバーが、この表示に対応していないためです。使用率は SwitchCenter で見てください。

## 不具合を知らせる

[ドライバーとアプリの Issues](https://github.com/hayato41200/Windows-for-Switch-Drivers/issues) か [UEFI の Issues](https://github.com/hayato41200/Windows-for-Switch/issues) へどうぞ。次のことがあると、調べやすくなります。

- 本体の型番と、Windows の版
- UEFI とドライバーの版（SwitchCenter の「ドライバー」のページ）
- 何をしたときに、どうなったか
- 画面の写真（ブルースクリーンなら Stop code の行）

シリアル番号や MAC アドレス、メールアドレスなどが写っていないか、送る前に確かめてください。
