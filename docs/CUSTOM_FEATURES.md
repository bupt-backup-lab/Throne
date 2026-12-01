# Throne 定制分支说明（使用指南 · 开发文档 · 上游同步维护）

对应分支：`feat/order-menu-ssr-juicity`

本分支在原版 Throne 基础上新增了三项实用功能，全部采用**非侵入式、不修改 `sing-box` / `xray-core` 代理内核协议栈**的方案实现，最大化降低与上游同步合并的冲突风险。

---

## 一、功能清单与使用说明

### 1. 节点列表左上角恢复顺序 + 保存当前顺序

#### 解决的痛点
* 表格左上角（行号列与列头交叉处的空白方块）在 Qt 默认行为下绑定为“全选（Select All）”。
* 当你整理好节点顺序或按某一列临时排序后，希望能够一键还原到自己保存好的顺序，同时也能把当前整理好的顺序固化保存下来。

#### 使用方法
* **保存你整理好的顺序**：
  * 方式一：右键点击表格**左上角按钮** → 选择 **保存当前顺序（Save current order）**。
  * 方式二：右键点击任意**列头（如 Type / Address / Name / Latency）** → 选择 **保存当前顺序（Save current order）**。
  * 说明：如果你通过鼠标拖拽调整行顺序，软件也会自动更新保存的自定义顺序；但如果你先点了某列排序（例如按延迟或名称排序），再点击“保存当前顺序”，即可将当前的排序结果正式固化为你的基准顺序并持久化到数据库。
* **恢复到已保存顺序**：
  * **左键点击左上角按钮**：立即取消当前列排序并恢复到你保存的顺序（`RestoreOriginalOrder()`）。
  * 同样也可以通过**左上角右键菜单 → 恢复已保存顺序**，或在排序状态下通过**列头右键菜单 → Restore original order**恢复。
* **仍需全选怎么办**：
  * 右键点击左上角按钮 → 选择 **全选（Select all）**（或直接在表格内按 `Ctrl+A`）。

---

### 2. 右键一级菜单 `Delete` 下方新增测速与延迟测试

#### 功能说明
* 保留原有的 **Test** 二级菜单及其中所有测试项（URL test、Speed test、Service check、Exit IP、Resolve domain 等）不变；
* 在节点右键一级菜单的 **Delete（删除）** 下方新增分隔线，并直接提供 **URL test**（`Ctrl+Shift+S`）和 **Speed test**（`Ctrl+Shift+P`）两个一级菜单项，选中节点后右键即可直接触发，与二级菜单中的按钮共享启用状态与快捷键。

---

### 3. 直接复制 `ssr://` 和 `juicity://` 链接使用（通过 Extra Core）

#### 实现原理
* 本分支**没有**修改 `sing-box` 内核，而是将 `ssr://` 与 `juicity://` 链接在导入阶段自动解析为 Throne 原生的 **`Extra Core`（额外核心）** 节点：
  * 剪贴板粘贴（`Ctrl+V` / 从剪贴板添加）、文本导入、或含 `ssr://` / `juicity://` 的订阅链接都会自动识别；
  * `juicity://` 自动生成 `juicity-client` 的 JSON 配置及 `run -c %s` 启动参数；
  * `ssr://` 自动生成 **`mihomo`（Clash.Meta）** 兼容的 JSON 配置（不含 GEO 规则，仅使用 `socks-port` 与 `MATCH,PROXY`，无需下载 GeoIP/MMDB 数据库）及 `-f %s` 启动参数。

