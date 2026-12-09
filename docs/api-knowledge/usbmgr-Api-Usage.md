# usb_manager API场景用法

面向SDD需求开发的场景知识：**需求场景 → API组合 → 用法骨架 → 约束检查点**。每节回答"要做X需求，用哪些API、怎么组合、坑在哪"。场景选取标准：SDD需求开发中反复出现的调用模式（设备接入、权限授权、传输形态选择、串口接入、事件订阅）。

> 源码基线：`9027258f9214437b8216613106c9030264957609`。
> 单API契约见 [API实体知识](usbmgr-Api.md)；新增API规范见 [api-conventions.md](api-conventions.md)。

## 场景：Native Development Kit应用枚举并连接USB设备

| 子维度 | 内容 |
|---|---|
| 需求描述 | 三方/系统Native Development Kit应用需要发现USB设备、获得用户授权并建立连接后续自行ioctl传输。SDD设计先定三件事：调用方身份（Native Development Kit的C ABI，无ohos.permission前置）、权限（设备right弹窗体系）、同步/异步边界（RequestPermission是唯一异步点） |
| 涉及API | CAPI组：`OH_UsbManager_GetUsbDeviceList`/`OH_UsbManager_FreeUsbDeviceList`/`OH_UsbManager_HasPermission`/`OH_UsbManager_RequestPermission`/`OH_UsbManager_ConnectDevice`/`OH_UsbManager_GetFileDescriptor`/`OH_UsbManager_ClosePipe`（见 [usbmgr-Api.md](usbmgr-Api.md) CAPI节） |
| 用法骨架 | 见下方代码（对照 `test/native/service_unittest/src/ohusb_manager_capi_device_test.cpp`） |
| 约束检查点 | ①GetUsbDeviceList的返回结构必须整体Free，禁止逐字段free；②deviceName格式为 busNum-devAddr；③RequestPermission返回SUCCESS仅是受理，授权结果看回调result；④回调线程非调用线程；⑤ConnectDevice只需device的busNum/devAddress两个字段；⑥ClosePipe之后pipe失效，重复close返回SERVICE_EXCEPTION |
| 常见错误 | 表现：14400009内存不足 → 根因：设备多+字符串深分配，或忘记Free泄漏累积 → 正确做法：查询-使用-Free成对；表现：偶发14400004 → 根因：设备已拔出/服务未起 → 正确做法：重新枚举再重连 |

```cpp
#include <BasicServicesKit/ohusb_manager.h>

OH_UsbManager_UsbDevice *devices = nullptr;
uint32_t count = 0;
if (OH_UsbManager_GetUsbDeviceList(&devices, &count) != OH_USBMANAGER_SUCCESS) {
    return; // SERVICE_EXCEPTION / NO_MEMORY
}
for (uint32_t i = 0; i < count; ++i) {
    bool has = false;
    // deviceName 形如 "<busNum>-<devAddress>"
    if (OH_UsbManager_HasPermission(devices[i].name, &has) == OH_USBMANAGER_SUCCESS && !has) {
        // 异步弹窗：受理成功≠用户已授权，结果经回调送达
        OH_UsbManager_RequestPermission(devices[i].name,
            [](OH_UsbManager_ErrorCode ec, bool granted, void *ctx) {
                // 注意：回调不在调用线程
            }, nullptr);
    }
    OH_UsbManager_UsbPipe pipe = {devices[i].busNum, devices[i].devAddress};
    if (OH_UsbManager_ConnectDevice(&devices[i], &pipe) == OH_USBMANAGER_SUCCESS) {
        int32_t fd = -1;
        OH_UsbManager_GetFileDescriptor(&pipe, &fd); // fd 用于底层 ioctl 传输
        OH_UsbManager_ClosePipe(&pipe);
    }
}
OH_UsbManager_FreeUsbDeviceList(devices, count); // null/0 安全
```

## 场景：系统进程用C++ Inner API完成同步bulk读写

