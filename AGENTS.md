# AGENTS.md

## 项目是什么
- **信创explorer**（仓库名 `XinChuang_explorer`）：面向不得不用 UOS 的办公用户，基于系统自带 `dde-file-manager` 做最小补丁，先把标签页交互改成浏览器习惯。
- 中文名与英文名并存；README 用中文。
- 当前阶段：**只有决策记录，尚未拉取源码**。不要臆造构建/测试命令；源码落地并验证后，把真实命令补到本文件。

## 先读这个
- `docs/decisions-file-manager.md` 是决策的唯一来源（目标、路线、许可证、验收标准都在里面）。
- 每定下一条新决策，就在该文件追加「结论 + 理由」；**不要删除或改写旧条目**，除非用户明确纠正。

## 容易猜错的环境事实
- 目标系统只有 **UOS Desktop 20 Professional，x86_64**；不做跨平台。
- 系统里的 `dde-file-manager` 是 **6.0.63.59**，依赖 **Qt 5.11.3 + DTK 5.6 + GCC 8**，不是 Qt6。
- 已安装 `qtbase5-dev`、`libdtkcore-dev`、`libdtkgui-dev`、`libdtkwidget-dev`、`cmake 3.22`、`g++ 8`，具备本地编译条件。
- 任何修改都必须在本机真实的文件管理器上手工验证，仓库目前没有自动化测试。

## 不要走错的路
- `libdfm-extension` 公共扩展 API 只能加右键菜单、文件角标、窗口事件，**不能拦截鼠标事件或控制标签页**。不要尝试用纯插件实现中键开标签，必须改 `dde-file-manager` 源码。
- 许可证 **GPL-3**：fork 后整个仓库保持 GPL-3，保留上游版权声明，不要引入不兼容许可证的代码。
- 只覆盖这台 UOS 机器，不要为其他发行版、架构或 Qt6 做兼容抽象。

## MVP 验收标准（用户已确认）
1. 文件管理器窗口中，中键点文件夹 → 后台新标签（不切换）
2. Ctrl+点击 → 新标签；Ctrl+Shift+点击 → 新窗口
3. 中键点标签 → 关闭
4. 图标视图与列表视图都生效
5. 桌面图标区不处理
6. 原有右键「在新标签页打开」、关闭最后一个标签的行为不回归

## 路线
- 先做最小补丁；后续再参考 Windows 资源管理器及 Windows 第三方文件管理器的优质功能逐步扩展。
- 作为独立开源项目发布，并注明基于 `dde-file-manager`。

## 构建与运行（本机已验证）
- 配置：
  `cmake -S . -B /tmp/opencode/dfm-build -DCMAKE_BUILD_TYPE=Debug -DCMAKE_INSTALL_PREFIX=/tmp/opencode/dfm-install`
- Debug 下 `CMakeLists.txt` 会强制开启测试，而测试会误链 conda 的 libgtest 导致链接失败。按需构建目标即可：
  `cmake --build /tmp/opencode/dfm-build -j8 --target dde-file-manager dfmplugin-workspace dfmplugin-sidebar`
- 运行：`bash scripts/run-debug.sh`。
- 运行必须做两件事，否则会启动失败或段错误：
  1. 隔离 `XDG_RUNTIME_DIR`：系统已有 `dde-file-manager -d` 持有单实例 socket，不隔离会直接把请求转给它。
  2. 清除 `LD_LIBRARY_PATH`、`QT_PLUGIN_PATH`、`QT_QPA_PLATFORM_PLUGIN_PATH`：用户 shell 可能注入 Qt 5.15（如 `/opt/deepin-shared-libs`），与本项目使用的系统 Qt 5.11 混用会崩溃。
- 验收靠手工操作真实窗口，目前没有自动化 UI 测试。
