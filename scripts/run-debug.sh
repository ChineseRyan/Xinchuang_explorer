#!/usr/bin/env bash
# 启动本地编译的 Debug 版 dde-file-manager。
#
# 两个必须的隔离：
# 1. XDG_RUNTIME_DIR：系统已有一个 `dde-file-manager -d` 持有单实例 socket，
#    不隔离的话新进程会把请求转给它然后退出。
# 2. LD_LIBRARY_PATH / QT_PLUGIN_PATH / QT_QPA_PLATFORM_PLUGIN_PATH：
#    用户 shell（如 conda）可能注入其他 Qt（例如 /opt/deepin-shared-libs 的
#    Qt 5.15），而本项目用系统 Qt 5.11 编译，混用会段错误。
set -euo pipefail

BUILD_DIR="${BUILD_DIR:-/tmp/opencode/dfm-build}"
RUNTIME_DIR="${RUNTIME_DIR:-/tmp/opencode/xdg-runtime}"

mkdir -p "$RUNTIME_DIR"
chmod 700 "$RUNTIME_DIR"
rm -f "$RUNTIME_DIR/dde-file-manager"

unset LD_LIBRARY_PATH QT_PLUGIN_PATH QT_QPA_PLATFORM_PLUGIN_PATH

export XDG_RUNTIME_DIR="$RUNTIME_DIR"
export DBUS_SESSION_BUS_ADDRESS="${DBUS_SESSION_BUS_ADDRESS:-unix:path=/run/user/$(id -u)/bus}"

exec "$BUILD_DIR/src/apps/dde-file-manager/dde-file-manager" "$@"
