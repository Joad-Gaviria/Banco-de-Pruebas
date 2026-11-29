$ErrorActionPreference = 'Stop'

& python -m pip install -r (Join-Path $PSScriptRoot 'requirements.txt') 'PyInstaller>=6.8,<7'
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

& python (Join-Path $PSScriptRoot 'build.py')
exit $LASTEXITCODE
