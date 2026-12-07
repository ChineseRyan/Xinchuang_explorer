# 调研：Windows 资源管理器与第三方文件管理器的优质功能

日期：2026-12-07
调研基线：`docs/decisions-file-manager.md` D11（最小补丁）、D15（后续逐步吸收优质功能）
目标用户：单位里不得不用 UOS、但用得很不顺手的办公一族
约束：Qt 5.11 + DTK 5.6 + GCC 8，单平台，GPL-3，不做架构级重写

> 本文只做调研与建议，不改源码、不改构建配置、不改决策记录。文中「代码落点」均为路径级线索，已在本仓库实际核对存在；标注「待确认」的地方表示尚未读源码坐实，不要当成既定事实。

---

## 1. 一页结论

### 1.1 核心判断

调研后最重要的发现是：**上游 `dde-file-manager` 已经自带大量「Windows 用户以为需要另装工具」的基础效率功能**，不该重复造轮子。已确认存在的有：

| 功能 | 证据 |
|---|---|
| Ctrl+Z 撤销 / Ctrl+Y 重做文件操作 | `utils/shortcuthelper.cpp:251`（Undo）、`:185`（Redo） |
| Ctrl+H 显示/隐藏文件 | `utils/shortcuthelper.cpp:164` |
| 空格键快速预览 | `utils/shortcuthelper.cpp:150` → `previewFiles()` |
| Shift+T 在终端中打开 | `utils/shortcuthelper.cpp:199` |
| Ctrl+I 属性 | `utils/shortcuthelper.cpp:168` |
| 复制当前路径 | `dfmplugin-titlebar/views/crumbbar.cpp:146` `writeUrlToClipboard()` |
| 面包屑地址栏 + 前进/后退历史 | `dfmplugin-titlebar/views/crumbbar.cpp`、`models/crumbmodel.cpp`、`utils/historystack.cpp` |
| 右键「在新标签页打开」、标签中键关闭 | 上游原生（见交接文档 §2） |

因此本项目真正值得补的缺口集中在两处：
1. **浏览器式标签键盘流**（Ctrl+T / Ctrl+W / Ctrl+Tab / Ctrl+Shift+T）——与 D8「对齐浏览器习惯」一脉相承，且本仓库未搜到对应实现。
2. **少量高频微交互**（如双击空白回上级、实时筛选、标签记忆），以及**低成本的生产力功能**（批量重命名）。

### 1.2 最值得做的 8 件事（按优先级）

| # | 功能 | 建议 | 一句话理由 |
|---|---|---|---|
| 1 | Ctrl+T 新标签 / Ctrl+W 关闭 / Ctrl+Tab 切换 | **P0** | 补齐 D8 只做了鼠标、没做键盘的半条腿；浏览器用户肌肉记忆天然会按 |
| 2 | Ctrl+Shift+T 重开误关的标签 | **P0** | 与 #1 同一套事件；误关可恢复，零学习成本 |
| 3 | 双击空白处返回上一级 | **P0** | Files/Q-Dir 的招牌微交互；目标用户频繁深层浏览时很省力 |
| 4 | 当前路径一键复制（含快捷键） | **P0** | 底层 `writeUrlToClipboard()` 已存在，缺的只是稳定入口/快捷键 |
| 5 | 搜索框实时筛选（输入即过滤当前目录） | **P1** | XYplorer/Files 高频功能；比「回车才出结果」轻得多 |
| 6 | 空格预览增强（左右切换文件 + 更多格式） | **P1** | 空格预览已有，只做增量，回归风险低 |
| 7 | 批量重命名（序列 / 查找替换 / 正则） | **P1** | TC/DO 的经典刚需；办公用户整理批量材料时高频 |
| 8 | 每个标签独立记住视图/排序状态 | **P1** | XYplorer 的「tabs remember their configuration individually」；解决来回切换反复调视图 |

**不建议现在做**：双栏/四栏（P2，牵动主视图布局与跨栏拖拽）、Everything 式全盘秒搜（P2，依赖索引架构）、FTP / 脚本 / Git 集成 / Windows 专有 API（不做，与目标用户无关或平台不通）。

