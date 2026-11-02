---
name: release-exe
description: Empaquetar la interfaz PyQt6 como ejecutable Windows con python build.py. Úsala cuando haya que generar o regenerar dist/MONUMENTA_SPECTRA.exe, o cuando el ejecutable falle por falta de recursos o dependencias. No la uses para compilar firmware (para eso está stm32-build-flash).
---

# Empaquetar el ejecutable

## Comando

```powershell
cd Sismografo_VSCODE
python build.py
```

Genera `dist/MONUMENTA_SPECTRA.exe`.

## Reglas

- **Usa siempre `python build.py`.** El antiguo `MONUMENTA_SPECTRA.spec` se
  eliminó porque contenía rutas absolutas de una máquina y no era portable.
- `build.py` incluye `Interfaz/Logo/` (no la carpeta `Logo/` de la raíz).
  **No elimines `Interfaz/Logo`** ni muevas los logos a otro sitio sin
  actualizar `build.py`.
- `requirements.txt` cubre solo la UI (PyQt6, pyserial, matplotlib,
  PyInstaller). Instálalo antes de empaquetar:

  ```powershell
  pip install -r requirements.txt
  ```

- `build/` y `dist/` son artefactos regenerables (~1 GB) y están en
  `.gitignore`. **No los commitees ni los dupliques.**

## Comprobación posterior

No hay tests automatizados. Verifica a mano:

1. El `.exe` arranca desde `dist/`.
2. Se ve el logo y la ventana principal (si falta el logo, revisa que
   `Interfaz/Logo/` exista y que `build.py` lo incluya).
3. Conecta la placa y confirma que llegan datos (ver skill `shm-protocol`).

## Errores típicos

| Síntoma | Causa probable |
| --- | --- |
| Arranca y cierra al instante | Falta un recurso (logo) o una dependencia no instalada |
| Falla solo en otro PC | Se usó el `.spec` con rutas absolutas |
| No aparecen datos | Problema de protocolo o de puerto, no del empaquetado |
