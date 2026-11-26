# ESP32 Eco Tool Suit

ESP32 Eco Tool Suit 是基于 ESP32-S3 的车载电子/ECU 多功能诊断与开发工具。固件提供本地 Web 控制界面，通过浏览器和设备建立 HTTP/WebSocket 连接，可通过 Wi-Fi 完成文件管理、CAN 数据监控、参数标定、报警诊断和程序刷写等工作。

![主页界面](docs/images/home.png)

## 功能特性

- 无线文件管理：浏览、上传、创建和删除设备存储中的文件与目录。
- USB MSC：可将内置 FAT 分区挂载到电脑，直接管理诊断文件。
- 程序刷写：支持加载 SRecord 文件，通过 UDS/ISO-TP 或 ASAP1a CCP 协议刷写 ECU。
- CANopen 快速 SDO：加载格式化 Excel 表，按表格批量读取或写入 CANopen 对象字典参数。
- DBC 信号监控：加载多个 DBC 文件，将实时 CAN 报文解码为可读信号并按消息分组显示。
- 实时报警与历史报警：加载格式化 Excel 报警定义，通过 CAN 报文识别实时报警，并导出历史报警记录。
- CAN 数据记录：实时接收和展示 CAN 帧，可作为浏览器端诊断及数据采集入口。
- 网络配置：支持 SoftAP、Station 或 SoftAP + Station 模式，并可在设置页面配置名称和密码。
- 本地屏幕：LVGL 驱动的 ST7735S 彩色屏幕显示启动日志、Wi-Fi 状态和页面切换信息。
- 断电检测：检测 GPIO 下降沿并进入设备关机流程；GPIO 0 长按可擦除 NVS 配置。

## 运行环境

### 硬件

- 主控：ESP32-S3-N16R8，16 MB Flash，8 MB Octal PSRAM
- CAN 收发器：TJA1050 或兼容收发器
- 显示屏：SPI ST7735S，80 × 160
- 触摸按键：TTP223 × 2，用于屏幕翻页
- 控制按键：GPIO 0，长按约 5 秒擦除 NVS
- 详细物料信息：[docs/BOM.xlsx](docs/BOM.xlsx)

### 固件开发环境

- ESP-IDF：`5.5.6`
- IDE：VS Code + Espressif IDF 扩展 `1.11.2`
- 目标芯片：`ESP32-S3`
- Flash：`16 MB`，以当前 `sdkconfig` 和分区配置为准
- 分区表：[partitions-16MiB.csv](partitions-16MiB.csv)

## 引脚与接口

以固件中的宏定义为准。

| 功能 | GPIO | 说明 |
|---|---:|---|
| CAN TX | 1 | 默认 TWAI 发送引脚，可在 menuconfig 修改 |
| CAN RX | 2 | 默认 TWAI 接收引脚，可在 menuconfig 修改 |
| LCD SCLK | 3 | ST7735S SPI 时钟 |
| LCD MOSI | 4 | ST7735S SPI 数据 |
| LCD RST | 5 | LCD 复位 |
| LCD DC | 6 | LCD 数据/命令选择 |
| LCD CS | 7 | LCD片选 |
| 断电检测 | 14 | 下降沿触发关机流程 |
| 屏幕翻页（上一页） | 42 | 按键松开时切换页面 |
| 屏幕翻页（下一页） | 45 | 按键松开时切换页面 |
| USB MSC 使能 | 46 | 按下时启用 USB MSC，松开时禁用 |
| 状态 LED | 48 | 显示启动、运行和关机状态 |
| NVS 恢复出厂 | 0 | 长按约 5 秒擦除 NVS |
| PSRAM CLK/CS | 30 / 26 | ESP32-S3 8 MB Octal PSRAM |

CAN 收发器需要共地，并根据实际总线拓扑连接或启用终端电阻。连接到车辆前请确认电源、隔离和信号电平。

## 快速开始

### 1. 配置 ESP-IDF

