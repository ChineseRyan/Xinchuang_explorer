#!/usr/bin/env bash
# 构建 信创explorer 的 .deb 安装包（与系统自带的 dde-file-manager 并存）。
#
# 关键点：
# - 应用私有库与插件装在 /usr/lib/<multiarch>/xinchuang-explorer，不覆盖系统文件。
# - 二进制安装为 /usr/bin/xinchuang-explorer；运行时通过代码里的独立单实例 key
#   与系统文件管理器共存。
# - 依赖系统已有的 dde-file-manager 包（提供 DConfig、翻译和 dfm-io/mount/burn 等库）。
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
VERSION="${VERSION:-0.1.0}"
BUILD_DIR="${BUILD_DIR:-/tmp/opencode/dfm-release}"
STAGE_DIR="${STAGE_DIR:-/tmp/opencode/dfm-deb}"
OUT_DIR="${OUT_DIR:-$ROOT/dist}"
JOBS="${JOBS:-$(nproc)}"
MAINTAINER="${MAINTAINER:-ChineseRyan <lu390943225@gmail.com>}"

ARCH="$(dpkg --print-architecture)"
MULTIARCH="$(dpkg-architecture -qDEB_HOST_MULTIARCH 2>/dev/null || gcc -print-multiarch)"
PKG_NAME="xinchuang-explorer"
LIB_DIR="/usr/lib/${MULTIARCH}/xinchuang-explorer"
PLUGIN_DIR="${LIB_DIR}/plugins"

echo "==> 配置 Release 构建"
cmake -S "$ROOT" -B "$BUILD_DIR" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=/usr \
    -DLIB_INSTALL_DIR="$LIB_DIR" \
    -DDFM_PLUGIN_DIR="$PLUGIN_DIR" \
    -DCMAKE_INSTALL_RPATH="$LIB_DIR" \
    -DXINCHUANG_VERSION="$VERSION" \
    -DBUILD_DOCS=OFF

echo "==> 编译（-j${JOBS}）"
cmake --build "$BUILD_DIR" -j"$JOBS"

echo "==> 安装到暂存目录"
rm -rf "$STAGE_DIR"
mkdir -p "$STAGE_DIR/install"
DESTDIR="$STAGE_DIR/install" cmake --install "$BUILD_DIR"

INST="$STAGE_DIR/install"
PKG="$STAGE_DIR/pkg"
rm -rf "$PKG"
mkdir -p "$PKG/DEBIAN" \
         "$PKG/usr/bin" \
         "$PKG/usr/share/applications" \
         "$PKG/usr/share/icons/hicolor/scalable/apps" \
         "$PKG$LIB_DIR" \
         "$PKG$PLUGIN_DIR"

echo "==> 组装包内容"
# 主程序：安装为 xinchuang-explorer
install -m 0755 "$INST/usr/bin/dde-file-manager" "$PKG/usr/bin/xinchuang-explorer"

# 私有库与工具（保留目录结构，插件目录单独处理）
(
    cd "$INST$LIB_DIR"
    find . -mindepth 1 -maxdepth 1 ! -name plugins -exec cp -a {} "$PKG$LIB_DIR/" \;
)

# 只带文件管理器应用实际加载的插件目录
for d in common-core filemanager-core common-edge filemanager-edge previews; do
    if [ -d "$INST$PLUGIN_DIR/$d" ]; then
        cp -a "$INST$PLUGIN_DIR/$d" "$PKG$PLUGIN_DIR/"
    fi
done

# desktop 条目与图标
install -m 0644 "$ROOT/src/apps/dde-file-manager/xinchuang-explorer.desktop" \
    "$PKG/usr/share/applications/"
install -m 0644 "$ROOT/src/apps/dde-file-manager/assets/icons/xinchuang-explorer.svg" \
    "$PKG/usr/share/icons/hicolor/scalable/apps/"

echo "==> 剥离调试符号"
find "$PKG" -type f \( -name "*.so*" -o -path "$PKG/usr/bin/*" \) -exec strip --strip-unneeded {} +

echo "==> 生成 DEBIAN 元数据"

# 升级/卸载前停掉旧实例：应用有常驻后台进程（dfm.headless 默认开启），
# 它占着单实例 socket，不杀掉的话下次启动只是把请求转给旧进程，
# 用户看到的就是“安装成功但应用没更新”。
cat > "$PKG/DEBIAN/prerm" <<'PRERM'
#!/bin/sh
set -e

stop_instances()
{
    sig="$1"
    for exe in /proc/[0-9]*/exe; do
        target=$(readlink "$exe" 2>/dev/null) || continue
        target=${target% (deleted)}
        [ "$target" = "/usr/bin/xinchuang-explorer" ] || continue
        pid=${exe#/proc/}
        pid=${pid%/exe}
        kill "-$sig" "$pid" 2>/dev/null || true
    done
}

case "$1" in
    upgrade|remove)
        # SIGTERM 让应用正常退出，且不会再拉起新的后台进程。
        stop_instances TERM
        sleep 1
        stop_instances KILL
        ;;
esac

exit 0
PRERM
chmod 0755 "$PKG/DEBIAN/prerm"

cat > "$PKG/DEBIAN/postinst" <<'POSTINST'
#!/bin/sh
set -e

if command -v update-desktop-database >/dev/null 2>&1; then
    update-desktop-database -q /usr/share/applications || true
fi

if command -v gtk-update-icon-cache >/dev/null 2>&1; then
    gtk-update-icon-cache -q -t -f /usr/share/icons/hicolor || true
fi

exit 0
POSTINST
chmod 0755 "$PKG/DEBIAN/postinst"

INSTALLED_SIZE="$(du -sk "$PKG" | cut -f1)"
cat > "$PKG/DEBIAN/control" <<EOF
Package: $PKG_NAME
Version: $VERSION
Section: utils
Priority: optional
Architecture: $ARCH
Maintainer: $MAINTAINER
Installed-Size: $INSTALLED_SIZE
Depends: dde-file-manager, xdg-utils
Description: 信创explorer - 改进版 UOS 文件管理器
 基于 dde-file-manager 源码的改进版：中键后台标签、侧边栏中键开标签、
 重开关闭的标签、双击空白返回上级、复制路径，以及带实时预览和冲突检测
 的批量重命名。
 .
 与系统自带文件管理器并存安装，不覆盖系统文件。
EOF

(
    cd "$PKG"
    find usr -type f -print0 | xargs -0 md5sum > DEBIAN/md5sums
)

mkdir -p "$OUT_DIR"
DEB_FILE="$OUT_DIR/${PKG_NAME}_${VERSION}_${ARCH}.deb"
dpkg-deb --build --root-owner-group "$PKG" "$DEB_FILE"

echo "==> 完成：$DEB_FILE"
dpkg-deb --info "$DEB_FILE" | sed -n '1,20p'
