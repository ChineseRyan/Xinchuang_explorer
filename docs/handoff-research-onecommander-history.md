# 交接文档：调研 OneCommander 的「历史记录」并给出改造方案

日期：2026-12-08
接收者：下一位接手调研的 agent

## 1. 项目背景

- 项目：**信创explorer**（仓库名 `XinChuang_explorer`），基于 UOS 自带 `dde-file-manager` 的改进版文件管理器，面向不得不用 UOS 的办公用户。
- 目标系统：UOS Desktop 20 Professional，x86_64，Qt 5.11.3 + DTK 5.6 + GCC 8。
- 许可证 GPL-3，独立开源项目。
- 决策记录：`docs/decisions-file-manager.md`（**只读**，不要修改）。

## 2. 这次要调研什么

用户看了目前侧边栏的「历史记录」后说「和我想的不太一样」，要求改为**参考 Windows 平台 OneCommander 的历史记录**。

目前不知道具体是哪里不一样（入口位置？作用域？条目内容？交互？），所以调研要覆盖 OneCommander 历史记录的**整体交互模型**，而不是单一细节。

一句话任务：**搞清楚 OneCommander 的 History 到底长什么样、怎么用，然后对照我们的现状给出可落地的改造规格。**

## 3. 本仓库现状（调研前必读）

当前实现（决策 D29）：

- 侧边栏「快捷访问」下方新增可折叠分组「历史记录」。
- **全局**历史：所有窗口、所有标签共享一份。
- 跨会话持久化：`~/.config/xinchuang-explorer/navigation-history.json`。
- 最多 20 条，最新在上，按 URL 去重（重复访问会把条目移到最上）。
- 只在「真正的新导航」时记录：从标题栏 `HistoryStack::append` 记录；后退/前进、切换标签不重复记录。
- 条目不显示时间、不按日期分组、不能搜索、不能固定。
- 左键在当前标签打开，中键后台新标签；右键菜单：在新标签页打开 / 在新窗口打开 / 从历史记录中移除 / 清空历史记录。
- 只记录本地文件和常见网络协议（smb/ftp/sftp/dav/mtp 等），不记录 search/trash/recent/computer 等虚拟视图。
- 设备卸载时自动移除对应条目。

相关代码（供可行性判断，不要修改）：

- `src/dfm-base/utils/navigationhistorymanager.h` / `.cpp`：历史数据的保存、去重、持久化。
- `src/plugins/filemanager/core/dfmplugin-sidebar/treeviews/sidebarwidget.cpp` / `.h`：侧边栏分组与条目、右键菜单。
- `src/plugins/filemanager/core/dfmplugin-sidebar/treemodels/sidebarmodel.cpp` / `.h`：侧边栏树模型（所有窗口共享同一个静态模型）。
- `src/plugins/filemanager/core/dfmplugin-titlebar/utils/historystack.cpp`：每个标签的后退/前进栈，也是当前唯一的记录入口。
- `src/plugins/filemanager/core/dfmplugin-titlebar/views/navwidget.cpp`：后退/前进/新标签栈的管理。

## 4. 调研对象与信息源

OneCommander 是 Windows 上的闭源商业软件（作者 Milos Paripovic），**不要试图读源码**，从公开资料和界面行为入手：

- 官方在线手册：<https://onecommander.com/help2>（我用 webfetch 能打开入口页，子页面形如 `Introduction.html`，需要自己顺着目录找 History / Navigation / Tabs 相关页面）。
- 离线 CHM 手册：<https://onecommander.com/OneCommanderHelp.chm>（若工具能解析）。
- 官网功能页与截图：<https://onecommander.com/>
- 更新日志：<https://onecommander.com/releasenotes.txt>
- 社区：Discord、Google Groups（<https://groups.google.com/g/onecommander>）、GitHub 上的用户讨论、Reddit、YouTube 演示视频。
- 注意：`docs.onecommander.com` 当前访问不了，不要浪费时间。

版本说明：官网当前稳定版为 v3（3.108.0.0），v4 是公开 beta。以**用户能看到的稳定版 v3**为主，v4 若历史记录有变化单独注明。

