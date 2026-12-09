# usb_manager API实体知识

按API组组织，每组一张五维表：**接口定义、语义与场景、规格与约束、知识关联、代码与符号**。路径相对仓根；涉及的运行机制细节见 [../knowledge/](../knowledge/)（术语表、技术机制），本页聚焦"对外契约"。文件前缀沿用本仓knowledge体系的 `usbmgr-` 前缀。

> 源码基线：`9027258f9214437b8216613106c9030264957609`。
> API分组与总览见 [api-inventory.md](api-inventory.md)；只摘录本模块**对外承诺**的方法，内部辅助函数不入本页。

## USB服务客户端（UsbSrvClient）

### 接口定义

| 子维度 | 内容 |
|---|---|
| 头文件与目标库 | `interfaces/innerkits/native/include/usb_srv_client.h`（libusbsrv_client.z.so，目标usbsrv_client） |
| 关键方法 | 约80个公开方法（usb_srv_client.h:53-144）。设备面：`OpenDevice`/`OpenDeviceWithMonitor`/`Close`/`CloseEx`/`ResetDevice`/`GetDevices`/`GetAllDevices`/`GetRawDescriptors`/`GetFileDescriptor`/`GetDeviceSpeed`；接口面：`ClaimInterface`/`ClaimInterfaceExclusive`/`ReleaseInterface`/`SetInterface`/`SetConfiguration`/`UsbAttachKernelDriver`/`UsbDetachKernelDriver`/`ClearHalt`/`GetInterfaceActiveStatus`；传输面：`BulkTransfer`/`ControlTransfer`/`UsbControlTransfer`/`RequestInitialize`/`RequestQueue`/`PipeRequestWait`/`RequestAbort`/`RequestFree`/`UsbSubmitTransfer`/`UsbCancelTransfer`/`RegBulkCallback`/`BulkRead`/`BulkWrite`/`BulkCancel`；权限面：`HasRight`/`HasRightEx`/`RequestRight`/`RemoveRight`/`AddAccessRight`/`UsbDeviceAuthorize`/`UsbInterfaceAuthorize`/`RegDeviceControlCallback`/`UnRegDeviceControlCallback`；管控面：`ManageGlobalInterface`/`ManageDevice`/`ManageDevicePolicy`/`ManageInterfaceType`/`ManageUsbType`；gadget面：`GetCurrentFunctions`/`SetCurrentFunctions`/`UsbFunctionsFromString`/`UsbFunctionsToString`；端口面：`GetPorts`/`GetSupportedModes`/`SetPortRole`；监听面：`RegisterConnectionListener`/`UnRegisterConnectionListener`；配件面：`GetAccessoryList`/`OpenAccessory`/`CloseAccessory`/`AddAccessoryRight`/`HasAccessoryRight`/`RequestAccessoryRight`/`CancelAccessoryRight`；串口面：`SerialGetPortList`/`SerialOpen`/`SerialClose`/`SerialRead`/`SerialWrite`/`SerialGetAttribute`/`SerialSetAttribute`/`HasSerialRight`/`RequestSerialRight`/`AddSerialRight`/`CancelSerialRight`；另有内联 `GetVersion`（返回SEVVERSION="001.001.025"） |
| 数据类型 | 入出参为 `UsbDevice`/`USBDevicePipe`/`UsbInterface`/`USBEndpoint`/`USBConfig`/`UsbPort`/`USBAccessory`/`UsbSerialPort`/`UsbSerialAttr` 等模型对象；传输控制块用HDI类型 `UsbCtrlTransfer`（v1_0）与 `UsbCtrlTransferParams`（v1_2）；`TransferCallbackInfo`（status/actualLength）与 `TransferCallback` 回调类型定义于 `interfaces/innerkits/native/include/iusb_srv.h` |
| 获取方式 | 单例：`UsbSrvClient::GetInstance()`；内部第一次调用时 `Connect()` 按需 `LoadSystemAbility`（usb_srv_client.cpp:84，SA 4201），并注册死亡通知自动重连（ResetProxy） |

### 语义与场景

| 子维度 | 内容 |
|---|---|
| 接口语义 | 系统内部消费者访问USB服务的唯一C++门面：所有方法先 Connect 取proxy再转发IPC；**返回值是同步执行结果**（非受理码），但 `RequestRight` 返回仅代表授权流程结束（弹窗被拒时返回错误码，权限是否落库以 `HasRight` 复查为准）；`OpenDevice` 只做打开，不含权限申请（权限校验在服务端，见 [../knowledge/usbmgr-Technology.md](../knowledge/usbmgr-Technology.md) 权限弹窗节） |
| 典型调用流程 | GetInstance → Connect（隐式，第一次调用自动加载SA）→ shared_lock读proxy_ → 转发IPC → 同步返回；服务端死亡时 UsbSrvDeathRecipient 置空proxy，下次调用自动重连 |
| 前置条件 | 宏条件：设备/传输/权限/管控/监听方法需编译期 USB_MANAGER_FEATURE_HOST；gadget面需 USB_MANAGER_FEATURE_DEVICE；端口面需 USB_MANAGER_FEATURE_PORT（`interfaces/innerkits/BUILD.gn` defines）；串口面无条件编译（始终编入） |
| 后置状态 | `RequestRight` 成功即权限记录入库（临时或永久，见 [../knowledge/usbmgr-Entity.md](../knowledge/usbmgr-Entity.md) 权限记录节）；`OpenDevice` 成功在服务端建立deviceConnectionMap_连接关系（death monitor绑定）；`ClaimInterface` 成功占用服务端claim状态表 |

### 规格与约束

| 子维度 | 内容 |
|---|---|
| 权限与授权 | 本客户端不做本地权限判断（除系统服务侧IPC token校验，见A2组）；管控面方法（Manage*系列）服务端校验系统API调用身份；串口 addSerialRight 类似 |
| 错误码 | `utils/native/include/usb_errors.h` 的 `UsbErrCode`：客户端段 UEC_INTERFACE_*（无内存/无效值/无初始化/死对象/IPC收发parcel失败/取SA失败等）；服务段 UEC_SERVICE_*（含EDM、accessory、serial细分段）；0=UEC_OK成功；另有 `UsbRightErrCode`（权限DB内部负值码，不对外直接返回） |
| 线程与并发 | 线程安全：proxy_读写以 `std::shared_mutex`（mutex_）保护，读共享锁；回调（TransferCallback/onConflict）在服务端IPC线程触发，消费方需自行切线程 |
| 容量与配额 | 传输限额由服务端执行：memSize 须大于0且小于 MEMSIZE_MAX（512MB，`services/native/src/usb_service.cpp:78`）；串口读≤64KB、写≤200KB（usb_service.cpp:72-73）；bulk超时0=无限等待（生产代码禁用） |
| 稳定性等级 | InnerAPI（platformsdk标签）；方法增删影响头文件三件（bundle.json声明），详见 [api-conventions.md](api-conventions.md) |

### 知识关联

| 子维度 | 内容 |
|---|---|
| 上游依赖 | IPC框架（ipc_core）、samgr（LoadSystemAbility）；HDI类型 v1_0/v1_1/v1_2/v1_2头（drivers_interface_usb） |
| 下游影响 | NAPI三模块、CAPI、Taihe、CLI全部经此客户端访问SA 4201 |
| 平级关联 | USBDevicePipe（管道方法的面向对象包装，转发到本客户端同名方法）；区别见"管道与传输对象"组 |

### 代码与符号

| 子维度 | 内容 |
|---|---|
| 接口定义 | `interfaces/innerkits/native/include/usb_srv_client.h`、`interfaces/innerkits/native/include/iusb_srv.h` |
| 实现入口 | `interfaces/innerkits/native/src/usb_srv_client.cpp`（OpenDevice:133/849双分支按HOST宏、RequestRight:207/892、Connect:84 LoadSystemAbility） |
| IPC接口码/协议 | `interfaces/innerkits/IUsbServer.idl`（idl生成proxy，见A2组） |
| 测试参考 | `test/native/service_unittest/src/usb_core_test.cpp`、`test/native/service_unittest/src/usb_service_host_test.cpp`（标准用法范例）；CAPI侧用法佐证 `test/native/service_unittest/src/ohusb_manager_capi_device_test.cpp` |

## 设备与配置数据模型（UsbDevice族）

### 接口定义