#### 使用步骤
1. **准备外部可执行文件**（均直接从官方 GitHub Releases 下载）：
   * **Juicity**：从 [juicity/juicity Releases](https://github.com/juicity/juicity/releases) 下载对应系统的压缩包（Windows 下载 x86_64/amd64 zip），解压出 **`juicity-client.exe`**（注意选 `client`，不是 `server`）。
   * **SSR（使用 `mihomo` 官方内核）**：从 [MetaCubeX/mihomo Releases](https://github.com/MetaCubeX/mihomo/releases) 下载对应系统的单文件可执行程序（Windows 常见为 `mihomo-windows-amd64-v3-*.zip` 或 `mihomo-windows-amd64-*.zip`，如老旧 CPU 可选 `compatible` 版），解压出 **`mihomo-windows-amd64.exe`**（可重命名为 `mihomo.exe`）。
2. **在 Throne 中设置核心路径**（只需设置一次）：
   * 打开 **Settings（设置） → Core（核心） → Extra Core (Juicity / SSR)**：
     * **Juicity Core Path**：浏览选择 `juicity-client.exe`；
     * **SSR Core Path**：浏览选择 `mihomo.exe`（或 `mihomo-windows-amd64.exe`）；
     * **Local SOCKS Port**：默认 `10810`（导入 `juicity://` / `ssr://` 链接时默认使用的本地 SOCKS5 监听端口，请确保不与 Mixed inbound `2080`、DNS `5533` 等端口冲突）。
3. **导入并连接**：
   * 直接复制 `juicity://...` 或 `ssr://...` 链接，在主界面按 `Ctrl+V`（或右键空白处 → 从剪贴板添加）；
   * 列表会显示 `Extra Core (Juicity)` 或 `Extra Core (SSR)`，Address 列会显示服务器地址和端口；
   * 选中节点按回车或点绿色启动按钮即可连接（支持系统代理和 Tun 模式，首次运行某一外部核心路径时，Throne 安全机制会弹出权限确认提示，确认一次即可）。
   * 小提示：即使你**先导入链接、后在设置里填写核心路径**也可以！只要单节点里的 `Core path` 留空，运行时会自动读取 `Settings → Core` 中配置的全局路径；如果某个节点想单独指定不同的程序版本，也可以在节点编辑页手动覆盖 `Core path`。

---

## 二、已知限制与不能使用的功能（重要）

由于 `ssr://` 与 `juicity://` 是通过 `Extra Core` 外部进程机制驱动，受限于 Throne 现有架构，存在以下明确限制：

1. **无法批量 URL Test / 批量 Speed Test / 批量 Exit IP / Service Check**：
   * Throne 在 [generate_test.cpp](file:///d:/workspace/antigravity/Throne/src/configs/generate_test.cpp) 中会直接跳过所有 `ExtraCore` 节点（日志显示 `Skipping extra-core conf`）。
   * 如果需要确认当前 `Extra Core` 节点是否连通，请先启动连接该节点，然后使用状态栏或工具菜单的**测试当前节点延迟 / 当前节点测速**。
2. **同时只能运行一个 Extra Core 实例，且不能用于 Auto Selector**：
   * Go 内核（`core/internal/rpc/lifecycle.go`）只维护单个全局 `extraProcess` 实例，因此不能把多个 `Extra Core` 节点放进 `Auto Selector` 自动选择池。
3. **链式代理限制**：
   * 在 Chain（链式代理）中，`Extra Core` 节点只能放在**最后一跳（最顶层）**，且当前不会通过前置代理映射自动转发 `juicity-client` / `ssr-local` 的流量。
4. **仅支持链接导入（`ssr://`、`juicity://`），不支持 Clash YAML / sing-box JSON 中的 `ssr` / `juicity`**：
   * 当前仅在 `SubscriptionParser::link` 做了链接格式解析；如果你的订阅是 Clash YAML 格式且包含 `type: ssr` 或 `type: juicity`，目前仍会被提示不支持的 Clash 类型而跳过。
5. **SSR 预设默认面向 `mihomo`（Clash.Meta）**：
   * 自动生成的 SSR JSON 采用 `MetaCubeX/mihomo` 配置结构（`socks-port`、`bind-address`、`proxies[0].type = "ssr"`、`proxy-groups`、`rules: ["MATCH,PROXY"]`）和 `-f %s` 启动参数，且禁用了状态持久化（`profile.store-selected: false`）与 GeoIP 规则，开箱无需额外数据库文件。
   * 如果你在节点编辑页修改了 `Socks port` 或 `Socks address`，保存时会自动同步更新 JSON 中的 `socks-port` 和 `bind-address`。
   * 如需改用其他第三方 SSR 客户端（如 `ssr-local`），可在节点编辑页修改启动参数（`Args`）并点 **JSON Editor** 调整 JSON 字段。
   * 提示：`mihomo` 在未传 `-d` 参数时默认使用用户目录（如 `%USERPROFILE%\.config\mihomo`）作为工作目录，如果此前用过旧版配置导致缓存干扰，可自行在 `Args` 中补充 `-d` 指定空目录（一般无需处理）。
6. **必须依赖外部可执行文件**：
   * `sing-box` 与 `xray-core` 内核本身不包含 SSR 和 Juicity 协议，若未在设置或节点中配置有效的外部客户端 exe 路径，启动时会直接报错提示未设置核心路径。
   * 注意：`shadowsocksrr/shadowsocksr-csharp`（`ShadowsocksR-dotnet4.0.exe`）是独立桌面 GUI 软件，不支持 `-f` / `-c` 命令行静默加载配置文件，**不能**作为 Extra Core 使用。

---

## 三、开发文档（修改文件与技术细节）

### 1. 修改与新增文件总览

| 模块 | 文件 | 修改内容 |
| :--- | :--- | :--- |
| 节点顺序数据层 | `include/database/entities/Group.h`<br>`src/database/entities/Group.cpp` | 新增 `Group::SaveCurrentOrder()`，将 `DisplayedProfiles()` 固化到 `custom_order` 与 `profiles`，清零 `sort`。 |
| 表格左上角交互 | `include/ui/utils/ProfilesTableView.h`<br>`src/ui/utils/ProfilesTableView.cpp` | 在构造函数中查找 `QAbstractButton`（`QTableCornerButton`），断开默认 `selectAll()`，转发 `cornerClicked` 和 `cornerContextMenuRequested` 信号。 |
| 主窗口交互与菜单 | `include/ui/mainwindow.h`<br>`src/ui/mainWindow/mainwindow_view.cpp`<br>`src/ui/mainWindow/mainwindow_setup.cpp`<br>`include/ui/mainwindow.ui` | 新增 `MainWindow::saveCurrentOrder()`；连接左上角点击（恢复顺序）与右键菜单（恢复/保存/全选）；列头右键菜单增加 `Save current order`；`menu_server` 在 `menu_delete` 下方直接添加 `actionUrl_Test_Selected` 与 `actionSpeedtest_Selected`。 |
| Go 核心扩展支持 | `core/internal/process/process.go`<br>`core/internal/process/process_windows.go`<br>`core/internal/process/process_unix.go`<br>`core/internal/rpc/lifecycle.go` | `CreateExtraConfig` 检测内容以 `{` 或 `[` 开头时生成 `.json` 临时配置文件（否则为 `.conf`）；参数替换同时支持 `%s` 与 `%config%`。 |
| Extra Core 扩展与链接解析 | `include/configs/outbounds/extracore.h`<br>`src/configs/outbounds/extracore.cpp`<br>`CMakeLists.txt` | 新增 `extraCorePreset`（`"juicity"` / `"ssr"`）、`server` / `server_port` 持久化与 `DisplayAddress()`、`ExportIdentity()`、`ResolvedExtraCorePath()`、`ExpandPlaceholders()`（支持 `%socks_port%`、`%socks_addr%`、`%server_addr%`、`%server_port%`）、`TryParseJuicityLink()`、`TryParseSsrLink()`。对有 preset 但未设路径的情况在导入校验时降级为 `Warning` 以便先导入后配置。 |
| 计划生成与订阅解析 | `src/configs/generate_plan.cpp`<br>`src/configs/sub/SubscriptionParser.cpp` | `generate_plan.cpp` 启动前校验 `ResolvedExtraCorePath()` 是否存在，并对参数与配置执行占位符展开；`SubscriptionParser.cpp` 的 `Parser::link()` 增加 `juicity://` 与 `ssr://` 解析分支。 |
| 设置与编辑界面 | `include/database/SettingsValues.h`<br>`src/database/SettingsSchema.cpp`<br>`include/ui/setting/dialog_basic_settings.ui`<br>`src/ui/setting/dialog_basic_settings.cpp`<br>`include/ui/profile/edit_extra_core.h`<br>`include/ui/profile/edit_extra_core.ui`<br>`src/ui/profile/edit_extra_core.cpp` | `Settings` 增加 `extra_core_juicity_path`、`extra_core_ssr_path`（用于 `mihomo`）、`extra_core_socks_port`（带端口冲突校验）；`EditExtraCore` 增加 `JSON Editor` 按钮、全局核心路径提示、保存 SSR 预设时自动同步 `socks-port`/`bind-address`，并在有 preset 时允许留空覆盖路径。 |
| 多语言翻译 | `res/translations/zh_CN.ts`<br>`res/translations/ru_RU.ts`<br>`res/translations/fa_IR.ts` | 补齐所有新增 UI 与校验文案翻译，确保 CI `check_translations.py` 检查通过。 |
| CI 自动构建 | `.github/workflows/custom-windows-build.yml` | 新增面向本分支的 Windows x64 自动构建与打包工作流（保留上游 `build.yml` 不变）。 |

### 2. 边界与规范说明
* **Engine / UI 分层边界（`cmake/EngineBoundary.cmake`）**：所有新增在 `configs/` 和 `database/` 下的代码均未引入任何 `QtWidgets` / `QtGui` / `MainWindow` 依赖，通过 `QObject::tr` 与 `QCoreApplication::translate("Validation", ...)` 输出文本。
* **数据库兼容性**：仅通过 `SettingsSchema` 增量新增 3 个设置项，未修改 SQLite 表结构，也未新增不兼容的 profile `type`（复用了原生 `extracore`），可安全在官方版与定制版之间保留配置。

---

## 四、后续如何跟踪上游维护与更新

假设你当前仓库 `origin` 指向你自己的 fork（`https://github.com/bupt-backup-lab/Throne`），上游原仓库为 `throneproj/Throne`：

### 1. 首次添加上游远程仓库
```bash
git remote add upstream https://github.com/throneproj/Throne.git
git fetch upstream
```

### 2. 同步上游更新到本分支（推荐 `merge` 或 `rebase`）
```bash
# 确保工作区干净
git checkout feat/order-menu-ssr-juicity
git fetch upstream

# 方式 A：Rebase（推荐，提交历史更干净，需要 force-with-lease 推送）
git rebase upstream/dev
git push --force-with-lease origin feat/order-menu-ssr-juicity

# 方式 B：Merge（不用强推，直接保留合并记录）
git merge upstream/dev
git push origin feat/order-menu-ssr-juicity
```

### 3. 合并时最可能出现冲突的文件及处理要点
由于我们的改动高度集中且未修改 `sing-box` 内核，绝大多数更新都能自动合并。若发生冲突，通常只涉及以下位置：
1. `res/translations/*.ts`：上游改动翻译文件时容易在文件尾部冲突，遇到冲突时接受上游版本，然后把本分支新增的 `<context>` / `<message>` 词条补回即可（也可在本地或 CI 跑 `python3 script/check_translations.py` 校验是否缺漏）。
2. `include/ui/mainwindow.ui` 或 `include/ui/setting/dialog_basic_settings.ui`：如果上游在 `menu_server` 或 `tab_core` 同一区域改了布局，按 XML 结构把 `actionUrl_Test_Selected`、`actionSpeedtest_Selected` 和 `extra_core_box` 保留即可。
3. `CMakeLists.txt`：仅在 `extracore.h` 下方多了一行 `src/configs/outbounds/extracore.cpp`，冲突时保留两者即可。

---

## 五、如何打包与发布

### 方式一：使用本分支自带的 GitHub Actions 自动构建（最省心）
本分支新增了 `.github/workflows/custom-windows-build.yml`：
1. **自动触发**：每次向 `feat/order-menu-ssr-juicity` 分支 `git push` 时，GitHub Actions 会自动执行：
   * `lint`（Engine/UI 边界检查）
   * `translations`（多语言覆盖检查）
   * `dashboard` + `build-go-windows` + `build-windows-amd64`
2. **下载安装包**：
   * 打开 GitHub 仓库的 **Actions → Custom Build (Windows x64)** → 进入最新完成的运行记录 → 在底部 **Artifacts** 中下载 `Throne-custom-windows-amd64`（内含可直接解压运行的 `Throne-*-windows-amd64.zip`）。
3. **手动指定版本号构建**：
   * 在 Actions 页面选择 **Custom Build (Windows x64)** → 点击 **Run workflow** → 填入自定义 `tag`（如 `1.4.5-custom.1`）即可。

### 方式二：触发上游完整矩阵 Workflow 发布到 GitHub Releases
如果你需要同时打包 Linux / macOS / 安装程序并发布到 GitHub Releases，可以直接手动触发原仓库自带的 `.github/workflows/build.yml`（`Throne build matrix`）：
1. 确保 `CHANGELOG.md` 顶部包含你要发布的 tag 对应的说明章节（或 `publish` 留空仅生成 Artifacts）；
2. 在 GitHub **Actions → Throne build matrix → Run workflow** 中填写 `tag`（如 `1.4.5-custom`），需要直接发布 Release 时将 `publish` 设为 `p`（Pre-release）或 `r`（Release）。

### 方式三：Windows 本地手动编译打包（参考步骤）
1. 准备环境：Visual Studio 2022（x64 MSVC）、CMake、Ninja、Go 1.27+、Qt 6.12.1、OpenSSL、7-Zip。
2. 编译 Go 核心：
   ```bash
   cd core
   go build -v -trimpath -ldflags "-w -s" -tags "with_clash_api,with_quic,with_wireguard,with_utls,with_dhcp,with_tailscale,with_openvpn,with_openconnect,badlinkname,tfogo_checklinkname0" -o ../deployment/ThroneCore.exe .
   ```
3. 编译 C++ GUI：
   ```bash
   mkdir build && cd build
   curl -fLso srslist.h "https://raw.githubusercontent.com/throneproj/routeprofiles/rule-set/srslist.h"
   cmake -GNinja -DCMAKE_BUILD_TYPE=RelWithDebInfo ..
   ninja
   ```
4. 将 `build/Throne.exe` 与 `ThroneCore.exe`、Qt 运行库（`windeployqt`）及 `openssl` DLL 放入同一目录压缩即可使用。
