# m5_display_ticker_bitflyer
M5Stack Basic/Core2 にBitflyerティッカーを表示する

![スクリーンショット](docs/screenshots/screenshot.png "スクリーンショット1")

![スクリーンショット](docs/screenshots/screenshot2.png "スクリーンショット2")

## 使い方

プロビジョニングアプリ`ESP BLE Provisioning`([Android](https://play.google.com/store/apps/details?id=com.espressif.provble)/[iOS](https://apps.apple.com/in/app/esp-ble-provisioning/id1473590141))をスマートフォンにインストールし、M5Stackに表示されたQRコードをアプリで読み取り、無線LANの設定を行ってください。

無線LANの接続に成功するとティッカー情報が表示されます。

無線LANの設定をやり直したい場合、中央のボタン（Core2の場合は中央〇）を長押ししてください。無線LANの設定がクリアされ再度QRコードが表示されます。

また左右のボタン（Core2の場合は左右の〇）で画面の明るさを調整できます。

## ビルド環境

[arduino-cli](https://arduino.github.io/arduino-cli/0.19/installation/)をインストールする。

```sh
curl -fsSL https://raw.githubusercontent.com/arduino/arduino-cli/master/install.sh | BINDIR=~/local/bin sh
```

初期設定ファイルを作成する。
```sh
arduino-cli config init
Config file written to: ~/.arduino15/arduino-cli.yaml
```

ボードマネージャのURLを追加する。
```
arduino-cli config add board_manager.additional_urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
```

`ESP32`用コアをインストールする。
```sh
arduino-cli core update-index
arduino-cli core install esp32:esp32
arduino-cli core list
ID                       インストール済 Latest Name
esp32:esp32              3.3.8   3.3.8  esp32
```

## ビルドと書き込み

### M5Stack Basic

```sh
arduino-cli compile --profile core
arduino-cli upload -p /dev/ttyS8
```

### M5Stack Core2

```sh
arduino-cli compile --profile core2
arduino-cli upload -p /dev/ttyS9
```
