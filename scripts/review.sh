#!/usr/bin/env sh
# Local review and release-prep script for ObConf.
# Runs the same build/test/install/dist matrix as .github/workflows/ci.yml.

set -eu

ROOT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
DIST_MODE=0
DEB_MODE=0
RPM_MODE=0
DIST_OUT=""

usage() {
    cat <<'EOF'
Usage: scripts/review.sh [OPTIONS]

Run the local ObConf review matrix (GCC full, Clang full, ASan+UBSan,
GCC no-NLS, staged install, and meson dist).

Options:
  --dist [DIR]    Prepare a clean release tarball via 'meson dist' (requires
                  a clean git working tree) and copy it + .sha256sum to DIR
                  (default: ./dist).
  --deb [DIR]     Build Debian/Ubuntu .deb package via dpkg-buildpackage and
                  copy it + SHA256SUMS-deb to DIR (default: ./dist).
  --rpm [DIR]     Build Fedora .rpm and .src.rpm packages via rpmbuild and
                  copy them + SHA256SUMS-rpm to DIR (default: ./dist).
  --help          Show this help and exit.
EOF
}

while [ $# -gt 0 ]; do
    case "$1" in
        --dist)
            DIST_MODE=1
            if [ $# -gt 1 ] && [ "${2#-}" = "$2" ]; then
                DIST_OUT="$2"
                shift 2
            else
                DIST_OUT="$ROOT_DIR/dist"
                shift
            fi
            ;;
        --deb)
            DEB_MODE=1
            if [ $# -gt 1 ] && [ "${2#-}" = "$2" ]; then
                DIST_OUT="$2"
                shift 2
            else
                DIST_OUT="$ROOT_DIR/dist"
                shift
            fi
            ;;
        --rpm)
            RPM_MODE=1
            if [ $# -gt 1 ] && [ "${2#-}" = "$2" ]; then
                DIST_OUT="$2"
                shift 2
            else
                DIST_OUT="$ROOT_DIR/dist"
                shift
            fi
            ;;
        --help|-h)
            usage
            exit 0
            ;;
        *)
            echo "Unknown option: $1" >&2
            usage >&2
            exit 2
            ;;
    esac
done

TMP_ROOT=$(mktemp -d "${TMPDIR:-/tmp}/obconf-review-XXXXXX")
trap 'rm -rf "$TMP_ROOT"' EXIT

step() {
    printf '\n==> %s\n' "$1"
}

run_config() {
    name="$1"
    cc="$2"
    shift 2
    bdir="$TMP_ROOT/$name"

    step "[$name] configure ($cc)"
    CC="$cc" meson setup "$bdir" "$ROOT_DIR" "$@" >/dev/null

    step "[$name] compile"
    meson compile -C "$bdir"

    step "[$name] test"
    G_DEBUG=gc-friendly meson test -C "$bdir" --print-errorlogs
}

if [ "$DIST_MODE" -eq 1 ]; then
    bdir="$TMP_ROOT/release-dist"
    step "Configure release build for meson dist"
    meson setup "$bdir" "$ROOT_DIR" --prefix=/usr -Dnls=enabled >/dev/null
    step "Build & verify dist tarball (requires clean git tree)"
    meson dist -C "$bdir" --formats xztar ${ACT:+--allow-dirty}
    mkdir -p "$DIST_OUT"
    cp -v "$bdir"/meson-dist/obconf-*.tar.xz* "$DIST_OUT"/
    printf '\nRelease archive written to %s\n' "$DIST_OUT"
    exit 0
fi

if [ "$DEB_MODE" -eq 1 ]; then
    if ! command -v dpkg-buildpackage >/dev/null 2>&1; then
        echo "dpkg-buildpackage not found (run on Debian/Ubuntu or via 'act -W .github/workflows/release.yml -j deb')" >&2
        exit 1
    fi
    bdir="$TMP_ROOT/deb-dist"
    unpack="$TMP_ROOT/deb-unpack"
    mkdir -p "$unpack"
    step "Creating source tarball (with generated debian/) via meson dist"
    meson setup "$bdir" "$ROOT_DIR" -Dnls=enabled >/dev/null
    meson dist -C "$bdir" --formats xztar --no-tests --allow-dirty
    tar -xJf "$bdir"/meson-dist/obconf-*.tar.xz -C "$unpack"
    src_dir=$(find "$unpack" -mindepth 1 -maxdepth 1 -type d | head -n 1)
    step "Building .deb package via dpkg-buildpackage"
    (cd "$src_dir" && dpkg-buildpackage -us -uc -b)
    mkdir -p "$DIST_OUT"
    cp -v "$unpack"/*.deb "$DIST_OUT"/
    (cd "$DIST_OUT" && sha256sum *.deb > SHA256SUMS-deb)
    printf '\nDebian package written to %s\n' "$DIST_OUT"
    exit 0
fi

if [ "$RPM_MODE" -eq 1 ]; then
    if ! command -v rpmbuild >/dev/null 2>&1; then
        echo "rpmbuild not found (run on Fedora or via 'act -W .github/workflows/release.yml -j rpm')" >&2
        exit 1
    fi
    bdir="$TMP_ROOT/rpm-dist"
    topdir="$TMP_ROOT/rpmbuild"
    mkdir -p "$topdir/SOURCES" "$topdir/SPECS" "$topdir/BUILD" "$topdir/RPMS" "$topdir/SRPMS"
    step "Creating source tarball (with generated fedora/obconf.spec) via meson dist"
    meson setup "$bdir" "$ROOT_DIR" -Dnls=enabled >/dev/null
    meson dist -C "$bdir" --formats xztar --no-tests --allow-dirty
    tarball=$(ls "$bdir"/meson-dist/obconf-*.tar.xz | head -n 1)
    step "Building Fedora RPMs directly from tarball via rpmbuild -ta"
    rpmbuild --define "_topdir $topdir" -ta "$tarball"
    mkdir -p "$DIST_OUT"
    find "$topdir/RPMS" "$topdir/SRPMS" -name '*.rpm' -exec cp -v {} "$DIST_OUT/" \;
    (cd "$DIST_OUT" && sha256sum *.rpm > SHA256SUMS-rpm)
    printf '\nRPM packages written to %s\n' "$DIST_OUT"
    exit 0
fi

# 1. GCC full + staged install + dist check
run_config gcc-full gcc --prefix=/usr -Dnls=enabled

step "[gcc-full] stage install"
stage="$TMP_ROOT/stage"
meson install -C "$TMP_ROOT/gcc-full" --destdir="$stage" >/dev/null

step "[gcc-full] meson dist --allow-dirty"
meson dist -C "$TMP_ROOT/gcc-full" --formats xztar --allow-dirty

# 2. Clang full
if command -v clang >/dev/null 2>&1; then
    run_config clang-full clang -Dnls=enabled
fi

# 3. GCC release
run_config gcc-release gcc --buildtype=release -Dnls=enabled

# 4. GCC sanitizers
run_config gcc-sanitizers gcc -Db_sanitize=address,undefined -Db_lundef=false -Dnls=enabled

# 5. GCC no-NLS
run_config gcc-no-nls gcc -Dnls=disabled

printf '\nAll ObConf review checks passed!\n'