| 子维度 | 内容 |
|---|---|
| 需求描述 | 系统内部服务（或本仓NAPI/CAPI/Taihe实现层）需要对已授权设备做同步bulk传输。SDD先定：调用方身份（进程内直连libusbsrv_client，无IPC权限前置）、权限（服务端校验设备right）、同步边界（BulkTransfer全程阻塞调用线程） |
| 涉及API | USB服务客户端组：`GetDevices`/`HasRightEx`/`RequestRight`/`OpenDevice`/`ClaimInterface`/`BulkTransfer`/`ReleaseInterface`/`Close`；模型组：UsbDevice/USBConfig/UsbInterface/USBEndpoint（见 [usbmgr-Api.md](usbmgr-Api.md) USB服务客户端节与设备模型节） |
| 用法骨架 | 见下方代码（对照 `test/native/service_unittest/src/usb_core_test.cpp`、`test/native/service_unittest/src/usb_device_transfer_test.cpp`） |
| 约束检查点 | ①编译期须USB_MANAGER_FEATURE_HOST开启；②OpenDevice不做权限申请——无权限时服务端返回错误，须先HasRightEx/RequestRight；③claim的interface须来自该设备configs遍历（端点方向IN/OUT由address位0x80区分）；④timeout=0为无限等待，生产禁用；⑤USBDevicePipe非线程安全，单pipe串行调用；⑥Close后重开须重新claim |
| 常见错误 | 表现：UEC_INTERFACE_NO_INIT → 根因：SA 4201未起或IPC断连（death recipient触发ResetProxy）→ 正确做法：重试（下次调用自动重连）；表现：claim失败/UEC_INTERFACE_BUSY（JS面14400014）→ 根因：接口被内核驱动或另一进程占用 → 正确做法：UsbDetachKernelDriver或改claimInterfaceExclusive并处理onConflict；表现：bulk读零长 → 根因：端点方向弄反 → 正确做法：用USBEndpoint.GetDirection核对（usb_common.h DIR_MASK） |

```cpp
using namespace OHOS::USB;
UsbSrvClient &client = UsbSrvClient::GetInstance();
std::vector<UsbDevice> devices;
if (client.GetDevices(devices) != UEC_OK) { return; }

bool hasRight = false;
client.HasRightEx(devices[0].GetName(), hasRight);
if (!hasRight) {
    client.RequestRight(devices[0].GetName()); // 返回时弹窗流程已结束
}

USBDevicePipe pipe;
if (client.OpenDevice(devices[0], pipe) != UEC_OK) { return; }

USBConfig config; UsbInterface iface; USBEndpoint ep;
devices[0].GetConfig(0, config); // 越界返回 ERR_INVALID_VALUE
// ... 遍历 config.GetInterfaces() 选目标接口与其 endpoint（注意 IN/OUT 方向）

if (client.ClaimInterface(pipe, iface, false) == UEC_OK) {
    std::vector<uint8_t> buffer(512);
    int32_t ret = client.BulkTransfer(pipe, ep, buffer, 1000 /* ms，勿传0 */);
    client.ReleaseInterface(pipe, iface);
}
client.Close(pipe);
```

## 场景：应用提交异步等时/中断传输并接收回调

