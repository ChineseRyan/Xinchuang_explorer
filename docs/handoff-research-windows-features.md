# 交接文档：调研 Windows 资源管理器与第三方文件管理器的优质功能

日期：2026-12-07
接收者：下一位接手调研的 agent

## 1. 项目背景

- 项目：**信创explorer**（仓库名 `XinChuang_explorer`），中文名「信创explorer」。
- 定位：面向「单位里不得不用 UOS、但用得很不顺手」的办公用户，基于系统自带的 `dde-file-manager` 做改进版。
- 路线：先做最小补丁，跑通日常使用；后续参考 Windows 资源管理器及 Windows 第三方文件管理器的优质功能逐步吸收（见 `docs/decisions-file-manager.md` 的 D11、D15）。
- 许可证：GPL-3.0-or-later（fork 自 `dde-file-manager`，必须保持 GPL-3）。
- 只覆盖本机：UOS Desktop 20 Professional，x86_64，Qt 5.11 + DTK 5.6 + GCC 8。不做跨平台、不做 Qt6 兼容抽象。

## 2. 当前状态（调研前必读）

### 已完成并验证
- 源码基线：UOS 安全仓库的 `dde-file-manager 6.0.58.91`。
- 主视图文件夹：
  - 中键点击 → 后台新标签（不切换）
  - Ctrl+点击 → 新标签
  - Ctrl+Shift+点击 → 新窗口
- 侧边栏快捷访问项：中键点击 → 后台新标签（不切换当前目录）。
- 标签中键关闭：上游原生已支持，未改动。
- 新增跨插件事件 `GlobalEventType::kOpenNewTabInBackground`（追加在枚举末尾，保持既有值稳定）。

### 尚未完整验收
- 六条 MVP 验收清单尚未逐条跑完（尤其图标视图/列表视图两种模式、关闭最后一个标签不回归）。调研 agent **不需要**做这些手工测试。

### 代码线索
- 决策唯一来源：`docs/decisions-file-manager.md`（D1–D17，只追加不改旧条目）。
- 主视图中键/修饰键：`src/plugins/filemanager/core/dfmplugin-workspace/views/fileview.cpp`
- 标签页：`src/plugins/filemanager/core/dfmplugin-workspace/views/tabbar.cpp` / `.h`（`createTab(bool activate = true)`）
- 后台标签：`src/plugins/filemanager/core/dfmplugin-workspace/views/workspacewidget.cpp`、`utils/workspacehelper.cpp`、`events/workspaceeventreceiver.cpp`
- 全局事件定义：`include/dfm-base/dfm_event_defines.h`
- 侧边栏（真正编译的是 `treeviews/`，不是 `views/`）：`src/plugins/filemanager/core/dfmplugin-sidebar/treeviews/sidebarview.cpp`、`sidebarwidget.cpp`、`events/sidebareventcaller.cpp`

### 构建与运行（如需验证代码可行性）
- 构建目录：`/tmp/opencode/dfm-build`（Debug）。
- 按需构建，避免测试目标误链 conda 的 libgtest：
  `cmake --build /tmp/opencode/dfm-build -j8 --target dde-file-manager dfmplugin-workspace dfmplugin-sidebar`
- 运行：`bash scripts/run-debug.sh`（隔离 `XDG_RUNTIME_DIR`，并清除 `LD_LIBRARY_PATH` / `QT_PLUGIN_PATH` / `QT_QPA_PLATFORM_PLUGIN_PATH`，防止混入 Qt 5.15 导致段错误）。
- 涉及操作真实电脑的测试交给人手动做，不要自动点击。

### Git
- 仓库已初始化，分支 `main`，首个提交 `22e9cc4 init: 信创explorer based on dde-file-manager 6.0.58.91`。
- 不要在调研阶段提交代码；如需落盘，只新增调研文档。

## 3. 调研任务

调研两类对象，提炼「值得被这个项目吸收」的功能：

### A. Windows 资源管理器（Windows 10 / 11）
关注交互习惯而非视觉皮肤，例如：标签页、地址栏/面包屑、快速访问、预览窗格、详细信息窗格、排序/分组/列自定义、快捷键、撤销、复制路径、在终端中打开、隐藏文件切换、搜索筛选、压缩包、共享等。

### B. Windows 上的优秀第三方文件管理器
至少覆盖这些代表，可增补：
- **Total Commander**：双栏、键盘流、批量重命名、目录同步、压缩包内操作、队列。
- **Directory Opus**：高度可定制、双栏、标签、查看器、批量重命名、FTP、脚本。
- **XYplorer**：目录缓存、标签、脚本、颜色标记、快速搜索。
- **Everything**：即时全盘搜索。
- **Files**（现代开源 Windows 管理器）：标签、侧边栏、标签分类。
- **Q-Dir**：四窗格。
- **FreeCommander / Double Commander**：双栏与免费替代。
- **QuickLook**：空格键快速预览。
- 其他：Far Manager、Midnight Commander、fman、TeraCopy、7-Zip 右键集成（按价值取舍）。

## 4. 筛选原则（判断「适合增加」的标准）

按以下维度给每个功能打分并排序：

1. **用户价值**：对「不得不用 UOS 的办公用户」是否高频、是否解决真实痛点。
2. **主题相关性**：是否属于标签/导航/鼠标键盘交互/文件操作效率。
3. **实现成本**：在本代码库（Qt 5.11 + DTK 5.6，最小补丁路线）里是小改、中改还是大改。
4. **风险**：是否容易破坏既有行为（回归风险）。
5. **平台可行性**：是否依赖 Windows 专有 API 或需要重写架构。

推荐的分级：
- **P0（下一步就做）**：低成本、高频、与浏览器式标签习惯一致。
- **P1（值得排期）**：中等成本的生产力功能。
- **P2（以后再说）**：大功能或依赖架构改造。
- **不做**：开发者向、Windows 专属、与目标用户无关。

## 5. 交付物与格式

写入新文件：`docs/research-windows-features.md`（中文）。建议结构：

1. 一页结论：最值得做的 5–10 个功能。
2. 分组清单：导航与标签、文件操作、搜索与预览、视图与布局、效率与自动化、外观与可访问性。
3. 每个功能一行表格：

| 功能 | 来源（Windows/TC/DO/…） | 用户价值 | 实现难度 | 建议 | 理由 | 代码落点线索 |
|------|------------------------|----------|----------|------|------|--------------|
| 例：Ctrl+Shift+T 重开关闭的标签 | 浏览器习惯 | 高 | 低 | P0 | 关错标签可恢复 | `dfmplugin-workspace/views/tabbar.cpp` |

4. 附录：被调研产品的功能全景（可折叠，避免正文臃肿）。

要求：
- 结论先行，正文精简；详细清单放附录。
- 每个「建议」必须给出理由，不能只列功能名。
- 对 P0/P1 项尽量给出代码落点（文件路径即可，不必写实现）。
- 不确定的地方标注「待确认」，不要臆造。
- **不要修改** `docs/decisions-file-manager.md`：决策由主 agent 与用户确认后追加。
- 不要改源码、不要改构建配置；这是纯调研任务。
