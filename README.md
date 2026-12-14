# FRDM-MCXN947 bare-metal (sin RTOS)

Proyecto en C para el core 0 (Cortex-M33) del MCXN947, sin Zephyr ni RTOS:
startup, linker script y superloop propios, más los drivers del SDK MCUXpresso
de NXP (copiados en `sdk/`, el proyecto no depende de ningún workspace externo).

## Hardware configurado

| Recurso      | Pin   | Notas                                   |
|--------------|-------|-----------------------------------------|
| LED rojo     | P0_10 | activo en bajo                          |
| LED verde    | P0_27 | activo en bajo                          |
| LED azul     | P1_2  | activo en bajo (también D6 de Arduino)  |
| Touch pad    | P1_3  | TSI0 canal 3, self-capacitance          |

Relojes: núcleo a 48 MHz (FRO_HF); TSI con clk_in (cristal de 24 MHz).

## Estructura

```
src/                 aplicación: main.c, led.*, touch.*, systick.*, version.*, syscalls.c
src/touch_detect.*   detección de toque (línea base, histéresis): sin hardware, testeable
src/periodic.h       temporización periódica (every_ms): sin hardware, testeable
board/               relojes y pines de la FRDM-MCXN947
startup/             tabla de vectores y Reset_Handler
linker/              linker script (flash 2 MB @0x0, RAM 416 KB @0x20000000)
sdk/                 CMSIS + headers MCXN947 + drivers NXP (clock, reset, gpio, tsi_v6)
cmake/               toolchain arm-none-eabi y plantilla de version.h
tests/               unit tests (Unity + CTest, se ejecutan en el PC)
VERSION              versión del firmware (0.0.0-local; CI la reescribe en cada release)
scripts/             set-version.sh y build-release.sh (usados por semantic-release)
.github/workflows/   CI, releases y validación del título de PR
.releaserc.json      configuración de semantic-release
```

## Compilar y programar

Requiere `arm-none-eabi-gcc` 14.2 (lo instala la extensión MCUXpresso for VS Code en
`%USERPROFILE%\.mcuxpressotools`), CMake ≥ 3.27, Ninja y una sonda (J-Link o LinkServer).

```sh
cmake --preset debug
cmake --build --preset debug
LinkServer flash MCXN947:FRDM-MCXN947 load build/debug/frdm_mcxn947_baremetal.elf
```

En VS Code: `Ctrl+Shift+B` compila; la tarea **Flash (debug)** programa con LinkServer;
F5 (**Debug (J-Link)**) depura con el MCU-Link de la placa en firmware J-Link. Si usas otra
sonda, cambia `probeSerialNumber` en `.vscode/launch.json`.

## Unit tests

La lógica sin hardware (`touch_detect`, `periodic`) se prueba en el PC con
[Unity](https://github.com/ThrowTheSwitch/Unity) (CMake la descarga sola) y CTest.
Requiere un `gcc` para el PC (MinGW en Windows, `build-essential` en Linux):

```sh
cmake -S tests -B build/tests -G Ninja
cmake --build build/tests
ctest --test-dir build/tests --output-on-failure
```

En VS Code: tarea **Unit tests**. Para que algo sea testeable, sepáralo del acceso a
registros: el driver (`touch.c`) lee el hardware y le pasa los datos a la lógica
(`touch_detect.c`), que es la que se prueba.

## Versionado (semantic-release)

Las versiones se calculan solas a partir de los mensajes de commit, con
[Conventional Commits](https://www.conventionalcommits.org/es/v1.0.0/):

| Commit (título del PR)              | Efecto en la versión      |
|-------------------------------------|---------------------------|
| `feat!:` o `BREAKING CHANGE:`       | major (`1.4.2` → `2.0.0`) |
| `feat:`                             | minor (`1.4.2` → `1.5.0`) |
| `fix:`, `perf:`, `refactor:`, `revert:` | patch (`1.4.2` → `1.4.3`) |
| `docs:`, `test:`, `ci:`, `build:`, `chore:`, `style:` | sin release |

| Rama        | Tipo de release | Ejemplo de tag   |
|-------------|-----------------|------------------|
| `developer` | pre-release     | `v1.3.0-dev.2`   |
| `main`      | estable         | `v1.3.0`         |

Cada release crea un **tag** y un **GitHub Release** con las notas de cambios y el firmware
(`.elf`, `.bin`, `.hex`, `.map`) compilado en modo release con esa versión. La versión queda
grabada en la flash como cadena (`frdm_mcxn947_baremetal v1.3.0`, símbolo `g_fw_version`);
los builds locales usan `0.0.0-local`, el valor del archivo `VERSION` del repo.

semantic-release **no hace commits** en `main` ni en `developer` (están protegidas): el
historial de cambios vive en la página de Releases de GitHub.

## Flujo de ramas

```
feature/<nombre> ──PR──► developer ──PR──► main
                    (CI)              (CI)
```

- `main`: versión estable (releases). Protegida.
- `developer`: integración; siempre debe compilar y pasar los tests. Protegida.
- `feature/<nombre>` / `fix/<nombre>`: ramas de trabajo, se crean desde `developer`.

`main` y `developer` no aceptan push directo: los cambios entran solo por pull request, con los
checks `Unit tests (Unity en host)` y `Build firmware (frdm_mcxn947 cm33_core0)` en verde.

| PR                                               | Tipo de merge             |
|--------------------------------------------------|---------------------------|
| `feature/*` → `developer`                        | **Squash and merge** (el título del PR es el commit) |
| `developer` → `main`                             | **Create a merge commit** |
| `main` → `developer` (tras cada release estable) | **Create a merge commit** |

Después de cada release estable, el job de release deja en su *Summary* un enlace para abrir el PR
`main` → `developer`. Mérgealo **antes** de integrar nuevas features en `developer`.

## API

```c
led_init();                     led_set(LED_RED, true);
led_toggle(LED_GREEN);          led_set_rgb(0x5);   // rojo + azul

touch_init();                   // calibra: no tocar el pad al arrancar
touch_event_t e = touch_poll(); // llamar en cada vuelta del lazo
touch_is_pressed();             touch_get_delta();  // diagnóstico

millis();  every_ms(&t, 500);   delay_ms(100);      // base de tiempo 1 ms
```

Para atender cualquier otra interrupción basta con definir su handler, p. ej.
`void GPIO00_IRQHandler(void) { ... }` (nombres en `startup/mcxn947_irq_vectors.h`).

## Comportamiento actual (verificación de hardware)

- Arranque: rojo → verde → azul.
- Tocar el pad enciende el LED azul mientras se mantiene.
- LED rojo parpadeando: el TSI no respondió en `touch_init()`.
