项目说明
## 项目信息
**esp32_EcoToolSuit**
- 基于乐鑫`esp32s3`和`浏览器`的`多功能诊断仪`。
- 原生`HTML`页面，通过`WiFi`使用`HTTP/WebSocket`协议与`esp32`交互。
- 支持`无线文件管理器`与`USB MSC`。
- 支持通过`CAN`总线与车辆`ECU`连接。
- 支持加载`SRecord`文件使用`CCP/UDS`协议进行程序刷写。
- 支持加载格式化的`Excel`文件进行`CANopen`快速`SDO`参数标定。
- 支持加载格式化的`Excel`文件进行实时报警显示与历史报警记录。
- 支持加载`DBC`文件进行报文信号状态监视。
- 支持`CAN`总线数据记录。

  ![home](docs/images/home.png)

---

## 开发环境
**SoC**
- ESP32-S3-N16R8

**IDE**
- [VS Code](https://code.visualstudio.com/Download)
  - `ESP-IDF`扩展插件(版本`1.11.2`)
- [ESP-IDF 5.5.6](https://dl.espressif.cn/dl/esp-idf/)

---

## 硬件信息
- CAN收发器
  - `TJA1050`

- 显示屏
  - `SPI`接口，0.96寸，`80*160`分辨率，`ST7735S`驱动，用于显示开机日志、扫码访问主页等

- 开关与按键
  - `TTP223`触摸按键 * 2，用于显示屏翻页
  - 4位拨码开关 * 1，用于使能终端电阻、开启USB MSC

- 其它，见[BOM](docs/BOM.xlsx)

---

## TODO
- 更详细的`README`
- 通过`WASM`利用`Python`的`A2L`解析库解析`A2L`文件，转为`JSON`格式供`JS`脚本使用
- 实现`CCP`协议的测量与标定，支持`VALUE\CURVE\MAP`类型的标定

结束