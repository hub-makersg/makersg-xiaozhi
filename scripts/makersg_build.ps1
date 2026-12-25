# Build một board MakerSG qua bản chép tạm (ESP-IDF không chạy trong đường dẫn có dấu cách).
# Mỗi board dùng thư mục build riêng nên nhiều phiên build cùng lúc không giẫm nhau.
param(
    [Parameter(Mandatory = $true)][string]$Board,
    [Parameter(Mandatory = $true)][string]$Name,
    [string]$Language = 'vi-VN',
    [string]$IdfPath = $(if ($env:MAKERSG_IDF6) { $env:MAKERSG_IDF6 } else { 'C:\Espressif\frameworks\esp-idf-v6.1' }),
    [string]$BuildDir = ''
)
$src = Split-Path $PSScriptRoot -Parent
if (-not $BuildDir) { $BuildDir = 'C:\xzc\' + ($Board -replace '[^\w.-]', '_') }
if ($BuildDir -match ' ') { throw "BuildDir không được có dấu cách: $BuildDir" }
if (-not (Test-Path (Join-Path $IdfPath 'export.ps1'))) { throw "Chưa có ESP-IDF 6 ở $IdfPath. Xem docs\makersg\BUILD.md" }

robocopy $src $BuildDir /MIR /XD .git .claude build managed_components releases /XF .git sdkconfig dependencies.lock /NFL /NDL /NJH /NJS /NP | Out-Null
if ($LASTEXITCODE -ge 8) { throw "robocopy lỗi $LASTEXITCODE" }

$env:PYTHONUTF8 = '1'
if (-not $env:IDF_TOOLS_PATH) { $env:IDF_TOOLS_PATH = 'C:\Espressif' }
# ESP-IDF 6 dùng Python 3.11 đi kèm bộ cài Espressif, không dùng Python 3.14 của máy.
$idfPy = Get-ChildItem (Join-Path $env:IDF_TOOLS_PATH 'tools\idf-python') -Directory -ErrorAction SilentlyContinue | Select-Object -Last 1
if ($idfPy) { $env:PATH = "$($idfPy.FullName);$env:PATH" }
. (Join-Path $IdfPath 'export.ps1') | Out-Null
Push-Location $BuildDir
try {
    python scripts\build.py $Board --name $Name --language $Language --zip
    $code = $LASTEXITCODE
} finally { Pop-Location }
if ($code -ne 0) { throw "build.py lỗi $code" }

$out = Join-Path $src 'releases'
New-Item -ItemType Directory -Force $out | Out-Null
Get-ChildItem (Join-Path $BuildDir 'releases') -Filter "v*_makersg-$Name.zip" | ForEach-Object {
    # Đóng lại zip kèm giấy phép; bản phát hành bắt buộc có, xem NOTICE.md
    $zip = Join-Path $out $_.Name
    python (Join-Path $src 'scripts\makersg_package.py') $_.FullName $zip --components (Join-Path $BuildDir 'managed_components') --idf $IdfPath
    if ($LASTEXITCODE -ne 0) { throw "Đóng gói giấy phép lỗi: $($_.Name)" }
    "Đã đóng gói: $zip"
}
