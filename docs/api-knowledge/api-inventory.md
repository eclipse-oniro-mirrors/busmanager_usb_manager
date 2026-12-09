# usb_manager API清单

本模块全部对外API面的盘点。共6类API面（Inner API / SA IPC / HDI消费面 / Native Development Kit-CAPI / NAPI-ArkTS与Taihe / CLI与配置声明）、16个API组。

> 源码基线：`9027258f9214437b8216613106c9030264957609`。
> 每组的契约详情见 [API实体知识](usbmgr-Api.md)；本页只回答"有什么、给谁用、多稳定"。

## API分类总览

| API类别 | 覆盖内容（目录/头文件） | 主要消费者 | 稳定性 | 详细条目 |
|---|---|---|---|---|
| Inner API（C++ innerkits） | `interfaces/innerkits/native/include`（22个头文件） | 本仓NAPI/CAPI/Taihe/CLI及系统进程（bundle.json声明inner_kit） | 需跨仓同步（platformsdk InnerAPI） | USB服务客户端 等8组 |
| SA IPC接口（IDL） | `interfaces/innerkits` 4个IDL + `sa_profile` | 跨进程调用方（idl工具生成Proxy/Stub） | 线序冻结（IDL方法序即契约） | SA IPC契约（IUsbServer） |
| HDI接口（消费侧） | 对 drivers_interface_usb 组件 v1_0/v1_1/v1_2/v2_0 与 serial v1_0 的依赖 | usb_service进程↔HDI驱动 | HDI版本化（定义在跨仓，本组只登记） | HDI消费面 |
| Native Development Kit / CAPI | `interfaces/kits/capi/include/ohusb_manager.h` | 三方/系统应用（Native Development Kit） | API评审冻结 | CAPI（ohusb_manager） |
| NAPI / ArkTS / Taihe | `interfaces/kits/js/napi` 三模块 + `frameworks/ets/taihe/usb_manager` | 应用（`@ohos.usbManager`系列） | API评审冻结（d.ts本体在跨仓） | NAPI三模块（usbManager）、Taihe（ANI）面 |
| CLI / 工具 | `tools/ohos-usbManager` | 开发者/调试（默认不编入） | 视工具定（版本随仓演进） | CLI查询工具（ohos-usbManager） |
| 配置声明格式 | `etc/param`、`usbmgr.gni`、`sa_profile`、`bundle.json` | 配置编写者/构建系统/SA部署 | 视格式定 | 配置与特性声明 |

## 各API面明细

### 1. Inner API（C++ innerkits）

目标库：usbsrv_client（产物 libusbsrv_client.z.so，`interfaces/innerkits/BUILD.gn`，innerapi_tags 为 platformsdk，符号导出边界 `interfaces/innerkits/usbsrv_client.map` 仅导出 OHOS::USB 命名空间符号）。

