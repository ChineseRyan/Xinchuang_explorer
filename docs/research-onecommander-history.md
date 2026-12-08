# OneCommander「历史记录」调研与改造规格

调研日期：2026-12-08
范围：OneCommander 稳定版 v3（3.108.0.0）；v4 公开 beta 单独注明。
性质：纯调研，未改源码 / 构建配置 / 决策记录。

---

## 1. 一页结论

**OneCommander 的 History 没有想象中复杂：它就是侧边栏里一个"长得像收藏夹分组"的面板。**

官方手册原话：

> History is a quick way to find what you browsed recently.
> It holds the most recently opened folders **regardless of window or tab** in which they were opened.
> If opened folder is already in the list, it is moved to the top.

也就是：**全局共享、只记文件夹、最新在上、按路径去重**。这和我们 D29 已经做的几乎一致（见第 4 节差距表）。

真正容易被忽略的是 **OneCommander 有两套互相独立的"历史"**：

| 名字 | 是什么 | 在哪 | 作用域 |
|---|---|---|---|
| **Sidebar History** | 最近打开的**文件夹**清单 | 侧边栏分组，长得像收藏夹 | **全局**（所有窗口、所有标签共享） |
| **Path history**（tab history） | 每个标签自己的**后退/前进栈** | Alt+Left/Right、鼠标 4/5 键、地址栏下拉顶部 | **每个标签一份** |

此外还有一个 **Recent Destinations**（最近目的地）浮层，和侧边栏 History 不是一个东西（见 2.8）。

**对照我们的现状，数据模型层面已经对齐 80%**，可见差异集中在四处：