| 子维度 | 内容 |
|---|---|
| 头文件与目标库 | `interfaces/innerkits/native/include/usb_device.h`、`interfaces/innerkits/native/include/usb_config.h`、`interfaces/innerkits/native/include/usb_interface.h`、`interfaces/innerkits/native/include/usb_endpoint.h`（libusbsrv_client.z.so） |
| 关键方法 | Parcelable值对象，以getter/setter为主：UsbDevice（`GetBusNum`/`GetDevAddr`/`GetVendorId`/`GetProductId`/`GetConfigs`/`GetConfig(index, config)`/`GetAuthorizeStatus`等，GetConfig越界返回ERR_INVALID_VALUE）；USBEndpoint（`GetNumber`/`GetDirection`/`GetType`位运算派生）；均有 `Marshalling`/`Unmarshalling` 与 `ToString`；UsbDevice另有cJSON构造/ `getJsonString`（CLI/NAPI序列化复用） |
| 数据类型 | UsbDevice字段：busNum/devAddr（uint8）、vendorId/productId/baseClass/subClass/protocol（int32）、name/manufacturerName/productName/version/serial（string）、configs数组（上限 `USB_CONFIG_MAX_NUM`=128）；`AuthorizeStatus` 枚举（DISABLED=0/ENABLED=1/NEW_ARRIVED=2，默认ENABLED）；USBEndpoint字段：address/attributes（uint32）、interval/maxPacketSize（int32）、interfaceId（uint8）；端点常量与位掩码在 `utils/native/include/usb_common.h`（`USB_ENDPOINT_XFER_CONTROL`=0/`USB_ENDPOINT_XFER_ISOC`=1/`USB_ENDPOINT_XFER_BULK`=2/`USB_ENDPOINT_XFER_INT`=3、XFERTYPE/NUMBER/DIR掩码） |
| 获取方式 | 由 `UsbSrvClient::GetDevices`/`GetAllDevices` 返回，或从cJSON（device.json）构造；不可自行new参与IPC语义（服务端以busNum+devAddr定位） |

### 语义与场景

| 子维度 | 内容 |
|---|---|
| 接口语义 | 设备/配置/接口/端点四层描述符的进程间载体：GetDevices返回的UsbDevice即应用侧可见的设备快照；`USB_CONFIG_MAX_NUM` 截断防御性上限 |
| 典型调用流程 | GetDevices取得列表 → 遍历GetConfigs/GetInterfaces/GetEndpoints选目标 → busNum+devAddr+interfaceId+endpoint参与后续claim/transfer |
| 前置条件 | 无（值对象）；Marshal顺序即线序（busNum→devAddr→ids→class→iXXX→bcd→字符串→configs） |
| 后置状态 | 无副作用；注意 Unmarshalling 对config解析失败项跳过（continue）而非整体失败 |

### 规格与约束

| 子维度 | 内容 |
|---|---|
| 权限与授权 | 无 |
| 错误码 | GetConfig越界返回ERR_INVALID_VALUE（utils层值）；模型本身不产生IPC错误码 |
| 线程与并发 | 值对象无锁；跨线程传递需自行同步 |
| 容量与配额 | configs序列化上限128（`USB_CONFIG_MAX_NUM`） |
| 稳定性等级 | InnerAPI；**Marshalling字段序是IDL sequenceable线序**，字段增删须评估旧版本parcel兼容 |

### 知识关联

| 子维度 | 内容 |
|---|---|
| 上游依赖 | Parcel（ipc）、cJSON |
| 下游影响 | NAPI对象序列化（usb_info.cpp）、CLI JSON输出（usb_cli_serialization.cpp）、EDM读取UsbDeviceInfo（A2组冻结布局） |
| 平级关联 | UsbDeviceInfo（IDL侧扁平结构，供EDM按打包块读取，字段序冻结）——两者数据相近但消费协议不同，勿混用 |

### 代码与符号

| 子维度 | 内容 |
|---|---|
| 接口定义 | `interfaces/innerkits/native/include/usb_device.h`（USB_CONFIG_MAX_NUM:32、AuthorizeStatus:34、Marshalling:59） |
| 实现入口 | 头文件内联实现（Marshalling/Unmarshalling/getJsonString） |
| IPC接口码/协议 | sequenceable声明见 `interfaces/innerkits/IUsbServer.idl`（UsbDevice..OHOS.USB.UsbDevice等） |
| 测试参考 | `test/native/service_unittest/src/usb_device_model_test.cpp`、`test/native/service_unittest/src/usb_model_parcel_test.cpp`（Parcel线序用例） |

## 管道与传输对象（USBDevicePipe）

### 接口定义

| 子维度 | 内容 |
|---|---|
| 头文件与目标库 | `interfaces/innerkits/native/include/usb_device_pipe.h`、`interfaces/innerkits/native/include/usb_request.h`、`interfaces/innerkits/native/include/usb_bulk_trans_data.h`（libusbsrv_client.z.so） |
| 关键方法 | USBDevicePipe：`ClaimInterface`/`ReleaseInterface`/`BulkTransfer`/`ControlTransfer`/`UsbControlTransfer`/`SetConfiguration`/`SetInterface`/`UsbSubmitTransfer`/`UsbCancelTransfer`/`Close`（全部转发UsbSrvClient同名方法）；UsbRequest：`Initialize(pipe, endpoint)`/`Queue()`/`Free()`/`Abort()`（+SetClientData/SetReqData载荷）；UsbBulkTransData：data_向量+Marshalling（长度+buffer） |
| 数据类型 | pipe定位对 busNum_/devAddr_（uint8，默认UINT8_MAX即无效）；UsbRequest持有pipe_+endpoint_+clientData_+reqData_ |
| 获取方式 | `UsbSrvClient::OpenDevice`/`OpenDeviceWithMonitor` 成功后填充出参 pipe（SetBusNum/SetDevAddr） |

### 语义与场景

| 子维度 | 内容 |
|---|---|
| 接口语义 | 打开设备的面向对象句柄：pipe是busNum+devAddr的薄包装（不含内核fd，fd经 `UsbSrvClient::GetFileDescriptor` 另取）；UsbRequest是request式异步传输的客户端状态载体；UsbBulkTransData是bulk IPC载荷线序对象（length前缀+rawbuffer，Unmarshalling用ReadUnpadBuffer） |
| 典型调用流程 | OpenDevice填充pipe → ClaimInterface → BulkTransfer（endpoint+buffer+timeout）→ Close；或 UsbRequest：Initialize → SetClientData/SetReqData → RequestQueue → PipeRequestWait → Abort/Free |
| 前置条件 | pipe须来自OpenDevice成功路径（busNum/devAddr有效且服务端有连接记录）；Request式传输前须已claim对应interface |
| 后置状态 | Close后pipe失效（服务端连接记录清除）；RequestFree后request不可复用须重新Initialize |
| 权限与授权 | 无（门面层无校验，服务端校验） |

### 规格与约束

| 子维度 | 内容 |
|---|---|
| 错误码 | 转发门面错误（UEC_INTERFACE_*本地检查+服务端返回码）；pipe无效时本地返回UEC_INTERFACE_INVALID_VALUE类错误 |
| 线程与并发 | UsbRequest非线程安全（单传输生命周期内独占）；BulkTransfer同步阻塞调用线程 |
| 容量与配额 | BulkTransfer缓冲受服务端MEMSIZE_MAX=512MB与端点maxPacketSize约束；timeout毫秒，0=无限（AGENTS.md生产禁令） |
| 稳定性等级 | InnerAPI；方法签名与HDI类型（UsbCtrlTransfer/UsbCtrlTransferParams）耦合，HDI类型演进需本面同步 |

### 知识关联

| 子维度 | 内容 |
|---|---|
| 上游依赖 | UsbSrvClient（全部转发）；HDI v1_0/v1_2类型 |
| 下游影响 | NAPI USBDevicePipe JS对象、CAPI OH_UsbManager_UsbPipe 的C形态映射 |
| 平级关联 | UsbSubmitTransfer+TransferCallback（回调式异步，走ashmem）；UsbRequest（request式异步，走clientData/reqData双缓冲）——两种异步机制不互通 |

### 代码与符号

| 子维度 | 内容 |
|---|---|
| 接口定义 | `interfaces/innerkits/native/include/usb_device_pipe.h`（类:25）、`interfaces/innerkits/native/include/usb_request.h`（类:25）、`interfaces/innerkits/native/include/usb_bulk_trans_data.h`（类:24） |
| 实现入口 | `interfaces/innerkits/native/src/usb_device_pipe.cpp`、`interfaces/innerkits/native/src/usb_request.cpp` |
| IPC接口码/协议 | UsbBulkTransData线序（length+UnpadBuffer）被 `interfaces/innerkits/IUsbServer.idl` 的BulkTransferRead/Write系列使用 |
| 测试参考 | `test/native/service_unittest/src/usb_device_pipe_test.cpp`、`test/native/service_unittest/src/usb_request_test.cpp`、`test/native/service_unittest/src/usb_device_transfer_test.cpp` |

## 设备类型与管控参数（usb_interface_type）

### 接口定义