| 头文件 | 库（BUILD.gn目标） | 接口组/类 | 用途一句话 | 条目 |
|---|---|---|---|---|
| `interfaces/innerkits/native/include/usb_srv_client.h` | usbsrv_client | UsbSrvClient | SA 4201客户端单一入口，约80个公开方法覆盖host/device/port/serial/accessory | USB服务客户端（UsbSrvClient） |
| `interfaces/innerkits/native/include/usb_device.h` | usbsrv_client | UsbDevice | 设备Parcelable模型（含cJSON构造与Parcel线序） | 设备与配置数据模型 |
| `interfaces/innerkits/native/include/usb_config.h` | usbsrv_client | USBConfig | 配置模型（设备模型的组成部分） | 设备与配置数据模型 |
| `interfaces/innerkits/native/include/usb_interface.h` | usbsrv_client | UsbInterface | 接口模型（设备模型的组成部分） | 设备与配置数据模型 |
| `interfaces/innerkits/native/include/usb_endpoint.h` | usbsrv_client | USBEndpoint | 端点模型（地址/方向/类型位运算） | 设备与配置数据模型 |
| `interfaces/innerkits/native/include/usb_device_pipe.h` | usbsrv_client | USBDevicePipe | 打开设备后的通信管道对象（claim/bulk/control转发） | 管道与传输对象（USBDevicePipe） |
| `interfaces/innerkits/native/include/usb_request.h` | usbsrv_client | UsbRequest | request式异步传输对象（Initialize/Queue/Free/Abort） | 管道与传输对象（USBDevicePipe） |
| `interfaces/innerkits/native/include/usb_bulk_trans_data.h` | usbsrv_client | UsbBulkTransData | bulk传输IPC载荷（长度+buffer线序） | 管道与传输对象（USBDevicePipe） |
| `interfaces/innerkits/native/include/usb_interface_type.h` | usbsrv_client | UsbDeviceType/InterfaceType/UsbDeviceId | 设备类型枚举（g_typeMap/d_typeMap类码映射）与管控策略参数 | 设备类型与管控参数（usb_interface_type） |
| `interfaces/innerkits/native/include/usb_port.h` | usbsrv_client | UsbPort/UsbPortStatus | 端口及角色状态模型 | 端口模型与功能常量（UsbPort/UsbSrvSupport） |
| `interfaces/innerkits/native/include/usb_srv_support.h` | usbsrv_client | UsbSrvSupport | gadget功能位图（FUNCTION_*）、端口角色/模式枚举、功能名字符串常量 | 端口模型与功能常量（UsbPort/UsbSrvSupport） |
| `interfaces/innerkits/native/include/usb_accessory.h` | usbsrv_client | USBAccessory | AOA配件模型（manufacturer/product/description/version/serialNumber） | 配件模型（USBAccessory） |
| `interfaces/innerkits/native/include/usb_serial_type.h` | usbsrv_client | UsbSerialPort/UsbSerialAttr | 串口端口标识与线属性（波特率/停止位/校验/数据位） | 串口数据类型（usb_serial_type） |
| `interfaces/innerkits/native/include/usbd_bulk_callback.h` | usbsrv_client | UsbdBulkCallBack | 客户端侧bulk异步回调IPC基类（仅HOST特性编译） | 客户端IPC回调基类 |
| `interfaces/innerkits/native/include/usbd_callback_stub.h` | usbsrv_client | UsbdStubCallBack | 客户端侧transfer异步回调IPC基类（v1_2等时包回调） | 客户端IPC回调基类 |
| `interfaces/innerkits/native/include/claim_exclusive_callback.h` | usbsrv_client | ClaimExclusiveCallback | 独占claim冲突回调（onConflict）客户端实现基类 | 客户端IPC回调基类 |

### 2. SA IPC接口（IDL）

`interfaces/innerkits/BUILD.gn` 的 idl_gen_interface（usb_server_interface）从以下IDL生成 Proxy/Stub/类型与回调骨架（生成物位于构建输出目录，不入手工编辑）；服务端侧另由 usb_server_stub 目标编入 `services`。

| IDL/文件 | 生成物归属 | 接口/结构 | 用途一句话 | 条目 |
|---|---|---|---|---|
| `interfaces/innerkits/IUsbServer.idl` | usbsrv_client（proxy+types+callback_stub）/ usb_server_stub（stub+types+callback_proxy） | OHOS.USB.IUsbServer | SA 4201全量方法契约：74个方法，按 [macrodef USB_MANAGER_FEATURE_HOST/DEVICE/PORT] 特性宏分组（host 49、device 11、port 3、serial 11） | SA IPC契约（IUsbServer） |
| `interfaces/innerkits/UsbServerTypes.idl` | 同上（types） | UsbCtlSetUp/UsbTransInfo/UsbDeviceTypeInfo/UsbDeviceIdInfo/UsbInterfaceInfo/UsbDeviceInfo | IPC数据结构；UsbInterfaceInfo与UsbDeviceInfo为EDM跨端冻结布局 | SA IPC契约（IUsbServer） |
| `interfaces/innerkits/IUsbConnectionCallback.idl` | 同上（callback） | OHOS.USB.IUsbConnectionCallback | 设备连接/断开双向通知（oneway OnDeviceConnected/OnDeviceDisconnected） | SA IPC契约（IUsbServer） |
| `interfaces/innerkits/IClaimExclusiveCallback.idl` | 同上（callback） | OHOS.USB.IClaimExclusiveCallback | 独占claim冲突通知（oneway onConflict） | SA IPC契约（IUsbServer） |
| `services/zidl/include/usb_service_ipc_interface_code.h` | 无编译引用（遗留参考枚举） | UsbInterfaceCode（0-67，68项） | 历史IPC码枚举副本；与当前IDL方法集不同步（IDL独有8个方法、枚举独有USB_FUN_GET_DEVICE），仅被CODEOWNERS评审规则与fuzz测试本地副本引用，非线序真源 | SA IPC契约（IUsbServer） |
| `sa_profile/4201.json` | samgr部署（sa_profile目标） | SA 4201配置 | usb_service进程按需加载/自动重启声明 | 配置与特性声明 |

### 3. HDI接口（消费侧登记）

本仓不定义HDI接口（定义在跨仓 drivers/interface/usb，按分类学不展开跨仓内容），以下仅登记本仓消费方式：

