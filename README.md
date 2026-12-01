# rpi-i2s-audio (DKMS版)

[PaulCreaser/rpi-i2s-audio](https://github.com/PaulCreaser/rpi-i2s-audio) の `my_loader` を DKMS 化したものです。
カーネル更新時（新しいヘッダが入った時点）に自動で再ビルドされます。

ASoC simple-card を platform_data で登録し、Raspberry Pi の I2S を ALSA カード（`snd_rpi_simple_card`）として使えるようにするローダーです。
既定値は Pi Zero 2 W（`3f203000.i2s`）、codec 側が BCLK/LRCLK を出す構成です。

動作確認: Raspberry Pi Zero 2 W / Raspberry Pi OS Bookworm (32bit) / 6.12.115+rpt-rpi-v7

## 前提

```sh
sudo apt install dkms
# カーネルヘッダ（更新に追従させるため、メタパッケージを入れておく）
#   Bookworm以降:  Pi Zero 2 W は OS に合わせて
#                    64bit (uname -m が aarch64) → linux-headers-rpi-v8
#                    32bit (uname -m が armv7l)  → linux-headers-rpi-v7
#   Bullseye以前:  raspberrypi-kernel-headers
```

`/boot/firmware/config.txt`（旧OSは `/boot/config.txt`）に `dtparam=i2s=on` が必要なのは従来どおりです。

## インストール

```sh
git clone https://github.com/cyberomusubi/rpi-i2s-audio-dkms.git
cd rpi-i2s-audio-dkms
sudo ./install.sh              # ヘッダのある全カーネル向けにビルド・インストール
sudo ./install.sh --autoload   # 上記 + 起動時自動ロード (/etc/modules-load.d/)
```

### 手ビルド版からの移行

`install.sh` が DKMS 管理外の `my_loader.ko` を見つけたらパスを表示します。それを削除して `sudo depmod -a` してください。
`/etc/modules` などに `my_loader` を書いていた場合はそのままで動きます（モジュール名は同じです）。

## モジュールパラメータ

| パラメータ | 既定値 | 備考 |
|---|---|---|
| `i2s_dev` | `3f203000.i2s` | Pi Zero 2 W / Pi 2 / Pi 3。Pi Zero W / Pi 1 は `20203000.i2s`、Pi 4 は `fe203000.i2s` |
| `codec` | `snd-soc-dummy` | |
| `codec_dai` | `snd-soc-dummy-dai` | |

実機の名前は `ls /sys/bus/platform/devices | grep i2s` で確認できます。設定例:

```sh
echo "options my_loader codec=xxx codec_dai=yyy" | sudo tee /etc/modprobe.d/rpi-i2s-audio.conf
```

## 確認・削除

```sh
dkms status                               # カーネルごとに installed になっているか
sudo dkms remove rpi-i2s-audio/1.0 --all  # アンインストール
```

## オリジナルからの変更点

- 6.7 で `asoc_simple_card_info` が `simple_util_info` に改名され、6.15 時点では旧名の `SND_SOC_DAIFMT_CBM_CFM` が削除済み。どちらもバージョンで分岐している（オリジナルは 6.7 以降のカーネルではコンパイルできない）
- static な `platform_device` をやめて `platform_device_register_data()` に変更。rmmod/insmod を繰り返しても安全
- 登録に失敗したら init がエラーを返す（オリジナルは常に 0 を返していたので、失敗後の rmmod で落ちる可能性があった）
- I2S/codec 名をモジュールパラメータ化（既定値は Pi Zero 2 W 向け `3f203000.i2s`）
- クロックは codec 側が BCLK/LRCLK を出す設定（旧 `SND_SOC_DAIFMT_CBM_CFM`）。新しいカーネルでは `CBM_CFM` がなくなり `CBP_CFP` に改名されているので、`CBP_CFP` を使い、古いカーネルでは `CBM_CFM` に読み替えている
- `bcm2708-dmaengine` の request_module はそのまま残してある（新しいカーネルには存在しないが、失敗しても影響はない）

## 不要なカーネル向けビルドについて

DKMS はヘッダが入っている全カーネル向けにビルドします。32bit の Raspberry Pi OS では v6 / v7 / v7l のヘッダが一緒に入ることがあるので、使わないものはメタパッケージごと外しておくと、カーネル更新時のビルドが1回で済みます（例: Pi Zero 2 W の 32bit なら `linux-headers-rpi-v7` だけ残す）。

## ライセンス・クレジット

GPL-2.0（オリジナルの `MODULE_LICENSE("GPL v2")` に従う）。`LICENSE` を参照。
オリジナル: [PaulCreaser/rpi-i2s-audio](https://github.com/PaulCreaser/rpi-i2s-audio)（[msperl/spi-config](https://github.com/msperl/spi-config) を参考に作成されたもの）
