#!/usr/bin/env powershell
<#
.SYNOPSIS
    Script para compilar MONUMENTA SPECTRA en un ejecutable de Windows
.DESCRIPTION
    Instala dependencias, compila y genera el .exe
.EXAMPLE
    .\build.ps1
#>

Write-Host "╔════════════════════════════════════════════════════════════════╗" -ForegroundColor Cyan
Write-Host "║         COMPILADOR - MONUMENTA SPECTRA                        ║" -ForegroundColor Cyan
Write-Host "║         Sistema de Monitoreo Estructural                       ║" -ForegroundColor Cyan
Write-Host "╚════════════════════════════════════════════════════════════════╝" -ForegroundColor Cyan
Write-Host ""

# Verificar si Python está instalado
Write-Host "Verificando Python..." -ForegroundColor Yellow
$python = python --version 2>$null
if ($LASTEXITCODE -ne 0) {
    Write-Host "✗ Python no está instalado o no está en PATH" -ForegroundColor Red
    Write-Host "Descárgalo desde: https://www.python.org/" -ForegroundColor Yellow
    exit 1
}
Write-Host "✓ $python" -ForegroundColor Green
Write-Host ""

# Instalar dependencias
Write-Host "Instalando dependencias..." -ForegroundColor Yellow
Write-Host "(Este proceso puede tardar algunos minutos en la primera ejecución)" -ForegroundColor Gray
Write-Host ""

pip install --upgrade pip | Out-Null
pip install -r requirements.txt

if ($LASTEXITCODE -ne 0) {
    Write-Host "✗ Error instalando dependencias" -ForegroundColor Red
    exit 1
}

Write-Host "✓ Dependencias instaladas" -ForegroundColor Green
Write-Host ""

# Compilar
Write-Host "Compilando ejecutable..." -ForegroundColor Yellow
Write-Host "(Este proceso puede tardar 1-2 minutos)" -ForegroundColor Gray
Write-Host ""

python build.py

if ($LASTEXITCODE -ne 0) {
    Write-Host "✗ Error durante la compilación" -ForegroundColor Red
    exit 1
}

Write-Host ""
Write-Host "╔════════════════════════════════════════════════════════════════╗" -ForegroundColor Green
Write-Host "║                  ✓ COMPILACIÓN EXITOSA                        ║" -ForegroundColor Green
Write-Host "╚════════════════════════════════════════════════════════════════╝" -ForegroundColor Green
Write-Host ""

Write-Host "📦 El ejecutable se encuentra en: " -ForegroundColor Cyan -NoNewline
Write-Host ".\dist\MONUMENTA_SPECTRA.exe" -ForegroundColor White -BackgroundColor DarkGray
Write-Host ""

Write-Host "Puedes:" -ForegroundColor Yellow
Write-Host "  1. Ejecutar localmente: .\dist\MONUMENTA_SPECTRA.exe" -ForegroundColor Gray
Write-Host "  2. Copiar a otra máquina: No necesita Python instalado" -ForegroundColor Gray
Write-Host "  3. Crear acceso directo: Click derecho → Crear acceso directo" -ForegroundColor Gray
Write-Host ""

# Opción para ejecutar inmediatamente
$run = Read-Host "¿Deseas ejecutar la aplicación ahora? (s/n)"
if ($run -eq "s" -or $run -eq "S") {
    .\dist\MONUMENTA_SPECTRA.exe
}