### 1.3 优先级口径

- **P0**：小改、高频、与浏览器式标签习惯一致、回归风险低。
- **P1**：中改、明确的生产力收益，排在 MVP 验收之后。
- **P2**：大功能或需动布局/索引架构，先看 P0/P1 落地效果再定。
- **不做**：开发者向、Windows 专属、或与「不得不用 UOS 的办公用户」无关。

评分维度：**用户价值 / 主题相关性 / 实现难度 / 风险 / 平台可行性**。平台可行性统一为「高」，除非依赖 Windows 专有机制（会在理由里点明）。

---

## 2. 分组清单

### 2.1 导航与标签

| 功能 | 来源 | 用户价值 | 实现难度 | 建议 | 理由 | 代码落点线索 |
|---|---|---|---|---|---|---|
| Ctrl+T 新标签 | Windows 11 / Files / 浏览器 | 高 | 低 | P0 | 浏览器肌肉记忆；本仓库未搜到 Ctrl+T 处理，与已做的中键开标签共用 `createTab()` 即可 | `utils/shortcuthelper.cpp`、`views/tabbar.cpp:51`、`views/workspacewidget.cpp:131` |
| Ctrl+W 关闭当前标签 | Windows 11 / 浏览器 | 高 | 低 | P0 | 与 Ctrl+T 成对；最后一个标签的关闭行为要保留（D14-6 不回归） | `views/tabbar.cpp:181`、`utils/workspacehelper.cpp:142` |
| Ctrl+Tab / Ctrl+Shift+Tab 切换标签 | Windows 11 / 浏览器 | 高 | 低 | P0 | 多标签下高频；需避开文件列表里 `fileview.cpp:1804` 已有的 Tab 焦点处理 | `views/tabbar.cpp`、`views/workspacewidget.cpp` |
| Ctrl+Shift+T 重开误关标签 | Files / 浏览器 | 中 | 低 | P0 | 误关恢复，成本仅是缓存关闭前的 URL 栈；与 #1/#2 同一处实现 | `views/tabbar.cpp`、`utils/workspacehelper.cpp` |
| Ctrl+1~9 跳到第 N 个标签 | Windows 11 | 低 | 低 | P1 | 顺手可得，但标签数通常 <5，收益有限；做在 #1 之后 | `views/tabbar.cpp` |
| 双击空白处返回上一级 | Files / Q-Dir | 高 | 低 | P0 | 深层目录浏览时比点面包屑/Alt+↑ 更快；需限定空白区，避免与选中项冲突 | `views/fileview.cpp`（鼠标事件）、`utils/shortcuthelper.cpp`（cdUp） |
| 地址栏可编辑输入路径 / Ctrl+L 聚焦 | Windows | 高 | 低 | P0（待确认现状） | `addressbar.cpp`/`crumbbar.cpp` 已具备补全模型，是否已支持直接键入路径**待确认**；若已有则只补快捷键 | `dfmplugin-titlebar/views/addressbar.cpp`、`views/crumbbar.cpp`、`models/completerviewmodel.cpp` |
| 复制当前目录路径（快捷键） | Windows (Ctrl+Shift+C) | 高 | 低 | P0 | 底层 `writeUrlToClipboard()` 已存在；缺的是统一入口和快捷键（现状**待确认**） | `dfmplugin-titlebar/views/crumbbar.cpp:146` |
| 标签记忆各自的视图/排序/滚动位置 | XYplorer / DO | 中 | 中 | P1 | 多标签来回切换不必反复调视图；需把状态挂到 tab 而非全局 | `views/tab.cpp`、`views/private/tab_p.cpp`、`models/fileviewmodel.cpp` |
| 新窗口/新标签打开文件夹的右键入口 | Windows / 已有 | 高 | 低 | 已有 | D14-6 明确不得回归，保持现状即可 | `menus/workspacemenuscene.cpp:91` |

### 2.2 文件操作

