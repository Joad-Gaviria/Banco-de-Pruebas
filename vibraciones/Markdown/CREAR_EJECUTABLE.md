# 📦 Crear Ejecutable - MONUMENTA SPECTRA

## Requisitos

Antes de compilar, asegúrate de tener instaladas las dependencias necesarias:

```powershell
pip install pyinstaller PyQt6 pyserial matplotlib
```

## Opción 1: Usando el script de compilación (RECOMENDADO)

1. Abre PowerShell en la carpeta raíz del proyecto
2. Ejecuta:

```powershell
python build.py
```

3. El ejecutable se creará en la carpeta `dist/` con el nombre `MONUMENTA_SPECTRA.exe`

## Opción 2: Comando manual de PyInstaller

Si prefieres usar PyInstaller directamente desde la terminal:

```powershell
pyinstaller --onefile --windowed --name=MONUMENTA_SPECTRA `
    --add-data "Interfaz\Logo;Logo" `
    --hidden-import=PyQt6.QtSvgWidgets `
    --hidden-import=matplotlib.backends.backend_qtagg `
    --collect-all=matplotlib `
    --collect-all=PyQt6 `
    Interfaz\Interfaz.py
```

## Opción 3: Crear un instalador (MSI)

Si quieres un instalador profesional, instala `pyinstaller-msi`:

```powershell
pip install pyinstaller-msi
```

Luego ejecuta:

```powershell
pyinstaller-msi build.py
```

## Resultado

Después de la compilación encontrarás:

- **`dist/MONUMENTA_SPECTRA.exe`** - El ejecutable (el archivo que necesitas)
- **`build/`** - Archivos temporales (puedes eliminar)
- **`MONUMENTA_SPECTRA.spec`** - Especificación de PyInstaller (puedes eliminar)

## Distribuir el ejecutable

Para compartir tu aplicación:

1. Copia solo el archivo `MONUMENTA_SPECTRA.exe` a otras máquinas
2. Funciona en cualquier PC con Windows 11, 10, 7, etc.
3. **No necesita Python instalado** (está incluido en el ejecutable)

## Solución de problemas

### Error: "No se encuentra Logo"
Asegúrate de que existe la carpeta `Interfaz/Logo/` con el archivo `Logo.svg`

### Error: "PyQt6 no encontrado"
Instala las dependencias:
```powershell
pip install PyQt6 PyQt6-sip
```

### El ejecutable es muy grande
Es normal (~150-300 MB). Contiene Python + todas las librerías.

### El .exe no se inicia
Ejecuta desde PowerShell para ver el error:
```powershell
.\dist\MONUMENTA_SPECTRA.exe
```

## Opcional: Agregar icono personalizado

1. Crea o descarga un archivo `.ico` (16x16 a 256x256 píxeles)
2. Colócalo en la raíz del proyecto como `icon.ico`
3. En `build.py`, descomenta la línea `--icon=ICON.ico`
4. Ejecuta nuevamente `python build.py`