| 子维度 | 内容 |
|---|---|
| 头文件与目标库 | `interfaces/innerkits/native/include/usb_interface_type.h`（libusbsrv_client.z.so；bundle.json声明头三件之一） |
| 关键方法 | 值类型为主：`UsbDeviceType`（operator==/operator<全字段比较+MessageParcel Marshal/Unmarshal）；`UsbDeviceId`（productId/vendorId对） |
| 数据类型 | `InterfaceType` 枚举（usb_device.h同级的类码枚举，含AUDIO/HID/STORAGE/PRINTER/VIDEO/VENDOR_SPECIFIC等70+项）；类码映射表 g_typeMap（通用）与d_typeMap（诊断/杂项细分）：映射形如 TYPE_STORAGE 对应类码三元组 8、-1、-1，表示baseClass=8、subClass/protocol通配（-1） |
| 获取方式 | 直接构造 `UsbDeviceType(baseClass, subClass, protocol, isDeviceType)`，用于Manage*管控接口入参 |

### 语义与场景

| 子维度 | 内容 |
|---|---|
| 接口语义 | 管控语义的类型词汇表：ManageInterfaceType/ManageUsbType按类型元组禁/启用；-1为通配；isDeviceType区分设备级/接口级匹配；isDeviceTypeAllMatch要求全字段精确匹配 |
| 典型调用流程 | 构造UsbDeviceType → UsbSrvClient::ManageInterfaceType(类型列表, disable) → 服务端落策略并拦截后续open/claim |
| 前置条件 | 系统API身份（服务端校验）；类码取值应来自typeMap或USB规范 |
| 后置状态 | 管控策略生效于服务端全局状态（见 [../knowledge/usbmgr-Technology.md](../knowledge/usbmgr-Technology.md) EDM策略节） |
| 权限与授权 | 系统API（普通应用调用服务端返回UEC_SERVICE_PERMISSION_DENIED_SYSAPI族） |

### 规格与约束

| 子维度 | 内容 |
|---|---|
| 错误码 | 无专属错误码；序列化失败由parcel宏返回false |
| 线程与并发 | 值对象无锁 |
| 容量与配额 | 无 |
| 稳定性等级 | InnerAPI；枚举追加只增不删（NAPI枚举面同源） |

### 知识关联

| 子维度 | 内容 |
|---|---|
| 上游依赖 | usb_common.h、MessageParcel |
| 下游影响 | NAPI管控接口参数、服务端UsbDeviceTypeChange转换（usb_srv_client.cpp:148） |
| 平级关联 | IDL侧 `UsbDeviceTypeInfo`（struct，字段同构isDeviceType/isDeviceTypeAllMatch）——客户端类型转IDL结构的适配层 |

### 代码与符号

| 子维度 | 内容 |
|---|---|
| 接口定义 | `interfaces/innerkits/native/include/usb_interface_type.h`（InterfaceType:23、UsbDeviceType:98、g_typeMap:165） |
| 实现入口 | `interfaces/innerkits/native/src/usb_interface_type.cpp`（UsbDeviceType序列化） |
| IPC接口码/协议 | UsbDeviceTypeInfo/UsbDeviceIdInfo见 `interfaces/innerkits/UsbServerTypes.idl` |
| 测试参考 | `test/native/service_unittest/src/usb_manage_interface_test.cpp`、`test/native/service_unittest/src/usb_manage_device_policy_test.cpp` |

## 端口模型与功能常量（UsbPort/UsbSrvSupport）

### 接口定义

| 子维度 | 内容 |
|---|---|
| 头文件与目标库 | `interfaces/innerkits/native/include/usb_port.h`、`interfaces/innerkits/native/include/usb_srv_support.h`（libusbsrv_client.z.so） |
| 关键方法 | UsbPort/UsbPortStatus为Parcelable struct（id/supportedModes/currentMode/currentPowerRole/currentDataRole全int32）；UsbSrvSupport为常量聚合struct（无方法） |
| 数据类型 | 角色枚举：`PowerRole`（NONE/SOURCE/SINK）、`DataRole`（NONE/HOST/DEVICE）、`PortMode`（NONE/DEVICE/HOST）；gadget功能位图 `Function`（FUNCTION_NONE=0、ACM=1、ECM=1<<1、HDC=1<<2、MTP=1<<3、PTP=1<<4、RNDIS=1<<5、NCM=1<<8、STORAGE=1<<9、DEVMODE_AUTH=1<<12）；功能名字符串 FUNCTION_NAME_NONE/HDC/ACM/ECM/MTP/PTP/DEVMODE_AUTH/RNDIS/NCM/STORAGE；CONNECTED常量 |
| 获取方式 | UsbPort由 `UsbSrvClient::GetPorts` 返回；常量直接引用 |

### 语义与场景

| 子维度 | 内容 |
|---|---|
| 接口语义 | 端口三态（模式/电源角色/数据角色）快照与gadget功能位图/名称互转词汇表；SetPortRole入参即此处角色枚举值 |
| 典型调用流程 | GetPorts → 读usbPortStatus判断当前角色 → SetPortRole(portId, powerRole, dataRole)；gadget面：SetCurrentFunctions(FUNCTION_MTP|FUNCTION_PTP) ↔ UsbFunctionsToString互转 |
| 前置条件 | 端口面需编译期 USB_MANAGER_FEATURE_PORT；角色切换是硬件相关操作（AGENTS.md硬件警告） |
| 后置状态 | SetPortRole改变端口角色可能影响已连接设备（需硬件团队确认，AGENTS.md硬件操作警告） |
| 权限与授权 | 系统API（服务端校验） |

### 规格与约束

| 子维度 | 内容 |
|---|---|
| 错误码 | 不支持切换返回UEC_SERVICE_NOT_SUPPORT_SWITCH_PORT（NAPI映射14400003） |
| 线程与并发 | 值对象无锁 |
| 容量与配额 | 无 |
| 稳定性等级 | InnerAPI；`Function` 位值与NAPI FunctionType枚举、d.ts数值必须一致（跨面同源） |

### 知识关联

| 子维度 | 内容 |
|---|---|
| 上游依赖 | Parcel |
| 下游影响 | NAPI PortRoleType/DataRoleType/PortModeType/FunctionType枚举导出（usb_info.cpp DeclareEnum） |
| 平级关联 | IDL GetSupportedModes返回int（与PortMode同值域）；机制见 [../knowledge/usbmgr-Technology.md](../knowledge/usbmgr-Technology.md) 端口角色管理节 |

### 代码与符号

| 子维度 | 内容 |
|---|---|
| 接口定义 | `interfaces/innerkits/native/include/usb_port.h`（struct:26/31）、`interfaces/innerkits/native/include/usb_srv_support.h`（角色枚举:34-50、Function位图:52-63） |
| 实现入口 | 头文件内联（Marshal在头内） |
| IPC接口码/协议 | sequenceable UsbPort声明见 `interfaces/innerkits/IUsbServer.idl` |
| 测试参考 | `test/native/service_unittest/src/usb_port_manager_test.cpp`、`test/native/service_unittest/src/usb_port_manager_extended_test.cpp` |

## 配件模型（USBAccessory）

### 接口定义

| 子维度 | 内容 |
|---|---|
| 头文件与目标库 | `interfaces/innerkits/native/include/usb_accessory.h`（libusbsrv_client.z.so） |
| 关键方法 | Parcelable值对象：`GetManufacturer`/`GetProduct`/`GetDescription`/`GetVersion`/`GetSerialNumber`及Set族；`SetAccessory(vector<string>)` 按索引装配（ACC_SIZE=5）；operator==全字段比较；Marshalling线序为5个String |
| 数据类型 | 五元组字段manufacturer_/product_/description_/version_/serialNumber_（std::string）；索引常量ACC_MANUFACTURER_INDEX=0…ACC_SERIAL_NUMBER_INDEX=4 |
| 获取方式 | `UsbSrvClient::GetAccessoryList` 返回或构造后传OpenAccessory |

### 语义与场景

| 子维度 | 内容 |
|---|---|
| 接口语义 | AOA（Android Open Accessory）配件标识模型：OpenAccessory以五元组匹配配件并取fd；权限系列（Add/Has/Request/CancelAccessoryRight）以同模型为键 |
| 典型调用流程 | GetAccessoryList → 选目标 → RequestAccessoryRight（弹窗）→ OpenAccessory取fd → 自行ioctl读写 → CloseAccessory(fd) |
| 前置条件 | gadget面需 USB_MANAGER_FEATURE_DEVICE；配件已连挿 |
| 后置状态 | OpenAccessory在服务端登记accessoryClientMap_会话；CloseAccessory按fd清除 |
| 权限与授权 | 配件权限独立于设备权限（accessory right体系） |

### 规格与约束

| 子维度 | 内容 |
|---|---|
| 错误码 | 配件专属：UEC_SERVICE_ACCESSORY_NOT_MATCH（14401001）、UEC_SERVICE_ACCESSORY_OPEN_FAILED（14401002）、UEC_SERVICE_ACCESSORY_REOPEN（14401003，不可重开） |
| 线程与并发 | 值对象无锁 |
| 容量与配额 | 无 |
| 稳定性等级 | InnerAPI；String序即线序 |

### 知识关联

