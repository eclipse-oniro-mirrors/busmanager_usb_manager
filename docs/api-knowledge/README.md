# usb_manager API知识库

面向SDD需求开发的API知识导航，回答四类问题：本模块**提供哪些API**、每个API的**契约与约束**、典型需求场景**如何组合API**、新增/修改API要遵守**什么规范**。模块内部实现机制见兄弟目录 [knowledge/](../knowledge/)——两者互补：knowledge解释"内部怎么实现"，本目录解释"API怎么用、怎么改"。文档前缀沿用knowledge体系的 `usbmgr-` 前缀（对应模块名 usb_manager）。

> 源码基线：`9027258f9214437b8216613106c9030264957609`。
> 生成日期：2026-12-09 | 代码路径均相对仓根解析
> 文档与源码冲突时以源码为准，并应同步更新本目录文档。

## 按问题路由

| 问题 | 先读 |
|---|---|
| 本模块对外有哪些API面？各面的消费者与稳定性？ | [API清单](api-inventory.md) |
| 某个API的签名、语义、错误码、线程与权限约束？ | [API实体知识](usbmgr-Api.md) |
| 一类需求场景应组合哪些API？用法骨架是什么？ | [API场景用法](usbmgr-Api-Usage.md) |
| 新增/修改API的命名、错误码、兼容性与评审要求？ | [API设计与变更约束](api-conventions.md) |

## 常用直查

| 要查的面 | 直达 |
|---|---|
| 系统进程C++接入（约80方法门面） | [usbmgr-Api.md](usbmgr-Api.md) USB服务客户端（UsbSrvClient）节 |
| SA 4201线序契约（IUsbServer.idl 74方法） | [usbmgr-Api.md](usbmgr-Api.md) SA IPC契约（IUsbServer）节 |
| NDK（Native Development Kit）应用接入（BasicServicesKit 7函数） | [usbmgr-Api.md](usbmgr-Api.md) CAPI（ohusb_manager）节 |
| ArkTS应用接入（usbManager/serial/usb三模块+Taihe） | [usbmgr-Api.md](usbmgr-Api.md) NAPI三模块节、Taihe（ANI）面节 |
| 错误码速查（UEC_*/14400xxx/31400xxx/OH_USBMANAGER_*） | [api-conventions.md](api-conventions.md) 错误码节 |
| 特性开关与编译裁剪 | [usbmgr-Api.md](usbmgr-Api.md) 配置与特性声明节 |

## 与既有知识目录的关系

| 依赖 | 说明 |
|---|---|
| [../knowledge/](../knowledge/) | 术语表、架构、业务实体与技术机制；本目录涉及其术语时直接链接，不重复定义（如 [术语表](../knowledge/glossary.md)、[技术机制](../knowledge/usbmgr-Technology.md)） |
| AGENTS.md | 代码修改的路由入口；本目录可作为其中"API知识路由"的补充章节 |
| bundle.json / `usbmgr.gni` | API面的事实来源之一；清单以 `interfaces` 实际目录为准，声明与目录不一致时已在本目录注明（见遗留声明差异：AGENTS.md将IDL位置写作 services/zidl，实际在 interfaces/innerkits） |

## 维护规则

- **变更同步**：新增/修改/删除API（头文件、IDL、taihe、NAPI导出、IPC线序、配置格式）的代码合入时，同步更新对应条目；[API清单](api-inventory.md)每个大版本后复查一次。
- **基线更新**：整目录重新生成时刷新基线commit与生成日期；单条目维护不动基线，但在条目内注明核实日期。
- **禁止编造**：所有条目必须落到真实代码路径；无法定位来源的写"待核实"并说明原因，不得臆测。
