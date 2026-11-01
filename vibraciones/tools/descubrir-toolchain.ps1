<#
.SYNOPSIS
    Descubre la instalación de STM32CubeIDE y las herramientas externas que trae.

.DESCRIPTION
    Script de SOLO LECTURA. No instala, no modifica el PATH y no escribe archivos.
    Recorre las carpetas STM32CubeIDE_* de -Root y localiza:
      - stm32cubeidec.exe (CLI headless)
      - la carpeta bin del toolchain GNU Tools for STM32
      - la carpeta bin del make que usa CubeIDE

    Las rutas descubiertas se pueden volcar a tools/toolchain.local.ps1
    (archivo ignorado por Git) con el parámetro -EmitLocal.

.PARAMETER Root
    Carpeta raíz donde están las instalaciones. Por defecto C:\ST.

.PARAMETER EmitLocal
    Genera el contenido de tools/toolchain.local.ps1 por la salida estándar,
    sin escribir nada en disco.

.PARAMETER OutFile
    Escribe las rutas descubiertas en ese archivo (normalmente
    tools/toolchain.local.ps1). Es el único caso en que el script escribe algo.

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File tools\descubrir-toolchain.ps1

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File tools\descubrir-toolchain.ps1 -OutFile tools\toolchain.local.ps1
#>

[CmdletBinding()]
param(
    [string]$Root = 'C:\ST',
    [switch]$EmitLocal,
    [string]$OutFile
)

$ErrorActionPreference = 'Stop'

# Consola en UTF-8 para que los acentos no salgan rotos.
try { [Console]::OutputEncoding = [System.Text.Encoding]::UTF8 } catch { }

if (-not (Test-Path -LiteralPath $Root -PathType Container)) {
    Write-Host "[ERROR] No existe la carpeta raíz '$Root'." -ForegroundColor Red
    Write-Host "        Indica dónde está instalado CubeIDE con -Root '<ruta>'." -ForegroundColor Yellow
    exit 1
}

$instalaciones = Get-ChildItem -LiteralPath $Root -Directory -Filter 'STM32CubeIDE_*' -ErrorAction SilentlyContinue

if (-not $instalaciones) {
    Write-Host "[ERROR] No hay carpetas STM32CubeIDE_* en '$Root'." -ForegroundColor Red
    Write-Host "        Indica dónde está instalado CubeIDE con -Root '<ruta>'." -ForegroundColor Yellow
    exit 1
}

function Find-ExternalTool {
    param(
        [Parameter(Mandatory)] [string]$PluginsDir,
        [Parameter(Mandatory)] [string]$Filter
    )
    # Las carpetas de herramientas externas no llevan extensión .jar
    Get-ChildItem -LiteralPath $PluginsDir -Directory -Filter $Filter -ErrorAction SilentlyContinue |
        Where-Object { Test-Path -LiteralPath (Join-Path $_.FullName 'tools\bin') } |
        Sort-Object Name
}

$resultado = @()

foreach ($instalacion in $instalaciones) {

    # La app vive en <instalación>\STM32CubeIDE; se localiza por stm32cubeidec.exe
    $appDir = Get-ChildItem -LiteralPath $instalacion.FullName -Directory |
        Where-Object { Test-Path -LiteralPath (Join-Path $_.FullName 'stm32cubeidec.exe') } |
        Select-Object -First 1

    if (-not $appDir) {
        Write-Host "[AVISO] '$($instalacion.Name)' no contiene stm32cubeidec.exe; se omite." -ForegroundColor Yellow
        continue
    }

    $plugins = Join-Path $appDir.FullName 'plugins'

    $gnu = Find-ExternalTool -PluginsDir $plugins -Filter 'com.st.stm32cube.ide.mcu.externaltools.gnu-tools-for-stm32.*.win32_*' |
        Select-Object -Last 1
    $make = Find-ExternalTool -PluginsDir $plugins -Filter 'com.st.stm32cube.ide.mcu.externaltools.make.win32_*' |
        Select-Object -Last 1

    $gnuBin = if ($gnu) { Join-Path $gnu.FullName 'tools\bin' } else { $null }
    $makeBin = if ($make) { Join-Path $make.FullName 'tools\bin' } else { $null }

    $gcc = if ($gnuBin) { Join-Path $gnuBin 'arm-none-eabi-gcc.exe' } else { $null }
    $makeExe = if ($makeBin) { Join-Path $makeBin 'make.exe' } else { $null }

    Write-Host ""
    Write-Host "Instalación : $($instalacion.Name)" -ForegroundColor Cyan
    Write-Host "  App        : $($appDir.FullName)"
    Write-Host "  cubeidec   : $(if (Test-Path -LiteralPath (Join-Path $appDir.FullName 'stm32cubeidec.exe')) { Join-Path $appDir.FullName 'stm32cubeidec.exe' } else { '(no encontrado)' })"
    Write-Host "  Toolchain  : $(if ($gnuBin) { $gnuBin } else { '(no encontrado)' })"
    Write-Host "    version  : $(if ($gnu) { $gnu.Name } else { '-' })"
    Write-Host "    gcc      : $(if ($gcc -and (Test-Path -LiteralPath $gcc)) { 'presente' } else { 'AUSENTE' })"
    Write-Host "  make       : $(if ($makeBin) { $makeBin } else { '(no encontrado)' })"
    Write-Host "    make.exe : $(if ($makeExe -and (Test-Path -LiteralPath $makeExe)) { 'presente' } else { 'AUSENTE' })"

    $resultado += [pscustomobject]@{
        Instalacion = $instalacion.Name
        AppDir      = $appDir.FullName
        CubeIDEC    = Join-Path $appDir.FullName 'stm32cubeidec.exe'
        GnuBin      = $gnuBin
        Gcc         = $gcc
        MakeBin     = $makeBin
        Make        = $makeExe
    }
}

if (-not $resultado) {
    Write-Host "[ERROR] Ninguna instalación utilizable encontrada en '$Root'." -ForegroundColor Red
    exit 1
}

Write-Host ""
Write-Host "Candidatas encontradas: $($resultado.Count). Se usa la última por orden alfabético (la más reciente)." -ForegroundColor Cyan

$sel = $resultado | Select-Object -Last 1

$bloqueLocal = @(
    "# Generado por tools/descubrir-toolchain.ps1. No versionar.",
    "`$env:CUBEIDE_ROOT      = '$($sel.AppDir)'",
    "`$env:CUBEIDE_HEADLESS  = '$($sel.CubeIDEC)'",
    "`$env:ARM_GCC_BIN       = '$($sel.GnuBin)'",
    "`$env:ARM_GCC           = '$($sel.Gcc)'",
    "`$env:CUBEIDE_MAKE_BIN  = '$($sel.MakeBin)'",
    "`$env:CUBEIDE_MAKE      = '$($sel.Make)'"
)

if ($OutFile) {
    $bloqueLocal | Set-Content -LiteralPath $OutFile -Encoding UTF8
    Write-Host ""
    Write-Host "Rutas escritas en: $OutFile" -ForegroundColor Green
}

if ($EmitLocal) {
    Write-Host ""
    Write-Host "--- contenido para tools/toolchain.local.ps1 ---" -ForegroundColor Cyan
    $bloqueLocal
}