| 子维度 | 内容 |
|---|---|
| 上游依赖 | Parcel |
| 下游影响 | NAPI USBAccessory JS对象；会话实体见 [../knowledge/usbmgr-Entity.md](../knowledge/usbmgr-Entity.md) 配件会话节 |
| 平级关联 | UsbDevice（主机侧设备）；fd会话语义同OpenDevice（death monitor生命周期） |

### 代码与符号

| 子维度 | 内容 |
|---|---|
| 接口定义 | `interfaces/innerkits/native/include/usb_accessory.h`（类:35、索引常量:27-32） |
| 实现入口 | 头文件内联 |
| IPC接口码/协议 | sequenceable UsbAccessory声明见 `interfaces/innerkits/IUsbServer.idl` |
| 测试参考 | `test/native/service_unittest/src/usb_accessory_manager_test.cpp` |

## 串口数据类型（usb_serial_type）

### 接口定义

| 子维度 | 内容 |
|---|---|
| 头文件与目标库 | `interfaces/innerkits/native/include/usb_serial_type.h`（libusbsrv_client.z.so） |
| 关键方法 | 两个Parcelable struct：UsbSerialPort（portId_/busNum_/devAddr_/vid_/pid_/serialNum_）；UsbSerialAttr（baudRate_ uint32、stopBits_/parity_/dataBits_ uint8）；各有Marshalling/Unmarshalling |
| 数据类型 | 串口定位键为portId_（int）而非busNum+devAddr；serialNum_为字符串 |
| 获取方式 | `UsbSrvClient::SerialGetPortList` 返回列表；属性经SerialGetAttribute出参取得 |

### 语义与场景

| 子维度 | 内容 |
|---|---|
| 接口语义 | 串口域的标识与参数模型：portId是服务端serialClientMap_会话键；UsbSerialAttr是线参数（波特率/停止位/校验/数据位） |
| 典型调用流程 | SerialGetPortList → RequestSerialRight(portId) → SerialOpen(portId) → SerialSetAttribute → SerialRead/SerialWrite → SerialClose |
| 前置条件 | 无宏条件（串口面始终编入）；Open前须有权限（无权限返回UEC_SERIAL_PORT_NOT_OPEN族前置校验失败） |
| 后置状态 | SerialOpen登记会话；重复Open返回UEC_SERIAL_PORT_REPEAT_OPEN；端口被占返回UEC_SERIAL_PORT_OCCUPIED（NAPI 31400004） |
| 权限与授权 | 串口权限体系（serial right，addSerialRight为系统API授予） |

### 规格与约束

| 子维度 | 内容 |
|---|---|
| 错误码 | UEC_SERIAL_*族（usb_errors.h:97-105：REPEAT_OPEN/REPEAT_CLOSE/NOT_OPEN/IO_EXCEPTION/DEVICENOTOPEN/OTHER_ERROR/NOT_EXIST/OCCUPIED/DATEBASE_ERROR）；NAPI映射31400001-31400007（serial_napi_errors.h） |
| 线程与并发 | 值对象无锁；会话独占（一port一会话） |
| 容量与配额 | 读≤64KB（SERIALREAD_SIZE_MAX）、写≤200KB（SERIALWRITE_SIZE_MAX，usb_service.cpp:72-73） |
| 稳定性等级 | InnerAPI；字段序即线序 |

### 知识关联

| 子维度 | 内容 |
|---|---|
| 上游依赖 | Parcel |
| 下游影响 | NAPI serial模块JS对象（serial_info.cpp）；会话实体见 [../knowledge/usbmgr-Entity.md](../knowledge/usbmgr-Entity.md) 串口会话节 |
| 平级关联 | UsbSerialPort定位键与设备域busNum+devAddr不同——勿混用两域定位方式（[../knowledge/glossary.md](../knowledge/glossary.md) 串口节） |

### 代码与符号

| 子维度 | 内容 |
|---|---|
| 接口定义 | `interfaces/innerkits/native/include/usb_serial_type.h`（UsbSerialPort:24、UsbSerialAttr:60） |
| 实现入口 | 头文件内联 |
| IPC接口码/协议 | sequenceable UsbSerialType双声明见 `interfaces/innerkits/IUsbServer.idl`（UsbSerialPort/UsbSerialAttr） |
| 测试参考 | `test/native/serial/src/serial_test.cpp`、`test/native/serial/src/serial_right_test.cpp`、`test/native/service_unittest/src/usb_service_serial_test.cpp` |

## 客户端IPC回调基类

### 接口定义

| 子维度 | 内容 |
|---|---|
| 头文件与目标库 | `interfaces/innerkits/native/include/usbd_bulk_callback.h`（UsbdBulkCallBack）、`interfaces/innerkits/native/include/usbd_callback_stub.h`（UsbdStubCallBack）、`interfaces/innerkits/native/include/claim_exclusive_callback.h`（ClaimExclusiveCallback）；同目录 `interfaces/innerkits/native/include/usbd_callback_server.h`、`interfaces/innerkits/native/include/device_death_monitor.h`、`interfaces/innerkits/native/include/serial_death_monitor.h`、`interfaces/innerkits/native/include/accessory_death_monitor.h` 为配套（libusbsrv_client.z.so） |
| 关键方法 | UsbdBulkCallBack：纯虚 `OnBulkWriteCallback(status, actLength)`/`OnBulkReadCallback(status, actLength)`，IPC码CMD_USBD_BULK_CALLBACK_READ/WRITE；UsbdStubCallBack：纯虚 `OnTransferWriteCallback`/`OnTransferReadCallback`（status/actLength/isoInfo向量/userData，v1_2等时包描述）；ClaimExclusiveCallback：覆写 `onConflict(busNum, devAddr, interfaceId)`，`AddListener`/`RemoveListener`/`RemoveListenersByDevice` 管理std::function监听 |
| 数据类型 | UsbdStubCallBack依赖 `UsbIsoPacketDescriptor`（HDI v1_2）；ClaimExclusiveCallback监听器键为busNum:devAddr:interfaceId字符串 |
| 获取方式 | 继承实现：消费方派生UsbdBulkCallBack/UsbdStubCallBack覆写纯虚函数后作为 `RegBulkCallback`/`UsbSubmitTransfer` 的IRemoteObject回调传入；ClaimExclusiveCallback直接实例化注册std::function |

### 语义与场景

| 子维度 | 内容 |
|---|---|
| 接口语义 | 客户端侧"被服务端反向调用"的三个通道：bulk异步完成通知（BulkRead/BulkWrite）、transfer（等时/中断）完成通知（UsbSubmitTransfer）、claim冲突通知（ClaimInterfaceExclusive被另一客户端抢占时onConflict）；death monitor三件（Device/Serial/AccessoryDeathMonitor）是OpenDeviceWithMonitor/SerialOpen/OpenAccessory注入给服务端的客户端死亡哨兵，客户端进程死亡时服务端自动清会话 |
| 典型调用流程 | 派生回调类 → sptr包装 → RegBulkCallback(pipe, endpoint, cb) / UsbSubmitTransfer(pipe, info, cb, ashmem) → 服务端完成时OnRemoteRequest分发到虚函数（**回调在IPC线程执行**）→ ReleaseUnRegBulkCallback注销 |
| 前置条件 | UsbdBulkCallBack/UsbdStubCallBack仅USB_MANAGER_FEATURE_HOST编译（BUILD.gn:70-74）；回调对象生命周期由消费方持有（sptr传递给服务端后服务端持有引用） |
| 后置状态 | 注销（UnRegBulkCallback/UsbCancelTransfer）后不再回调；未注销而客户端析构=服务端持有悬垂风险（death monitor兜底） |
| 权限与授权 | 无（回调由既有会话反向触发） |

### 规格与约束

| 子维度 | 内容 |
|---|---|
| 错误码 | 回调参数status为传输结果码（0成功，HDI/内核错误码原样透传）；onConflict无返回值 |
| 线程与并发 | 回调在服务端IPC线程（Binder驱动线程池）执行——**禁止在回调内做重活/再同步调USB API**；ClaimExclusiveCallback内部mutex_保护listeners_映射 |
| 容量与配额 | 无 |
| 稳定性等级 | InnerAPI；CMD_USBD_*枚举序即回调线序（UsbdBulkCallback.V1_0/UsbdStubCallback.V1_2接口描述符） |

### 知识关联

| 子维度 | 内容 |
|---|---|
| 上游依赖 | IPCObjectStub（ipc）、HDI v1_2类型、idl生成的callback骨架（claim_exclusive_callback_stub.h，构建生成） |
| 下游影响 | 服务端反向IPC的落点；NAPI异步回调（async_work）从这里桥接 |
| 平级关联 | IUsbConnectionCallback（IDL声明、服务端主动推送设备连接事件，客户端用idl生成proxy侧接收）与本组手写stub基类并存——两种回调机制（生成侧/手写侧），新回调优先走IDL [callback]声明 |

### 代码与符号

