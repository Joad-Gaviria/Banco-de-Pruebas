<#
.SYNOPSIS
    Compila el firmware con la CLI headless de STM32CubeIDE.

.DESCRIPTION
    Usa stm32cubeidec.exe con un workspace temporal para no tocar el workspace
    del IDE. Importa la carpeta que contiene .project y ejecuta -cleanBuild
    sobre <Proyecto>/<Configuracion>.

    Las rutas de la toolchain NO están en el repositorio: se leen de
    tools/toolchain.local.ps1 (ignorado por Git, generado con
    tools/descubrir-toolchain.ps1) o de la variable de entorno
    CUBEIDE_HEADLESS.

    Cierra STM32CubeIDE antes de ejecutar: dos procesos sobre el mismo proyecto
    pueden corromper Debug/.

.PARAMETER ProjectDir
    Carpeta que contiene .project. Por defecto, la raíz del repositorio.

.PARAMETER Config
    Configuración de build. Por defecto Debug.

.PARAMETER Workspace
    Workspace temporal para el proceso headless. Por defecto
    %TEMP%\cubeide-ws.

.PARAMETER DryRun
    Muestra el comando sin ejecutarlo.

.PARAMETER Force
    Continúa aunque se detecte stm32cubeide.exe en ejecución.

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File tools\build-headless.ps1 -DryRun

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File tools\build-headless.ps1
#>

[CmdletBinding()]
param(
    [string]$ProjectDir = '',
    [string]$Config = 'Debug',
    [string]$Workspace = (Join-Path $env:TEMP 'cubeide-ws'),
    [switch]$DryRun,
    [switch]$Force
)

$ErrorActionPreference = 'Stop'

try { [Console]::OutputEncoding = [System.Text.Encoding]::UTF8 } catch { }

# $PSScriptRoot no está disponible al evaluar los valores por defecto en
# Windows PowerShell 5.1, así que la raíz del repo se resuelve aquí.
if (-not $ProjectDir) {
    $ProjectDir = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
}

# --- 1. Localizar stm32cubeidec.exe sin rutas fijas ---------------------------

$localFile = Join-Path $PSScriptRoot 'toolchain.local.ps1'
if (Test-Path -LiteralPath $localFile) {
    . $localFile
}

$cubeidec = $env:CUBEIDE_HEADLESS

if (-not $cubeidec) {
    Write-Host "[ERROR] No se conoce la ruta de stm32cubeidec.exe." -ForegroundColor Red
    Write-Host "        Genera las rutas locales con:" -ForegroundColor Yellow
    Write-Host "          powershell -ExecutionPolicy Bypass -File tools\descubrir-toolchain.ps1 -OutFile tools\toolchain.local.ps1" -ForegroundColor Yellow
    Write-Host "        o define la variable de entorno CUBEIDE_HEADLESS." -ForegroundColor Yellow
    exit 1
}

if (-not (Test-Path -LiteralPath $cubeidec)) {
    Write-Host "[ERROR] No existe '$cubeidec'. Regenera tools/toolchain.local.ps1." -ForegroundColor Red
    exit 1
}

# --- 2. Nombre del proyecto desde .project -----------------------------------

$projectFile = Join-Path $ProjectDir '.project'
if (-not (Test-Path -LiteralPath $projectFile)) {
    Write-Host "[ERROR] No hay .project en '$ProjectDir'." -ForegroundColor Red
    exit 1
}

[xml]$xml = Get-Content -LiteralPath $projectFile -Encoding UTF8
$projectName = $xml.projectDescription.name

if (-not $projectName) {
    Write-Host "[ERROR] No se pudo leer <name> en '$projectFile'." -ForegroundColor Red
    exit 1
}

# --- 3. Comprobar que el IDE no está abierto ---------------------------------

$ide = Get-Process -Name 'stm32cubeide' -ErrorAction SilentlyContinue
if ($ide -and -not $Force) {
    Write-Host "[BLOQUEADO] STM32CubeIDE está en ejecución (PID $($ide.Id -join ', '))." -ForegroundColor Red
    Write-Host "            Ciérralo antes de compilar en headless y vuelve a intentarlo." -ForegroundColor Yellow
    Write-Host "            Si estás seguro, usa -Force." -ForegroundColor Yellow
    exit 1
}

# --- 4. Preparar workspace temporal ------------------------------------------

if (-not (Test-Path -LiteralPath $Workspace)) {
    New-Item -ItemType Directory -Path $Workspace -Force | Out-Null
}

$logFile = Join-Path $Workspace ("build-{0}.log" -f (Get-Date -Format 'yyyyMMdd-HHmmss'))

$argumentos = @(
    '-nosplash',
    '-application', 'org.eclipse.cdt.managedbuilder.core.headlessbuild',
    '-data', $Workspace,
    '-import', $ProjectDir,
    '-cleanBuild', "$projectName/$Config"
)

Write-Host "Proyecto    : $projectName"
Write-Host "Configuración: $Config"
Write-Host "Carpeta     : $ProjectDir"
Write-Host "Workspace   : $Workspace"
Write-Host "Log         : $logFile"
Write-Host "Comando     : `"$cubeidec`" $($argumentos -join ' ')"
Write-Host ""

if ($DryRun) {
    Write-Host "[DryRun] No se ejecuta nada." -ForegroundColor Cyan
    exit 0
}

# --- 5. Compilar -------------------------------------------------------------

# Tee-Object de PowerShell 5.1 escribe UTF-16 y el log no se puede grepear;
# se escribe UTF-8 sin BOM mostrando la salida en vivo.
$escritor = New-Object System.IO.StreamWriter($logFile, $false, (New-Object System.Text.UTF8Encoding($false)))
try {
    & $cubeidec @argumentos 2>&1 | ForEach-Object {
        $linea = $_.ToString()
        Write-Host $linea
        $escritor.WriteLine($linea)
    }
    $codigo = $LASTEXITCODE
} finally {
    $escritor.Dispose()
}

Write-Host ""
if ($codigo -eq 0) {
    Write-Host "[OK] Compilación terminada con código 0." -ForegroundColor Green
} else {
    Write-Host "[FALLO] Compilación terminada con código $codigo." -ForegroundColor Red
}

Write-Host "Log completo: $logFile"
exit $codigo
