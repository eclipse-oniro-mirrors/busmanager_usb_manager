# usb_manager API设计与变更约束

新增或修改本模块API前必读。本页是**API层面的模块铁律**；通用编码约束见 [../knowledge/coding-standards.md](../knowledge/coding-standards.md)，不重复。

> 源码基线：`9027258f9214437b8216613106c9030264957609`。
> 本页规则必须从当前代码/构建配置中核实得出；社区通用规范仅在与本仓实际一致时引用。

## 命名与风格

- C++（Inner API）：命名空间 `OHOS::USB`；类PascalCase（UsbSrvClient/USBDevicePipe）；方法PascalCase（GetDevices/ClaimInterface）；成员snake_case带下划线后缀（proxy_/mutex_）；新增对外类放 `interfaces/innerkits/native/include`，实现放 `interfaces/innerkits/native/src` 并登记进 `interfaces/innerkits/BUILD.gn` 的usbsrv_client目标sources。
- CAPI：C接口统一 `OH_UsbManager_` 前缀+动词（`OH_UsbManager_GetUsbDeviceList`）；类型 `OH_UsbManager_` 前缀结构体；错误码 `OH_USBMANAGER_` 前缀枚举值；头文件唯一入口 `interfaces/kits/capi/include/ohusb_manager.h`，每个函数必须带完整doxygen注释（@param/@return/@since，当前基线全量满足）。
- NAPI：JS函数camelCase（getDevices/usbSubmitTransfer）；模块注册名固定 `usbManager`/`serial`/`usb`（nm_modname，usbmanager_middle.cpp:25、serial_middle.cpp:24、usb_middle.cpp:30——改名即断旧应用import）；导出集中登记在 `interfaces/kits/js/napi/src/usb_info.cpp` 与 `serial_info.cpp` 的desc数组。
- Taihe：IDL函数名与d.ts面一致（camelCase）；taihe文件仅放 `frameworks/ets/taihe/usb_manager/idl`；`@gen_promise` 注解控制Promise形态。
- 宏前缀：特性宏统一 `USB_MANAGER_FEATURE_HOST`、`USB_MANAGER_FEATURE_DEVICE`、`USB_MANAGER_FEATURE_PORT`（defines，`interfaces/innerkits/BUILD.gn`），gni开关名统一 `usb_manager_*`（`usbmgr.gni` declare_args）。

## 错误码

- 事实来源与取值段（三套对外体系+一套内部）：
  - C++内部：`utils/native/include/usb_errors.h`，基址 `ErrCodeOffset(SUB_SYS_USB, USB_MODULE_TYPE_SERVICE)`，客户端段UEC_INTERFACE_*与服务段UEC_SERVICE_*两段（间隔USB_OFFSET=100）；权限DB内部另有 `UsbRightErrCode`（负值，不对外返回）。
  - JS设备面：`utils/native/include/usb_napi_errors.h`：公共段201/202/401/801；USB段14400001-14400014（14400001无权限、14400002HDC禁、14400003端口切换、14400004服务、14400005DB、14400006不支持、14400007-14400012传输段、14400013pipe校验、14400014接口忙）；配件段14401001-14401003。
  - JS串口面：`utils/native/include/serial_napi_errors.h`：31400001-31400007（服务/无权限/不存在/被占/未开/超时/IO）+401/201/202。
  - CAPI：`interfaces/kits/capi/include/ohusb_manager.h` 枚举（0、14400001、14400004、14400008、14400009、14400012、14400014——取值与NAPI段对齐但为子集）。
- 新增错误码规则：**只追加不复用**——JS面在对应段末尾追加并同步ERRCODE_MSG_MAP（两处：usb_napi_errors.h与serial_napi_errors.h各持一份映射，勿漏）；C++面在UEC_SERVICE段末尾追加；CAPI面新码须SDK评审（值已发布）。新增内部错误码时同步NAPI映射是强制项（`utils/native/src/usb_napi_errors.cpp` 两模块都编入该源）。

## 权限与安全

- 本模块公共API**无ohos.permission.*声明前置**：设备/串口/配件访问授权走right弹窗体系（RequestRight/RequestSerialRight/RequestAccessoryRight，机制见 [../knowledge/usbmgr-Technology.md](../knowledge/usbmgr-Technology.md) 权限弹窗节）。
- 系统API边界：管控面（Manage*、SetCurrentFunctions、SetPortRole、AddAccessRight、AddSerialRight、授权授予类）仅系统应用——服务端按AccessToken校验，普通应用收到201/202（NAPI）或UEC_SERVICE_PERMISSION_DENIED_SYSAPI族（C++）。新增API须在SDD阶段明确系统/公共归属并同步d.ts标注。
- 敏感信息约束：日志与dump不得输出设备serial number、用户token、授权挑战值（AGENTS.md DFX铁律）；新增API的日志点遵守。

## 兼容性与版本