| 功能 | 来源 | 用户价值 | 实现难度 | 建议 | 理由 | 代码落点线索 |
|---|---|---|---|---|---|---|
| Ctrl+Z 撤销 / Ctrl+Y 重做 | Windows / Everything | 高 | 低 | 已有 | 已走 QAction 标准键接 `undoFiles()`/`redoFiles()`；不要重复实现 | `utils/shortcuthelper.cpp:251`、`:185` |
| Shift+T 在终端中打开 | Windows / TC | 中 | 低 | 已有 | 快捷键已绑定；无需改动 | `utils/shortcuthelper.cpp:199` |
| 批量重命名（序列 / 查找替换 / 正则） | TC / DO / XYplorer | 高 | 中 | P1 | 整理一批照片、合同、报表时刚需；可从「序列 + 前后缀 + 查找替换」最小集起步 | `utils/fileoperatorhelper.cpp`、`views/renamebar.cpp`、`views/private/renamebar_p.cpp` |
| 复制文件哈希（MD5/SHA-256） | Files | 低 | 低 | P2 | 校验下载件有用，但办公用户频次低 | `src/dfm-base/file/local/localfilehandler.cpp` |
| 队列式复制（多任务可暂停/续传） | DO / TC | 中 | 高 | P2 | 大批量跨盘拷贝有价值，但涉及文件操作框架改造 | `utils/fileoperatorhelper.cpp`、`src/dfm-base/file/local/localfilehandler.cpp` |
| 目录同步（双向比较） | TC / DO / Double Commander | 中 | 高 | P2 | 备份场景有用，但误操作会覆盖文件，风险高，先不做 | `utils/fileoperatorhelper.cpp` |
| FTP / 网络协议直连 | TC / DO | 低 | 高 | 不做 | 目标用户是普通办公族，UOS 环境另有挂载方式 | — |
| 脚本 / 自定义命令 | DO / XYplorer | 低 | 高 | 不做 | 开发者向，与 D7「业余 AI 开发、MVP 聚焦」冲突 | — |

### 2.3 搜索与预览

| 功能 | 来源 | 用户价值 | 实现难度 | 建议 | 理由 | 代码落点线索 |
|---|---|---|---|---|---|---|
| 搜索框实时筛选当前目录（输入即过滤） | XYplorer / Files | 高 | 低 | P1 | 找文件时不必按回车；可在现有搜索框架上加「即时过滤」模式 | `dfmplugin-search/topwidget/advancesearchbar.cpp`、`utils/searchhelper.cpp` |
| 空格预览（已存在）→ 增加左右键切换 | QuickLook / Everything | 高 | 低 | P1 | 已有 `previewFiles()`；补 ←/→ 在选中项间连续预览，几乎零风险 | `utils/shortcuthelper.cpp:150`、`views/fileview.cpp` |
| 预览窗格（右侧常驻，点选即看） | Windows Alt+P | 中 | 中 | P1（待确认） | 本仓库未找到独立 preview 插件；是否已有侧栏**待确认**，若没有则属中改 | `dfmplugin-workspace/views/workspacewidget.cpp`、`views/private/fileview_p.cpp` |
| 详细信息窗格（元数据） | Windows Alt+Shift+P | 中 | 中 | P2 | 可用 Ctrl+I 属性替代，优先级低于预览窗格 | `utils/shortcuthelper.cpp:168` |
| Everything 式全盘秒搜 | Everything | 高（但） | 高 | P2 / 不做 | 依赖 NTFS MFT + USN Journal，Windows 专有；UOS 上要重建索引（inotify + 自建库），架构级改造，**平台可行性低** | `dfmplugin-search/searchmanager/searcher/`（已有 fsearch/anything/fulltext 三套 searcher，可先评估） |
| 搜索筛选器（类型 / 大小 / 日期） | Windows / Everything | 中 | 中 | P1 | 现有 `advancesearchbar.cpp` 已有高级搜索面板，优先补齐筛选维度而不是新开窗口 | `dfmplugin-search/topwidget/advancesearchbar.cpp`、`menus/searchmenuscene.cpp` |

### 2.4 视图与布局