| 子维度 | 内容 |
|---|---|
| 需求描述 | 高吞吐或实时性需求（音频/视频类等时端点、HID类中断端点）不能走同步BulkTransfer，需要提交异步传输并在完成时回调。SDD先定：传输形态（UsbSubmitTransfer回调式 vs UsbRequest队列式——两者不互通）、缓冲策略（ashmem共享内存）、回调线程纪律 |
| 涉及API | USB服务客户端组：`UsbSubmitTransfer`（入参USBTransferInfo含endpoint/flags/type/timeOut/length/numIsoPackets）/`UsbCancelTransfer`；客户端IPC回调基类组：UsbdStubCallBack（OnTransferRead/WriteCallback带UsbIsoPacketDescriptor向量与userData）；等时/中断type值见usb_service.cpp的ISO/INTP type常量（见 [usbmgr-Api.md](usbmgr-Api.md) 客户端IPC回调基类节） |
| 用法骨架 | 见下方代码（对照 `test/native/service_unittest/src/usb_submit_transfer_isochronous_test.cpp`、`test/native/service_unittest/src/usb_submit_transfer_interrupt_test.cpp`、`test/native/service_unittest/src/usb_submit_transfer_bulk_test.cpp`） |
| 约束检查点 | ①回调在服务端IPC线程执行——禁止回调内重入USB API或阻塞；②memSize须>0且<512MB（usb_service.cpp:2243前置校验，越界返回UEC_SERVICE_INVALID_VALUE）；③取消不存在的传输返回14400011（JS面）；④JS侧对应usbSubmitTransfer/usbCancelTransfer，错误码14400007-14400012段（usb_napi_errors.h:44-49）；⑤资源占用（接口被另一客户端claim）返回14400007 |
| 常见错误 | 表现：提交即14400007 → 根因：同一endpoint已有在途传输，或接口未claim/被另一客户端占用 → 正确做法：先UsbCancelTransfer再重提；确保claim；表现：回调status非0 → 根因：HDI/内核错误透传（设备拔出、总线错误）→ 正确做法：按status分支处理并释放本次载荷 |

```cpp
class MyTransferCb : public OHOS::USB::UsbdStubCallBack {
public:
    int32_t OnTransferReadCallback(int32_t status, int32_t actLength,
        std::vector<HDI::Usb::V1_2::UsbIsoPacketDescriptor> &isoInfo, uint64_t userData) override
    {
        // IPC 线程：只做轻量记录，重活抛给业务线程
        return 0;
    }
    int32_t OnTransferWriteCallback(int32_t, int32_t,
        std::vector<HDI::Usb::V1_2::UsbIsoPacketDescriptor> &, uint64_t) override { return 0; }
};

sptr<MyTransferCb> cb = sptr<MyTransferCb>::MakeSptr();
HDI::Usb::V1_2::USBTransferInfo info{};
info.endpoint = epAddr; info.type = 1 /* isochronous */;
info.timeOut = 1000; info.length = len; info.numIsoPackets = packets;
sptr<Ashmem> ashmem; // 服务端要求的共享内存缓冲
int32_t ret = client.UsbSubmitTransfer(pipe, info,
    [cb](const TransferCallbackInfo &ci,
         const std::vector<HDI::Usb::V1_2::UsbIsoPacketDescriptor> &iso, uint64_t ud) {
        // TransferCallback 形态：完成/出错时触发
    }, ashmem);
// 出错路径：int32_t ep = epAddr; client.UsbCancelTransfer(pipe, ep);
```

## 场景：应用接入USB串口设备

| 子维度 | 内容 |
|---|---|
| 需求描述 | 应用与USB串口外设（工控/POS/调试器类）收发数据。SDD先定：调用面（ArkTS `@ohos.usbManager.serial` 或C++ UsbSrvClient串口面）、权限（serial right弹窗/系统授予）、同步边界（read/write有同步与异步两种形态） |
| 涉及API | 串口面（IDL无宏恒编入）：`SerialGetPortList`/`HasSerialRight`/`RequestSerialRight`/`SerialOpen`/`SerialSetAttribute`/`SerialRead`/`SerialWrite`/`SerialClose`（系统授予侧 `AddSerialRight`/`CancelSerialRight`）；NAPI侧13函数（serial_info.cpp）；类型组UsbSerialPort/UsbSerialAttr（见 [usbmgr-Api.md](usbmgr-Api.md) 串口数据类型节与NAPI三模块节） |
| 用法骨架 | 见下方代码（对照 `test/native/serial/src/serial_test.cpp`、`test/native/serial/src/serial_right_test.cpp`、`test/native/js_unittest/usb_serial_js_test/UsbSerialJsTest.js`） |
| 约束检查点 | ①串口定位键是portId（非busNum+devAddr，两域勿混）；②read≤64KB、write≤200KB（usb_service.cpp:72-73，越界UEC_SERIAL_IO_EXCEPTION/INVALID_VALUE）；③会话独占：端口被占31400004、未开就读写31400005、重复open/close对应UEC_SERIAL_PORT_REPEAT_*；④serial权限独立于设备权限（先requestSerialRight）；⑤无权限报31400002（提示先request）；⑥JS侧同步方法为readSync/writeSync，异步read/write为Promise |
| 常见错误 | 表现：31400003 port not exist → 根因：portId来自旧列表（设备已拔）→ 正确做法：重新getPortList；表现：31400006超时 → 根因：timeout内无数据/对端不回 → 正确做法：按需调timeout并做超时重试；表现：31400007 IO exception → 根因：传输被取消或设备给出超量数据（serial_napi_errors.h:57-59注释）→ 正确做法：按异常分支复位会话 |

