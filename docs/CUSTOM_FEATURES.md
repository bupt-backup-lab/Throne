# Throne 定制分支说明与版本功能文档（`mainuse`）

> **当前主用分支**：`mainuse`（基于最新 `dev` 分支 `56cc656a` / 上游 `1.5.0`）
>
> 本分支整合了上游 `dev` 最新提交以及此前所有定制分支（`feat/order-menu-ssr-juicity`、`feat/goflyway-link-import`、`feat/custom-features`）的全部功能。定制部分采用**最小侵入式设计**——不修改 `sing-box` / `xray-core` 协议栈，也不改动 `libcore.proto` RPC 协议——在保证日常使用的同时，最大化降低后续同步上游代码时的合并冲突成本。
>
> **文档维护约定**：后续在 `mainuse` 分支中**每新增或修改一项功能、每发布一个版本**，都应同步登记在下方「[一、版本功能记录](#一版本功能记录什么版本增加了什么功能)」中，并按需补充使用说明与开发文件清单。

---

## 目录
- [一、版本功能记录（什么版本增加了什么功能）](#一版本功能记录什么版本增加了什么功能)
  - [记录模板（后续新增功能请按此格式追加）](#记录模板后续新增功能请按此格式追加)
- [二、功能清单与使用说明](#二功能清单与使用说明)
  - [1. 节点列表左上角恢复顺序 + 保存当前顺序](#1-节点列表左上角恢复顺序--保存当前顺序)
  - [2. 右键一级菜单 Delete 下方新增测速与延迟测试](#2-右键一级菜单-delete-下方新增测速与延迟测试)
  - [3. 支持 SSR / Goflyway / Juicity / Yamabiko（通过 Extra Core）](#3-支持-ssr--goflyway--juicity--yamabiko通过-extra-core)
  - [4. 直接复制 / 导入 / 移动节点到订阅分组](#4-直接复制--导入--移动节点到订阅分组)
- [三、SSR / Goflyway / Juicity / Yamabiko 节点测延迟与测速方式（Route B）](#三ssr--goflyway--juicity--yamabiko-节点测延迟与测速方式route-b)
- [四、工作原理与原生节点对比（TUN / 系统代理 / 路由 / 链式代理 / allow-lan）](#四工作原理与原生节点对比tun--系统代理--路由--链式代理--allow-lan)
- [五、已知限制与排错 FAQ](#五已知限制与排错-faq)
- [六、开发文档（改动清单与架构说明）](#六开发文档改动清单与架构说明)
- [七、后续维护：如何同步上游与持续记录新功能](#七后续维护如何同步上游与持续记录新功能)
- [八、如何编译与发布 Release](#八如何编译与发布-release)

---

## 一、版本功能记录（什么版本增加了什么功能）

### `v1.5.0-custom.2`（2026-12-30 · `mainuse`）
* **上游基线**：`dev`（`56cc656a`）
* **新增功能**：
  * **整合 Yamabiko / `tsubasa://`（方案 A）**：
    * 支持复制/订阅导入 `tsubasa://` 分享链接（兼容 `transport`、`obfs`、`look`、`sni`、`hello`、`via`、`ip`、`also`、`ports` 等全部参数），并支持右键分享再次导出 `tsubasa://` 链接；
    * 自动生成面向 Throne 的 `yamabiko.toml`（`mode = "proxy"` + `socks-listen = "%socks_addr%:%socks_port%"` + `password` + `exits` + `[route] domestic = "none"` + `[fec]`；因 `yamabiko` 在 `socks-listen` 模式下不支持 `nodes = [...]`），双击即可在节点编辑框直接修改 TOML 配置（如调整 `paths`、`transport`、`look` 或 `[obfs]`）；
    * **New profile** 新增 **`Extra Core (Yamabiko)`**，预置带注释的标准 `yamabiko.toml` 模板，无需分享链接也能直接编辑配置文件运行；
    * **Settings → Core** 新增 **Yamabiko Core Path**（`extra_core_yamabiko_path`）全局路径设置；
    * Go 端 `CreateExtraConfig` 支持识别 TOML 配置并生成 `.toml` 临时配置文件。
  * **GitHub Release 触发自动打包上传**：`.github/workflows/custom-windows-build.yml` 新增 `release: [published]` 触发器，在 GitHub Releases 页面手动创建并发布 Release（Target 选择 `mainuse`）时，会自动构建 `Throne-<tag>-windows-amd64.zip` 并挂载到该 Release 下。
* **优化与修复**：
  * **修复 Windows 下 Extra Core 子进程残留导致端口占用问题**：在 `process_windows.go` 中为 Extra Core 子进程（含提权降权路径）绑定带 `JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE` 的 Job Object，并在 `Process.Stop()` 中等待子进程完全退出与清理完成（最长 5 秒），防止切换节点或 `ThroneCore` 异常退出后 `yamabiko.exe` 等残留占用本地 SOCKS 端口。
* **涉及文件**：`core/internal/process/process.go`、`core/internal/process/process_unix.go`、`core/internal/process/process_windows.go`、`include/configs/outbounds/extracore.h`、`src/configs/outbounds/extracore.cpp`、`src/configs/sub/SubscriptionParser.cpp`、`include/database/SettingsValues.h`、`src/database/SettingsSchema.cpp`、`include/ui/setting/dialog_basic_settings.ui`、`src/ui/setting/dialog_basic_settings.cpp`、`src/ui/profile/dialog_edit_profile.cpp`、`src/ui/profile/edit_extra_core.cpp`、`res/translations/*.ts`、`.github/workflows/custom-windows-build.yml`

### `v1.5.0-custom.1`（整合版 · `mainuse`）
* **上游基线**：同步 `dev` 至 `56cc656a`（上游 `1.5.0` 系列最新提交），完整保留以下上游新特性：
  * 新增 NetBird、SSTP、Sudoku 协议支持；
  * URL 测试与自动选择器新增卡死/假连接检测（`Stalls`），运行中节点改用与 URL 测试一致的测量方式；
  * 支持 WireGuard 与 WARP MASQUE 握手经由其他节点代理（Proxy handshake through）；
  * 路由编辑器支持多选与撤销、连接面板记录近期关闭连接、支持 WireGuard `.conf` 导出、日志文件大小/数量/时间限制；
  * 支持直接复制 / 粘贴 / 导入 / 移动节点到订阅分组。
* **整合的定制功能**：
  1. **节点列表顺序保存与恢复**：表格左上角按钮改为一键恢复已保存顺序，右键左上角或任意列头支持 **Save current order（保存当前顺序）**；
  2. **右键一级菜单快捷测试**：在节点右键一级菜单 `Delete` 下方直接新增 **URL test** 与 **Speed test**（保留原有 `Test` 二级菜单及快捷键）；
  3. **SSR 支持（Extra Core + `mihomo`）**：支持 `ssr://` 链接复制/订阅导入，自动生成最小 `mihomo` JSON 配置并托管运行；
  4. **Juicity 支持（Extra Core + `juicity-client`）**：支持 `juicity://` 链接复制/订阅导入，自动生成 `juicity-client` JSON 配置并托管运行；
  5. **Goflyway 支持（Extra Core + 专用表单 + 链接导入/导出）**：支持 `goflyway://密码@地址:端口?mode=http#名称` 导入与分享导出，并在「新建节点 → `Extra Core (Goflyway)`」提供服务器/端口/密码/协议（`HTTP` / `CDN (cf://)`）专用编辑表单；
  6. **全局 Extra Core 设置页**：`Settings → Core` 新增 **Extra Core (SSR / Goflyway / Juicity)** 分组与统一默认本地 SOCKS5 端口（默认 `10810`）；
  7. **Extra Core 单节点测延迟 / 测速（Route B）**：适配 `1.5.0` 重构后的 `TestRunner::runBatches`，支持对运行中的 Extra Core 节点直接右键 URL test / Speed test 并写回表格结果，未启动或批量 Exit IP 测试时在日志给出清晰中文/英文提示；
  8. **CI 构建与 Release 发布支持**：更新 `.github/workflows/custom-windows-build.yml` 监听 `mainuse` 分支，并新增可选的 `publish` 参数支持一键发布 Windows x64 GitHub Release / Pre-release。

### 历史定制分支演进（已全部整合至 `mainuse`）
* **`feat/custom-features`（基线 `e554f468`）**：
  * `ca801ab9`：新增 `goflyway://` 链接解析与分享链接导出（`ExportToLink`），完善 `SubscriptionParser` 入口校验；
  * `fee82c8f`：将定制工作流与文档切换至 `feat/custom-features`。
* **`feat/order-menu-ssr-juicity` / `feat/goflyway-link-import`（已合入）**：
  * `57b75cfa`：新增 `Extra Core (Goflyway)` 新建/编辑表单及 `SSR / Goflyway / Juicity` 设置排列顺序；
  * `b77e713a`：调整设置界面顺序，将 `SSR` 置于 `Juicity` 之前；
  * `0bfe7f73`：实现 Extra Core URL/Speed 测试 Route B 方案；
  * `a0170828`：将 SSR 预设核心从独立客户端切换为 `MetaCubeX/mihomo`；
  * `6a23152b`：实现节点顺序保存/恢复、右键一级菜单测速/延迟、`ssr://` 与 `juicity://` 链接导入及 Windows 自动构建工作流。

### 记录模板（后续新增功能请按此格式追加）
```markdown
### `vX.Y.Z-custom.N`（YYYY-MM-DD）
* **上游基线**：`dev`（`<commit>`）
* **新增功能**：
  * **功能名称**：一句话说明用途、入口位置与支持格式/协议。
* **优化与修复**：
  * 说明本次调整的交互细节或 bug 修复。
* **涉及文件**：`path/to/file1`、`path/to/file2`
```

---

## 二、功能清单与使用说明

### 1. 节点列表左上角恢复顺序 + 保存当前顺序

#### 解决的问题
* Qt 表格控件默认将**左上角空白方块**（行号与表头交叉处）绑定为“全选（Select All）”，点一下会把所有节点全选，容易误操作，且无法一键还原顺序。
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
* 在节点右键**一级菜单**的最底部（`Add from clipboard` 与 `Select all` 下方）直接放置：
  * **URL test**（`Ctrl+Shift+S`）
  * **Speed test**（`Ctrl+Shift+P`）
* 选中单个或多个节点后，右键即可直接在一级菜单最底部点选测延迟或测速，启用条件和快捷键与二级菜单保持一致。

---

### 3. 支持 SSR / Goflyway / Juicity / Yamabiko（通过 Extra Core）

#### 实现方式概述
原版 Throne 依赖 `sing-box` 与 `xray-core`，而上游这两个内核未内置 SSR、Goflyway、Juicity 和 Yamabiko（`tsubasa`）。本分支通过 Throne 原生的 **`Extra Core`（额外核心）** 机制来运行外部轻量级官方客户端：
* **`ssr://` 链接**：复制粘贴/订阅自动解析并生成 **`MetaCubeX/mihomo`** 兼容的最小 JSON 配置（仅包含单个 `ssr` 代理节点、`socks-port` 本地监听与 `"MATCH,PROXY"`，不依赖任何 GeoIP/MMDB/SRS 数据库文件），启动参数为 `-f %s`。
* **`Goflyway`（`goflyway://` 链接 + 新建节点表单）**：支持直接复制粘贴/订阅解析 `goflyway://密码@地址:端口?mode=http#名称`（`mode` 支持 `http` / `cf`）并支持导出分享链接；也支持在 **新建节点（New profile） → 类型选 `Extra Core (Goflyway)`** 手工填写位置名称、服务器 IP、端口、密码和客户端协议（`HTTP` 或 `CDN (cf://)`），自动生成命令行参数（`-up=... -k=... -l=...`），无需手工编写 JSON 或命令行参数。
* **`juicity://` 链接**：复制粘贴/订阅自动解析并生成 **`juicity/juicity`（`juicity-client`）** 官方 JSON 配置，启动参数为 `run -c %s`。
* **`Yamabiko`（`tsubasa://` 链接 + 可编辑 `yamabiko.toml`）**：支持直接复制粘贴/订阅导入 `tsubasa://...` 链接（以及导出分享链接），自动生成 `mode = "proxy"` + `socks-listen` 的 `yamabiko.toml` 配置文件；也支持在 **New profile → `Extra Core (Yamabiko)`** 直接手写或修改 TOML 配置文件运行，启动参数为 `-config %s`。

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
4. **Yamabiko（使用 `yamabiko.exe`）**：
   * 下载地址：[AFK-in-RL/yamabiko Releases](https://github.com/AFK-in-RL/yamabiko/releases)
   * Windows 解压出 `yamabiko.exe`（若需要在配置中使用 `transport = "faketcp"` 或 `"faketcp-auto"`，需同时保留同目录下的 `WinDivert.dll` / `WinDivert64.sys` 并以管理员身份启动核心；普通 UDP + `obfs=tls` 或 `look=quic` 无需管理员权限）。
   * **服务端要求**：服务端 `tsubasa-tun` 必须开启 `-streams`（`streams = true`），推荐通过 `tsubasa-tun -mode server ... -streams -link 你的IP` 直接生成 `tsubasa://` 链接。

#### 第二步：在 Throne 中配置一次全局路径
1. 打开 Throne → **Settings（设置） → Core（核心）**；
2. 找到 **Extra Core (SSR / Goflyway / Juicity / Yamabiko)** 区域（按此顺序排列）：
   * **SSR Core Path**：选择 `mihomo.exe`；
   * **Goflyway Core Path**：选择命令行版 `goflyway.exe`；
   * **Juicity Core Path**：选择 `juicity-client.exe`；
   * **Yamabiko Core Path**：选择 `yamabiko.exe`；
   * **Local SOCKS Port**：默认 `10810`（作为内部与 Throne 通信的本地 SOCKS5 端口；请确保不与 Mixed 入站端口 `2080`、内置 DNS 端口或本机其他软件端口冲突）。
3. 点击确定保存。

> 提示：**先导入/新建节点、再配核心路径**也完全没问题！只要节点的 `Core path` 保持留空（界面显示灰色提示 `Using Settings > Core...`），启动时会自动读取全局设置中的核心路径；如果某个节点想单独指定不同版本的可执行文件，也可以在该节点编辑窗口中手动填写覆盖路径。

#### 第三步：导入链接或新建节点
* **SSR / Goflyway / Juicity / Yamabiko（复制链接即用）**：
  * 复制任意 `ssr://...`、`goflyway://...`、`juicity://...` 或 `tsubasa://...` 链接，在主界面按 `Ctrl+V`（或右键空白处 → 从剪贴板添加）；
  * 节点列表中会生成 `Extra Core (SSR)`、`Extra Core (Goflyway)`、`Extra Core (Juicity)` 或 `Extra Core (Yamabiko)`：
    * SSR / Juicity 双击编辑时右侧提供 **JSON Editor**（修改 `Socks port` / `Socks address` 会自动同步更新 SSR 的 `socks-port` / `bind-address`）；
    * Yamabiko 双击编辑时可在 Config 文本框直接编辑 `yamabiko.toml`（修改 `nodes` 中的 `tsubasa://` 链接或 `exits` 地址时，保存会自动同步主列表的服务器地址显示和 `Copy link` 分享导出）；
    * Goflyway 双击则进入专用表单，且支持直接复制/生成 `goflyway://` 分享链接。
* **Yamabiko（也可直接新建并编辑配置文件）**：
  * 点击顶部 **Program / Profiles → New profile**，**Type（类型）** 选择 **`Extra Core (Yamabiko)`**；
  * 默认参数已填好 `-config %s` 及 `mode = "proxy"`、`socks-listen = "%socks_addr%:%socks_port%"`、`password` + `exits` + `[route] domestic = "none"` 模板（注意 `yamabiko` 在 `socks-listen` 模式下不支持 `nodes = [...]`）；
  * 按需替换 `password`、`exits = ["exit=server:15300"]`，并可调整 `paths = 4`、`transport = "faketcp-auto"`、`look = "quic"` / `[obfs]`、`[fec]` 等完整 TOML 选项。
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

* **功能说明**：上游同步提交（`6db245b3`）已放开对订阅分组的限制，本分支已完整同步该特性：
  * 可直接在**订阅分组**中通过 `Ctrl+V` / 右键 **Add from clipboard**、文件导入或深链导入节点（包含 `ssr://`、`goflyway://`、`juicity://` 等全部链接格式），不再弹窗拦截；
  * 右键菜单 **Move to group（移动到分组）** 同样支持将其他分组的节点移动到订阅分组（仅在该订阅分组正在更新期间返回忙状态保护）。
* **使用提示**：手动导入/移动到订阅分组的节点在下一次**更新订阅**时，仍会按订阅刷新规则处理（开启 `Clear profiles` 或不在新订阅列表中的节点会被清理/替换；若勾选了分组的 `keep_working` 且节点可用则可能保留）。

---

## 三、SSR / Goflyway / Juicity / Yamabiko 节点测延迟与测速方式（Route B）

原版 Throne 在批量测试引擎（`BuildTestConfig`）中会直接跳过所有 `Extra Core` 节点并输出 `Skipping extra-core conf`，因此直接选中未启动的 `Extra Core` 节点右键测速会跳过、表格没有任何延迟/速度数值。

本分支采用**最小侵入的 Route B 方案**解决了交互问题：

### 正确测延迟 / 测速步骤
1. **先启动该节点**：选中 `Extra Core (SSR)`、`Extra Core (Goflyway)` 或 `Extra Core (Juicity)` 节点，按回车键或点击顶部绿色启动按钮（▶），等待日志出现核心启动成功信息。
   * 说明：首次运行某个外部 exe 路径时，Throne 的安全机制会弹出一次运行确认框，允许即可。
2. **直接右键测延迟或测速**：
   * 右键该**正在运行中**的 `Extra Core` 节点 → 在 **Delete** 下方直接点击 **URL test**（`Ctrl+Shift+S`）或 **Speed test**（`Ctrl+Shift+P`）（或从 `Test` 二级菜单点选）。
   * 底层会自动通过 Go 内核的 `test_current = true` 对当前正在工作的代理通道发起 URL 延迟测试或 Speedtest 测速，并**自动把结果写回主列表该节点的 `Latency` / `Speed` 列中**，同时正常累计测速流量统计。
3. 如果节点**尚未启动**时直接右键点击 URL test / Speed test：
   * 日志栏会给出清晰中文/英文提示：`请先启动自定义核心配置 "..." 后再测延迟。` / `请先启动自定义核心配置 "..." 后再测速。`，而不会只打印一句含糊的 `Skipping extra-core conf`。
4. 你也可以同样使用工具栏 **Tools → Speedtest Current** 或底部状态栏点击测速。

### 为什么不能像 VLESS / SS 一样选中 10 个停止中的 SSR/Goflyway/Juicity 节点一起批量测速？
* 原生节点均运行在同一个 `sing-box` 进程内，测试器只需动态生成一个带多个 `outbound` 的临时配置即可同时并发测试 10~100 个节点。
* 而 `Extra Core` 依赖独立外部二进制进程（`mihomo.exe` / `goflyway.exe` / `juicity-client.exe`），如果要离线批量测试 N 个节点，就必须在测试期管理 N 个并发外部进程、动态分配 N 个不冲突的本地端口，并大改 `libcore.proto` 和 Go 端 `testenv`，这会带来很高的源码耦合度和上游同步冲突风险。
* 采用 Route B 只在当前激活节点上复用 Go 原生已有的 `test_current` 通道，做到了零内核/Protobuf 改动且可直接右键把结果写回当前行。

---

## 四、工作原理与原生节点对比（TUN / 系统代理 / 路由 / 链式代理 / allow-lan）

### 1. 流量链路图
当启动一个 `Extra Core`（SSR / Goflyway / Juicity）节点时，实际流量路径如下：

```text
[你的浏览器 / 软件 / TUN 虚拟网卡]
          │
          ▼
[Throne 主内核 sing-box]
  ├─ 入站：Mixed (默认 127.0.0.1:2080) / System Proxy / TUN 网卡
  ├─ DNS 解析与路由引擎：根据 Throne 的 Network/Routing 分流规则（直连 / 拦截 / 代理）
  └─ 命中「代理」的流量 ──► 转发到本地 outbound: socks5://127.0.0.1:10810
                                    │
                                    ▼
             [外部进程：mihomo.exe / goflyway.exe / juicity-client.exe]
                                    │  (配置中 MATCH,PROXY 纯转发，无额外规则)
                                    ▼
                     [远端 SSR / Goflyway / Juicity 服务器]
```

为了防止流量在 TUN 模式下死循环，Throne 在生成 `sing-box` 路由表时（`generate_route.cpp`）会自动为外部核心的可执行文件路径注入一条高优先级的 `process_path -> direct` 直连规则。

### 2. 与原生节点能力对照表

| 特性 / 场景 | 是否支持 | 详细说明 |
| :--- | :---: | :--- |
| **系统代理（System Proxy）** | **支持** | 与原生节点完全一致。系统/浏览器连接 Throne 的 Mixed 端口，经过 `sing-box` 分流后走 `10810` 转发出去。 |
| **TUN 模式（虚拟网卡全局/规则接管）** | **支持** | 与原生节点完全一致。`sing-box` 接管 TUN 流量后分流给外部核心，并自动对其 exe 进程放行直连，防止回环。 |
| **Throne 路由规则、分流、绕过大陆、自定义 DNS** | **支持** | **全部由 Throne 的 `sing-box` 统一处理**。直连和拦截流量不会进入外部核心；`mihomo` 内部仅保留最简 `MATCH,PROXY` 当作纯隧道出口。 |
| **流量统计与实时速度图 / 连接表** | **支持** | 流量仍经过 `sing-box`，因此主界面的流量图、Connections 连接面板和节点流量统计全部正常显示。 |
| **链式代理（Chain）** | **有限支持** | 在 `generate_chain.cpp` 中有限制：**一个链里最多只能放 1 个 Extra Core，且只能放在最后一跳（链编辑界面的最顶部 / Final Hop）**。流量顺序为 `你的电脑 → sing-box 前置跳 → Extra Core → 远端` 是不允许的，目前机制只允许 `Extra Core` 作为终端出口接入，且不能把前面的节点当做外部 exe 的前置跳代理。 |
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

## 五、已知限制与排错 FAQ

1. **导入订阅里的 Clash YAML 格式 SSR/Juicity 节点没反应？**
   * 目前仅在 `SubscriptionParser::link()` 实现了基于 URL Scheme 的 `ssr://`、`goflyway://` 和 `juicity://` 链接解析。若订阅返回的是 Clash YAML 且其中包含 `type: ssr` 或 `type: juicity`，当前仍会按不支持的 Clash 类型处理。如果服务端支持 base64 节点列表订阅（每行一个 `ssr://...` / `juicity://...`），即可直接识别导入。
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

## 六、开发文档（改动清单与架构说明）

### 1. 修改与新增文件总览

| 模块 | 文件 | 修改内容 |
| :--- | :--- | :--- |
| 节点顺序数据层 | `include/database/entities/Group.h`<br>`src/database/entities/Group.cpp` | 新增 `Group::SaveCurrentOrder()`，将 `DisplayedProfiles()` 固化到 `custom_order` 与 `profiles` 并清零 `sort`。 |
| 表格左上角交互 | `include/ui/utils/ProfilesTableView.h`<br>`src/ui/utils/ProfilesTableView.cpp` | 查找表格内置 `QAbstractButton`（`QTableCornerButton`），断开默认 `selectAll()`，转发 `cornerClicked` 与 `cornerContextMenuRequested`。 |
| 主窗口交互与菜单 | `include/ui/mainwindow.h`<br>`src/ui/mainWindow/mainwindow_view.cpp`<br>`src/ui/mainWindow/mainwindow_setup.cpp`<br>`include/ui/mainwindow.ui` | 新增 `MainWindow::saveCurrentOrder()`；绑定左上角左键（恢复顺序）与右键菜单（恢复/保存/全选）；列头菜单新增保存入口；`menu_server` 在 `menu_delete` 下方直接加入分隔线、`actionUrl_Test_Selected` 与 `actionSpeedtest_Selected`（保留底部 `menu_add_from_clipboard` 与 `menu_select_all`）。 |
| Go 核心扩展支持 | `core/internal/process/process.go`<br>`core/internal/process/process_windows.go`<br>`core/internal/process/process_unix.go`<br>`core/internal/rpc/lifecycle.go` | `CreateExtraConfig` 对 JSON 内容使用 `.json` 后缀、对 Yamabiko TOML 内容使用 `.toml` 后缀生成临时文件；参数展开同时支持 `%s` 与 `%config%`。 |
| Extra Core 扩展与链接解析 | `include/configs/outbounds/extracore.h`<br>`src/configs/outbounds/extracore.cpp`<br>`CMakeLists.txt` | 新增 `extraCorePreset`（`"ssr"` / `"goflyway"` / `"juicity"` / `"yamabiko"`）、`server` / `server_port` / `goflyway_key` / `goflyway_mode` / `yamabikoShareLink` 字段及 `DisplayAddress()`、`DisplayType()`、`ExportIdentity()`、`ExportToLink()`（Goflyway / Yamabiko）、`ResolvedExtraCorePath()`、`BuildGoflywayArgs()`、`ExpandPlaceholders()`（支持 `%socks_port%`、`%socks_addr%`、`%server_addr%`、`%server_port%`）、`TryParseJuicityLink()`、`TryParseGoflywayLink()`、`TryParseSsrLink()`、`TryParseTsubasaLink()`、`SyncYamabikoFromConfig()`、`DefaultYamabikoConfig()`。针对存在 preset 但全局路径暂未设置的情况，导入校验降级为 `Warning` 以便“先导入后配路径”。 |
| 计划生成与订阅解析 | `src/configs/generate_plan.cpp`<br>`src/configs/sub/SubscriptionParser.cpp` | `generate_plan.cpp` 启动前验证 `ResolvedExtraCorePath()` 存在性并对参数/配置做占位符替换；`SubscriptionParser.cpp` 的 `Parser::link()` 增加 `juicity://`、`goflyway://`、`ssr://` 与 `tsubasa://` 解析入口。 |
| Route B 右键测试支持 | `src/engine/tests/TestRunner.cpp` | 新增 `testRunnerIsExtraCoreProfile()`；`testRunnerUrlRequest` 补充设置 `req.test_current = target.testCurrent`；在 `runBatches` 中将 Extra Core 节点分流出来：已启动的 Extra Core 节点在 `Latency` / `Speed` 测试时复用 `testRunnerLiveTarget(profile->id)` 执行并回写当前节点行列（`Speed` 测速前后维护 `testingCurrent_` 标记），未启动或 `Ip` 批量测试时输出明确指引日志且避免误触 `auto_clear_unavailable`。 |
| 设置与编辑界面 | `include/database/SettingsValues.h`<br>`src/database/SettingsSchema.cpp`<br>`include/ui/setting/dialog_basic_settings.ui`<br>`src/ui/setting/dialog_basic_settings.cpp`<br>`src/ui/profile/dialog_edit_profile.cpp`<br>`include/ui/profile/edit_extra_core.h`<br>`include/ui/profile/edit_extra_core.ui`<br>`src/ui/profile/edit_extra_core.cpp` | 设置按 SSR / Goflyway / Juicity / Yamabiko 顺序增加 `extra_core_ssr_path`、`extra_core_goflyway_path`、`extra_core_juicity_path`、`extra_core_yamabiko_path`、`extra_core_socks_port`；`DialogEditProfile` 新增 `Extra Core (Goflyway)` 与 `Extra Core (Yamabiko)` 类型；`EditExtraCore` 支持 Goflyway 专用简洁表单、Yamabiko TOML 编辑同步及通用模式的 `JSON Editor` 按钮。 |
| 多语言翻译 | `res/translations/zh_CN.ts`<br>`res/translations/ru_RU.ts`<br>`res/translations/fa_IR.ts` | 补充全部新增 UI 字符串与 `MainWindow` / `DialogBasicSettings` / `DialogEditProfile` / `EditExtraCore` / `ProfilesTableView` / `QObject` / `Validation` 翻译词条。 |
| CI 自动构建与发布 | `.github/workflows/custom-windows-build.yml` | 面向 `mainuse` 分支与 GitHub `release: [published]` 的 Windows x64 构建流程（含 `lint`、`translations`、`dashboard`、`build-go-windows`、`build-windows-amd64` 与自动/手动 `publish-release`）。 |

### 2. 分层边界与数据兼容性
* **Engine / UI 分层（`cmake/EngineBoundary.cmake`）**：所有位于 `src/engine/`、`src/configs/`、`src/database/` 的新增或修改代码严格遵守无 UI 头文件/符号隔离边界，不直接引用 `QtWidgets`、`QtGui` 或 `MainWindow`，文本翻译使用 `MainWindowTr`、`BasicSettingsTr` 与 `QCoreApplication::translate("Validation", ...)`。
* **数据库向后兼容**：配置仅通过 `SettingsSchema` 增量新增了 5 个键（`extra_core_ssr_path`、`extra_core_goflyway_path`、`extra_core_juicity_path`、`extra_core_yamabiko_path`、`extra_core_socks_port`），节点复用原生 `"extracore"` 类型及既有字段，未破坏官方版数据库 Schema，可在定制版与原版之间无损切换或保留数据。

---

## 七、后续维护：如何同步上游与持续记录新功能

假设 `origin` 指向你的 fork（`https://github.com/bupt-backup-lab/Throne`），上游原仓库为 `https://github.com/throneproj/Throne`：

### 1. 首次添加上游源（如尚未添加）
```bash
git remote add upstream https://github.com/throneproj/Throne.git
git fetch upstream
```

### 2. 日常同步上游 `dev` 并整合到 `mainuse`
```bash
# 1) 先同步 dev
git checkout dev
git pull origin dev
# 若在本地同步 upstream：git merge --ff-only upstream/dev && git push origin dev

# 2) 将最新 dev 合入 mainuse
git checkout mainuse
git merge dev
git push origin mainuse
```

### 3. 冲突高发点与处理建议
由于未修改 Go 核心测试通道、`libcore.proto` 和 `sing-box`，大多数上游版本都能平滑合入。若遇到冲突，通常仅集中在以下几类文件：
1. `res/translations/*.ts`：优先保留最新 `dev` 译文，再将定制新增词条补回对应 `<context>`，并用 `python3 -I script/check_translations.py --lupdate ...` 校验零 missing / 零 stale。
2. `include/ui/mainwindow.ui` / `include/ui/setting/dialog_basic_settings.ui`：保留上游新布局的同时保留 `actionUrl_Test_Selected`、`actionSpeedtest_Selected` 与 `extra_core_box`。
3. `src/engine/tests/TestRunner.cpp`：若上游重构测试流水线，在批次分流处保持 `testRunnerIsExtraCoreProfile` 的 Route B 处理即可。
4. `CMakeLists.txt`：确保保留 `src/configs/outbounds/extracore.cpp`。

### 4. 新增功能时的登记流程
每次在 `mainuse` 新增功能后，请按以下步骤更新本文档：
1. 在「[一、版本功能记录](#一版本功能记录什么版本增加了什么功能)」顶部按模板添加新版本条目（写明版本号、基准 `dev` 提交、新增功能、优化修复、涉及文件）；
2. 在「二、功能清单与使用说明」中补充使用步骤与截图/配置示例；
3. 在「六、开发文档」文件总览表中补充新增或修改的文件。

---

## 八、如何编译与发布 Release

### 方式一：通过 `Custom Build (Windows x64)` 一键编译并发布 Windows Release（推荐）
本分支自带 `.github/workflows/custom-windows-build.yml`：

1. **自动编译测试版（每次推送触发）**：
   * 每次向 `mainuse` 分支执行 `git push` 时会自动运行 `lint`、`translations`、`dashboard`、`build-go-windows`、`build-windows-amd64`。
   * 运行完成后，在 GitHub 仓库 **Actions → Custom Build (Windows x64) → Artifacts** 下载 **`Throne-custom-windows-amd64`**（内含 `Throne-*-windows-amd64.zip`，解压即用）。
2. **在 GitHub Releases 页面手动发布 Release 自动构建上传（推荐）**：
   * 先将最新 `mainuse` 分支推送到 GitHub；
   * 进入仓库 **Releases → Draft a new release**，**Target** 选择 **`mainuse`**，填写版本号 Tag（例如 `1.5.0-custom.2`）和更新说明，点击 **Publish release**；
   * 发布后会自动触发 `Custom Build (Windows x64)`（`release: [published]`），编译完成后自动将 `Throne-<tag>-windows-amd64.zip` 上传挂载到该 Release 下。
3. **或在 Actions 页面一键触发构建并创建 Release**：
   * 打开 GitHub 仓库 **Actions → Custom Build (Windows x64) → Run workflow**；
   * **Use workflow from**：选择 **`mainuse`**；
   * **tag**：填写本次发布版本号（例如 `1.5.0-custom.2`，注意不要留默认的 `custom`）；
   * **publish**：填写 **`r`**（发布正式 Release）或 **`p`**（发布 Pre-release）；若留空则仅生成 Artifact 不发 Release；
   * 点击 **Run workflow**，工作流编译完成后会自动在仓库 **Releases** 页面创建对应 Tag 的 Release 并上传 `Throne-<tag>-windows-amd64.zip`。

### 方式二：通过 `Throne build matrix` 构建全平台（Windows / Linux / macOS）并发布 Release
如果需要同时产出 Windows / Linux / macOS 多平台包并发布 Release，可使用原仓库工作流 `.github/workflows/build.yml`：

1. **先更新 `CHANGELOG.md`**：`build.yml` 的 `lint` 作业在 `publish` 为 `r` 或 `p` 时会调用 `script/release_notes.sh "$TAG"` 检查 `CHANGELOG.md` 顶部是否存在 `#### <TAG>` 章节（例如 `#### 1.5.0-custom.1`），缺失会直接报错退出；
2. 进入 **Actions → Throne build matrix → Run workflow**，分支选择 **`mainuse`**：
   * **tag**：填写与 `CHANGELOG.md` 顶部标题完全一致的版本号（如 `1.5.0-custom.1`）；
   * **publish**：
     * 建议在个人 fork 仓库使用 **`p`**（Pre-release）或留空后手动上传 Release：因为 **`r`** 会额外触发上游专用的 `publish-aur`、`publish-homebrew`、`publish-repos` 作业，这些作业依赖上游私有密钥（`AUR_SSH_PRIVATE_KEY`、`HOMEBREW_TAP_SSH_KEY`、`REPO_SIGNING_KEY`），在 fork 仓库中会在 Release 创建后报错失败；而 **`p`** 只执行 `publish` 作业，使用仓库自带的 `GITHUB_TOKEN` 即可正常创建 GitHub Pre-release（需要正式版可在 Releases 页面手动取消 Pre-release 勾选，或直接改用方式一）。

### 方式三：Windows 本地手动编译
如需在本机直接编译调试，需要准备以下环境：
* **工具链**：Visual Studio 2022（Desktop development with C++，x64 MSVC）、CMake ≥ 3.20、Ninja、Go `1.27.4`、`protoc` `36.2`（及 `protoc-gen-go` `v1.36.12`、`protoc-gen-go-grpc` `v1.6.2`）、Qt `6.12.1`（x64）、OpenSSL、7-Zip、Git Bash / MSYS2（用于运行 `.sh` 部署脚本）。
* **步骤 1：生成 Protobuf 与编译 Go 核心（`ThroneCore.exe`）**
  ```bash
  export DEST="$PWD/deployment/windows-amd64"
  GOOS=windows GOARCH=amd64 ./script/build_go.sh
  ```
* **步骤 2：下载规则集头文件并编译 Qt 主程序**
  ```bash
  mkdir -p build && cd build
  curl -fLso srslist.h "https://raw.githubusercontent.com/throneproj/routeprofiles/rule-set/srslist.h"
  cmake -GNinja -DCMAKE_BUILD_TYPE=RelWithDebInfo ..
  ninja
  cd ..
  ```
* **步骤 3：打包运行目录**
  ```bash
  ./script/deploy_windows.sh
  ```
  完成后在 `deployment/windows-amd64/` 目录即可得到包含 `Throne.exe`、`ThroneCore.exe`、Qt 依赖库与 OpenSSL DLL 的完整绿色版目录，压缩为 `.zip` 即可分发或手动在 GitHub Releases 上传发布。
