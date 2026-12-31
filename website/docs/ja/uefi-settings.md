# UEFI の設定画面

Windows が始まる前に開ける画面です。本体の状態を見たり、起動するものを選んだり、hekate に戻ったりできます。

このページは **UEFI R457H** の説明です。版は、画面の左上に出ています。画像の数字や表示は見本です。

## 開き方

1. hekate の起動メニューから **Windows (SwitchWOA)** を選ぶ。
2. ロゴが出ている間に、**音量 +** を押す。

何も押さなければ、そのまま Windows が始まります。

## 操作

タッチでも、本体のボタンでも操作できます。

| 操作 | すること |
|---|---|
| 音量 + / 音量 − | 前の項目、次の項目に移る |
| 電源ボタンを短く押す | 決定 |
| 電源ボタンを 1 秒ほど押す | 戻る。Easy Mode では、画面を閉じて起動を続ける |
| タッチ | 触った項目を決定 |

USB キーボードがあれば、矢印キー、Enter、Esc でも操作できます。

## Easy Mode

最初に出る画面です。よく使うものが 1 つにまとまっています。

![Easy Mode の画面。本体の情報、温度、電池、ファン、起動するものの一覧が並んでいる](/images/uefi/easy.png)

- **Boot Priority:** 起動できるものの一覧。触ると、それをすぐに起動する
- **Display:** 画面の向きと明るさ
- **Start Windows:** Windows を起動する
- **Return to hekate:** 再起動して、hekate に戻る
- **Power Off:** 電源を切る

右下の **Advanced Mode** を押すと、くわしい画面に移ります。

## Advanced Mode

上のタブでページを選びます。右下の **Easy Mode** で、最初の画面に戻ります。

| タブ | 内容 |
|---|---|
| Main | 本体の情報と UEFI の版 |
| Boot | 起動するものを選ぶ |
| Display | 画面の向き（180°）と明るさ |
| [Devices](#devices) | 機器が準備できたか |
| [Battery](#battery) | 電池の状態 |
| Tools | UEFI 標準の Boot Manager と、コマンドを打つ UEFI Shell。どちらも縦向きで出る。Shell には USB キーボードが必要 |
| Monitor | 温度とファン |
| [Log](#log) | 起動の記録 |
| Exit | Windows の起動、hekate に戻る、電源を切る |

### Devices（機器） {#devices}

起動中に、それぞれの機器を準備できたかを見られます。

![Devices の画面。機器ごとに Ready、Off、Problem と、その理由が出ている](/images/uefi/devices.png)

| 表示 | 意味 |
|---|---|
| Ready | 準備できた |
| Off | 使っていない。テレビをつないでいないときなど |
| Problem | 準備できなかった。下の小さい文字が、その理由 |

ここで Ready なのに Windows で動かないときは、Windows のドライバー側に原因があるかもしれません。

### Battery（電池） {#battery}

![Battery の画面。残量、電圧、温度、満充電の容量、Health、充電回数が出ている](/images/uefi/battery.png)

- **Voltage and current:** 電圧と電流。電流は、+ が充電中、− が使用中
- **Full charge:** 今の満充電の容量と、新品のときの容量
- **Health:** 新品と比べて、どれだけためられるか
- **Charge cycles:** 充電した回数の目安

Full charge が「Not known」のときは、[よくある質問](./faq.md#battery-not-known)を見てください。

### Log（記録） {#log}

起動中に UEFI がしたことの記録です。

![Log の画面。起動の記録が文字で並び、問題かもしれない行が黄色になっている](/images/uefi/log.png)

- **Older / Newer:** 前後のページに移る
- **First / Last:** 最初、最後に移る
- **Possible problems:** 問題かもしれない行だけを出す。もう一度押すと、全部の行に戻る

「FAIL」や「not found」などの言葉がある行を、黄色で出しています。黄色でも、故障とは限りません。

## 知っておくこと

- **変えた内容は自動で保存されます。** 画面の向き、明るさ、表示モード（Easy / Advanced）は、電源を切っても残ります。保存すると、左下に「Saved.」と出ます。
- **「Kept until the restart.」と出たとき**は、保存用のファイルがありません。SwitchCenter 0.20.1 以降の「ドライバー」のページにある「更新」で、**UEFI の設定を保存できるようにする…** を押してください。
- **Windows の画面の向き**は、Windows で変えます。
- **テレビ用のアダプターをつないで起動したとき**は、この画面で USB キーボードや USB メモリを使えません。Windows では使えます。

## うまく動かないとき

**Devices** のページと、**Log** の「Possible problems」を写真に撮って、[報告](https://github.com/hayato41200/Windows-for-Switch-Drivers/issues)に付けてください。どこで止まったかが分かり、原因を調べやすくなります。