```ts
import serial from '@ohos.usbManager.serial';

const ports: Array<serial.UsbSerialPort> = await serial.getPortList();
if (ports.length === 0) { return; }
const portId: number = ports[0].portId;

const granted = await serial.requestSerialRight(portId); // 弹窗；返回即流程结束
if (!granted) { return; }

await serial.open(portId); // 会话独占
await serial.setAttribute(portId, { baudRate: 115200, dataBits: 8, stopBits: 1, parity: 0 });

const data: Array<number> = await serial.read(portId, 1024, 500 /* timeout ms */);
await serial.write(portId, payload, payload.length, 500);

await serial.close(portId); // 重复 close 报错；进程死亡由服务端 death monitor 兜底清理
```

```cpp
// C++ 形态（同面）：UsbSrvClient::GetInstance().SerialGetPortList / SerialOpen /
// SerialSetAttribute / SerialRead / SerialWrite / SerialClose
```

## 场景：跨进程客户端订阅设备连接事件

| 子维度 | 内容 |
|---|---|
| 需求描述 | 系统进程需要在设备插拔时得到通知（而非轮询GetDevices），用于驱动业务流程。SDD先定：订阅通道（IDL回调IUsbConnectionCallback——服务端主动推送，区别于本进程内查询）、通知粒度（带uid与bundleName的按应用通知）、生命周期（注册/注销/进程死亡兜底） |
| 涉及API | USB服务客户端组：`RegisterConnectionListener`/`UnRegisterConnectionListener`；SA IPC契约组：IUsbConnectionCallback（oneway OnDeviceConnected/OnDeviceDisconnected(device, uid, bundleName)）（见 [usbmgr-Api.md](usbmgr-Api.md) USB服务客户端节与SA IPC契约节） |
| 用法骨架 | 见下方代码（IDL契约 `interfaces/innerkits/IUsbConnectionCallback.idl`；fuzz佐证 `test/fuzztest/usbmgrregconnectionlistener_fuzzer`） |
| 约束检查点 | ①回调oneway异步、在IPC线程触发——轻处理；②通知按uid+bundleName定向（服务端connectionNotifier过滤），注册方仅收到与己相关的设备事件；③客户端进程死亡由服务端死亡哨兵清理注册（deviceListener death recipient）；④注销须传同一callback对象；⑤需USB_MANAGER_FEATURE_HOST |
| 常见错误 | 表现：注册后收不到事件 → 根因：事件按uid/bundleName定向，调用方身份与预期不符，或设备事件发生在注册前 → 正确做法：核对调用进程uid，插拔复测；表现：重复回调 → 根因：同一listener重复注册 → 正确做法：注册前查重、注销配对 |

```cpp
using namespace OHOS::USB;
// 回调骨架：idl 工具生成 IUsbConnectionCallback proxy 侧接口
class ConnListener : public IUsbConnectionCallbackStub { // 生成骨架的客户端实现基类
public:
    void OnDeviceConnected(UsbDevice &device, int32_t uid, std::string &bundleName) override
    {
        // IPC 线程：转发到业务队列后立即返回（oneway）
    }
    void OnDeviceDisconnected(UsbDevice &device, int32_t uid, std::string &bundleName) override {}
};

sptr<ConnListener> listener = sptr<ConnListener>::MakeSptr();
UsbSrvClient::GetInstance().RegisterConnectionListener(listener);
// ... 业务期 ...
UsbSrvClient::GetInstance().UnRegisterConnectionListener(listener);
```
