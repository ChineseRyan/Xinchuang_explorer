# 信创explorer

> 面向不得不用 UOS 的办公用户，把系统自带的文件管理器改得更顺手。

信创explorer（仓库名 `XinChuang_explorer`）基于 UOS/Deepin 自带的 `dde-file-manager` 做最小补丁：先把标签页交互改成浏览器习惯，再补充少量高频效率功能。只面向本机环境，不做跨平台兼容层。

- 上游基线：`dde-file-manager 6.0.58.91`
- 许可：GPL-3.0-or-later
- 平台：UOS Desktop 20 Professional，x86_64

## 功能

### 标签页与导航

- **中键点击文件夹** → 后台新标签，不切换当前目录
- **中键点击侧边栏**的目录或快捷访问项 → 后台新标签
- **侧边栏「历史记录」**：最近打开的路径（跨重启保留，最多 20 条），左键打开、中键后台标签，右键可移除单条或清空
- **Ctrl+Shift+T** 重开误关的标签（每个窗口记住最近 10 个）
- **双击空白区域** → 返回上一级
- **Ctrl+Shift+C** 复制路径：
  - 有选中项：复制选中项的完整路径，多选时每行一个
  - 无选中项：复制当前目录路径
- `Ctrl` / `Ctrl+Shift` 点击保留标准多选语义
- 其余标签快捷键沿用上游：`Ctrl+T` 新建、`Ctrl+W` 关闭、`Ctrl+Tab` 切换、`Ctrl+1~9` 跳转等

### 批量重命名

多选文件后右键「重命名」打开重命名栏：

- **实时预览**：原名 / 新名 / 状态并排显示
- **查找替换**，可选正则表达式
- **加前缀 / 加后缀 / 在指定字符位置插入文本**
- **序号**：起始值、步长、补零位数、序号放在名称前或后
- **冲突检测**：目标重名、目标已存在、非法字符、空名称、父子目录同批改名
- **撤销上次**：一次批量改名作为一次撤销，而不是 N 次
- 扩展名默认保持不变，规则只作用于主名
- 目前只支持本地文件

## 平台与依赖

- UOS Desktop 20 Professional，x86_64
- 系统自带 Qt 5.11、DTK 5.6、GCC 8
- CMake 3.22 及以上
- 不使用 Qt6，不兼容其他发行版或架构

## 构建

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build -j"$(nproc)" --target \
    dde-file-manager \
    dfmplugin-workspace \
    dfmplugin-sidebar \
    dfmplugin-titlebar \
    dfmplugin-fileoperations
```

说明：Debug 构建会强制开启测试目标，而测试可能链接到环境里的其他 `gtest` 导致链接失败；按上面的目标列表构建可以绕开测试。

## 运行

```bash
bash scripts/run-debug.sh
```

脚本做两件必需的事：

1. 隔离 `XDG_RUNTIME_DIR`：系统里通常已有常驻的 `dde-file-manager -d` 持有单实例 socket，不隔离的话新进程只会把请求转给它。
2. 清除 `LD_LIBRARY_PATH`、`QT_PLUGIN_PATH`、`QT_QPA_PLATFORM_PLUGIN_PATH`：避免混入其他 Qt 版本（例如 Qt 5.15）导致崩溃。

## 安装

当前只支持 UOS Desktop 20 x86_64。从源码构建 deb：

```bash
bash scripts/build-deb.sh
sudo dpkg -i dist/xinchuang-explorer_0.1.0_amd64.deb
sudo apt-get -f install   # 如有缺失依赖
```

安装后从启动器打开「信创explorer」，或运行 `xinchuang-explorer`。重装/升级会自动停掉正在运行的旧实例，不需要先卸载。

- 与系统自带的文件管理器**并存**，不覆盖系统文件。
- 设置对话框中可切换是否作为默认文件管理器。
- 卸载：`sudo dpkg -r xinchuang-explorer`

## 已知限制

- 只针对 UOS Desktop 20 / x86_64，未做其他平台适配
- 批量重命名预览只支持本地文件，网络路径与回收站保持上游行为
- 没有自动化 UI 测试，验收依赖手工操作
- 与上游的差异尽量保持最小，便于跟进上游更新

## 许可证

GPL-3.0-or-later。本项目基于 UnionTech / Deepin 的 `dde-file-manager`，保留上游版权声明；分发与修改需遵守 GPL-3 条款。完整许可证见 [LICENSE](LICENSE)。

## 致谢

- **统信 UOS / UnionTech**：上游 `dde-file-manager` 的开发者与维护者；本项目的源码基线来自统信 UOS 仓库的 6.0.58.91
- [dde-file-manager](https://github.com/linuxdeepin/dde-file-manager) 与 Deepin 社区
- 交互设计参考 Windows 资源管理器及第三方文件管理器：Total Commander、Directory Opus、XYplorer、Everything、Files 等
