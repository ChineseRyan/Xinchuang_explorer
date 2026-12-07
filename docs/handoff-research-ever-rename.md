# 交接文档：调研 Quicker「Ever重命名」并设计批量重命名

日期：2026-12-07
接收者：下一位接手调研的 agent

## 1. 项目背景

- 项目：**信创explorer**（仓库名 `XinChuang_explorer`），基于 `dde-file-manager` 的改进版，面向不得不用 UOS 的办公用户。
- 路线：最小补丁（`docs/decisions-file-manager.md` D11、D15）。
- 约束：UOS Desktop 20 Professional x86_64，Qt 5.11 + DTK 5.6 + GCC 8，只覆盖本机，GPL-3。
- 当前状态：中键/Ctrl 开标签、侧边栏中键开标签已完成；第一批小功能（Ctrl+Shift+T、双击空白回上级、Ctrl+Shift+C）已实现，见 D18/D19。

## 2. 这次要调研什么

用户提出：批量重命名想参考 Windows 上 **Quicker** 的一个动作，名字大概是「**Ever重命名**」。

注意：动作名不确定，可能是「Ever重命名」「EVER重命名」「EverRename」或类似变体，调研时先确认到底是哪一个动作。

需要回答：

1. **它到底是什么**：Quicker 动作库里的哪个动作？作者是谁？它的重命名界面长什么样？
2. **它提供哪些规则**：例如查找替换、正则、序列编号、前后缀、日期、大小写、扩展名处理、预览、冲突检测、撤销？
3. **它的交互流程**：选中文件 → 触发动作 → 编辑规则 → 预览 → 确认，还是别的？
4. **哪些值得借鉴**：对照 Total Commander、Directory Opus、XYplorer、Files 的批量重命名，找出「办公用户最常用、实现成本可控」的最小集。
5. **在我们的代码库里怎么落地**：给出功能范围与实现思路（不用写代码）。

## 3. 本仓库现状（调研前必读）

- 已有单文件重命名：`src/plugins/filemanager/core/dfmplugin-workspace/views/renamebar.cpp` / `.h`、`views/private/renamebar_p.h`。
- 文件操作入口：`src/plugins/filemanager/core/dfmplugin-workspace/utils/fileoperatorhelper.cpp`。
- 快捷键：`src/plugins/filemanager/core/dfmplugin-workspace/utils/shortcuthelper.cpp`（F2 重命名走 delegate 编辑器）。
- 决策记录：`docs/decisions-file-manager.md`（只读，不要修改）。
- 已有调研：`docs/research-windows-features.md`（批量重命名被列为 P1）。

## 4. 约束与筛选原则

- 目标用户是办公族，不是开发者：优先「一批照片/合同/报表」的常见整理需求。
- 最小补丁：不要设计成脚本引擎或插件系统。
- Qt 5.11 / DTK 5.6 可用，不要引入新依赖。
- 要能撤销（至少依赖现有的文件操作撤销机制，或明确说明不支持撤销的风险）。
- 必须处理：名称冲突、非法字符、空文件名、扩展名保留、部分文件失败。

## 5. 交付物

写入新文件：`docs/research-ever-rename.md`（中文）。建议结构：

1. **一页结论**：Ever重命名是什么 + 建议我们做哪 5–8 条规则。
2. **Ever重命名拆解**：界面、规则、交互流程（有截图描述更好，没有就文字）。
3. **横向对比**：TC / DO / XYplorer / Files 的同类功能。
4. **建议的最小集**：每条规则写「用户场景 + 优先级 + 实现难度」。
5. **交互设计草案**：在现有 renamebar 上如何扩展（多选时出现哪些控件、预览表、冲突提示）。
6. **风险与边界**：撤销、冲突、失败回滚、非本地文件（smb/trash）。

要求：

- 结论先行，不要贴大段网页原文。
- 不确定的地方标注「待确认」，不要臆造 Ever重命名的具体行为。
- **不要改源码、不要改构建配置、不要改决策记录**；这是纯调研任务。