| 功能 | 来源 | 用户价值 | 实现难度 | 建议 | 理由 | 代码落点线索 |
|---|---|---|---|---|---|---|
| Ctrl+鼠标滚轮调整图标大小 | Windows | 中 | 低 | P0（待确认） | 上游是否有该行为**待确认**；若已支持则不重复做 | `views/fileview.cpp`（wheelEvent） |
| 按列排序 / 分组显示 | Windows / DO | 中 | 低 | 已有 | 已有 `basesortmenuscene.cpp`、`sortanddisplaymenuscene.cpp` 与 `headerview.cpp` | `menus/basesortmenuscene.cpp`、`views/headerview.cpp`、`utils/filesortworker.cpp` |
| 自定义列（显示/隐藏列） | TC / XYplorer | 低 | 中 | P2 | 办公用户很少调；改动涉及 model 与表头 | `views/headerview.cpp`、`models/fileviewmodel.cpp` |
| 双栏并排 | TC / DO / Files / FreeCommander | 高 | 高 | P2 | 生产力收益大，但牵动主视图布局、拖拽、键盘焦点；等 P0/P1 稳定后再评估 | `views/workspacewidget.cpp`、`utils/dragdrophelper.cpp` |
| 四窗格 | Q-Dir | 低 | 高 | 不做 | 小屏拥挤，目标用户场景少 | — |
| 列式导航（Miller columns） | Files / OneCommander | 低 | 高 | 不做 | 与当前单视图模型差异过大 | — |
| 文件夹大小直接显示在列表 | Files / DO | 中 | 中 | P2 | 需遍历统计，大目录有性能成本 | `utils/filedatamanager.cpp`、`models/fileitemdata.cpp` |

### 2.5 效率与自动化

| 功能 | 来源 | 用户价值 | 实现难度 | 建议 | 理由 | 代码落点线索 |
|---|---|---|---|---|---|---|
| 命令面板（Ctrl+ 输入命令） | Files / VS Code | 中 | 中 | P1 | 「隐藏功能可发现性」好，但要先有稳定的动作注册中心；放在标签键盘流之后 | `utils/shortcuthelper.cpp`、`menus/workspacemenuscene.cpp` |
| 可自定义快捷键 | Files / DO / XYplorer | 中 | 中 | P2 | 需要设置持久化与冲突检测；当前 `src/dfm-base/shortcut/shortcut.cpp` 是基础 | `src/dfm-base/shortcut/shortcut.cpp`、`src/dfm-base/base/configs/settingbackend.cpp` |
| 快速跳转目录（Ctrl+G 输入路径） | DO / TC | 中 | 低 | P1 | 与「地址栏可编辑」高度重叠，二选一即可；若地址栏已支持则不单列 | `dfmplugin-titlebar/views/addressbar.cpp` |
| 颜色标签 / 星级标记 | DO / XYplorer / Files | 中 | 中 | P2 | 分类有用，但涉及角标与数据库（`tagdb` 已有基础设施，可复用） | `src/plugins/server/serverplugin-tagdaemon/tagdbhandler.cpp`、`views/baseitemdelegate.cpp` |
| 文件哈希校验 | Files | 低 | 低 | P2 | 见 2.2 | `src/dfm-base/file/local/localfilehandler.cpp` |
| 截图自动落盘为图片文件 | Files | 低 | 低 | 不做 | Windows 剪贴板生态差异大，UOS 有系统截图工具 | — |

### 2.6 外观与可访问性

