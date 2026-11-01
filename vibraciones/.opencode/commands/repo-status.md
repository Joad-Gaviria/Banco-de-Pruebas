---
description: Resume el estado del repositorio (rama, cambios, últimos commits) sin tocar nada
agent: planner
---

Resume el estado del repositorio usando solo lecturas de Git.

1. `git status --short --branch` para rama actual, seguimiento y archivos
   modificados.
2. `git log --oneline -10` para los últimos commits.
3. `git diff --stat` para lo no preparado y `git diff --cached --stat` para lo
   preparado.
4. Indica qué está ignorado de forma relevante (`build/`, `dist/`, `Debug/`) y
   recuerda que no se versionan.

Entrega un resumen breve: rama, si hay algo sin commitear, últimos commits y
siguiente paso sugerido. **No hagas commit, no hagas push y no modifiques
archivos**: si el usuario quiere publicar, que lo pida explícitamente.
