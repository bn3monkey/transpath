<#
.SYNOPSIS
  transpath 바이너리 다운로드 + SHA256 무결성 검증 + 설치 (Windows/PowerShell).

.DESCRIPTION
  GitHub Release 에서 현재 아키텍처에 맞는 바이너리를 받아 체크섬을 검증한 뒤
  지정한 디렉토리에 설치한다.

.PARAMETER Dest
  설치 디렉토리 (기본: 현재 디렉토리).

.EXAMPLE
  ./install.ps1 -Dest .\tools
  $env:TRANSPATH_VERSION='v1.0.0'; ./install.ps1 -Dest 'C:\bin'

.NOTES
  환경변수:
    TRANSPATH_REPO     GitHub repo 슬러그 (기본: bn3monkey/transpath)
    TRANSPATH_VERSION  릴리스 태그 (기본: latest)
#>
[CmdletBinding()]
param(
    [string]$Dest = "."
)

$ErrorActionPreference = "Stop"

$repo    = if ($env:TRANSPATH_REPO)    { $env:TRANSPATH_REPO }    else { "bn3monkey/transpath" }
$version = if ($env:TRANSPATH_VERSION) { $env:TRANSPATH_VERSION } else { "latest" }

function Log([string]$m) { Write-Host "[install] $m" }

# ----- 아키텍처 판별 → 자산 이름 --------------------------------------------
$arch = $env:PROCESSOR_ARCHITECTURE
if ($arch -ne "AMD64") {
    throw "지원하지 않는 아키텍처: $arch (현재 x64 바이너리만 제공)"
}
$asset = "transpath-windows-x64.exe"
$out   = "transpath.exe"
Log "대상 자산 : $asset"

# ----- 다운로드 URL ----------------------------------------------------------
if ($version -eq "latest") {
    $base = "https://github.com/$repo/releases/latest/download"
} else {
    $base = "https://github.com/$repo/releases/download/$version"
}

$tmp = New-Item -ItemType Directory -Path (Join-Path $env:TEMP ("transpath-" + [guid]::NewGuid().ToString()))
try {
    $assetPath = Join-Path $tmp $asset
    $sumsPath  = Join-Path $tmp "SHA256SUMS"

    Log "다운로드 : $base/$asset"
    Invoke-WebRequest -Uri "$base/$asset" -OutFile $assetPath -UseBasicParsing
    Log "다운로드 : $base/SHA256SUMS"
    Invoke-WebRequest -Uri "$base/SHA256SUMS" -OutFile $sumsPath -UseBasicParsing

    # ----- 무결성 검증 -------------------------------------------------------
    Log "SHA256 검증 중..."
    $actual = (Get-FileHash -Path $assetPath -Algorithm SHA256).Hash.ToLower()

    # SHA256SUMS 형식:  <hash>  <filename>   (공백/스타 구분)
    $expected = $null
    foreach ($line in Get-Content $sumsPath) {
        $parts = $line -split '\s+', 2
        if ($parts.Count -eq 2 -and $parts[1].TrimStart('*').Trim() -eq $asset) {
            $expected = $parts[0].ToLower()
            break
        }
    }
    if (-not $expected) { throw "SHA256SUMS 에서 $asset 항목을 찾지 못했습니다." }
    if ($actual -ne $expected) {
        throw "체크섬 불일치 — 설치 중단. expected=$expected actual=$actual"
    }
    Log "무결성 검증 통과"

    # ----- 설치 --------------------------------------------------------------
    if (-not (Test-Path $Dest)) { New-Item -ItemType Directory -Path $Dest | Out-Null }
    $installPath = Join-Path $Dest $out
    Move-Item -Force -Path $assetPath -Destination $installPath
    Log "설치 완료 : $installPath"
}
finally {
    Remove-Item -Recurse -Force $tmp -ErrorAction SilentlyContinue
}