使用 VS Code 打开项目根目录，并选择 ESP-IDF `5.5.6` 环境。

```powershell
idf.py set-target esp32s3
idf.py menuconfig
idf.py build
idf.py -p COMx flash monitor
```

若使用 ESP-IDF VS Code 扩展，也可通过命令面板执行：

- `ESP-IDF: Set Espressif Device Target`
- `ESP-IDF: SDK Configuration editor (menuconfig)`
- `ESP-IDF: Build your project`
- `ESP-IDF: Flash your project`
- `ESP-IDF: Monitor Device`

### 2. 配置 TWAI/CAN

在 `menuconfig` 的 `Eco Tool Suit Configuration > TWAI Configuration` 中修改：

- CAN TX GPIO：默认 GPIO 1
- CAN RX GPIO：默认 GPIO 2
- 重试次数：默认 3；`-1` 表示持续重试
- 接收队列深度：默认 16

运行时刷写、SDO、CAN 监控和 CAN 记录页面可选择不同波特率。

### 3. 启动设备并连接网络

固件启动后默认创建 SoftAP：

- SSID：`Eco-Tool-Suit`
- 密码：空（开放网络）
- IP：`192.168.4.1`

手机或电脑连接该热点后，在浏览器访问：

```text
http://192.168.4.1/
```

也可在 Web 设置页面切换为 Station 或 SoftAP + Station 模式，并配置连接参数。

## Web 功能页面

| 页面 | 路径 | 功能 |
|---|---|---|
| 主页 | `/` | 进入各诊断模块 |
| 文件管理 | `/filemanager/fm_list.html` | 浏览、上传、创建、删除文件和目录 |
| 程序刷写 | `/flash/flash.html` | 配置协议、地址、波特率并刷写 SRecord 文件 |
| 状态/标定 | `/sdo/sdo.html` | CANopen SDO 标定、DBC 报文解码与状态监视 |
| 报警/诊断 | `/alarm/alarm.html` | 实时报警、报警详情和历史报警导出 |
| CAN 记录 | `/canrec/canrec.html` | 实时记录和查看 CAN 总线帧 |
| 设置 | `/settings/settings.html` | 设置 Wi-Fi 模式、热点或网络信息 |

浏览器端使用原生 JavaScript 和 HTTP/WebSocket 与固件通信。WebSocket 握手必须携带由固件项目名生成的 token，相关实现位于 HTTP 服务模块中。

## 存储与文件格式

设备使用内部 Flash 的 `storage` FAT 分区，挂载到：

```text
/disk
```

常见目录与用途：

```text
/disk/
├── System/             # 系统目录
├── flash/              # 建议存放待刷写的 SRecord 文件
├── ccp/                # CCP 刷写文件示例目录
├── uds/                # UDS 刷写文件示例目录
├── dbc/                # DBC 文件目录（可由页面加载）
└── ...                 # 用户创建的诊断文件
```

支持的主要格式：

- 程序刷写：`.s19`、`.s28`、`.s37`、`.s`、`.s1`、`.s2`、`.s3`、`.sx`、`.srec`、`.exo`、`.mot`、`.mxt`
- CANopen/报警配置：`.xlsx`
- DBC 信号定义：`.dbc`
- 记录导出：浏览器端可生成历史报警 `.xlsx` 文件

项目内的 [TestFiles](TestFiles/) 提供了一组用于功能验证的数据样例：

- `TestFiles/ccp/`：CCP 固件和 A2L 数据
- `TestFiles/uds/`：UDS 固件和 A2L 数据
- `TestFiles/dbc/`：DBC 与 Excel 示例
- `TestFiles/excel/`：通讯协议 Excel 示例

## 分区与存储

当前 16 MB 分区配置如下：

