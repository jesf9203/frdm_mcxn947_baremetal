# Tests SIL con Renode

Estos tests corren **el mismo `.elf`** que se programa en la tarjeta en una
FRDM-MCXN947 simulada. El simulador (modelos de periféricos, plataforma y palabras
clave de Robot) vive en otro repo:
[MCXN947_Visual_SIM](https://github.com/jesf9203/MCXN947_Visual_SIM). Ahí está
documentado qué se modela y qué no.

```
sim.json                 qué versión del simulador usa este firmware
cmake/get_sim.cmake      la descarga en build/sim y verifica su SHA-256
renode/tests/*.robot     tests de este firmware
renode/run_tests.ps1     corre los tests (Windows)
```

## Instalación (una vez)

Renode y el entorno de Python van en `..\tools`, fuera del repo: ver
[Instalación](https://github.com/jesf9203/MCXN947_Visual_SIM#instalación-una-vez)
en el repo del simulador. El simulador no hay que instalarlo: se descarga solo.

## Uso

Compila primero (`cmake --build --preset debug`).

**Tests** (VS Code: tarea *Renode tests (SIL)*):

```powershell
.\renode\run_tests.ps1               # todas las suites
.\renode\run_tests.ps1 app           # solo la aplicación
```

Reporte en `build\renode-results\report.html`.

**En CI**: el job *Renode tests (SIL)* corre todas las suites en Linux con el
firmware que compila el job *build*. Si fallan, no se publica el release.

**Simulación interactiva** (tareas *Renode: simular app* / *simular periph_demo*):

```powershell
cmake -P cmake/get_sim.cmake
..\tools\renode\renode.exe -e '$bin=@build/debug/periph_demo.elf; include @build/sim/renode/frdm_mcxn947.resc; start'
```

**Depurar en VS Code**: en *Run and Debug* elige **Debug (Renode): app** o
**Debug (Renode): periph_demo** y pulsa F5 (usa la extensión C/C++ de Microsoft).
Se detiene en `Reset_Handler`. También se detiene en `Default_Handler` si el
firmware provoca un fault: la línea culpable está en *Call Stack*, debajo de
`<signal handler called>`. Solo puede haber una sesión a la vez (puerto 3333).

## Actualizar el simulador

1. Copia la versión y el SHA-256 del paquete:

   ```powershell
   gh release view v1.0.0 -R jesf9203/MCXN947_Visual_SIM --json assets -q '.assets[] | .name, .digest'
   ```

2. Ponlos en `sim.json` (el hash sin el prefijo `sha256:`).
3. Corre los tests y abre el PR.

## Cambiar el simulador y el firmware a la vez

Apunta `SIM_DIR` a tu clon del simulador para probar cambios sin publicarlos:

```powershell
$env:SIM_DIR = '..\MCXN947_Visual_SIM'
.\renode\run_tests.ps1
Remove-Item Env:SIM_DIR      # vuelve a la versión de sim.json
```

Afecta solo a `run_tests.ps1`; las tareas de simular y depurar usan siempre
`build/sim`. Cuando funcione: PR y release en el simulador, y después actualiza
`sim.json` aquí.