| 功能 | 来源 | 用户价值 | 实现难度 | 建议 | 理由 | 代码落点线索 |
|---|---|---|---|---|---|---|
| 深色/浅色主题切换 | Windows / DO / Files | 中 | 低 | 已有（待确认） | DTK 自带主题切换，本项目不必单独做；**待确认**应用内是否跟随 | `src/dfm-base/base/application/application.cpp`、`src/dfm-base/qrc/configure/dde-file-manager.default.json` |
| 紧凑视图（减小行距） | Windows 11 | 中 | 低 | P1 | 一屏看更多文件，改 delegate 行高即可，风险低 | `views/listitemdelegate.cpp`、`views/iconitemdelegate.cpp` |
| 显示文件扩展名 / 隐藏文件 | Windows | 高 | 低 | 已有 | Ctrl+H 已绑定；不要重复实现 | `utils/shortcuthelper.cpp:164` |
| 文件夹自定义背景 / 水印 | Files | 低 | 中 | 不做 | 纯装饰，与「办公效率」主题弱相关 | — |
| 高对比度 / 字号放大 | Windows | 中 | 中 | P2 | 可访问性有价值，但 DTK 层已部分覆盖，先确认现状 | `src/dfm-base/base/application/application.cpp` |

---

## 3. 实施建议（给主 agent）

1. **第一批只做 P0 的 4 项**：标签键盘流（Ctrl+T / Ctrl+W / Ctrl+Tab / Ctrl+Shift+T）、双击空白回上级、复制路径快捷键。共用 `shortcuthelper.cpp` + `tabbar.cpp` 两处，改动集中、可一次性手工验收。
2. **P0 前先做一次现状核对**：Ctrl+L / Ctrl+滚轮 / 预览窗格 / 主题跟随这几项标了「待确认」，请读源码或在跑起来的窗口里试一下，避免重做。
3. **P1 逐项排期**，每项单独手工验收；不要和 D14 的六条 MVP 验收混在一起，先跑完 MVP。
4. **不要碰**：双栏、Everything 式索引、FTP、脚本、Git。这些要么平台不通，要么超出「最小补丁 + 业余 AI 开发」范围。
5. 每条新决策确认后按 AGENTS.md 要求追加到 `docs/decisions-file-manager.md`（本文不写决策）。

---

## 附录 A：被调研产品的功能全景

<details>
<summary><b>A.1 Windows 10 / 11 文件资源管理器</b>（标签、地址栏、快速访问、窗格、搜索、快捷键）</summary>

- **标签（Win11 22H2+）**：Ctrl+T 新标签、Ctrl+W 关闭、Ctrl+Tab / Ctrl+Shift+Tab 切换、Ctrl+1~9 跳转、右键「在新标签页中打开」、Ctrl+N 开新窗口；Ctrl+Shift+T 重开误关标签在新版可用（**待确认具体 build**）。
- **地址栏/面包屑**：Alt+D / Ctrl+L 聚焦，可直接输入路径（含 `%USERPROFILE%` 等变量），面包屑点击祖先目录；前进/后退/向上。
- **快速访问**：22H2 起桌面/文档/下载/图片/音乐/视频默认固定；可钉住任意文件夹、可清除浏览历史（隐私）。
- **两种窗格**：Alt+P 预览窗格（单击即预览图片/PDF/Office/文本）；Alt+Shift+P 详细信息窗格（类型/大小/日期/作者/尺寸等元数据）。
- **视图**：大图标/列表/详细信息、 Compact view、Ctrl+滚轮调图标大小；详细信息视图点列头排序，再点反向。
- **显示控制**：显示扩展名、显示隐藏项、单选/双击模式。
- **搜索**：Ctrl+E / Ctrl+F 聚焦；可按修改日期、种类、大小、系统、压缩包筛选；索引加速。
- **文件操作**：Ctrl+C/X/V/Z/Y、F2 重命名、Shift+Delete 永久删除、Ctrl+Shift+C 复制路径、Alt+Enter 属性、Ctrl+Shift+N 新建文件夹。
- **压缩包**：内建 ZIP 压缩/解压；7z/RAR 需第三方。
- **共享**：右键共享、OneDrive 状态图标（仅联机/本地可用/始终保留）。
- **可借鉴点**：标签键盘流、地址栏直输、两种窗格、复制路径快捷键、Compact view、搜索筛选。

</details>

<details>
<summary><b>A.2 Total Commander</b>（双栏、键盘流、批量重命名、目录同步、压缩包内操作、队列）</summary>