| 子维度 | 内容 |
|---|---|
| 接口定义 | `interfaces/innerkits/native/include/usbd_bulk_callback.h`（类:22）、`interfaces/innerkits/native/include/usbd_callback_stub.h`（类:23）、`interfaces/innerkits/native/include/claim_exclusive_callback.h`（类:27） |
| 实现入口 | `interfaces/innerkits/native/src/usbd_bulk_callback.cpp`、`interfaces/innerkits/native/src/usbd_callback_stub.cpp`、`interfaces/innerkits/native/src/usbd_callback_server.cpp`、`interfaces/innerkits/native/src/claim_exclusive_callback.cpp` |
| IPC接口码/协议 | CMD_USBD_BULK_CALLBACK_READ=0/WRITE=1（usbd_bulk_callback.h:24-27）；CMD_USBD_TRANSFER_CALLBACK_READ=0/WRITE=1（usbd_callback_stub.h:25-28）；onConflict线序见 `interfaces/innerkits/IClaimExclusiveCallback.idl` |
| 测试参考 | `test/native/service_unittest/src/usb_bulkcallback_test.cpp`、`test/native/service_unittest/src/usb_submit_transfer_isochronous_test.cpp` |

## SA IPC契约（IUsbServer）

### 接口定义

| 子维度 | 参数 |
|---|---|
| 头文件与目标库 | `interfaces/innerkits/IUsbServer.idl` + `interfaces/innerkits/UsbServerTypes.idl` + `interfaces/innerkits/IUsbConnectionCallback.idl` + `interfaces/innerkits/IClaimExclusiveCallback.idl`；idl_gen_interface目标usb_server_interface（`interfaces/innerkits/BUILD.gn`）生成proxy/stub/types/callback骨架于构建输出目录；客户端编入usbsrv_client（proxy侧），服务端编入usb_server_stub目标（stub侧，services构建引入） |
| 关键方法 | 共74个方法按[macrodef]特性宏分组：HOST段49个（GetDevices→UnRegisterConnectionListener，IUsbServer.idl:29-77）含打开/claim/传输/权限/管控/监听；DEVICE段11个（GetCurrentFunctions→CloseAccessory，:79-89）；PORT段3个（GetPorts/GetSupportedModes/SetPortRole，:91-93）；SERIAL段11个（SerialOpen→CancelSerialRight，:95-105，无宏） |
| 数据类型 | `UsbServerTypes.idl`：UsbCtlSetUp（reqType/reqCmd/value/index/index/length/timeout）、UsbTransInfo（endpoint/flags/type/timeOut/length/userData/numIsoPackets）、UsbDeviceTypeInfo、UsbDeviceIdInfo、UsbInterfaceInfo、UsbDeviceInfo；sequenceable复用A1模型类（UsbDevice/USBAccessory/UsbPort/USBEndpoint/UsbSerialPort/UsbSerialAttr/UsbBulkTransData） |
| 获取方式 | 客户端经samgr按SA ID 4201加载（usb_srv_client.cpp:84）；服务端由safwk按 `sa_profile/4201.json` 承载libusbservice.z.so，`UsbService` 继承 SystemAbility+UsbServerStub（services/native/include/usb_service.h:78） |

### 语义与场景

| 子维度 | 内容 |
|---|---|
| 接口语义 | SA 4201全部能力的线序契约：**方法声明顺序即生成接口码顺序**（idl工具生成，构建期落产物）；[macrodef]宏决定方法是否编入当前构建；`UsbInterfaceInfo`/`UsbDeviceInfo` 带FROZEN LAYOUT注释——EDM客户端按打包块直读parcel，字段序冻结；返回值语义：多数同步方法返回int执行结果（错误码体系同A1），`RequestRight` 等权限方法返回时弹窗流程已结束 |
| 典型调用流程 | 客户端proxy封包 → IPC（接口码=生成序号）→ 服务端UsbServerStub::OnRemoteRequest分发 → UsbService实现（manager分层）→ reply返回/回调反向IPC |
| 前置条件 | 服务端部署依赖 sa_profile min_hdi_proxy_version（libusb_proxy_2.0.z.so、libserial_proxy_1.0.z.so）；按需加载（run-on-create false），第一次IPC触发拉起 |
| 后置状态 | 方法副作用见A1组各面；新增/删除/移动IDL方法=改线序（老客户端对新服务端错码分发） |
| 权限与授权 | Stub入口统一做token校验（系统API方法校验调用者身份；权限细节见 [../knowledge/usbmgr-Technology.md](../knowledge/usbmgr-Technology.md) SA与IPC节） |

### 规格与约束

| 子维度 | 内容 |
|---|---|
| 权限与授权 | 服务端校验AccessToken/系统应用身份（PERMISSION_DENIED_SYSAPI族标记系统API面） |
| 错误码 | 线序层错误：接口码不匹配=分发失败；业务错误码同UsbErrCode |
| 线程与并发 | Stub在IPC线程池执行；服务端内部状态以各manager的mutex保护（见 [../knowledge/architecture.md](../knowledge/architecture.md) 并发边界） |
| 容量与配额 | 序列化数据受parcel上限与MEMSIZE_MAX=512MB（bulk ashmem路径）约束 |
| 稳定性等级 | 线序冻结级：**只允许在对应宏段末尾追加方法**；`services/zidl/include/usb_service_ipc_interface_code.h` 为遗留枚举副本（68项，与IDL 74方法不同步，无编译引用，受CODEOWNERS @leonchan5评审保护）——真源是IDL本身 |

### 知识关联

| 子维度 | 内容 |
|---|---|
| 上游依赖 | idl_tool（构建组件）、ipc、samgr/safwk（SA生命周期） |
| 下游影响 | 生成proxy（客户端库）与stub（服务端库）必须同源同版本；EDM（跨仓）按UsbDeviceInfo冻结布局读parcel |
| 平级关联 | HDI接口（跨仓drivers/interface/usb）是服务端下行依赖，非本SA对外面；SA ID 4201在samgr仓 system_ability_definition.h 登记 |

### 代码与符号

| 子维度 | 内容 |
|---|---|
| 接口定义 | `interfaces/innerkits/IUsbServer.idl`、`interfaces/innerkits/UsbServerTypes.idl`、`interfaces/innerkits/IUsbConnectionCallback.idl`、`interfaces/innerkits/IClaimExclusiveCallback.idl` |
| 实现入口 | 服务端：`services/native/src/usb_service.cpp`（UsbService覆写全部IDL方法，分发到 `services/native/include` 各manager）；客户端：`interfaces/innerkits/native/src/usb_srv_client.cpp` |
| IPC接口码/协议 | 生成物（构建目录，勿手编）；遗留枚举 `services/zidl/include/usb_service_ipc_interface_code.h`（声明"SAID: 4201"） |
| 测试参考 | `test/fuzztest`（各fuzzer含本地接口码枚举副本直发IPC，佐证线序敏感性）；`test/native/service_unittest/src/usb_service_test.cpp` |

## HDI消费面

### 接口定义

| 子维度 | 内容 |
|---|---|
| 头文件与目标库 | 无本仓定义；消费以下跨仓产物（`interfaces/innerkits/BUILD.gn`、`interfaces/kits/js/napi/BUILD.gn`、`services/native/include/usb_service.h` 声明依赖）：drivers_interface_usb 的 usb_idl_headers（v1_0）、usb_idl_headers_1.1、usb_idl_headers_1.2、libusb_proxy_1.1/1.2（HAL模式）、v2_0/iusb_host_interface.h（直通模式）、libserial_proxy_1.0与serial/v1_0/serial_types.h |
| 关键方法 | 内部API签名直接暴露的HDI类型：`UsbCtrlTransfer`（v1_0，ControlTransfer入参）、`UsbCtrlTransferParams`（v1_2，UsbControlTransfer入参）、`USBTransferInfo`/`UsbIsoPacketDescriptor`（v1_2，UsbSubmitTransfer与回调）；服务端持有v1_1/v1_2 IUsbInterface代理与v2_0 IUsbHostInterface |
| 数据类型 | 见上述HDI类型；serial侧 UsbSerialAttr映射seriald v1_0类型 |
| 获取方式 | 经drivers_interface_usb生成代理库（sa_profile min_hdi_proxy_version约束） |

### 语义与场景

| 子维度 | 内容 |
|---|---|
| 接口语义 | 本仓是HDI**消费方**：HAL模式（usb_proxy_1.1/1.2）与直通模式（`usb_manager_pass_through`，v2_0 host接口+libusb用户态）双轨由特性开关切换（见 [../knowledge/glossary.md](../knowledge/glossary.md) 直通模式节） |
| 典型调用流程 | usb_service初始化订阅usbd事件（v1_0 iusbd_subscriber）→ 热插拔/列表/传输经v1_1/v1_2代理或v2_0直通 → serial走libserial_proxy_1.0独立于usbd |
| 前置条件 | 产品需具备对应HDI服务（usbd/seriald）；版本约束以 sa_profile min_hdi_proxy_version 为准 |
| 后置状态 | 无（消费方向） |
| 权限与授权 | HDI层由驱动侧权限域管理（跨仓） |

