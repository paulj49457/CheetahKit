# Get the libraries from GoldenCheetah, as WindowsSDK not configured for CheetahKit
if (-not (Test-Path 'C:\LIBS')) {
  Start-FileDownload "https://github.com/GoldenCheetah/WindowsSDK/releases/download/v0.1.1/gc-ci-libs.zip"
  7z x -y gc-ci-libs.zip -oC:\LIBS
}

# Get jom
if (-not (Test-Path 'C:\JOM')) {
  Start-FileDownload "https://download.qt.io/official_releases/jom/jom_1_1_3.zip"
  7z x -y jom_1_1_3.zip -oC:\JOM\
}

# GSL
vcpkg install gsl:x64-windows