| 分区 | 类型 | 大小 | 用途 |
|---|---|---:|---|
| nvs | data/nvs | 24 KB | Wi-Fi 和运行参数等配置 |
| phy_init | data/phy | 4 KB | PHY 初始化数据 |
| factory | app/factory | 2 MB | 主应用固件 |
| coredump | data/coredump | 128 KB | 系统崩溃转储 |
| storage | data/fat | 约 13.3 MB | 文件、网页资源和诊断数据 |

Web 页面资源嵌入固件映像；运行时文件管理器使用同一块 FAT 分区。首次挂载失败时固件可自动格式化存储分区。

## USB MSC 使用

按住或保持 GPIO 46 对应的使能按键，重启或启动设备后会初始化 USB 大容量存储设备。松开按键后不会立即终止 USB 会话，应先在电脑上执行安全弹出，再断开设备或执行页面中的重连操作。

- 挡位/按键模式以硬件接线为准：当前固件通过按键按下状态判断启用
- 启用后可直接读取和修改 FAT 分区文件
- 上传或删除文件后，页面可请求重置 MSC 连接

## 架构说明

```text
浏览器原生 HTML/CSS/JavaScript
        │ HTTP / WebSocket
        ▼
ESP-IDF HTTP Server
        ├── 文件管理与上传
        ├── 设置与 NVS
        ├── 实时日志
        └── CAN/刷写数据分发
        │
        ├── TWAI/CAN
        │     ├── CAN Bridge
        │     ├── CANopen SDO（简单实现或 CANopenNode）
        │     ├── UDS / ISO-TP
        │     └── ASAP1a CCP
        │
        ├── FAT Flash Storage
        ├── LVGL + ST7735S
        └── USB TinyUSB MSC
```

主要目录：

```text
main/                 # 主程序和应用模块
├── app_main.c        # 系统启动、关机和模块初始化
├── http_server/      # HTTP、WebSocket、文件上传下载与 CORS
├── fs/               # FAT Flash 分区挂载和目录操作
├── usb/              # USB 大容量存储回调
├── wifi_ctrl/        # Wi-Fi AP/STA 配置（位于 components）
├── eco_flash/        # CCP 与 UDS 刷写
├── sdoc/             # CANopen SDO 客户端
├── can_bridge/       # CAN 帧桥接与批量转发
├── lvgl_port/        # ST7735S/LVGL 移植
├── ui/               # 本地屏幕界面
├── btn/              # 按键与长按恢复逻辑
└── led/              # 状态 LED 指示

components/           # 自维护和第三方组件
├── canopennode/      # CANopenNode 协议栈
├── can_wrap/         # TWAI CAN 驱动封装
├── ccpc/             # CCP 协议栈
├── udsc/             # UDS 服务实现
├── srecord/          # SRecord/Motorola S-Record 解析
├── esp_isotp/        # ISO-TP 传输层
├── wifi_ctrl/        # Wi-Fi 控制
├── nvs_opt/          # NVS 封装
└── utils/            # 通用工具

WebFiles/             # 浏览器端页面及资源
TestFiles/            # CCP、UDS、DBC 和 Excel 测试数据
xba2l/                # A2L 前端工具相关文件
docs/                 # BOM、截图和说明资料
```


## 启动流程与本地屏幕

上电后，[app_main.c](main/app_main.c) 大致按以下顺序初始化：

1. 创建关机事件队列和任务，并监听 GPIO 14 的下降沿。
2. 初始化状态 LED；启动期间显示约 2 秒的启动闪烁。
3. 初始化 SPI ST7735S、LVGL 与本地页面。
4. 初始化按键、NVS 和 FAT 存储分区。
5. 若存储分区根目录发现无效入口，则尝试重新格式化。
6. 启动 Wi-Fi、HTTP/WebSocket 服务器和 USB MSC（受 GPIO 46 状态控制）。
7. 注册远程日志与 CAN Bridge 回调，进入运行状态。

本地屏幕共有 4 个页面，可使用 GPIO 42 和 GPIO 45 切换：

