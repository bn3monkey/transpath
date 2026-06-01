#!/usr/bin/env bash
# =============================================================================
# install.sh — transpath 바이너리 다운로드 + SHA256 무결성 검증 + 설치
# -----------------------------------------------------------------------------
# GitHub Release 에서 현재 OS/arch 에 맞는 바이너리를 받아 체크섬을 검증한 뒤
# 지정한 디렉토리에 설치한다.
#
# 사용법:
#   ./install.sh [설치_디렉토리]        # 기본: 현재 디렉토리
#
# 환경변수:
#   TRANSPATH_REPO     GitHub repo 슬러그 (기본: bn3monkey/transpath)
#   TRANSPATH_VERSION  릴리스 태그 (기본: latest)
#
# 예:
#   ./install.sh ./tools
#   TRANSPATH_VERSION=v1.0.0 ./install.sh /usr/local/bin
# =============================================================================
set -euo pipefail

REPO="${TRANSPATH_REPO:-bn3monkey/transpath}"
VERSION="${TRANSPATH_VERSION:-latest}"
DEST="${1:-.}"

log() { echo "[install] $*"; }
die() { echo "[install][ERROR] $*" >&2; exit 1; }

# ----- OS / arch 판별 → 릴리스 자산 이름 -------------------------------------
uname_s="$(uname -s)"
uname_m="$(uname -m)"
case "$uname_s" in
    Linux)
        case "$uname_m" in
            x86_64|amd64) ASSET="transpath-linux-x86_64" ;;
            *) die "지원하지 않는 Linux 아키텍처: $uname_m" ;;
        esac
        OUT="transpath"
        ;;
    MINGW*|MSYS*|CYGWIN*)
        ASSET="transpath-windows-x64.exe"
        OUT="transpath.exe"
        ;;
    *)
        die "지원하지 않는 OS: $uname_s (현재 Windows/Linux 바이너리만 제공)"
        ;;
esac
log "대상 자산 : $ASSET"

# ----- 다운로드 URL ----------------------------------------------------------
if [ "$VERSION" = "latest" ]; then
    BASE="https://github.com/$REPO/releases/latest/download"
else
    BASE="https://github.com/$REPO/releases/download/$VERSION"
fi

# ----- 다운로드 도구 ---------------------------------------------------------
fetch() {  # fetch <url> <out>
    if command -v curl >/dev/null 2>&1; then
        curl -fsSL "$1" -o "$2"
    elif command -v wget >/dev/null 2>&1; then
        wget -qO "$2" "$1"
    else
        die "curl 또는 wget 이 필요합니다."
    fi
}

TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

log "다운로드 : $BASE/$ASSET"
fetch "$BASE/$ASSET" "$TMP/$ASSET" || die "바이너리 다운로드 실패"
log "다운로드 : $BASE/SHA256SUMS"
fetch "$BASE/SHA256SUMS" "$TMP/SHA256SUMS" || die "SHA256SUMS 다운로드 실패"

# ----- 무결성 검증 -----------------------------------------------------------
log "SHA256 검증 중..."
(
    cd "$TMP"
    if command -v sha256sum >/dev/null 2>&1; then
        sha256sum -c SHA256SUMS --ignore-missing
    elif command -v shasum >/dev/null 2>&1; then
        grep " $ASSET\$" SHA256SUMS | shasum -a 256 -c -
    else
        die "sha256sum 또는 shasum 이 필요합니다."
    fi
) || die "체크섬 불일치 — 설치를 중단합니다."
log "무결성 검증 통과"

# ----- 설치 ------------------------------------------------------------------
mkdir -p "$DEST"
install_path="$DEST/$OUT"
mv "$TMP/$ASSET" "$install_path"
chmod +x "$install_path" 2>/dev/null || true
log "설치 완료 : $install_path"