### 规格与约束

| 子维度 | 内容 |
|---|---|
| 权限与授权 | 无本仓侧约束 |
| 错误码 | HDI错误码原样透传到TransferCallbackInfo.status等（消费方自行解释） |
| 线程与并发 | HDI回调线程模型由驱动侧定义；服务端在 `services/native/include/usbd_transfer_callback_impl.h` 等桥接 |
| 容量与配额 | 传输最终受HDI/内核约束（MEMSIZE_MAX为本仓前置校验） |
| 稳定性等级 | HDI版本化（跨仓 drivers/interface/usb 版本目录演进；本仓同步升级头/代理依赖版本） |

### 知识关联

| 子维度 | 内容 |
|---|---|
| 上游依赖 | drivers_interface_usb组件（bundle.json deps声明） |
| 下游影响 | 换HDI主版本（1.x→2.0直通）改变服务端整个交互层（usbmgr.gni pass_through开关） |
| 平级关联 | external_device_manager的DDK usb/usb_serial面（三方驱动扩展用，与本仓inner API面向不同消费者） |

### 代码与符号

| 子维度 | 内容 |
|---|---|
| 接口定义 | `interfaces/innerkits/native/include/iusb_srv.h`（HDI类型include）、`services/native/include/usb_service.h`（v1_2/v2_0头include:44/57） |
| 实现入口 | `services/native/src/usb_service.cpp`（HDI交互）、`services/native/src/serial_manager.cpp` |
| IPC接口码/协议 | 无（HDI线序归驱动仓） |
| 测试参考 | `test/native/service_unittest/src/usb_service_test.cpp`（mock HDI注入，`usbmgr.gni` test_support开关） |

## CAPI（ohusb_manager）

### 接口定义

| 子维度 | 内容 |
|---|---|
| 头文件与目标库 | `interfaces/kits/capi/include/ohusb_manager.h`（libohusb_manager.so，目标ohusb_manager，安装于Native Development Kit目录，`interfaces/kits/capi/BUILD.gn`）；应用侧include写法 <BasicServicesKit/ohusb_manager.h>，kit=BasicServicesKit，syscap=SystemCapability.USB.USBManager，@since 26.0.1 |
| 关键方法 | 7个C函数：`OH_UsbManager_GetUsbDeviceList(devices, deviceCount)`（分配数组，须配Free）；`OH_UsbManager_FreeUsbDeviceList(devices, deviceCount)`（释放，null/0安全）；`OH_UsbManager_ConnectDevice(device, pipe)`（仅需busNum/devAddress字段）；`OH_UsbManager_HasPermission(deviceName, result)`；`OH_UsbManager_RequestPermission(deviceName, callback, userContext)`（**异步**，可能弹系统授权框）；`OH_UsbManager_GetFileDescriptor(pipe, fd)`（取fd做底层ioctl传输）；`OH_UsbManager_ClosePipe(pipe)` |
| 数据类型 | C结构体：OH_UsbManager_UsbDevice/UsbConfig/UsbInterface/UsbEndpoint（自描述嵌套数组+count，字符串为const char*内部分配）；OH_UsbManager_UsbPipe（busNum+devAddress）；枚举 `OH_UsbManager_ErrorCode`（SUCCESS=0、PERMISSION_DENIED=14400001、SERVICE_EXCEPTION=14400004、NO_DEVICE=14400008、NO_MEMORY=14400009、IO_ERROR=14400012、INVALID_PARAMETER=14400014）与 `OH_UsbManager_RequestDirection`（TO_DEVICE=0/FROM_DEVICE=0x80）；回调类型 `OH_UsbManager_PermissionCallback(errorCode, result, userContext)` |
| 获取方式 | 直接链接libohusb_manager.so调用（extern "C"）；实现层直接转 `UsbSrvClient`（ohusb_manager.cpp:245-410：GetDevices/OpenDeviceWithMonitor/HasRightEx/RequestRight/GetFileDescriptor/CloseEx） |

### 语义与场景

| 子维度 | 内容 |
|---|---|
| 接口语义 | Native Development Kit应用的设备枚举+连接+权限+fd最小闭环：**不含claim/bulk/控制传输**（传输由应用持fd自行ioctl，头文件注释明示low-level ioctl-based USB transfers）；GetUsbDeviceList返回的是**调用方须整体释放**的深分配结构（禁止逐字段free）；RequestPermission返回成功仅代表**请求受理**，授权结果经回调异步送达（受理≠授权） |
| 典型调用流程 | GetUsbDeviceList → HasPermission(设备名"bus-dev") → 无权限则RequestPermission（异步回调）→ ConnectDevice → GetFileDescriptor → （应用自行ioctl传输）→ ClosePipe → FreeUsbDeviceList |
| 前置条件 | USB服务在运行（否则SERVICE_EXCEPTION）；deviceName格式 `<busNum>-<devAddr>` |
| 后置状态 | ClosePipe后pipe失效；泄漏未Free=内存泄漏（文档明示） |
| 权限与授权 | 无ohos.permission.*前置；设备访问授权走USB right弹窗体系（RequestPermission触发） |

### 规格与约束

| 子维度 | 内容 |
|---|---|
| 权限与授权 | 见上；错误码14400001与NAPI设备面同值段（对齐） |
| 错误码 | OH_UsbManager_ErrorCode（头文件内全量注释：每个函数的返回分支与触发条件、建议动作）；0=成功 |
| 线程与并发 | CAPI实现持内部互斥（race测试佐证）；PermissionCallback回调线程为实现内部线程（非调用线程），回调内勿再调同步CAPI |
| 容量与配额 | 设备数量无显式上限（受内存） |
| 稳定性等级 | API评审冻结（@since 26.0.1，错误码值已发布不可改语义） |

### 知识关联

| 子维度 | 内容 |
|---|---|
| 上游依赖 | UsbSrvClient（OpenDeviceWithMonitor路径，death monitor自动清连接） |
| 下游影响 | Native Development Kit三方应用访问USB的标准入口（BasicServicesKit） |
| 平级关联 | NAPI `@ohos.usbManager`（ArkTS面，能力更全含claim/transfer）；CAPI刻意只暴露最小面+fd直通路线 |

### 代码与符号

| 子维度 | 内容 |
|---|---|
| 接口定义 | `interfaces/kits/capi/include/ohusb_manager.h`（错误码:52-101、函数:462-603） |
| 实现入口 | `interfaces/kits/capi/src/ohusb_manager.cpp` |
| IPC接口码/协议 | 无（经A1客户端间接IPC） |
| 测试参考 | `test/native/service_unittest/src/ohusb_manager_capi_device_test.cpp`（标准用法）、`test/native/service_unittest/src/ohusb_manager_capi_errcode_test.cpp`、`test/native/service_unittest/src/ohusb_manager_capi_param_test.cpp`、`test/native/service_unittest/src/ohusb_manager_capi_race_test.cpp` |

## NAPI三模块（usbManager）

### 接口定义

| 子维度 | 内容 |
|---|---|
| 头文件与目标库 | `interfaces/kits/js/napi/src/usbmanager_middle.cpp`（模块注册名"usbManager"）+ `interfaces/kits/js/napi/src/usb_info.cpp`（导出清单）+ `interfaces/kits/js/napi/src/serial_middle.cpp`（模块注册名"serial"）+ `interfaces/kits/js/napi/src/serial_info.cpp`；产物：libusbmanager.z.so（module目录，版本脚本 `interfaces/kits/js/napi/usbmanager.versionscript`）、libserial.z.so（module/usbmanager目录）；d.ts本体在跨仓 interface/sdk_c（@ohos.usbManager.d.ts、@ohos.usbManager.serial.d.ts） |
| 关键方法 | usbManager模块48个函数（usb_info.cpp:3353-3403）：core面16（getDevices/connectDevice/hasRight/requestRight/usbFunctionsFromString/getFunctionsFromString/usbFunctionsToString/getStringFromFunctions/setCurrentFunctions/setDeviceFunctions/getCurrentFunctions/getDeviceFunctions/getPorts/getPortList/getVersion）；port面4（getSupportedModes/getPortSupportModes/setPortRoles/setPortRoleTypes）；pipe面15（claimInterface/claimInterfaceExclusive/releaseInterface/bulkTransfer/controlTransfer/usbControlTransfer/setInterface/setConfiguration/getRawDescriptor/getFileDescriptor/closePipe/resetUsbDevice/usbCancelTransfer/usbSubmitTransfer）；管控与配件面13（addDeviceAccessRight/removeRight/getAccessoryList/openAccessory/closeAccessory/addAccessoryRight/hasAccessoryRight/requestAccessoryRight/cancelAccessoryRight）；枚举10组（PowerRoleType/DataRoleType/PortModeType/USBRequestTargetType/USBControlRequestType/USBRequestDirection/FunctionType/UsbTransferFlags/UsbEndpointTransferType/UsbTransferStatus，DeclareEnum:3286-3343）。serial模块13个函数（serial_info.cpp:1015-1028）：getPortList/open/close/read/readSync/write/writeSync/getAttribute/setAttribute/hasSerialRight/requestSerialRight/addSerialRight/cancelSerialRight |
| 数据类型 | JS对象映射A1模型；异步方法Promise化（Promise/callback双形态）；枚举数值与 `interfaces/innerkits/native/include/usb_srv_support.h` 等C++常量同源 |
| 获取方式 | `import usbManager from '@ohos.usbManager'`；serial为 `@ohos.usbManager.serial` |