| 依赖（BUILD.gn声明） | 版本 | 本仓消费点 | 条目 |
|---|---|---|---|
| drivers_interface_usb:usb_idl_headers / usb_idl_headers_1.1 / usb_idl_headers_1.2 | v1_0/v1_1/v1_2 | UsbCtrlTransfer、USBTransferInfo等HDI类型直接出现在inner API签名；服务端v1_1/v1_2代理交互 | HDI消费面 |
| drivers_interface_usb:libusb_proxy_1.1 / libusb_proxy_1.2 | v1_1/v1_2 | usb_server_stub（HAL模式）经代理调用usbd | HDI消费面 |
| drivers_interface_usb:usb_idl_headers_1.2（v2_0头）+ v2_0/iusb_host_interface.h | v2_0 | usb_service.h直通模式（USB_MANAGER_PASS_THROUGH）消费 | HDI消费面 |
| drivers_interface_usb:libserial_proxy_1.0 + serial/v1_0/serial_types.h | serial v1_0 | serial NAPI与usbsrv_client直连seriald | HDI消费面 |

### 4. Native Development Kit / CAPI

| d.ts / 头文件 | Kit归属 | syscap | 开放级别 | 条目 |
|---|---|---|---|---|
| `interfaces/kits/capi/include/ohusb_manager.h` | BasicServicesKit（安装于Native Development Kit目录，libohusb_manager.so） | SystemCapability.USB.USBManager | 公共API（Native Development Kit，@since 26.0.1）：7个函数+6个结构体+2枚举 | CAPI（ohusb_manager） |

### 5. NAPI / ArkTS / Taihe

d.ts本体在跨仓 interface/sdk_c（`@ohos.usb.d.ts`、`@ohos.usbManager.d.ts`、`@ohos.usbManager.serial.d.ts`），本仓只登记kit归属与实现侧：

| 实现侧 | 模块名/产物 | 导出面 | 开放级别 | 条目 |
|---|---|---|---|---|
| `interfaces/kits/js/napi/src/usbmanager_middle.cpp` + usb_info.cpp | `usbManager`（`libusbmanager.z.so`，安装module目录，版本脚本 `interfaces/kits/js/napi/usbmanager.versionscript`） | 48个函数（getDevices/connectDevice/hasRight/requestRight/bulkTransfer/usbSubmitTransfer/串口外的设备侧与管控面）+ 10组枚举 | 公共API+系统API混合（管控类为系统API） | NAPI三模块（usbManager） |
| `interfaces/kits/js/napi/src/serial_middle.cpp` + serial_info.cpp | serial（安装module/usbmanager目录） | 13个函数（getPortList/open/close/read/readSync/write/writeSync/getAttribute/setAttribute/hasSerialRight/requestSerialRight/addSerialRight/cancelSerialRight） | 公共API+系统API（addSerialRight为系统API） | NAPI三模块（usbManager） |
| `interfaces/kits/js/napi/src/usb_middle.cpp` | usb（垫片so） | 无自有实现：dlopen `libusbmanager.z.so` 转发 UsbInit 注册函数，承载旧 @ohos.usb 入口 | 公共API（兼容面） | NAPI三模块（usb兼容垫片） |
| `frameworks/ets/taihe/usb_manager/idl/ohos.usbManager.taihe` 与 `frameworks/ets/taihe/usb_manager/idl/ohos.usbManager.serial.taihe` | usb_manager_taihe_native.z（shlib_type ani）+ /system/framework/usb_manager_abc.abc、usbmanager_serial_abc.abc | `@ohos.usbManager` 与 `@ohos.usbManager.serial` 的ArkTS原生（ANI）实现 | 与对应d.ts同面（API评审冻结） | Taihe（ANI）面 |

### 6. CLI / 工具

| 工具 | 入口 | 子命令/用法 | 说明 | 条目 |
|---|---|---|---|---|
| `ohos-usbManager` | `tools/ohos-usbManager/src/usb_cli.cpp`（安装 /system/bin/cli_tool/executable） | get-device-list / get-accessory-list / get-serial-list（均支持 --help/--version） | 只读查询工具，内部直接调UsbSrvClient；由 `usb_manager_feature_support_cli` 特性开关控制（默认false） | CLI查询工具（ohos-usbManager） |

### 7. 配置声明格式