- **IPC与序列化**：SA方法唯一真源是 `interfaces/innerkits/IUsbServer.idl`——**只允许在对应[macrodef]宏段末尾追加方法，禁止删除/重排/改名**（方法序=生成线序码；两侧生成物必须同源重生成并同版本发布）。`UsbServerTypes.idl` 的UsbInterfaceInfo/UsbDeviceInfo带FROZEN注释（EDM按打包块直读parcel），字段增删改序需与EDM侧协调变更。`services/zidl/include/usb_service_ipc_interface_code.h` 为遗留枚举（无编译引用、与IDL不同步），不作为变更依据，但该文件受CODEOWNERS专人评审，动它前先对齐。A1模型类的Marshalling字段序同样是线序（sequenceable复用），改字段须评估旧客户端兼容。
- **符号边界**：`interfaces/innerkits/usbsrv_client.map` 仅导出 `OHOS::USB` 命名空间符号（local: *）；新增对外符号勿落全局命名空间。NAPI模块符号边界 `interfaces/kits/js/napi/usbmanager.versionscript`。
- **枚举与ID**：SA ID 4201登记在samgr仓system_ability_definition.h（跨仓）；`usb_srv_support.h` 的Function位值与NAPI FunctionType、d.ts枚举值三方同源——改一处必核三处。bundle.json inner_kits头三件（usb_srv_client.h、usb_interface_type.h、iusb_srv.h）是对外头清单，头文件改名=破坏InnerAPI契约。
- **HDI版本化**：消费头/代理版本（usb_idl_headers、libusb_proxy_1.1/1.2、v2_0、libserial_proxy_1.0）升级须与 `sa_profile/4201.json` 的min_hdi_proxy_version一致；pass_through开关切换改变整个交互层（AGENTS.md要求先确认）。
- **Native Development Kit/公共API**：CAPI与d.ts走SDK API评审：新函数标注@since（当前CAPI为26.0.1）；d.ts在跨仓 interface/sdk_c，本仓实现侧（NAPI导出、taihe IDL）变更必须与跨仓d.ts同步评审——三处（NAPI desc、taihe IDL、跨仓d.ts）一次变更内对齐。
- **兼容旧面**：`@ohos.usb` 旧入口依赖usb垫片转发`libusbmanager.z.so`的UsbInit符号（usb_middle.cpp:46）——重命名UsbInit或拆`libusbmanager.z.so`导出面会静默断掉旧应用。

## syscap与产品适配

- syscap声明：`bundle.json` 两项——`SystemCapability.USB.USBManager`与`SystemCapability.USB.USBManager.Serial`；新增公共API须归入既有syscap或走syscap新增流程；serial面API以Serial syscap裁剪（NAPI serial模块独立安装目录module/usbmanager）。
- 适配范围：adapted_system_type仅standard；产品通过build args覆盖 `usbmgr.gni` 特性开关裁剪API面（host/device/port默认true、cli默认false、pass_through默认true）——**开关与IDL [macrodef]必须联动**：IDL方法宏标注的宏名要与BUILD.gn defines一致，产品关掉特性而IDL未裁=编译产物与服务能力错位。
- 特性开关行为验证：开关变更需两种取值各编译一次（AGENTS.md验证要求）。

## DFX要求

- 新增API的错误/耗时路径须有HiSysEvent埋点，事件定义在 `hisysevent.yaml`（bundle.json hisysevent_config声明）——事件定义变更需DFX团队对齐（AGENTS.md约束）。
- 日志：USB_HILOGI/E/D(MODULE_USB_*)，**不得移除或降级既有日志点**（故障归因依赖）；域ID 0xD002A03（idl生成目标log_domainid，`interfaces/innerkits/BUILD.gn`）。
- 耗时路径走HiTrace（hitrace_meter依赖已在各目标声明）；SA支持hidumper（dump_level=1，`sa_profile/4201.json`）。
- api_metrics（`usb_manager_feature_metrics_enable`）按部件存在自动启用，新增NAPI函数同步登记指标。

## 变更检查清单

### 新增API

- [ ] 声明位置符合"命名与风格"（Inner API进innerkits头+BUILD.gn sources；CAPI只进ohusb_manager.h；NAPI进usb_info/serial_info的desc；taihe进idl目录）
- [ ] 错误码已在对应头文件追加且ERRCODE_MSG_MAP两处同步；CAPI错误码过SDK评审
- [ ] 权限（系统/公共）、syscap归属已评估；日志无敏感信息
- [ ] IDL新方法只在宏段末尾追加且[macrodef]宏与BUILD.gn defines一致；两侧生成物同源重生成
- [ ] d.ts（跨仓）/NAPI desc/taihe IDL三处对齐；@since标注
- [ ] 单测/接口测试已新增（目标：`test/native/service_unittest`、`test/native/serial`、`test/native/js_unittest`、`test/fuzztest`）
- [ ] [api-inventory.md](api-inventory.md) 与 [usbmgr-Api.md](usbmgr-Api.md) 已同步新条目

### 修改API

- [ ] 签名/语义/返回值影响域已核对（消费者视图：本仓NAPI/CAPI/Taihe/CLI四下游+bundle.json inner_kits消费方）
- [ ] 兼容性评估完成（IDL线序、sequenceable字段序、versionscript/map符号面、CAPI/d.ts已发布面）
- [ ] 序列化/协议变更两侧（proxy/stub）与EDM冻结布局协调已完成
- [ ] 相关知识条目（本目录+ `docs/knowledge` 对应机制节）已更新到新语义

### 删除/废弃API

- [ ] 消费方已确认（无消费或已迁移）；deprecated标注与替代说明已在d.ts/CAPI头给出
- [ ] IDL方法删除=线序破坏性变更：禁止直接删，走废弃+双版本过渡（宏段保留占位）
- [ ] [api-inventory.md](api-inventory.md) 稳定性边界声明未违反（线序冻结级面不可删）