### 语义与场景

| 子维度 | 内容 |
|---|---|
| 接口语义 | 应用侧主入口：usbManager覆盖设备/gadget/端口/管控/配件全query与pipe传输；serial覆盖串口会话；同步与异步（Promise）方法并存——**RequestRight（Promise）resolve=true仅代表用户已授权**；管控类（setCurrentFunctions等）为系统API（NAPI侧按调用者身份抛201/202） |
| 典型调用流程 | getDevices(Promise) → requestRight → connectDevice得pipe → claimInterface → bulkTransfer（Promise+timeout）→ closePipe；JS错误以BusinessError抛出（ThrowBusinessError） |
| 前置条件 | usbmanager/serial模块按特性宏裁剪（BUILD.gn defines HOST/DEVICE/PORT）；serial模块依赖libserial_proxy_1.0直连seriald（与usbsrv_client并存） |
| 后置状态 | 与A1客户端一致（转发语义） |
| 权限与授权 | 公共API无ohos.permission前置（right弹窗体系）；系统API面（管控/授权授予类）服务端校验，NAPI映射201/202 BusinessError |

### 规格与约束

| 子维度 | 内容 |
|---|---|
| 权限与授权 | 见上 |
| 错误码 | JS BusinessError：公共段201（权限）/202（系统API被普通应用调）/401（参数）/801（能力不支持）；USB段14400001-14400014（usb_napi_errors.h:31-51全表：无权限/HDC禁用/端口切换不支持/服务异常/权限DB/功能不支持/资源占用/无设备/无内存/未分类错误/传输未找到/IO/pipe校验/接口忙）；串口段31400001-31400007（serial_napi_errors.h:34-42）；配件段14401001-14401003 |
| 线程与并发 | 异步方法走napi async_work（worker线程执行C++调用，JS线程resolve）；回调式usbSubmitTransfer在IPC线程触发后桥接JS |
| 容量与配额 | 与A1客户端同（512MB/64KB/200KB） |
| 稳定性等级 | API评审冻结（d.ts在 interface/sdk_c 跨仓，函数名/枚举值/错误码语义不可改；新API走SDK评审流程） |

### 知识关联

| 子维度 | 内容 |
|---|---|
| 上游依赖 | usbsrv_client、libserial_proxy_1.0、api_metrics（可选指标） |
| 下游影响 | 应用生态主消费面；Taihe（ANI）是同d.ts面的并行实现（见下组） |
| 平级关联 | 旧 @ohos.usb 模块（usb垫片，见下组）；CAPI最小面——三面能力集：usbManager ⊇ usb垫片转发的旧面 > CAPI |

### 代码与符号

| 子维度 | 内容 |
|---|---|
| 接口定义 | `interfaces/kits/js/napi/src/usb_info.cpp`（UsbInit:3349、desc:3353-3403、DeclareEnum:3286）、`interfaces/kits/js/napi/src/serial_info.cpp`（desc:1015-1028） |
| 实现入口 | `interfaces/kits/js/napi/src/usbmanager_middle.cpp`（模块注册:25）、`interfaces/kits/js/napi/src/serial_middle.cpp`（模块注册:24）、`interfaces/kits/js/napi/include` 下的async context头 |
| IPC接口码/协议 | 经A1客户端间接IPC |
| 测试参考 | `test/native/js_unittest/usb_manager_js_test`（UsbCoreJsunit.test.js等全系）、`test/native/js_unittest/usb_serial_js_test/UsbSerialJsTest.js` |

## NAPI三模块（usb兼容垫片）

### 接口定义

| 子维度 | 内容 |
|---|---|
| 头文件与目标库 | `interfaces/kits/js/napi/src/usb_middle.cpp`（产物libusb.z.so，module目录，`interfaces/kits/js/napi/BUILD.gn` 目标usb——无usbsrv_client依赖） |
| 关键方法 | 无自有导出：构造函数 `RegisterModule`（usb_middle.cpp:39）dlopen libusbmanager.z.so → dlsym `UsbInit` → 挂为自身注册函数；析构 `ReleaseModule` dlclose |
| 数据类型 | 无 |
| 获取方式 | `import usb from '@ohos.usb'`（旧命名空间） |

### 语义与场景

| 子维度 | 内容 |
|---|---|
| 接口语义 | 旧 @ohos.usb 命名空间的兼容转发层：**运行时把注册函数替换为新usbManager模块的UsbInit**，旧import看到的函数集=usbManager导出集（getDevices/hasRight等，见usb_info.cpp导出）；加载失败（libusbmanager.z.so缺失或无UsbInit符号）则模块空注册并记USB_HILOGE |
| 典型调用流程 | JS import '@ohos.usb' → 加载libusb.z.so → constructor自动dlopen转发 → 调用直达usbmanager实现 |
| 前置条件 | libusbmanager.z.so同装（module目录） |
| 后置状态 | 无额外状态 |
| 权限与授权 | 与usbManager面一致 |

### 规格与约束

| 子维度 | 内容 |
|---|---|
| 权限与授权 | 同usbManager |
| 错误码 | 转发语义；加载失败无JS错误（模块函数缺失） |
| 线程与并发 | 注册于模块加载时（JS线程）一次性完成 |
| 容量与配额 | 无 |
| 稳定性等级 | API评审冻结（旧d.ts面，废弃路线由SDK管理；本垫片是兼容实现细节，修改需评审旧API兼容性） |

### 知识关联

| 子维度 | 内容 |
|---|---|
| 上游依赖 | libusbmanager.z.so（运行时符号UsbInit） |
| 下游影响 | 旧应用兼容；新应用应直接用 '@ohos.usbManager' |
| 平级关联 | usbManager本体模块（上一组） |

### 代码与符号

| 子维度 | 内容 |
|---|---|
| 接口定义 | `interfaces/kits/js/napi/src/usb_middle.cpp`（g_module:26、RegisterModule:39、ReleaseModule:55） |
| 实现入口 | 同上（自包含） |
| IPC接口码/协议 | 无 |
| 测试参考 | `test/native/js_unittest/usb_manager_js_test/UsbCoreJsunit.test.js`（兼容面用例） |

## Taihe（ANI）面

### 接口定义

| 子维度 | 内容 |
|---|---|
| 头文件与目标库 | IDL：`frameworks/ets/taihe/usb_manager/idl/ohos.usbManager.taihe`、`frameworks/ets/taihe/usb_manager/idl/ohos.usbManager.serial.taihe`；目标：usb_manager_taihe_native（taihe_shared_library，shlib_type ani，产物usb_manager_taihe_native.z）+ abc产物（/system/framework/usb_manager_abc.abc、usbmanager_serial_abc.abc）；构建定义 `frameworks/ets/taihe/usb_manager/BUILD.gn` |
| 关键方法 | taihe IDL声明的函数面与d.ts对齐（getDevices/connectDevice/hasRight/requestRightSync(@gen_promise requestRight)/removeRight/addDeviceAccessRight/getFunctionsFromString/getStringFromFunctions/setDeviceFunctionsSync/getDeviceFunctions/getPortList/getPortSupportModes/setPortRoleTypes等，ohos.usbManager.taihe:24起）；serial面另有ohos.usbManager.serial.taihe |
| 数据类型 | taihe IDL类型（i32/String/bool/Array/自定义struct）；`@!namespace("@ohos.usbManager", "usbManager")` 声明命名空间；`@gen_promise` 注解生成Promise形态 |
| 获取方式 | ArkTS侧import '@ohos.usbManager'（运行时static块 loadLibraryWithPermissionCheck 加载usb_manager_taihe_native.z，ohos.usbManager.taihe:20-22） |

### 语义与场景

| 子维度 | 内容 |
|---|---|
| 接口语义 | @ohos.usbManager 的ArkTS原生（ANI）实现通道：与NAPI模块**同一d.ts面**的并行实现（abc预编译+native ani库），语义与NAPI版对齐；impl层复用 `UsbSrvClient`（BUILD.gn deps:usbsrv_client） |
| 典型调用流程 | ArkTS import → taihe生成胶水（.ani.cpp/.abi.c）→ impl.cpp（ohos.usbManager.impl.cpp）→ UsbSrvClient → SA 4201 |
| 前置条件 | 特性宏HOST/DEVICE/PORT与NAPI面同步裁剪（BUILD.gn defines:66-75） |
| 后置状态 | 与NAPI面同（转发语义） |
| 权限与授权 | 与NAPI面同（d.ts层面的权限语义） |

