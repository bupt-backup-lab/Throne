# Throne 定制分支说明（使用指南 · 工作原理 · 开发文档 · 上游同步维护）

对应分支：`feat/custom-features`（基于最新 `dev` 分支 `e554f468`）

本分支在原版最新 `dev` 代码基础上重新集成了全部定制功能，并保留上游最新特性（包括**允许将节点直接复制/粘贴/导入/移动到订阅分组**）。定制部分全部采用**最小侵入式设计**——不修改 `sing-box` / `xray-core` 协议栈，也不改动 `libcore.proto` RPC 协议——在满足日常使用的同时，最大化降低后续同步上游代码时的合并冲突成本。

---

## 目录
- [一、功能清单与使用说明](#一功能清单与使用说明)
  - [1. 节点列表左上角恢复顺序 + 保存当前顺序](#1-节点列表左上角恢复顺序--保存当前顺序)
  - [2. 右键一级菜单 Delete 下方新增测速与延迟测试](#2-右键一级菜单-delete-下方新增测速与延迟测试)
  - [3. 支持 SSR / Goflyway / Juicity（通过 Extra Core）](#3-支持-ssr--goflyway--juicity通过-extra-core)
  - [4. 直接复制 / 导入 / 移动节点到订阅分组](#4-直接复制--导入--移动节点到订阅分组)
- [二、SSR / Juicity 节点测延迟与测速使用方式（Route B）](#二ssr--juicity-节点测延迟与测速使用方式route-b)
- [三、工作原理与原生节点对比（TUN / 系统代理 / 路由 / 链式代理 / allow-lan）](#三工作原理与原生节点对比tun--系统代理--路由--链式代理--allow-lan)
- [四、已知限制与排错 FAQ](#四已知限制与排错-faq)
- [五、开发文档（改动清单与架构说明）](#五开发文档改动清单与架构说明)
- [六、如何跟踪上游仓库持续维护](#六如何跟踪上游仓库持续维护)
- [七、如何通过 GitHub Actions 自动打包与发布](#七如何通过-github-actions-自动打包与发布)

---

## 一、功能清单与使用说明

### 1. 节点列表左上角恢复顺序 + 保存当前顺序

#### 解决的问题
* Qt 表格控件默认将**左上角空白方块**（行号与表头交叉处）绑定为“全选（Select All）”，点一下会把所有节点全选，容易误操作，且无法像旧版那样一键还原顺序。
* 鼠标拖拽行可以调整自定义顺序，但如果通过表头列（如按延迟、名称、流量）排完序后想把当前排序直接“固化”为以后默认顺序，原版缺少显式保存入口。

#### 操作方式
* **保存整理后的顺序**：
  * **方式一**：右键点击表格**左上角按钮** → **保存当前顺序（Save current order）**。
  * **方式二**：右键点击任意**列表头**（如 `Type` / `Address` / `Name` / `Latency`）→ **保存当前顺序（Save current order）**。
  * 保存动作会把当前显示的节点顺序写入当前分组的 `custom_order` 与 `profiles` 并清零列排序状态，重启软件后依然生效。
  * 注：普通状态下直接鼠标拖拽行仍然会自动保存排序结果。
* **一键恢复到保存好的顺序**：
  * **左键点击左上角按钮**：立即清除当前列排序指示器并恢复到已保存顺序。
  * 也可以右键左上角按钮 → **恢复已保存顺序（Restore saved order）**，或在列排序激活时右键列头 → `Restore original order`。
* **需要全选节点时**：
  * 右键左上角按钮 → **全选（Select all）**，或者在节点表格区域直接按键盘快捷键 `Ctrl+A`。

---

### 2. 右键一级菜单 `Delete` 下方新增测速与延迟测试

* 保留原有的 **Test（测试）** 二级菜单及其中所有项目（URL test、Speed test、Service check、Exit IP、Resolve domain、Stop testing、Clear results）完全不变；
* 在节点右键**一级菜单**的 **Delete（删除）** 下方新增一条分隔线，并在其下方直接放置：
  * **URL test**（`Ctrl+Shift+S`）
  * **Speed test**（`Ctrl+Shift+P`）
* 选中单个或多个节点后，右键即可直接在一级菜单点选测延迟或测速，启用条件和快捷键与二级菜单保持一致。

---

### 3. 支持 SSR / Goflyway / Juicity（通过 Extra Core）

#### 实现方式概述
原版 Throne 依赖 `sing-box` 与 `xray-core`，而上游这两个内核未内置 SSR、Goflyway 和 Juicity。本分支通过 Throne 原生的 **`Extra Core`（额外核心）** 机制来运行外部轻量级官方客户端：
* **`ssr://` 链接**：复制粘贴/订阅自动解析并生成 **`MetaCubeX/mihomo`** 兼容的最小 JSON 配置（仅包含单个 `ssr` 代理节点、`socks-port` 本地监听与 `"MATCH,PROXY"`，不依赖任何 GeoIP/MMDB/SRS 数据库文件），启动参数为 `-f %s`。
* **`Goflyway`（`goflyway://` 链接 + 新建节点表单）**：支持直接复制粘贴/订阅解析 `goflyway://密码@地址:端口?mode=http#名称`（`mode` 支持 `http` / `cf`）并支持导出分享链接；也支持在 **新建节点（New profile） → 类型选 `Extra Core (Goflyway)`** 手工填写位置名称、服务器 IP、端口、密码和客户端协议（`HTTP` 或 `CDN (cf://)`），自动生成命令行参数（`-up=... -k=... -l=...`），无需手工编写 JSON 或命令行参数。
* **`juicity://` 链接**：复制粘贴/订阅自动解析并生成 **`juicity/juicity`（`juicity-client`）** 官方 JSON 配置，启动参数为 `run -c %s`。

#### 第一步：下载外部核心程序
各核心均可从官方 GitHub Releases 下载并放在固定目录中：
1. **SSR（使用 `mihomo` 官方内核）**：
   * 下载地址：[MetaCubeX/mihomo Releases](https://github.com/MetaCubeX/mihomo/releases)
   * Windows 推荐文件：`mihomo-windows-amd64-v3-*.zip` 或 `mihomo-windows-amd64-*.zip`（老旧 CPU 可选 `compatible` 版本），解压出单文件可执行程序（可重命名为 `mihomo.exe`）。
   * 注意：`shadowsocksrr/shadowsocksr-csharp` 是独立桌面 GUI 程序，不支持命令行 `-f`/`-c` 静默读取配置，**不能**用于 Extra Core。
2. **Goflyway（使用命令行版 `goflyway.exe` v1.x）**：
   * 下载地址：[coyove/goflyway Releases](https://github.com/coyove/goflyway/releases)（选择带 `-up`/`-k`/`-l` 参数的 v1 命令行客户端，如 `v1.3.0a` 对应的 Windows `goflyway.exe`）。
   * 注意：第三方带界面的 `GoflywayTools.exe` 是桌面 GUI 壳，不能作为无界面外部核心托管；`v2.0.0` 重写版参数格式不同，请使用 v1 客户端。
3. **Juicity（使用 `juicity-client`）**：
   * 下载地址：[juicity/juicity Releases](https://github.com/juicity/juicity/releases)
   * Windows 选择 `juicity-windows-x86_64.zip`（或对应架构），解压出 **`juicity-client.exe`**（切勿误选 `juicity-server.exe`）。

#### 第二步：在 Throne 中配置一次全局路径
1. 打开 Throne → **Settings（设置） → Core（核心）**；
2. 找到 **Extra Core (SSR / Goflyway / Juicity)** 区域（按此顺序排列）：
   * **SSR Core Path**：选择 `mihomo.exe`；
   * **Goflyway Core Path**：选择命令行版 `goflyway.exe`；
   * **Juicity Core Path**：选择 `juicity-client.exe`；
   * **Local SOCKS Port**：默认 `10810`（作为内部与 Throne 通信的本地 SOCKS5 端口；请确保不与 Mixed 入站端口 `2080`、内置 DNS 端口或本机其他软件端口冲突）。
3. 点击确定保存。

> 提示：**先导入/新建节点、再配核心路径**也完全没问题！只要节点的 `Core path` 保持留空（界面显示灰色提示 `Using Settings > Core...`），启动时会自动读取全局设置中的核心路径；如果某个节点想单独指定不同版本的可执行文件，也可以在该节点编辑窗口中手动填写覆盖路径。

#### 第三步：导入链接或新建节点
* **SSR / Goflyway / Juicity（复制链接即用）**：
  * 复制任意 `ssr://...`、`goflyway://...` 或 `juicity://...` 链接，在主界面按 `Ctrl+V`（或右键空白处 → 从剪贴板添加）；
  * 节点列表中会生成 `Extra Core (SSR)`、`Extra Core (Goflyway)` 或 `Extra Core (Juicity)`：其中 SSR / Juicity 双击编辑时右侧提供 **JSON Editor**（修改 `Socks port` / `Socks address` 会自动同步更新 SSR 的 `socks-port` / `bind-address`）；Goflyway 双击则进入专用表单，且支持直接复制/生成 `goflyway://` 分享链接。
* **Goflyway（也可通过新建节点表单手工创建）**：
  * 点击顶部 **Program / Profiles → New profile**，**Type（类型）** 选择 **`Extra Core (Goflyway)`**；
  * 依次填入：
    * **Name**（位置备注，如 `洛杉矶`）
    * **Server**（IP / 域名，如 `198.200.34.100`）
    * **Port**（端口，如 `12345`）
    * **Password**（密码，如 `github.com/Alvin9999-newpac/fanqiang`）
    * **Protocol**（`HTTP` 或 `CDN (cf://)`，选择 CDN 时会自动在 `-up` 地址前拼上 `cf://`）
  * 点击 **OK** 即可在列表看到 `Extra Core (Goflyway)` 及服务器地址端口，后续双击也可随时修改任意字段。

---

### 4. 直接复制 / 导入 / 移动节点到订阅分组

* **功能说明**：原版近期一度在 `Engine::ImportService::CheckTarget` 中拦截了向订阅分组（`!group->url.isEmpty()`）粘贴/导入节点的操作并弹出 `This group is a subscription: its next update removes profiles imported into it.` 提示框。
* **当前行为**：同步至最新上游 `dev`（包含上游提交 `6db245b3`）后，已重新放开对订阅分组的限制：
  * 可直接在**订阅分组**中通过 `Ctrl+V` / 右键 **Add from clipboard**、文件导入或深链导入节点（包含 `ssr://`、`juicity://` 等全部链接格式），不再弹窗拦截；
  * 右键菜单 **Move to group（移动到分组）** 同样支持将其他分组的节点移动到订阅分组（仅在该订阅分组正在更新期间返回忙状态保护）。
* **使用提示**：手动导入/移动到订阅分组的节点在下一次**更新订阅**时，仍会按订阅刷新规则处理（开启 `Clear profiles` 或不在新订阅列表中的节点会被清理/替换；若勾选了分组的 `keep_working` 且节点可用则可能保留）。

---

## 二、SSR / Juicity 节点测延迟与测速使用方式（Route B）

原版 Throne 在批量测试引擎（`BuildTestConfig`）中会直接跳过所有 `Extra Core` 节点并输出 `Skipping extra-core conf`，因此直接选中未启动的 `Extra Core` 节点右键测速会跳过、表格没有任何延迟/速度数值。

本分支采用**最小侵入的 Route B 方案**解决了交互问题：

### 正确测延迟 / 测速步骤
1. **先启动该节点**：选中 `Extra Core (SSR)` 或 `Extra Core (Juicity)` 节点，按回车键或点击顶部绿色启动按钮（▶），等待日志出现核心启动成功信息。
   * 说明：首次运行某个外部 exe 路径时，Throne 的安全机制会弹出一次运行确认框，允许即可。
2. **直接右键测延迟或测速**：
   * 右键该**正在运行中**的 `Extra Core` 节点 → 在 **Delete** 下方直接点击 **URL test**（`Ctrl+Shift+S`）或 **Speed test**（`Ctrl+Shift+P`）（或从 `Test` 二级菜单点选）。
   * 底层会自动通过 Go 内核的 `test_current = true` 对当前正在工作的代理通道发起 URL 延迟测试或 Speedtest 测速，并**自动把结果写回主列表该节点的 `Latency` / `Speed` 列中**，同时正常累计测速流量统计。
3. 如果节点**尚未启动**时直接右键点击 URL test / Speed test：
   * 日志栏会给出清晰中文/英文提示：`请先启动自定义核心配置 "..." 后再测延迟。` / `请先启动自定义核心配置 "..." 后再测速。`，而不会只打印一句含糊的 `Skipping extra-core conf`。
4. 你也可以同样使用工具栏 **Tools → Speedtest Current** 或底部状态栏点击测速。

### 为什么不能像 VLESS / SS 一样选中 10 个停止中的 SSR/Juicity 节点一起批量测速？
* 原生节点均运行在同一个 `sing-box` 进程内，测试器只需动态生成一个带多个 `outbound` 的临时配置即可同时并发测试 10~100 个节点。
* 而 `Extra Core` 依赖独立外部二进制进程（`mihomo.exe` / `juicity-client.exe`），如果要离线批量测试 N 个节点，就必须在测试期管理 N 个并发外部进程、动态分配 N 个不冲突的本地端口，并大改 `libcore.proto` 和 Go 端 `testenv`，这会带来很高的源码耦合度和上游同步冲突风险。
* 采用 Route B 只在当前激活节点上复用 Go 原生已有的 `test_current` 通道，做到了零内核/Protobuf 改动且可直接右键把结果写回当前行。

---

## 三、工作原理与原生节点对比（TUN / 系统代理 / 路由 / 链式代理 / allow-lan）

很多人会关心：通过 `Extra Core` 跑起来的 SSR 和 Juicity，和原生 `sing-box`/`xray` 节点在使用体验上到底有哪些一样、哪些不一样？

### 1. 流量链路图
当启动一个 `Extra Core (SSR)` 或 `Extra Core (Juicity)` 节点时，实际流量路径如下：

```text
[你的浏览器 / 软件 / TUN 虚拟网卡]
          │
          ▼
[Throne 主内核 sing-box]
  ├─ 入站：Mixed (默认 127.0.0.1:2080) / System Proxy / TUN 网卡
  ├─ DNS 解析与路由引擎：根据 Throne 的 Routing 分流规则（直连 / 拦截 / 代理）
  └─ 命中「代理」的流量 ──► 转发到本地 outbound: socks5://127.0.0.1:10810
                                    │
                                    ▼
                     [外部进程：mihomo.exe 或 juicity-client.exe]
                                    │  (配置中 MATCH,PROXY 纯转发，无额外规则)
                                    ▼
                        [远端 SSR / Juicity 服务器]
```

为了防止流量在 TUN 模式下死循环，Throne 在生成 `sing-box` 路由表时（`generate_route.cpp`）会自动为外部核心的可执行文件路径注入一条高优先级的 `process_path -> direct` 直连规则。

### 2. 与原生节点能力对照表

| 特性 / 场景 | 是否支持 | 详细说明 |
| :--- | :---: | :--- |
| **系统代理（System Proxy）** | **支持** | 与原生节点完全一致。系统/浏览器连接 Throne 的 Mixed 端口，经过 `sing-box` 分流后走 `10810` 转发出去。 |
| **TUN 模式（虚拟网卡全局/规则接管）** | **支持** | 与原生节点完全一致。`sing-box` 接管 TUN 流量后分流给外部核心，并自动对其 exe 进程放行直连，防止回环。 |
| **Throne 路由规则、分流、绕过大陆、自定义 DNS** | **支持** | **全部由 Throne 的 `sing-box` 统一处理**。直连和拦截流量不会进入 `mihomo` / `juicity-client`；`mihomo` 内部仅保留最简 `MATCH,PROXY` 当作纯隧道出口。 |
| **流量统计与实时速度图 / 连接表** | **支持** | 流量仍经过 `sing-box`，因此主界面的流量图、Connections 连接面板和节点流量统计全部正常显示。 |
| **链式代理（Chain）** | **有限支持** | 在 `generate_chain.cpp` 中有限制：**一个链里最多只能放 1 个 Extra Core，且只能放在最后一跳（链编辑界面的最顶部 / Final Hop）**。流量顺序为 `你的电脑 → sing-box 前置跳 → Extra Core → 远端` 是不允许反向嵌套的，目前机制只允许 `Extra Core` 作为终端出口接入，且不能把前面的节点当做外部 exe 的前置跳代理。 |
| **Auto Selector（自动选择 / 故障转移池）** | **不支持** | Go 端同一时刻只维护一个全局外部进程槽位，因此 `Extra Core` 节点无法放入 `Auto Selector` 池中轮询。 |
| **单节点右键延迟 / 测速** | **支持（先启动后测试）** | 启动节点后，可在一级右键菜单直接 `URL test` / `Speed test` 并更新表格当前行结果。 |
| **多选批量离线测延迟 / 测速 / Exit IP** | **不支持** | 批量构建会跳过未启动的 `Extra Core` 节点并在日志中给出提示。 |

### 3. 关于 `mihomo` JSON 中的 `"allow-lan": false` 与 `"bind-address": "127.0.0.1"`
很多用户看到编辑框中生成了这两行配置会产生疑问：**“如果我在 Throne 里开启了局域网共享，这里写 `false` 和 `127.0.0.1` 是不是会拦截局域网设备？”**

**答案是：不会，应该保持默认值，以 Throne 软件设置为准。** 原因如下：
1. **局域网设备访问的是 Throne 的入站端口（如 `2080`）**，由 **Throne → Settings → Inbound（入站设置）中的监听地址**（`127.0.0.1` 或 `0.0.0.0` / 开启 Allow LAN）决定外部设备能否连进来。
2. `mihomo` JSON 中的 `"allow-lan": false`、`"bind-address": "127.0.0.1"` 和 `"socks-port": 10810` 控制的是 **“内部中转桥梁端口（10810）”**：只有本机运行的 `Throne / sing-box` 会去连这个 `10810` 端口。
3. 把 `10810` 绑定在 `127.0.0.1`、关闭 `mihomo` 的 `allow-lan`，恰恰可以避免一个无认证的内部 SOCKS5 端口被暴露到局域网引发安全风险；局域网其他设备通过 Throne 的 Mixed 端口接入后，同样能通过本机回环转给 `mihomo` 正常上网。

---

## 四、已知限制与排错 FAQ

1. **导入订阅里的 Clash YAML 格式 SSR/Juicity 节点没反应？**
   * 目前仅在 `SubscriptionParser::link()` 实现了基于 URL Scheme 的 `ssr://` 和 `juicity://` 链接解析。若订阅返回的是 Clash YAML 且其中包含 `type: ssr` 或 `type: juicity`，当前仍会按不支持的 Clash 类型处理。如果服务端支持 base64 节点列表订阅（每行一个 `ssr://...` / `juicity://...`），即可直接识别导入。
2. **启动提示 `Extra Core path is not set` 或文件不存在？**
   * 请检查 **Settings → Core → Extra Core (SSR / Goflyway / Juicity)** 是否已正确选择对应的 `.exe` 文件，且文件名没有多出额外的压缩包后缀或路径被移动。
3. **启动后 `mihomo` 报错端口被占用，或与旧 Clash 配置冲突？**
   * 可在 **Settings → Core** 将 `Local SOCKS Port` 从默认 `10810` 改为其他未占用端口（如 `10812`），新导入的节点会自动使用新端口；已存在的旧节点可双击编辑修改 `Socks port` 后点 OK（保存时会自动同步 JSON 里的 `socks-port`）。
   * 若本机 `%USERPROFILE%\.config\mihomo` 目录曾存放过其他规则/缓存导致异常，可在节点编辑界面的 `Args` 字段补充 `-d %s_dir` 或指定一个空目录（一般极少需要）。
4. **开启 TUN 模式后出现断网或外部 exe 一直重连？**
   * 确保在 `Settings → Core` 填写的是最终真实的 `.exe` 路径而不是快捷方式 `.lnk`。Throne 通过配置中的 `ResolvedExtraCorePath()` 注入 `process_path` 直连防回环规则。
5. **点右键测试一直显示失败/超时，但实际能上外网？**
   * 检查是否先**启动**了该 `Extra Core` 节点；启动后等待几秒钟让外部内核完成握手，再右键点 `URL test` / `Speed test`。如果节点本身不支持测试 URL（默认探测地址被墙或服务器本身已失效），也会返回超时错误。

---

## 五、开发文档（改动清单与架构说明）

### 1. 修改与新增文件总览

| 模块 | 文件 | 修改内容 |
| :--- | :--- | :--- |
| 节点顺序数据层 | `include/database/entities/Group.h`<br>`src/database/entities/Group.cpp` | 新增 `Group::SaveCurrentOrder()`，将 `DisplayedProfiles()` 固化到 `custom_order` 与 `profiles` 并清零 `sort`。 |
| 表格左上角交互 | `include/ui/utils/ProfilesTableView.h`<br>`src/ui/utils/ProfilesTableView.cpp` | 查找表格内置 `QAbstractButton`（`QTableCornerButton`），断开默认 `selectAll()`，转发 `cornerClicked` 与 `cornerContextMenuRequested`。 |
| 主窗口交互与菜单 | `include/ui/mainwindow.h`<br>`src/ui/mainWindow/mainwindow_view.cpp`<br>`src/ui/mainWindow/mainwindow_setup.cpp`<br>`include/ui/mainwindow.ui` | 新增 `MainWindow::saveCurrentOrder()`；绑定左上角左键（恢复顺序）与右键菜单（恢复/保存/全选）；列头菜单新增保存入口；`menu_server` 在 `menu_delete` 下方直接加入分隔线、`actionUrl_Test_Selected` 与 `actionSpeedtest_Selected`。 |
| Go 核心扩展支持 | `core/internal/process/process.go`<br>`core/internal/process/process_windows.go`<br>`core/internal/process/process_unix.go`<br>`core/internal/rpc/lifecycle.go` | `CreateExtraConfig` 在配置内容去除空白后以 `{` 或 `[` 开头时使用 `.json` 后缀生成临时文件（适配 `mihomo` 与 `juicity-client`）；参数展开同时支持 `%s` 与 `%config%`。 |
| Extra Core 扩展与链接解析 | `include/configs/outbounds/extracore.h`<br>`src/configs/outbounds/extracore.cpp`<br>`CMakeLists.txt` | 新增 `extraCorePreset`（`"ssr"` / `"goflyway"` / `"juicity"`）、`server` / `server_port` / `goflyway_key` / `goflyway_mode` 字段及 `DisplayAddress()`、`DisplayType()`、`ExportIdentity()`、`ExportToLink()`（Goflyway）、`ResolvedExtraCorePath()`、`BuildGoflywayArgs()`、`ExpandPlaceholders()`（支持 `%socks_port%`、`%socks_addr%`、`%server_addr%`、`%server_port%`）、`TryParseJuicityLink()`、`TryParseGoflywayLink()`、`TryParseSsrLink()`。针对存在 preset 但全局路径暂未设置的情况，导入校验降级为 `Warning` 以便“先导入后配路径”。 |
| 计划生成与订阅解析 | `src/configs/generate_plan.cpp`<br>`src/configs/sub/SubscriptionParser.cpp` | `generate_plan.cpp` 启动前验证 `ResolvedExtraCorePath()` 存在性并对参数/配置做占位符替换；`SubscriptionParser.cpp` 的 `Parser::link()` 增加 `juicity://`、`goflyway://` 与 `ssr://` 解析入口。 |
| Route B 右键测试支持 | `src/engine/tests/TestRunner.cpp` | 新增 `testRunnerIsExtraCoreProfile()`；`runUrlProbe` 补充设置 `req.test_current = target.testCurrent`；在 `runLatencyGroup` 与 `runSpeedTests` 中对已启动的 `Extra Core` 节点复用 `testCurrent = true` 执行测延迟和测速并写回当前节点行列，未启动或非实时场景输出明确指引日志且避免误触 `auto_clear_unavailable`。 |
| 设置与编辑界面 | `include/database/SettingsValues.h`<br>`src/database/SettingsSchema.cpp`<br>`include/ui/setting/dialog_basic_settings.ui`<br>`src/ui/setting/dialog_basic_settings.cpp`<br>`src/ui/profile/dialog_edit_profile.cpp`<br>`include/ui/profile/edit_extra_core.h`<br>`include/ui/profile/edit_extra_core.ui`<br>`src/ui/profile/edit_extra_core.cpp` | 设置按 SSR / Goflyway / Juicity 顺序增加 `extra_core_ssr_path`、`extra_core_goflyway_path`、`extra_core_juicity_path`、`extra_core_socks_port`；`DialogEditProfile` 新增 `Extra Core (Goflyway)` 类型并在保存 `Serverless` 节点时保留预设 `server`/`server_port`；`EditExtraCore` 支持 Goflyway 专用简洁表单及通用模式的 `JSON Editor` 按钮。 |
| 订阅分组导入支持 | `src/engine/services/ImportService.cpp`<br>`src/engine/services/ProfileService.cpp`<br>`src/ui/mainWindow/mainwindow_menus.cpp` | 通过跟踪上游最新 `dev`（提交 `6db245b3`），移除 `subscription_group` 拦截，直接支持复制/导入/移动节点到订阅分组，并在移动目标忙时返回 `busy` 保护。 |
| 多语言翻译 | `res/translations/zh_CN.ts`<br>`res/translations/ru_RU.ts`<br>`res/translations/fa_IR.ts` | 补充全部新增 UI 字符串与 `MainWindow` / `DialogBasicSettings` / `Validation` 翻译词条。 |
| CI 自动构建 | `.github/workflows/custom-windows-build.yml` | 新增面向 `feat/custom-features` 分支的 Windows x64 构建流程（含 `lint`、`translations`、`dashboard`、`build-go-windows`、`build-windows-amd64`）。 |

### 2. 分层边界与数据兼容性
* **Engine / UI 分层（`cmake/EngineBoundary.cmake`）**：所有位于 `src/engine/`、`src/configs/`、`src/database/` 的新增或修改代码严格遵守无 UI 头文件/符号隔离边界，不直接引用 `QtWidgets`、`QtGui` 或 `MainWindow`，文本翻译使用 `MainWindowTr`、`BasicSettingsTr` 与 `QCoreApplication::translate("Validation", ...)`。
* **数据库向后兼容**：配置仅通过 `SettingsSchema` 增量新增了 4 个键（`extra_core_ssr_path`、`extra_core_goflyway_path`、`extra_core_juicity_path`、`extra_core_socks_port`），节点复用原生 `"extracore"` 类型及既有字段，未破坏官方版数据库 Schema，可在定制版与原版之间无损切换或保留数据。

---

## 六、如何跟踪上游仓库持续维护

假设你的仓库 `origin` 指向你的 fork（`https://github.com/bupt-backup-lab/Throne`），上游原仓库为 `https://github.com/throneproj/Throne`：

### 1. 首次添加上游源
```bash
git remote add upstream https://github.com/throneproj/Throne.git
git fetch upstream
```

### 2. 日常同步上游更新（推荐 `rebase` 或 `merge`）
```bash
git checkout feat/custom-features
git fetch upstream

# 方式 A：Rebase（提交历史更清晰，把你的定制提交置于上游最新代码之上）
git rebase upstream/dev
git push --force-with-lease origin feat/custom-features

# 方式 B：Merge（不改写提交历史，直接合入上游更新）
git merge upstream/dev
git push origin feat/custom-features
```

### 3. 冲突高发点与处理建议
由于未修改 Go 核心测试通道、`libcore.proto` 和 `sing-box`，大多数上游版本都能无缝合入。若遇到冲突，通常仅集中在以下 3 类文件：
1. `res/translations/*.ts`：优先接受上游（`--theirs`）翻译变动，再把本分支新增的词条补到各自 `<context>` 尾部，并使用 `python3 script/check_translations.py` 检查是否漏词条或有重复。
2. `include/ui/mainwindow.ui` / `include/ui/setting/dialog_basic_settings.ui`：保留上游其它布局变更，在 XML 中保留 `actionUrl_Test_Selected`、`actionSpeedtest_Selected` 与 `extra_core_box` 块即可。
3. `CMakeLists.txt`：保留 `src/configs/outbounds/extracore.cpp` 这一行。
4. `src/engine/tests/TestRunner.cpp`：若上游重构了 `runLatencyGroup` 或 `runSpeedTests`，仅需在新循环体中重新接入 `testRunnerIsExtraCoreProfile` 的分流逻辑。

---

## 七、如何通过 GitHub Actions 自动打包与发布

### 方式一：本分支自带的自动编译工作流（推荐）
本分支自带 `.github/workflows/custom-windows-build.yml`：
1. **自动触发**：每次向 `feat/custom-features` 分支执行 `git push` 时会自动运行：
   * `lint`（CMake 架构边界与代码检查）
   * `translations`（多语言 `.ts` 完整性校验）
   * `dashboard` + `build-go-windows` + `build-windows-amd64`
2. **获取成品包**：
   * 进入 GitHub 仓库的 **Actions → Custom Build (Windows x64)** → 打开最近一次成功（绿色对勾）的运行记录 → 在页面底部的 **Artifacts** 下载 **`Throne-custom-windows-amd64`**（解压其中的 `Throne-*-windows-amd64.zip` 即可直接运行）。
3. **手动指定版本号编译**：
   * 在 **Custom Build (Windows x64)** 页面点击 **Run workflow**，填写自定义 `tag`（如 `1.4.5-custom.2`）即可。

### 方式二：手动触发原仓库多平台构建矩阵发布 Release
如果需要同时构建 Linux / macOS / 安装器并自动创建 GitHub Release，可手动运行 `.github/workflows/build.yml`（`Throne build matrix`）：
1. 确保 `CHANGELOG.md` 顶部存在对应版本号章节（如果只需 Artifacts 不发布 Release，可留空 `publish`）；
2. 进入 **Actions → Throne build matrix → Run workflow**，填写 `tag`，按需选择 `publish`（`p` 为 Pre-release，`r` 为正式 Release）。

### 方式三：Windows 本地手动编译（参考）
1. 准备环境：Visual Studio 2022（x64 MSVC）、CMake、Ninja、Go 1.27+、Qt 6.12.1、OpenSSL、7-Zip；
2. 编译 Go 核心：
   ```bash
   cd core
   go build -v -trimpath -ldflags "-w -s" -tags "with_clash_api,with_quic,with_wireguard,with_utls,with_dhcp,with_tailscale,with_openvpn,with_openconnect,badlinkname,tfogo_checklinkname0" -o ../deployment/ThroneCore.exe .
   ```
3. 编译 Qt 主程序：
   ```bash
   mkdir build && cd build
   curl -fLso srslist.h "https://raw.githubusercontent.com/throneproj/routeprofiles/rule-set/srslist.h"
   cmake -GNinja -DCMAKE_BUILD_TYPE=RelWithDebInfo ..
   ninja
   ```
4. 将 `Throne.exe`、`ThroneCore.exe`、Qt 运行库（`windeployqt`）及 `openssl` DLL 打包即可。