| 页面 | 内容 |
|---|---|
| Term | 系统启动步骤、初始化状态与运行日志摘要 |
| WiFi | 模式、SSID、密码、连接状态和 IP 地址 |
| QR Code | 显示首页访问二维码 |
| Log File | 显示日志文件状态；当前日志路由到文件功能默认关闭 |

长按 GPIO 0 约 5 秒会擦除 NVS 分区并重启设备。擦除后，Wi-Fi 与刷写、SDO、CAN 参数可能恢复为首次启动或代码默认值。

## HTTP、WebSocket 与参数恢复

固件使用 ESP HTTP Server 提供页面和文件服务。页面资源优先从 FAT 分区中的 `/disk/System/WebFiles` 查找，找不到时回退到固件编译时嵌入的 `WebFiles/` 资源。

主要接口：

| 方法 | 路径 | 功能 |
|---|---|---|
| `GET` | `/` 或任意页面路径 | 下载主页、功能页面、CSS、JavaScript 和文件资源 |
| `GET` | `/settings/*` | 设置页面或修改 Wi-Fi 参数；修改成功后设备等待约 3 秒并重启 |
| `GET` | `/filemanager/list/<路径>` | 列出目录及文件信息 |
| `GET` | `/filemanager/reset_msc` | 重置 USB MSC 状态 |
| `POST` | `/filemanager/create/<路径>` | 创建目录 |
| `POST` | `/filemanager/upload/<路径>` | 上传文件并异步写入 FAT 分区 |
| `POST` | `/filemanager/delete/<路径>` | 删除文件或空目录 |
| `GET` | `/WebSocket/<模块>?token=<项目名>` | 建立刷写、SDO、报警、CAN 记录等模块的 WebSocket 会话 |

连接建立后，各模块会从 NVS 回复最近使用的参数：

- `alarm` / `canrec`：恢复 CAN Bridge 波特率
- `sdo`：恢复 SDO 波特率和节点地址
- `flash`：恢复协议、波特率、请求地址、响应地址和辅助地址

### 刷写 WebSocket JSON

刷写页面向 `/WebSocket/flash` 发送：

```json
{
  "type": "start_flash",
  "file": "/flash/example.mot",
  "params": {
    "proto": "UDS",
    "baud": 500,
    "req_addr": 1937,
    "resp_addr": 1945,
    "func_addr": 2015
  }
}
```

其中：

- `proto` 只支持 `UDS` 或 `CCP`
- `baud` 单位为 kbps
- 地址字段使用十进制 JSON 数字；UDS 中表示请求、响应和功能寻址，CCP 中表示 CRO、DTO 和站地址
- `file` 必须是设备 FAT 分区中的 SRecord 路径

### SDO WebSocket JSON

SDO 页面向 `/WebSocket/sdo` 发送：

```json
{
  "type": "sdo",
  "params": {
    "id": 1,
    "cmd": 1,
    "baud": 500,
    "nodeid": 124,
    "index": 25664,
    "subindex": 2,
    "data": [144, 17, 0, 0]
  }
}
```

`cmd` 使用以下命令值：

| 命令 | 十进制 | 十六进制 | 说明 |
|---|---:|---:|---|
| READ | 0 | `0x00` | 读取对象字典数据 |
| WRITE | 1 | `0x01` | 写入 4 字节对象字典数据 |
| QWRITE | 2 | `0x02` | 快速写入，由 SDO 服务器决定实际写入内容 |
| START | 16 | `0x10` | 启动 SDO 客户端 |
| STOP | 17 | `0x11` | 停止 SDO 客户端 |
| START_CAN_BRG | 32 | `0x20` | 启动 CAN Bridge |
| STOP_CAN_BRG | 33 | `0x21` | 停止 CAN Bridge |

## Web 前端开发与格式化

`WebFiles/` 是浏览器端源文件，无需独立 Web 构建服务器。修改后重新编译固件，ESP-IDF 会把页面嵌入应用映像。

