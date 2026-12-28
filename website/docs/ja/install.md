# 導入ガイド

PC の **SwitchPatcher** で microSD を作り、Switch の hekate から起動します。

::: warning SD の中身が消えます
新しい SD を作ると、**カード全体**が消えます。emuMMC の入っている SD は使わず、別の SD を用意してください。
:::

## 1. 用意するもの

- **未対策の初代 Switch**（[対応機種](./compatibility.md)）と、hekate を起動できる環境
- **microSD**。64 GB 以上がおすすめ
- **Windows の PC**（x64）と SD カードリーダー
- **Windows 11 Arm64 のイメージ**（ISO、WIM、ESD のどれか）。23H2 がおすすめ
- **USB-C のハブとキーボード**。必須ではないが、初期設定で困ったときに役立つ
- **`bl31.bin`**。起動に使う。新しい SD では必ず要る。LineageOS の Switch 版から取り出す
- **Switchroot Linux（Ubuntu など）のインストールファイル**。USB、Wi-Fi、Bluetooth、GPU のファームウェアを取り出すのに使う。PC に展開しておくだけでよく、Linux を起動しなくてよい

Windows、`bl31.bin`、ファームウェアは、権利の都合で配布できません。

::: details ファームウェアを手で集めるとき
次のファイルを 1 つのフォルダーに入れて、SwitchPatcher で選びます。

| ファイル | 使うもの | Switchroot Linux での場所 |
|---|---|---|
| `tegra21x_xusb_firmware` | USB | `/lib/firmware` |
| `brcmfmac4356A3-pcie.bin` と `.txt` | Wi-Fi | `/lib/firmware/brcm` |
| `BCM4356A3.hcd` | Bluetooth | `/lib/firmware/brcm` |
| `nvidia/gm20b` のフォルダー | GPU（任意） | `/lib/firmware`。`.zst` は展開しておく |
:::

## 2. SwitchPatcher を動かす

1. [最新のリリース](https://github.com/hayato41200/Windows-for-Switch-Drivers/releases/latest)から `SwitchPatcher-<版>-x64.zip` をダウンロードして、展開する。
2. microSD を PC に挿す。
3. `SwitchPatcher.exe` を起動する。管理者の確認が出たら許可する。

<!-- 写真: SwitchPatcher の「はじめに」の画面 -->

## 3. SD を作る

画面の順に進みます。

1. **はじめに:** 注意を読んで同意する。
2. **SD カード:** Switch 用の SD を選ぶ。大きさを見て、別のドライブでないことを確かめる。
3. **すること:** 初めてなら「新しい SD に Windows を入れる」を選び、Windows のイメージとエディションを選ぶ。
4. **入れるもの:** ドライバー、テストモード、コントロールセンターはオンのままにする。「インストールファイルから取り出す」を押し、展開した Switchroot の `switchroot\install\l4t.00` を選ぶ。`l4t.01` などの続きのファイルも、同じ場所に全部そろえておく。
5. **hekate:** 「hekate から起動できるようにする」をオンにして、`bl31.bin` を選ぶ。`bl33.bin` は空のままでよい（リリースのものが入る）。新しい SD なら「hekate も入れる・新しくする」もオンにする。
6. **確認と開始:** 内容を確かめて始める。確認のため、SD の大きさを入力する。

終わったら、「安全に取り外す」で SD を外します。

::: details すでに Windows の入った SD を使うとき
「すること」で、次のどちらかを選びます。

- **入っている Windows にパッチを当てる:** 今の Windows とデータを残して、ドライバーなどを入れる。
- **Windows のイメージを入れる:** Windows の区画だけを消して、入れ直す。
:::

<!-- 写真: 「入れるもの」と「hekate」の画面 -->

## 4. Switch で起動する

1. 電源を切った Switch に SD を挿す。
2. いつもの方法で hekate を起動する。
3. hekate の起動メニューから **Windows (SwitchWOA)** を選ぶ。
4. UEFI の画面に文字がたくさん出たあと、Windows が始まる。
5. 初期設定で、アカウントを作る。Microsoft アカウントやネットワークがなくても進められる。

初回は時間がかかります。電池を十分に充電しておいてください。

## 5. 最初にすること

1. **コントロールセンター**（SwitchCenter）を開く。ログインすると自動で起動する。
2. 「ドライバー」のページで、入っていないものがないか見る。
3. 「更新を確認」を押し、更新があれば入れて再起動する。
4. Wi-Fi につなぐ。

これからの更新も、同じページからできます。UEFI の更新も入ります。

## GPU モードを試す（任意）

デスクトップを GPU で描く、実験的な機能です。まれにブルースクリーンや画面の停止が起きるかもしれないので、作業を保存してから使ってください。

1. GPU のファームウェア（`nvidia/gm20b`）を入れておく。
2. SwitchCenter の「画面」で、「GPU で画面を描く」と「GPU モード（実験的）」をオンにする。
3. Windows を再起動する。

起動できなかったときは、次の起動で自動的に元の表示に戻ります。
