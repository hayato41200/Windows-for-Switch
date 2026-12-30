# 起動の流れ

電源を入れてから、Windows のデスクトップが出るまでの話です。

| 順 | 動くもの | すること |
|---|---|---|
| 1 | hekate | SD の設定を読み、BL31 と UEFI をメモリーに置く |
| 2 | BL31 | CPU の一番強い権限で動き続ける、小さなプログラム。CPU のコアの起動などを受け持つ |
| 3 | UEFI（`bl33.bin`） | 本体の部品を準備して、Windows に渡す情報を作る |
| 4 | SD 用のローダー | 「SD カードはここにある」という情報を足す |
| 5 | Windows Boot Manager | Windows を読み込む |
| 6 | Windows のドライバー | 画面、タッチ、Wi-Fi などを動かす |

## hekate から UEFI へ

Switch で Linux を起動するときと同じ、hekate の L4T 用の仕組みを使います。hekate から見ると、Linux のブートローダーの代わりに、この UEFI が入っている形です。

`bl33.bin` の先頭 4 KB は、hekate から受け取るための小さな入口です。割り込みを止めて、すぐ後ろにある UEFI の本体へ進みます。

## UEFI がすること

UEFI は、[EDK2](https://github.com/tianocore/edk2) という、PC でも使われているオープンソースの UEFI から作っています。元になったのは [imbushuo/NintendoSwitchPkg](https://github.com/imbushuo/NintendoSwitchPkg) です。

Windows は Switch の部品を知りません。そこで、UEFI が先に準備をします。

- **電源とクロック:** 各部品に電気とクロックを送る。CPU は約 1020 MHz にする
- **USB:** USB のコントローラーにファームウェアを読み込ませて、動いたまま Windows に渡す
- **USB-C:** 充電、USB 機器への給電、テレビへの出力を切り替える
- **Wi-Fi:** チップとの接続（PCIe）をつないでおく
- **音:** 音のチップの初期設定をする

準備の間は、画面にロゴを出します。ロゴが出ている間に音量 − を長押しすると、準備の記録を文字で見られます。音量 + を押すと、[設定画面](../uefi-settings.md)が開きます。

### 部品の一覧を渡す（ACPI）

PC の Windows は、**ACPI** という表を見て「この機械には何が、どこに付いているか」を知ります。Switch にはこの表がないので、UEFI の中に自分たちで書いています。

たとえばタッチパネルの項目には、こう書いてあります。

```text
Device (TCH0)
    名前      SWOA0501
    つなぎ先  I2C3 の 0x49 番
    割り込み  GPIO の 185 番
```

Windows は `SWOA0501` という名前を見て、同じ名前の書いてあるドライバー `switchtouch.sys` を読み込みます。`SWOA` は、このプロジェクトで決めた名前です。

表の全体は [Dsdt.asl](https://github.com/hayato41200/Windows-for-Switch/blob/main/AcpiTables/Dsdt/Dsdt.asl) にあります。

## SD カードから起動する

一番の難所の 1 つでした。Windows 11 の標準の SD ドライバーでは、Switch の SD から起動できなかったためです。

そこで、専用のドライバー `nvtsdhc.sys` を使います。Windows 自体が SD に入っているので、ほかのドライバーより早く、起動の最初に読み込みます。

このとき、SD カードを「取り外せないディスク」として見せています。こうすると Windows がページングファイルを置けるので、メモリーが足りないときにも SD を使えます。

SD を読めないと `0xD…` で始まるストップコードを出します。[コードの読み方](https://github.com/hayato41200/Windows-for-Switch-Drivers/blob/main/README-ja.md#ブルースクリーンのストップコード)から、どこで止まったかが分かります。

## 再起動と電源オフ

本体をただリセットすると、元の Switch の起動が始まってしまいます。

そのため、`switchpwrbtn.sys` が、SD にある hekate（`bootloader\update.bin`）をメモリーに置いてから本体をリセットします。これで hekate に戻ります。SwitchCenter で設定しておくと、hekate が自動で Windows の項目を選び、そのまま Windows に戻ります。電源オフは、電源を管理するチップに直接頼みます。

## 次に読む

- [ドライバーの仕組み](./drivers.md)
- [GPU で画面が出るまで](./gpu.md)