项目提供了 [WebFiles/biome.json](WebFiles/biome.json) 和 Biome 开发依赖。可在该目录执行：

```powershell
cd WebFiles
npm install
npx @biomejs/biome format --write "**/*.{html,css,js,json}"
```

格式化只影响前端源文件；发布固件前仍需执行 `idf.py build`，确保嵌入资源和固件一起更新。

## NVS 与恢复出厂设置

设备配置保存在 NVS 分区：

- `wifimode`、`apssid`、`appasswd`
- `stassid`、`stapasswd`
- `flash_proto`、`flash_baud`、`flash_txid`、`flash_rxid`、`flash_auxid`
- `sdo_baud`、`sdo_nodeid`
- `can_brg_baud`
- `logid`

长按 GPIO 0 约 5 秒时，[nvs_opt.c](components/nvs_opt/nvs_opt.c) 会擦除 NVS 分区并重启设备。擦除后，请重新配置 Wi-Fi 和诊断参数。

## 部署与故障排查

### Wi-Fi 设置未生效

设置页面提交配置后会调用重启；等待约 3 秒后重新连接。若此前使用 Station 模式且路由器不可达，热点模式更适合恢复访问。

当前页面的“热点 + 无线”选项处于禁用状态。固件底层支持读取 `apsta` 模式，但本页面版本未开放选择。

### 浏览器无法打开首页

- 确认设备处于 SoftAP 模式并已连接热点
- 浏览器访问 `http://192.168.4.1/`，不要使用 `https://`
- 检查串口启动日志是否包含 HTTP server 和 Wi-Fi 成功信息
- 通过文件管理重置或重新烧录固件后确认 FAT 分区正常挂载

### CAN 无数据

- 确认收发器供电、共地、TX/RX 连线和节点地址
- 确认总线两端终端电阻配置；错误接入终端电阻会影响原有网络
- 检查页面与 ECU 使用的波特率是否一致
- 确认 CAN RX 实际接收到帧，而不只是发送方向流量

### 刷写失败或超时

- 保持 ECU 与诊断仪供电稳定，禁止低电量或中途断电操作
- 确认诊断地址、响应地址、功能地址及协议选择
- 确认文件在 `/disk` 下且格式受设备端解析器支持
- 对 UDS 等待 ISO-TP 超时；对 CCP 检查站地址及 CRO/DTO 配置

### USB MSC 无法挂载

- 启动时保持 GPIO 46 对应按键为按下状态
- 从主机安全弹出设备后再断开或切换 USB MSC 状态
- 若主机仍占用存储，先关闭诊断页面和文件管理器再弹出

## 已知限制与规划

- CANopen SDO 实现可在简单版本和 CANopenNode 版本之间切换；当前 `sdkconfig` 未启用 `CONFIG_CO_SDO_CLIENT`。
- 日志路由到文件的逻辑目前在启动流程中以开关形式保留，默认未启用。
- 需在实际硬件上验证 CAN 收发器、终端电阻和隔离方案。
- 后续计划：
  - 使用 WASM 调用 Python 的 A2L 解析库，将 A2L 转为浏览器可用的 JSON
  - CCP 增加 VALUE/CURVE/MAP 类型测量与标定

## 安全与使用建议

- ECU 刷写会修改目标设备固件，请在操作前确认车型、控制器、地址、校验和与软件版本。
- 刷写前备份原厂固件及标定数据，确保供电稳定，避免断电或总线中断。
- 不要在未知总线拓扑上直接启用终端电阻或接入 12 V/24 V 电源。
- 不要使用开放 SoftAP 暴露在不可信网络中；如需长期部署，应配置 Wi-Fi 密码。
- 可以通过文件管理页面管理设备存储，但应避免删除系统目录中的运行文件。

## License

请根据项目实际分发需求补充或核对各组件许可证；本项目中集成了 CANopenNode、LVGL、TinyUSB、Biome 等第三方组件，各组件保留其自身许可证。