### 规格与约束

| 子维度 | 内容 |
|---|---|
| 权限与授权 | 同usbManager NAPI面 |
| 错误码 | 同usbManager JS错误码体系（BusinessError） |
| 线程与并发 | 异步经eventhandler（external_deps eventhandler:libeventhandler）；回调桥接由taihe胶水生成 |
| 容量与配额 | 与A1客户端同 |
| 稳定性等级 | API评审冻结（d.ts同源）；taihe IDL文件是本仓内该面的**声明真源**（d.ts在跨仓，两侧须同步） |

### 知识关联

| 子维度 | 内容 |
|---|---|
| 上游依赖 | taihe工具链（ets_frontend）、usbsrv_client、eventhandler |
| 下游影响 | ArkTS运行时直接消费（abc预编译减少运行时解析） |
| 平级关联 | NAPI usbmanager模块——**同一API面的两种运行时实现**；修改函数签名需两侧同步（taihe IDL + NAPI导出 + 跨仓d.ts） |

### 代码与符号

| 子维度 | 内容 |
|---|---|
| 接口定义 | `frameworks/ets/taihe/usb_manager/idl/ohos.usbManager.taihe`、`frameworks/ets/taihe/usb_manager/idl/ohos.usbManager.serial.taihe` |
| 实现入口 | `frameworks/ets/taihe/usb_manager/src/ohos.usbManager.impl.cpp`、`frameworks/ets/taihe/usb_manager/src/ohos.usbManager.serial.impl.cpp`、`frameworks/ets/taihe/usb_manager/src/ani_constructor.cpp` |
| IPC接口码/协议 | 经A1客户端间接IPC |
| 测试参考 | `frameworks/ets/taihe/usb_manager/test/xts`（usb_base_test.ets、usb_transfer_test.ets、SerialBaseTest.test.ets等） |

## CLI查询工具（ohos-usbManager）

### 接口定义

| 子维度 | 内容 |
|---|---|
| 头文件与目标库 | `tools/ohos-usbManager/src/usb_cli.cpp`（目标usb_cli，`tools/ohos-usbManager/BUILD.gn`；安装 /system/bin/cli_tool/executable，`tools/ohos-usbManager/README.md`）；工具名ohos-usbManager、版本1.0.0（TOOL_VERSION，usb_cli.cpp:31） |
| 关键方法 | 3个子命令：`get-device-list`（列已接入USB外设）、`get-accessory-list`（列配件）、`get-serial-list`（列串口）；全局参数 --help/--version |
| 数据类型 | JSON输出（`tools/ohos-usbManager/src/usb_cli_serialization.cpp` 序列化） |
| 获取方式 | `usb_manager_feature_support_cli = true` 后构建（`tools/ohos-usbManager/BUILD.gn`），设备shell执行 ohos-usbManager `<子命令>` |

### 语义与场景

| 子维度 | 内容 |
|---|---|
| 接口语义 | 只读查询工具：直接调 `UsbSrvClient::GetInstance()` 的GetDevices/GetAccessoryList/SerialGetPortList（usb_cli.cpp:110/133/153），无权限申请、无传输能力 |
| 典型调用流程 | shell执行 → 解析子命令 → UsbSrvClient查询 → JSON打印stdout → 0成功/非0失败 |
| 前置条件 | 默认不编入（`usbmgr.gni` 中 usb_manager_feature_support_cli 默认false）；USB服务可用 |
| 后置状态 | 无（只读） |
| 权限与授权 | 无（CLI进程身份执行，查询面开放） |

### 规格与约束

| 子维度 | 内容 |
|---|---|
| 权限与授权 | 无 |
| 错误码 | 进程退出码（非0=失败）；JSON内含ret码 |
| 线程与并发 | 单线程同步 |
| 容量与配额 | 无 |
| 稳定性等级 | 工具面（子命令名与输出JSON结构为调试契约，变更需在 `tools/ohos-usbManager/docs/README.md` 同步说明） |

### 知识关联

| 子维度 | 内容 |
|---|---|
| 上游依赖 | UsbSrvClient |
| 下游影响 | 开发者/测试排查（hdc shell） |
| 平级关联 | hidumper（SA dump能力，dump_level=1见sa_profile）；CLI面向脚本化查询 |

### 代码与符号

| 子维度 | 内容 |
|---|---|
| 接口定义 | `tools/ohos-usbManager/src/usb_cli.cpp`（子命令常量:34-36、PrintMainHelp:38） |
| 实现入口 | `tools/ohos-usbManager/src/usb_cli.cpp`、`tools/ohos-usbManager/src/usb_cli_serialization.cpp` |
| IPC接口码/协议 | 经A1客户端间接IPC |
| 测试参考 | `tools/ohos-usbManager/tests`（bundle.json test目标 usb_cli_test） |

## 配置与特性声明

### 接口定义

| 子维度 | 内容 |
|---|---|
| 头文件与目标库 | `etc/param/usb_service.para` + `etc/param/usb_service.para.dac`（etc目标usb_etc_files）；`sa_profile/4201.json`（usbmgr_sa_profile）；`usbmgr.gni`（declare_args）；`bundle.json`（部件声明） |
| 关键方法 | 系统参数：persist.usb.setting.gadget_conn_prompt（gadget连接提示弹窗开关，默认true）；DAC：persist.usb.setting.与usb.setting.属主usb:usb:660；SA profile：process=usb_service、libpath=libusbservice.z.so、run-on-create=false（按需）、auto-restart=true、distributed=false、dump_level=1、min_hdi_proxy_version=[libusb_proxy_2.0.z.so, libserial_proxy_1.0.z.so]；特性开关11项（`usbmgr.gni` declare_args:20-34）：feature_host/device/port默认true、pass_through默认true、support_cli默认false、pop_up_func_switch_model默认true、peripheral_fault_notifier/metrics按部件存在性自动置位、test_support/virtual_bus_coverage默认false（测试专用）；bundle.json：syscap两项（SystemCapability.USB.USBManager与.Serial）、features六项（对外暴露的特性名）、inner_kits头三件（usb_srv_client.h、usb_interface_type.h、iusb_srv.h） |
| 数据类型 | para键值、JSON、gni布尔 |
| 获取方式 | 参数：system api读取（usb_service消费gadget_conn_prompt）；开关：产品build args覆盖 |

### 语义与场景

| 子维度 | 内容 |
|---|---|
| 接口语义 | 对外可配置面：系统参数影响运行时行为（弹窗开关）；SA profile决定部署形态与HDI最低版本；gni开关决定API面的**编译裁剪**（宏与IDL [macrodef]联动）；bundle.json是部件管理者视角的API声明（syscap/features/inner_kits） |
| 典型调用流程 | 产品配置build args → 编译期裁剪（宏+IDL生成物）→ 部署形态（sa_profile）→ 运行时参数读取 |
| 前置条件 | 修改特性开关需验证两种取值下编译（AGENTS.md要求） |
| 后置状态 | 开关变更影响全部条件编译面（A1宏、IDL方法生成、NAPI defines） |
| 权限与授权 | 参数DAC限制usb属主可写 |

### 规格与约束

| 子维度 | 内容 |
|---|---|
| 权限与授权 | para DAC 660（usb:usb）；sa_profile变更需SA管理约束评估（AGENTS.md升级要求） |
| 错误码 | 无 |
| 线程与并发 | 无 |
| 容量与配额 | 无 |
| 稳定性等级 | sa_profile的SA ID/libpath是部署契约；gni开关名是产品配置契约（改名=产品脚本破坏）；bundle.json syscap是应用可见能力声明（变更走syscap管理） |

### 知识关联

| 子维度 | 内容 |
|---|---|
| 上游依赖 | 构建系统（ohos.gni）、samgr/safwk |
| 下游影响 | 全部API面的编译存在性；机制见 [../knowledge/architecture.md](../knowledge/architecture.md) 构建与特性开关节 |
| 平级关联 | hisysevent.yaml（DFX事件定义，非API面，变更需DFX团队对齐——本组豁免收录） |

### 代码与符号

| 子维度 | 内容 |
|---|---|
| 接口定义 | `etc/param/usb_service.para`、`etc/param/usb_service.para.dac`、`sa_profile/4201.json`、`usbmgr.gni`（declare_args:20-34）、`bundle.json`（syscap:24-27、inner_kits:92-104） |
| 实现入口 | 参数消费：`services/native/src/usb_service.cpp`（parameter读取）；开关消费：各BUILD.gn |
| IPC接口码/协议 | 无 |
| 测试参考 | `test/native/service_unittest/src/usb_function_switch_window_test.cpp`（弹窗开关行为） |