- 两个并排文件窗口 + 每个面板多标签；F3~F8 查看/编辑/复制/改名/建目录/删除；Ctrl+S 快速过滤；Ctrl+D 目录收藏。
- 批量重命名（Ctrl+M）：占位符 `[YMD]_[N]`、`[N1-5]` 截取、空格转下划线、正则替换。
- 目录同步、按内容比较文件（带编辑器）、同步空目录。
- 压缩包内直接浏览：Ctrl+PageDown 进入 ZIP/7z/RAR/ARJ/LZH/TAR/GZ/CAB/ACE；插件扩展。
- 内置 FTP/FTPS（含代理、断点续传）、密码管理器；复制队列；自定义列、缩略图、Quick View 面板。
- **可借鉴点**：批量重命名、快速过滤、Ctrl+PageDown 式压缩包 navigation、标签化双栏。**不借鉴**：FTP、Windows 专有集成。

</details>

<details>
<summary><b>A.3 Directory Opus</b>（高度可定制、双栏、标签、查看器、批量重命名、FTP、脚本）</summary>

- 单/双面板 + 双目录树 + 多标签；Explorer Replacement 模式。
- 集成查看器、元数据编辑器、工具面板；复制队列、批量重命名（含键盘宏）。
- 筛选/排序/分组、颜色编码、状态图标、星级评分、标签与描述、重复文件查找、目录同步、文件夹大小统计。
- FTP、ZIP/7z/RAR、图片转换、元数据编辑；完整脚本接口（含可脚本化对话框）。
- 600+ 可配置颜色字体、工具栏/菜单/热键全可改、亮/暗主题。
- **可借鉴点**：颜色标记/星级、复制队列、批量重命名、窗格与筛选。**不借鉴**：脚本、FTP、深度定制（成本过高）。

</details>

<details>
<summary><b>A.4 XYplorer</b>（目录缓存、标签、脚本、颜色标记、快速搜索）</summary>

- 绿色便携、免安装；标签可拖拽/隐藏/锁定/命名，单独记住各自配置并跨会话保留，支持标签集与双栏。
- 强搜索 + 实时过滤框（Live Filter Box）、多功能预览、悬停图片预览。
- 迷你树、树路径追踪、树区域着色、面包屑、自定义列、自定义工具栏。
- 脚本开箱即用（无需插件）；纯文本保存所有配置（目录缓存/脚本/标签库），透明可迁移。
- **可借鉴点**：标签独立记忆、实时过滤、树路径追踪、颜色标记。

</details>

<details>
<summary><b>A.5 Everything（voidtools）</b>（即时全盘搜索）</summary>

- 首次运行数秒建好 NTFS 卷索引（25 万文件约 5 秒，100 万约 1 分钟）；输入文件名片段即出结果。
- 靠 NTFS MFT + USN Journal 实时更新；内存占用极低（100 万文件约 100MB）。
- 布尔/通配符/正则、`content:` 全文（未索引，较慢）；按名称/类型/大小/日期筛选排序。
- 预览窗格（Alt+P）、缩略图、书签、运行次数记忆、结果导出 CSV/TXT/EFU、Undo/Ctrl+Z。
- **可借鉴点**：即时过滤的交互手感、运行次数记忆、Undo 历史。**不借鉴**：MFT/USN 索引（Windows 专有，平台可行性低）。

</details>

<details>
<summary><b>A.6 Files（files.community，现代开源 Windows 管理器）</b>（标签、侧边栏、标签分类）</summary>

- 标签页、双栏、彩色标签（侧栏点标签看所有同类项）、列式布局（每层一个列）。
- 命令面板（Omnibar，每条命令可改快捷键）、自定义工具栏（可放「复制路径」）。
- 智能解压（Ctrl+Shift+E，单文件就地、多文件建新目录）、密码保护压缩包、内建 ZIP/RAR/7z。
- 文件夹大小显示、文件夹自定义背景、粘贴截图自动存图、双击空白回上级、Ctrl+Shift+F 过滤当前文件夹。
- Ctrl+Shift+T 重开关闭的标签、文件哈希、在代码编辑器中打开、紧凑悬浮窗、Git 集成、云盘（OneDrive/Google Drive/iCloud）、QuickLook/SeerPro 空格预览。
- **可借鉴点**：双击空白回上级、Ctrl+Shift+T、Ctrl+Shift+F 实时过滤、自定义工具栏放复制路径、智能解压。**不借鉴**：Git/云盘/截图落盘。