## 5. 必须回答的问题清单

### 5.1 入口与布局
1. History 出现在哪里？左侧边栏、独立面板、地址栏下拉、菜单、快捷键弹窗？
2. 默认是否可见？能否开关/折叠？藏在哪个菜单或设置里？
3. 双栏（dual-pane）模式下，历史是每个 pane 一份还是共享？
4. 有没有截图/视频能看清 History 的真实界面？请描述布局。

### 5.2 作用域
5. 历史是每个标签一份、每个 pane 一份、每个窗口一份，还是全局一份？
6. 关闭标签/窗口后，它的历史会怎样？
7. 新标签是否继承上一个标签的历史？

### 5.3 记录内容
8. 记录的是「访问过的目录」还是「打开过的文件」？两者都记吗？
9. 搜索、过滤、压缩包内浏览、回收站、网络位置、虚拟文件夹会被记录吗？
10. 后退/前进会新增记录吗？重复访问同一路径会去重还是保留多条？
11. 是否保留每条的访问时间？同一路径多次访问保留最新时间还是全部？

### 5.4 展示
12. 条目显示什么？文件夹名、完整路径、图标、时间戳？悬停提示？
13. 是否按日期分组（今天/昨天/更早）？排序规则？
14. 有数量上限吗？自动清理旧条目吗？
15. History 内能搜索/过滤吗？

### 5.5 交互
16. 单击、双击、中键分别做什么？在当前标签打开还是新标签？
17. 右键菜单有哪些项？（在新标签打开、在新窗口打开、固定、删除单条、清空……）
18. 能否固定（pin）常用条目？能否拖动条目？
19. 如何清空历史？全部还是单条？有没有确认对话框？
20. 有没有打开 History 的快捷键？

### 5.6 持久化与隐私
21. 历史跨会话保存吗？存在哪里（配置文件/注册表）？
22. 有没有「退出时清除」或隐私模式？
23. 多窗口之间是否实时同步？

### 5.7 快捷键与导航
24. 后退/前进的快捷键是什么？History 面板本身有没有快捷键？
25. 鼠标侧键、地址栏、面包屑与 History 的关系？

### 5.8 概念区分
26. OneCommander 是否区分 History（访问过的目录）、Recent（最近文件）、Favorites（收藏）？各自的定义是什么？
27. 与 Windows 资源管理器的「最近访问」有什么本质区别？

## 6. 约束与筛选原则

- 只覆盖本机 UOS，不要设计跨平台抽象；不要建议 Windows 专有 API。
- Qt 5.11 / DTK 5.6，不引入新依赖。
- 侧边栏目前是**所有窗口共享的单一静态模型**；如果 OneCommander 的历史是「每个标签独立」，要明确指出这与现有架构的冲突和最小改法。
- 最小补丁原则：优先复用现有的 `NavigationHistoryManager`、`HistoryStack`、侧边栏模型，不要重写导航系统。
- 目标用户是办公族：宁可少而清楚，不要做成开发者工具。
- 不要加一堆设置开关；交互改动默认就是用户想要的。

## 7. 交付物

写入新文件：`docs/research-onecommander-history.md`（中文）。建议结构：

1. **一页结论**：OneCommander 的历史记录是什么形态，建议我们改成什么样。
2. **OneCommander 拆解**：按 5.1–5.8 的维度逐条写，能截图就描述截图内容。
3. **证据与来源**：每条结论尽量带链接或出处；界面看不到、只能推测的明确标「未确认」。
4. **与当前实现的差距表**：一行一个维度（作用域、展示、条目内容、交互、持久化、快捷键……），列出 OneCommander / 我们现在的做法 / 建议。
5. **改造方案**：P0/P1 优先级，每条写「用户场景 + 优先级 + 实现难度 + 代码落点（文件/类）」。
6. **需要用户拍板的问题**：列出 2–5 个真正有分歧的选项。

要求：

- 结论先行，不要贴大段网页原文。
- **不确定就写「待确认」，绝不臆造** OneCommander 的行为。
- **不要改源码、不要改构建配置、不要改决策记录**；这是纯调研任务。