| 格式 | 典型文件位置 | 声明对象 | 解析方 | 条目 |
|---|---|---|---|---|
| 系统参数（para） | `etc/param/usb_service.para` | persist.usb.setting.gadget_conn_prompt（ gadget连接提示弹窗开关，默认true） | usb_service（system parameter读取） | 配置与特性声明 |
| 系统参数DAC | `etc/param/usb_service.para.dac` | persist.usb.setting. / usb.setting. 属主 usb:usb:660 | init参数权限 | 配置与特性声明 |
| SA profile（JSON） | `sa_profile/4201.json` | SA 4201（进程usb_service、libusbservice.z.so、按需加载、自动重启、min_hdi_proxy_version） | samgr/safwk | 配置与特性声明 |
| 特性开关（gni declare_args） | `usbmgr.gni` | usb_manager_feature_host/device/port/pass_through/support_cli等11项（含测试专用开关） | GN构建系统（条件编译入口） | 配置与特性声明 |
| 部件声明（bundle.json） | `bundle.json` | syscap两项、features六项、inner_kits（usbsrv_client头文件三件）、fwk_group/service_group目标清单 | 构建系统/部件管理 | 配置与特性声明 |

## 消费者视图

| API面 | 已知主要消费方 | 跨仓同步点（如有） |
|---|---|---|
| Inner API（usbsrv_client） | 本仓NAPI三模块、CAPI（interfaces/kits/capi/BUILD.gn依赖usbsrv_client）、Taihe impl、CLI；跨仓系统消费者按bundle.json inner_kits声明引入（具体清单以各自仓依赖为准，本仓不可核实） | 头文件三件（usb_srv_client.h、usb_interface_type.h、iusb_srv.h）为bundle.json声明头；符号边界以 usbsrv_client.map 为准 |
| SA IPC（IDL） | 同仓两端：usbsrv_client内嵌proxy（客户端）、usb_server_stub编入usbservice（服务端）；外部若直连SA 4201需自行处理线序 | IDL方法序即线序契约，两侧生成物必须同源重生成；SA ID 4201定义在samgr仓 system_ability_definition.h |
| CAPI / NAPI / Taihe | 三方与系统应用 | d.ts在 interface/sdk_c 跨仓，API变更需SDK评审同步；CAPI头 @since 26.0.1 |
| HDI消费面 | usb_service进程（HAL/直通两模式）与usbsrv_client（serial代理） | HDI IDL在 drivers/interface/usb 跨仓；sa_profile的 min_hdi_proxy_version 约束最低代理版本 |

## 稳定性与变更边界

- **自由演进（仓内）**：客户端IPC回调基类（usbd_bulk_callback.h等）与death monitor等基础设施头文件，仅服务本仓与InnerAPI消费者编译期，无独立线序承诺；CLI子命令随版本演进（工具版本1.0.0）。
- **需跨仓同步**：IUsbServer.idl方法增删/重排会改变生成线序码——客户端库与服务端so必须同源重生成并同版本发布；UsbInterfaceInfo/UsbDeviceInfo为EDM冻结布局（IDL内注释明示协调变更）；SA ID 4201与samgr仓对齐；d.ts与 interface/sdk_c 对齐。
- **评审冻结/版本化**：CAPI（ohusb_manager.h，@since 26.0.1，错误码14400001段已发布）；NAPI函数面与枚举面（d.ts评审）；HDI消费版本（v1_0/v1_1/v1_2/v2_0、serial v1_0）随驱动仓版本化。
- **遗留声明差异**：`services/zidl/include/usb_service_ipc_interface_code.h` 枚举与当前IDL不同步且无编译引用；AGENTS.md将IDL位置描述为 services/zidl/，实际IDL位于 interfaces/innerkits/（以源码为准）。

## 覆盖率豁免说明

以下目录/文件经评估不入API组清单，理由：

| 对象 | 豁免理由 |
|---|---|
| `frameworks/dialog`（dialog_hap目标） | USB授权/功能选择弹窗的UIExtensionAbility实现，由服务内部拉起，无对外调用契约；机制归 [../knowledge/usbmgr-Technology.md](../knowledge/usbmgr-Technology.md) 权限弹窗节 |
| `hisysevent.yaml` | DFX事件定义（bundle.json hisysevent_config声明），事件名是观测契约而非调用API，变更需DFX团队对齐 |
| `test` 与 `utils` | 测试与内部支撑代码；错误码定义头（`utils/native/include/usb_errors.h`、`utils/native/include/usb_napi_errors.h`、`utils/native/include/serial_napi_errors.h`）作为API契约事实来源在 [api-conventions.md](api-conventions.md) 错误码节收录 |
| `services/native` | SA服务端实现（消费者视角归"SA IPC契约（IUsbServer）"条目的实现入口） |
| `figures`、`UsbManagerParamExJsTest` | 图片资源与测试存档，非API面 |
