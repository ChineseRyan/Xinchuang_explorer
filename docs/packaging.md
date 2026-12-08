# 打包与分发设计

日期：2026-12-07
相关决策：D24（安装策略 C）、D25（发布渠道 B）、D26（品牌与版本）、D27（默认接管开关）、D28（图标）

## 目标

- 与系统自带的 `dde-file-manager` **并存**，不覆盖系统文件。
- 用户可显式选择是否把 信创explorer 设为默认文件管理器（应用内开关）。
- 安装包发布到 GitHub Releases，并同步 Gitee。

## 包结构（deb）

```
/usr/bin/xinchuang-explorer
/usr/lib/<multiarch>/xinchuang-explorer/
    libdfm-*.so*
    dde-file-manager/tools/...          # 缩略图等工具（若安装）
    plugins/
        common-core/
        filemanager-core/
        common-edge/
        filemanager-edge/
        previews/
/usr/share/applications/xinchuang-explorer.desktop
/usr/share/icons/hicolor/scalable/apps/xinchuang-explorer.svg
```

- 私有库与插件全部放在自己的目录，避免 ABI 冲突。
- 可执行文件安装为 `xinchuang-explorer`。

## 身份策略

- 代码中显式 `setApplicationName("dde-file-manager")`：继续复用系统包提供的翻译（`.qm`）、DConfig 和已有配置，避免整套语言/配置体系失效。
- 单实例 key 改为 `xinchuang-explorer`：允许与系统文件管理器同时运行。
- `setDesktopFileName("xinchuang-explorer")`：任务栏/窗口按我们的 desktop 条目归组。
- 窗口显示名：信创explorer；图标主题名：xinchuang-explorer。

## 运行时依赖

包声明依赖系统已有的 `dde-file-manager`，原因：

- 提供 DConfig schema 与翻译文件。
- 提供 `libdfm-io`、`libdfm-mount`、`libdfm-burn` 等仍由系统包管理的库。
- 系统 daemon/server 组件继续由原包提供，我们不接管。

副作用：卸载系统文件管理器会破坏本应用；这是策略 C 的代价。

## 构建安装包

```bash
bash scripts/build-deb.sh
```

可覆盖的环境变量：`VERSION`、`BUILD_DIR`、`STAGE_DIR`、`OUT_DIR`、`JOBS`、`MAINTAINER`。

产物：`dist/xinchuang-explorer_<version>_<arch>.deb`。

## 安装 / 卸载

```bash
sudo dpkg -i dist/xinchuang-explorer_0.1.0_amd64.deb
sudo apt-get -f install   # 如有缺失依赖
sudo dpkg -r xinchuang-explorer
```

### 维护脚本

- `prerm`：在 `upgrade` / `remove` 时向所有正在运行的 `xinchuang-explorer` 进程发送 SIGTERM（1 秒后对残留进程 SIGKILL）。应用有常驻后台进程（`dfm.headless` 默认开启）并占用单实例 socket，不先停掉旧进程，重装后启动的仍是旧实例。SIGTERM 同时会阻止其再拉起新的后台进程。
- `postinst`：刷新 desktop 数据库与图标缓存（工具存在时）。
- 注意：升级时会关闭正在运行的窗口（会话可恢复），正在进行的文件操作会被中断。

## 默认文件管理器开关（待实现）

计划在设置对话框中加入一个可逆开关：

- 读取：`xdg-mime query default inode/directory`
- 开启：`xdg-mime default xinchuang-explorer.desktop inode/directory`
- 关闭：恢复为 `dde-file-manager.desktop`（或用户原来的值）

具体落点：`src/dfm-base/dialogs/settingsdialog/settingdialog.cpp` 的 widget factory + 设置模板 JSON。

## 待办

- [ ] 验证系统翻译在 `applicationName=dde-file-manager` 下能被正确加载
- [ ] 验证私有 RPATH 下插件与库都能加载
- [x] 应用内「设为默认」开关（设置对话框，待实机验证）
- [ ] Gitee 镜像发布流程
- [ ] 包签名与 sha256 校验（可选）