</details>

<details>
<summary><b>A.7 Q-Dir</b>（四窗格）</summary>

- 单窗口最多四个窗格，可切 1/2/3/4；每个窗格独立多标签。
- 极轻量、启动快、绿色便携；文件着色、快速筛选、预览、收藏文件夹。
- 强项是多窗格浏览，批量改名/FTP 较弱。
- **可借鉴点**：每个窗格独立标签的设计思想（若未来做分栏）。**不借鉴**：四窗格本身（小屏拥挤）。

</details>

<details>
<summary><b>A.8 FreeCommander / Double Commander</b>（双栏免费替代）</summary>

- FreeCommander XE：单/双栏可切 + 标签 + 目录树 + 快速查看 + ZIP 管理 + 批量改名 + 目录同步 + 保存布局方案；界面比 DC 现代，免费版够用。
- Double Commander：跨平台开源，双栏 + 多标签 + TC 插件兼容 + 正则批量改名 + 目录同步 + 内置 SFTP + 队列 + 文件筛选；界面偏复古。
- **可借鉴点**：「保存布局方案」、双栏 + 标签组合。**不借鉴**：跨平台抽象（与 D6 单平台约束冲突）。

</details>

<details>
<summary><b>A.9 QuickLook</b>（空格键快速预览）</summary>

- 选中文件按 Space 弹出预览，再按 Space/Esc 关闭，Enter 用默认程序打开；←/→ 切上/下个文件；Ctrl+滚轮缩放。
- 100+ 格式（图片/视频/音频/PDF/Office/文本/代码/压缩包/3D 模型），插件扩展；GPL-3、轻量、可从第三方文件管理器调用。
- **可借鉴点**：←/→ 连续预览（本项目空格预览已有，这是低成本增量）。**不借鉴**：Windows 应用本体（平台不通）。

</details>

<details>
<summary><b>A.10 其他（按价值取舍，仅备查）</b></summary>

- **Far Manager / Midnight Commander**：终端式双栏，键盘流极强；对办公用户学习成本过高 → 不做。
- **fman**：双栏 + 内建终端 + 批量重命名；小众 → 不做。
- **TeraCopy**：增强复制（校验、暂停续传、错误恢复）；价值在队列复制，归 P2。
- **7-Zip 右键集成**：压缩包处理；UOS 有归档管理器，优先级低 → 不做。
- **OneCommander**：Fluent UI + 米勒列 + 双栏 + 星级/彩色标签；列式布局不做，标签标记可留作 P2 参考。
- **Listary / 小姚快速跳转**：全局 Ctrl+G 快速跳转；若地址栏直输已覆盖则不需要。

</details>

---

## 附录 B：资料来源

调研以产品官网/官方文档为主，核实当前功能状态（访问日期 2026-12-07）：

- Microsoft 支持：Windows 文件资源管理器（快速访问、视图、预览/详细窗格、搜索筛选）；Windows 键盘快捷方式（Ctrl+T/W/Tab/1-9、Alt+P 等）
- `https://files.community/` 与 `https://files.community/blog/posts/ten-things`（Files 功能全景）
- `https://www.ghisler.com/` 与 `https://totalcommander.dev/cn/features.html`（Total Commander）
- `https://www.gpsoft.com.au/`（Directory Opus）
- `https://www.xyplorer.com/product.php?dark`（XYplorer）
- `http://voidtools.com/support/everything/using_everything` 与 `http://voidtools.com/faq`（Everything）
- `https://microsoft.com/store/productId/9nv4bs3l1h4s` 与 QuickLook 官网（空格预览交互）
- `https://freewarehome.tw/pc/free-file-manager-comparison/`（Q-Dir / FreeCommander / Double Commander 对比）

代码落点均在本仓库 `src/` 下实测核对，关键路径见正文表格。