1. **头部「…」菜单缺失**：OneCommander 的 History 分组头部有 `…` 按钮，可「隐藏/移除整个 History 面板」和「清空历史缓存」；我们只能右键**条目**清空，没有面板级开关。
2. **图标统一**：OneCommander 的截图里 `Documents` / `E:\` / `Pictures` 各显示自己的图标；我们所有条目都是同一个 `folder` 图标（`sidebarwidget.cpp:62`）。这是最直观的"看起来不一样"。
3. **条数不可配置**：官方说可在 `Settings > Window > Sidebar` 改"remembered folders"数量；我们硬编码 20（`navigationhistorymanager.cpp:24`）。
4. **per-tab 路径历史只有按钮**：我们有每个标签的后退/前进栈，但没有 OneCommander 的 Alt+Left/Right、鼠标侧键、地址栏下拉入口。

**建议**：先让用户确认"和我想的不太一样"到底指哪一层（视觉？作用域？per-tab 历史？），再决定 P0 做哪几项。若按最小补丁直接落地，优先做 P0-1/P0-2/P0-3（都在侧边栏内，不动导航系统），per-tab 那套列 P1 单独评估。

---

## 2. OneCommander 拆解（按 5.1–5.8）

### 5.1 入口与布局

1. **History 出现在哪里？** 左侧边栏的一个分组。官方手册把它列为 Sidebar 的第 3 节，排在 Favorites 之后、Main Toolbar 之前。它"是一个不同的面板，只是被做成看起来像收藏夹分组"：

   > You can't move the history pane up, or mix with favorites, because it is a different panel just made to look like favorites group.

   **它没有独立的快捷键弹窗，也不在地址栏下拉里**（地址栏下拉里的是 per-tab 路径历史，见下）。

2. **默认可见 / 开关**：侧边栏整体可用 **Alt+S** 折叠展开。History 面板自身可通过分组头部的 `…` 菜单里的"remove history pane"整个隐藏/移除；同一个菜单里还能"clear history cache"（清空缓存）。数量等选项在 `Settings > Window > Sidebar`。

3. **双栏模式**：History 面板是**全局一条**，不随 pane 数量变成两份（手册明确"regardless of window or tab"）。

4. **真实界面（截图描述）**：第三方教程的截图（见来源 [S1]）显示一个圆角深色小面板：
   - 顶部标题 `History`（浅蓝色字），右上角一个 `…` 按钮；
   - 下面 3 条，每条 = **小图标 + 短名称**：`Documents`（文档样式图标）、`E:\`（磁盘图标）、`Pictures`（图片图标）；
   - 第一条 `Documents` 有浅色高亮底（表示当前选中/悬停）；
   - **没有时间戳、没有完整路径、没有日期分组**；
   - 面板下方紧接着主工具栏（设置、信息、布局、搜索等按钮）。
   
   官方手册的截图因页面图片较旧，未单独给 History 配图；上述来自第三方教程截图，标为**已见截图但非官方**。

### 5.2 作用域

5. **作用域**：**全局一份**，所有窗口、所有标签共享。原文："regardless of window or tab in which they were opened"。

6. **关闭标签/窗口后**：全局 History 不受影响（推断，因为它是全局清单）；**per-tab 路径历史**随标签销毁，但 OneCommander 有 `Ctrl+Shift+T` 恢复刚关闭的标签（Tabs 页），恢复后该标签的历史是否一并恢复——**待确认**。

7. **新标签是否继承历史**：Ctrl+T 创建的是"当前标签的克隆（clone）"，新标签默认打开当前路径，也可在 `Settings > Other` 设为固定路径。克隆是否继承后退/前进栈——**待确认**；手册另有一条提示："如果标签是从 Favorites 创建的，在真正沿路径来回走之前，该标签没有任何可前进/后退的历史"，说明 per-tab 历史初始可以为空。

### 5.3 记录内容

8. **目录还是文件**：手册原文"most recently opened **folders**"——**只记文件夹**，不记打开过的文件。（"最近文件"是另一个概念，见 2.8。）

9. **搜索 / 压缩包 / 回收站 / 网络位置 / 虚拟文件夹**：手册未逐条说明，**待确认**。可确认的是侧边栏 History 明确记录 folder；而地址栏下拉会按类型给出不同内容（收藏、最近标签、剪贴板路径），未提及虚拟视图。

10. **后退/前进是否新增记录**：侧边栏 History 不重复记录同一路径——"If opened folder is already in the list, it is moved to the top."。per-tab 路径历史另有 v3.72 设置项：「Option to enable/disable removing duplicates from tab history (back/forward button functionality) (Settings > Advanced)」——默认去重，可关。

11. **访问时间**：侧边栏 History 不显示时间；是否存储时间用于排序——手册未提，**待确认**（截图与手册都只体现"最新在上"）。

### 5.4 展示

12. **条目内容**：小图标 + 短名称（文件夹名或盘符，如 `E:\`）。无时间戳、无完整路径常显；hover 是否有 tooltip——**待确认**。

13. **分组/排序**：没有"今天/昨天/更早"分组，就是**最新在最上**的单一列表。

14. **数量上限**：无硬编码上限的公开数字；官方明确"可在 Settings > Window > Sidebar 改 number of remembered folders"。**默认值多少、最大值多少——待确认**（v3 手册的 Window 页并未展开该小节）。

15. **搜索/过滤**：手册和截图都没有 History 内搜索框，**未发现**（标"未确认"而非"确定没有"）。侧边栏整体也没有搜索入口。

### 5.5 交互

16. **单击 / 双击 / 中键**：手册没有专门写 History 的点击行为，但 History 面板"made to look like favorites group"，而 Favorites 的规则是：单击在当前 active browser 的当前标签打开，MMB 在新标签打开；双栏布局下 hover 会出现两个小按钮让你选哪个 pane 打开。History 是否完全沿用这套——**待确认**，按"长得像收藏夹分组"推断大概率一致。

17. **右键菜单**：官方只提到头部 `…` 菜单（隐藏面板 / 清空缓存）。**条目级右键菜单的具体项未公开，待确认**（对照 Favorites 的条目菜单有"在新标签打开 / 换别名 / 从分组移除"，History 大概率有"打开 / 移除单条"，但无证据，不要照抄）。

18. **固定 / 拖动**：明确不能移动 History 面板、不能和收藏夹混排（见 5.1）。条目能否拖动——**待确认**；"固定"是 Favorites 的职责，History 本身没有 pin 概念。

19. **清空**：头部 `…` 菜单里"clear history cache"，是**全部清空**。是否支持删单条、有无确认对话框——**待确认**。

20. **History 面板快捷键**：**没有专门快捷键**。侧边栏整体 Alt+S。

### 5.6 持久化与隐私

21. **跨会话保存**：推断为**是**——更新日志 v3.91 有「Fixed issue with History pane having no items after a RDP connection」，说明它从某种持久数据恢复；v3.99 提到「Improved loading and saving for tags, favorites and the rest」。具体文件位置**待确认**（安装版设置在 `%LOCALAPPDATA%\OneCommander`，便携版在 exe 旁，见来源 [S4]；History 单独文件名未查到）。

22. **退出时清除 / 隐私模式**：手册与更新日志均未提及，**未发现**。

23. **多窗口实时同步**：按"全局一份 + regardless of window"推断为是，但**未实测确认**。

### 5.7 快捷键与导航

24. **后退/前进**（这是 per-tab 的 **path history**，不是侧边栏 History）：

   | 操作 | 快捷键 |
   |---|---|
   | 打开父目录 | `Backspace` 或 `Alt+Up` |
   | 上一个路径 | `Alt+Left` 或 **鼠标第 4 键**（侧键） |
   | 下一个路径 | `Alt+Right` 或 **鼠标第 5 键** |
   | 编辑路径 | `\` 或 `Alt+D` 或 `Ctrl+L` |
   | 折叠/展开侧边栏 | `Alt+S` |

   官方快捷键表明确注释：**"Path history is saved for each Tab"**。

25. **鼠标侧键 / 地址栏 / 面包屑与 History 的关系**：
   - 鼠标 4/5 键 → 走 **per-tab path history**；
   - 地址栏下拉（`Alt+↓` / `\` / `Alt+D` / `Ctrl+L`）→ 显示收藏、最近标签、**剪贴板路径**；更新日志 v3.93 起："Path dropdown contains **per-tab history** on top. Clipboard path, if any, shown on top"；
   - 面包屑式文件夹列（Miller columns）上方的箭头按钮也走 per-tab path history；
   - 三者都**不指向**侧边栏那份全局 History 面板。

### 5.8 概念区分

26. **History / Recent / Favorites 的定义**：

   | 概念 | 定义 | 谁维护 |
   |---|---|---|
   | **Sidebar History** | 最近打开的**文件夹**，全局最新在上 | 自动 |
   | **Favorites** | 用户固定的书签，可分组、可改名（alias）、可拖动排序 | 用户手动 |
   | **Recent Destinations** | 一个 flyout（浮层）里的"最近目的地"清单；v3.58 限制 `SavedDestinationsCount` 为 32，v3.80 增加"Settings > Other 清空"选项；v3.57 提到它"遮住导航窗格"的 bug | 自动 |
   | **Path history / tab history** | 每个标签自己的后退/前进栈；v3.72 可关去重 | 自动 |

   来源：官方 Sidebar/Tabs/Shortcutkeys 页 + 更新日志 3.22/3.57/3.58/3.72/3.80/3.93。

27. **与 Windows 资源管理器「最近访问」的本质区别**：资源管理器的"快速访问"把**固定项 + 最近文件 + 最近文件夹 + 访问频率**混在一个区域；OneCommander 把"手动固定"（Favorites）和"自动最近文件夹"（History）**彻底分成两个面板**，History 里不混文件、不显示频率。这正是第三方评测说的"sidebar shows you pinned locations but also your recent history"（来源 [S5]）。

**v4 beta 说明**：官方 beta 页列出的改动里**没有单独提到 History 面板**，主要是性能、预览、文件夹大小、Taskmaster、主题/工具栏、窗口与会话恢复（"saved windows, temporary windows, restoration of complete sessions"）、可搜索的设置等。v4 明确"不推荐生产使用"，本次规格**以 v3 为准**。

---

## 3. 证据与来源

**官方文档（权威）**

- [D1] Sidebar 页（History 段落是核心依据）：<https://onecommander.com/help2/Sidebar.html>
- [D2] Tabs 页（每标签持有 path/scroll/selection/history；Ctrl+T 克隆；Ctrl+Shift+T 恢复）：<https://onecommander.com/help2/Tabs.html>
- [D3] Shortcut keys 页（Alt+Left/Right、4th/5th mouse button、"Path history is saved for each Tab"、Alt+S）：<https://onecommander.com/help2/Shortcutkeys.html>
- [D4] Folder Columns and Navigation Pane 页（Per-tab path history 的详细说明、从 Favorites 建的标签初始无历史）：<https://onecommander.com/help2/FolderColumnsandNavigationPane.html>
- [D5] Path Edit Dropdown 页（下拉内容 = favorites / recent tabs / 剪贴板，搜索与自动补全）：<https://onecommander.com/help2/PathEditDropdown.html>
- [D6] Window 设置页（确认手册未展开 Sidebar 小节）：<https://onecommander.com/help2/Window.html>
- [D7] Other 设置页（新标签默认路径、tab alias 等）：<https://onecommander.com/help2/Other.html>
- [D8] 更新日志（3.22/3.57/3.58/3.72/3.80/3.91/3.93 的历史相关条目）：<https://onecommander.com/releasenotes.txt>
- [D9] v4 Beta 页：<https://onecommander.com/beta>
- [D10] 旧版 PDF 手册：无 History 章节，仅作旁证（<https://www.onecommander.com/help.pdf>）

**第三方（用于界面细节，可信度低于官方）**

- [S1] Online Computer Tips 教程与 History 截图（头部 `…` 菜单可"remove history pane"/"clear history cache"）：<https://onlinecomputertips.com/support-categories/software/onecommander-file-explorer-alternative>，截图 `s1350-1.jpg`
- [S2] XDA 评测（sidebar 同时有 pinned locations 与 recent history）：<https://www.xda-developers.com/reasons-onecommander-favorite-free-file-manager-windows-not-even-close/>
- [S3] How-To-Windows 中文评测（"历史"标签记录浏览历史）：<https://cn.how-to-windows.com/?p=77>
- [S4] 设置存放位置（安装版 `%LOCALAPPDATA%\OneCommander`，便携版在 exe 旁）：<https://filepathgeek.com/posts/onecommander-settings-location>
- [S5] Windows.day 评测（侧边栏历史分组用于回到先前文件夹）：<https://cn.windows.day/?p=152307>

**不可信来源（未采用）**：`onecommander.com.tw`、`one-commander.com` 等中文镜像站内容疑似机器生成，与官方手册冲突处一律以官方为准。

**明确标注"待确认"的项**：per-tab 历史是否跨标签继承 / 随关闭标签恢复、History 是否存访问时间、remembered folders 默认值与上限、History 条目右键菜单具体项、条目 hover tooltip、History 内是否可搜索、历史具体配置文件名、多窗口是否实时同步。这些在公开资料里查不到，不臆造。

---

## 4. 与当前实现的差距表

代码落点已在本仓库实测核对（行号基于当前工作树）。

| 维度 | OneCommander v3 | 我们现在 | 建议 |
|---|---|---|---|
| 入口位置 | 侧边栏分组，Favorites 之后、工具栏之前；不可移动、不可与收藏混排 | 侧边栏「历史记录」，Quick access 之后、Partitions 之前（`sidebarwidget.cpp:428-437`） | **保持**，已对齐 |
| 面板开关 | 头部 `…` 菜单可"remove history pane"隐藏整个面板 | 无头部菜单；只有右键**条目**才有"清空历史记录"（`sidebarwidget.cpp:350-372`） | **P0-1 补头部菜单** |
| 作用域 | 全局：所有窗口/标签共享一份 | 全局单例 `NavigationHistoryManager`（`navigationhistorymanager.h:18`） | **保持** |
| 双栏 | 不按 pane 分份 | 不按 pane 分份 | **保持** |
| 记录内容 | 只记文件夹 | 本地文件 + smb/ftp/sftp/dav/mtp 等可记录 scheme（`navigationhistorymanager.cpp:26-35,102-109`） | **保持**（比 OC 略宽，属已有能力） |
| 虚拟视图 | 未说明（待确认） | 不记 search/trash/recent/computer | **保持** |
| 去重规则 | 重复访问移到最上 | 重复访问移到最上，若已是第一条则 no-op（`navigationhistorymanager.cpp:55-73`） | **保持** |
| 后退/前进是否记入全局 | 不记（两套独立） | 不记：`HistoryStack::append` 的重复检查挡掉（`historystack.cpp:29-52`） | **保持** |
| 条目展示 | 图标 + 短名称；截图中不同文件夹显示不同图标 | 统一 `folder` 图标 + 短名称 + tooltip 全路径（`sidebarwidget.cpp:43-66`） | **P0-2 图标差异化** |
| 时间/日期分组 | 不显示、不分组 | 不存时间、不分组（`navigationhistorymanager.cpp:154-156` 只存 URL 字符串） | **保持** |
| 数量上限 | 设置里可改 remembered folders | 硬编码 20（`navigationhistorymanager.cpp:24,68-69,140-141`） | **P1-3 可配置**（可选，见约束） |
| 面板内搜索 | 未发现 | 无 | **保持** |
| 单击/中键 | 单击当前标签、MMB 新标签（推断，待确认）；双栏 hover 可选 pane | 单击当前标签（`sidebarwidget.cpp:483-488`）、中键后台新标签（`sidebarwidget.cpp:490-494`） | **保持** |
| 右键菜单 | 头部 `…`：隐藏面板 / 清空缓存；条目级待确认 | 条目级 4 项；头部右键只有"清空历史记录" | **P0-1** |
| 固定/拖动 | 面板不可拖动；pin 归 Favorites | 不可拖动，条目 flags 只有 Selectable/Enabled（`sidebarwidget.cpp:65`） | **保持** |
| 清空确认 | 待确认 | 无确认对话框，直接 `clear()`（`sidebarwidget.cpp:369-371`） | 待用户拍板 |
| 快捷键 | Alt+S 侧边栏；Alt+Left/Right + 鼠标 4/5 键走 per-tab 历史；无 History 面板快捷键 | 无侧边栏/后退前进快捷键；只有导航按钮（`navwidget.cpp:181-186,212-213`） | **P1-1** |
| 地址栏下拉 | 顶部显示 per-tab 路径历史 + 剪贴板路径（v3.93） | completer 数据源是搜索历史 / IP 历史（`addressbar.cpp:160-170`），**不是**导航历史 | **P1-2** |
| 持久化 | 推断跨会话；具体文件待确认 | `~/.config/xinchuang-explorer/navigation-history.json`，JSON 字符串数组（`navigationhistorymanager.cpp:111-159`） | **保持** |
| 架构冲突 | — | 侧边栏是**所有窗口共享的静态模型** `kSidebarModelIns`（`sidebarwidget.cpp:70`），与"全局历史"一致，无冲突 | 若改"每标签独立历史"则会冲突，见第 6 节问题 1 |

---

## 5. 改造方案（P0 / P1）

### P0-1：历史分组头部「…」菜单（隐藏面板 + 清空）

- **用户场景**：用户按 OneCommander 的习惯去点分组头部的 `…`，期望能隐藏整个 History 面板或清空；我们现在必须右键某个条目才能清空，且根本没有"隐藏面板"入口。
- **优先级**：P0（最直观的"看起来不一样"，且改动都在侧边栏内）。
- **实现难度**：中。需要在分组头（`SideBarItemSeparator`）上接点击/右键，弹 `DMenu`，复用现有的 `NavigationHistoryManager::clear()`。隐藏面板需要一个标志位 + 侧边栏显隐刷新；隐藏后如何恢复需在 `SideBarView` 空白处右键或设置里给入口（见第 6 节问题 2）。
- **代码落点**：`sidebarwidget.cpp:350-372` 的 `showHistoryContextMenu`（已含 clear 逻辑）；分组头对象在 `sidebarwidget.cpp:463-471` 遍历得到；头部点击委托在 `SideBarItemDelegate` / `SideBarView`（`sidebarwidget.cpp:500-504` 已接 `changeExpandState`）。

### P0-2：历史条目按路径取图标

- **用户场景**：OneCommander 截图里 `Documents` / `E:\` / `Pictures` 图标各不相同，一眼能分辨；我们全是同一个灰色文件夹图标，视觉上"不像"。
- **优先级**：P0（成本最低、观感差异最大）。
- **实现难度**：低-中。Qt 5.11 可用 `QFileIconProvider::icon(QFileInfo(...))` 或项目已有的 DFM 图标接口；网络路径/已不存在的路径要有 folder 图标回退；注意别为每个条目同步发网络请求。
- **代码落点**：`sidebarwidget.cpp:62` 的 `QIcon::fromTheme("folder")` 一行。

### P0-3（可选）： remembered folders 数量可配置

- **用户场景**：OneCommander 在 `Settings > Window > Sidebar` 让用户改保留条数；我们固定 20。
- **优先级**：P1（放在 P0 段是因为它同属"侧边栏数据层"，但按本项目"不要加一堆设置开关"的约束，可由用户拍板跳过）。
- **实现难度**：低。把常量改为从 DConfig 读，默认 20；`addUrl` 裁剪与 `load` 读取都用同一上限。项目已有 DConfig 用法可参考（`addressbar.cpp:166` 的 `DConfigSearch::kDisplaySearchHistory`）。
- **代码落点**：`navigationhistorymanager.cpp:24`（常量）、`68-69`（新增后裁剪）、`140-141`（加载时裁剪）。

### P1-1：后退/前进快捷键与鼠标侧键

- **用户场景**：OneCommander 用 Alt+Left/Right、鼠标第 4/5 键直接走 per-tab 路径历史；我们只有一个后退/前进按钮，键盘用户和习惯鼠标侧键的用户会觉得"历史不好用"。
- **优先级**：P1。
- **实现难度**：中。Alt+Left/Right 可用 `QShortcut` 或 titlebar 的 keyPressEvent；X11 下鼠标侧键需处理 `QEvent::MouseButtonPress` 的 `Qt::BackButton` / `Qt::ForwardButton`（这是 X11/Qt 行为，不涉及 Windows 专有 API）。
- **代码落点**：`navwidget.cpp:76-106`（`back()`/`forward()`）、`212-213`（按钮 connect）；快捷键注册位置需按实际 titlebar 的 shortcut 归属再确认（本仓库 `dfmplugin-titlebar` 下未找到 `QKeySequence` 注册，可能要走事件过滤器）。

### P1-2：地址栏下拉显示 per-tab 路径历史

- **用户场景**：OneCommander v3.93 起在地址栏下拉顶部显示当前标签的路径历史 + 剪贴板路径，形成"第二条历史动线"；我们的地址栏补全只有搜索历史/IP 历史。
- **优先级**：P1（改动较大，需先确认用户是否要这条完整体验）。
- **实现难度**：中-高。需要把当前标签的 `HistoryStack` 列表以只读方式暴露给 completer model，并与现有搜索历史项混排、去重；还要处理"当前路径"是否置顶。
- **代码落点**：`addressbar.cpp:160-170`（`AddressBarPrivate::updateHistory()`）、`completerview.cpp`；数据源 `navwidget.cpp:129`（`allNavStacks`）与 `159`（`switchHistoryStack`）。

---

## 6. 需要用户拍板的问题

1. **"和我想的不太一样"具体是哪一层？** 这决定 P0 做哪几项：
   - (a) 视觉：图标 / 头部 `…` 菜单 / 紧凑面板样式 → 做 P0-1/P0-2；
   - (b) 作用域：你期望**每个标签各自一份**历史，而不是全局共享 → 与 OneCommander 相反，且与侧边栏静态模型架构冲突（需单独设计）；
   - (c) 动线：你其实想要 OneCommander 那种**后退/前进 + 地址栏下拉**的 per-tab 历史 → 做 P1-1/P1-2。

2. **要不要做"隐藏历史记录面板"开关？** OneCommander 在头部 `…` 菜单提供；做了就得决定隐藏后从哪里恢复（侧边栏空白处右键 / 配置项 / 不可恢复只能重置）。本项目原则是"不加一堆设置开关"，请确认是否值得破例。

3. **20 条上限是否改成可配置？** 若要改，默认值继续用 20 还是跟 OneCommander 对齐到某个值（OneCommander 默认值**待确认**）？

4. **是否要补齐 per-tab 路径历史的快捷键与地址栏下拉？** 这是 OneCommander 完整 History 体验的一半，但改动面比侧边栏大；如果不做，请在决策记录里写明"我们只做全局文件夹历史"。

5. **清空历史要不要加确认对话框？** OneCommander 是否有确认**待确认**；我们现在是直接清空无确认。批量误清空无法撤销，建议至少给个确认。
