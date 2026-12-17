# Simulación SIL de la FRDM-MCXN947 con Renode

Modelo de la placa para correr **el mismo `.elf`** que se programa en la tarjeta,
sin hardware, y probarlo con tests automáticos (Robot Framework). Sirve para
validar lógica, drivers y secuencias de arranque antes de llegar a la placa.

```
renode/
  frdm_mcxn947.resc        script de arranque: carga modelos, plataforma y ELF
  platforms/mcxn947.repl   el MCU: núcleo, memoria, GPIO, LP_FLEXCOMM, ADC, TSI
  platforms/frdm_mcxn947.repl  la placa: LED RGB, SW2, SW3
  peripherals/*.cs         modelos propios de periféricos de la MCXN947
  tests/*.robot            tests SIL
  run_tests.ps1            corre los tests (Windows)
  debug.resc               igual que frdm_mcxn947.resc, con servidor GDB
  stop_debug.ps1           cierra el Renode de la sesión de depuración
```

## Qué está modelado

| Bloque | Modelo | Estado |
|---|---|---|
| Cortex-M33 + NVIC + SysTick (48 MHz) | Renode (`CortexM`, `NVIC`) | completo, sin TrustZone |
| Flash 2 MB, SRAMX, SRAM 416 KB | Renode (`MappedMemory`) | completo |
| GPIO0-5 (RGPIO) | `MCXN_GPIO.cs` | salidas, entradas, interrupciones por nivel/flanco (IRQ0/IRQ1) |
| PORT0-5 | memoria | guarda lo escrito (mux, pulls); no afecta a la simulación |
| LPUART0-9 | Renode `NXP_LPUART` | TX/RX con FIFO; consola en **LPUART4** |
| LPI2C0-9 (maestro) | `MCXN_LPI2C.cs` | copia corregida del modelo de Renode (ver abajo) |
| LP_FLEXCOMM0-9 (PSELID) | `MCXN_System.cs` | selección UART/SPI/I2C; IRQ compartida |
| ADC0-1 (LPADC) | `MCXN_LPADC.cs` | triggers por SW, comandos con LOOP/NEXT, 2 FIFOs, IRQs, 12 y 16 bits |
| TSI0 (touch) | `MCXN_TSI.cs` | self-cap por disparo SW, umbrales, IRQ fin de escaneo |
| SYSCON, SCG | `MCXN_System.cs` | stubs: los lazos de espera de `CLOCK_*` / `RESET_*` del SDK terminan |
| Relojes AHB y resets de periféricos | `MCXN_System.cs` | tocar un periférico sin reloj o en reset da BusFault (ver abajo) |
| SPC, VBAT, VREF, ITRC, GDET, CMC, FMU | sin modelo | leen 0, ignoran escrituras (aparecen en el log) |

**No** se modela: core 1, LPSPI, DMA, disparos por hardware del ADC, CTIMER/PWM,
USB, Ethernet, FlexIO/LCD, NPU, consumo ni tiempos reales de los periféricos (una
conversión ADC o una transferencia I2C terminan en el acto). El reloj del núcleo
es fijo: cambiar la frecuencia en `board.c` no cambia la del SysTick simulado
(`systickFrequency` en `mcxn947.repl`).

Tampoco se simula la boot ROM (CMPA/CFPA, ISP, validación de la imagen): la
simulación empieza en `Reset_Handler`, con la RAM en cero.

### Periféricos sin reloj o en reset

Si el firmware toca un periférico sin haber llamado a `CLOCK_EnableClock()`, o
mientras está en reset, el modelo escribe un error en el log y genera un
**BusFault** (HardFault si no está habilitado), con `CFSR` y `BFAR` correctos:

```
[ERROR] gpio0: [cpu: 0x6A8] Lectura en frdm_mcxn947.gpio0+0x50, desde GPIO_PinRead: sin reloj (falta CLOCK_EnableClock: AHBCLKCTRL0[19]=0)
```

```
syscon GatedAccessCount              accesos indebidos desde el reset (debe ser 0)
syscon LastGatedAccess               descripción del último
syscon GatingMode Warn               Fault (por defecto) | Warn (solo avisa) | Off
```

Cada periférico se asocia a su bit en la sección `init:` de `syscon`, en
`mcxn947.repl`. **Al agregar un periférico al modelo, agrega su línea `Gate`**;
sin ella, no se vigila. Los bits salen de `kCLOCK_*` (`fsl_clock.h`) y
`k*_RST_SHIFT_RSTn` (`fsl_reset.h`).

Límites:

- El estado tras reset es el del SVD de NXP: sin reloj y fuera de reset. Por eso,
  olvidar `RESET_ReleasePeripheralReset()` al arrancar no se detecta; sí se
  detecta usar un periférico que el firmware dejó en reset.
- No se vigila el reloj *funcional* (`CLOCK_AttachClk()`, `CLOCK_SetClkDiv()`).
- Poner un periférico en reset bloquea el acceso, pero no borra sus registros.
- GPIO5 y PORT5 no tienen bit en SYSCON, y los bloques sin modelo (SPC, VREF...)
  no se vigilan.

### Arreglo en el LPI2C

El modelo `S32K3XX_LowPowerInterIntegratedCircuit` de Renode 1.17.1 calcula
`MRDR.RXEMPTY` *después* de sacar el byte de la FIFO; al leer el último byte el
registro dice "vacío" y `LPI2C_MasterReceive()` del SDK se queda colgado.
`MCXN_LPI2C.cs` es una copia (licencia MIT, `LICENSE-renode-infrastructure.txt`)
con ese único cambio.

## Instalación (una vez)

Probado con Renode 1.17.1 portable en Windows 11:

1. Descarga `renode-1.17.1.windows-portable.zip` de
   https://github.com/renode/renode/releases y descomprímelo en `..\tools\renode`
   (junto al repo: `D:\MCU\tools\renode`).
2. Crea el entorno de Python para los tests (Python 3.12; el 3.14 no tiene
   ruedas para algunas dependencias fijadas por Renode):

   ```powershell
   & "$env:USERPROFILE\.mcuxpressotools\python-3.12\python.exe" -m venv ..\tools\renode-venv
   ..\tools\renode-venv\Scripts\python -m pip install -r ..\tools\renode\tests\requirements.txt
   ```

Si los pones en otro sitio, define `RENODE_DIR` y `RENODE_VENV`.

## Uso

Compila primero (`cmake --build --preset debug`): se generan
`frdm_mcxn947_baremetal.elf` (la aplicación) y `periph_demo.elf` (firmware de
prueba de periféricos).

**Tests automáticos** (VS Code: tarea *Renode tests (SIL)*):

```powershell
.\renode\run_tests.ps1               # todas las suites
.\renode\run_tests.ps1 app           # solo la aplicación
```

Reporte en `build\renode-results\report.html` (y `log.html` con cada paso).

**En CI**: el job *Renode tests (SIL)* de `.github/workflows/ci.yml` corre todas
las suites en Linux con el firmware que compila el job *build*. Si fallan, no se
publica el release. El reporte queda en el artefacto `renode-test-results`.

**Simulación interactiva** (tareas *Renode: simular app* / *simular periph_demo*):

```powershell
..\tools\renode\renode.exe -e 'include @renode/frdm_mcxn947.resc; start'
..\tools\renode\renode.exe -e '$bin=@build/debug/periph_demo.elf; include @renode/frdm_mcxn947.resc; start'
```

Se abre el monitor y una ventana con la consola LPUART4 (en `periph_demo`
escribe `help`). Comandos útiles en el monitor:

```
gpio0.led_red State                  estado de un LED
gpio0.sw2 Press / Release / PressAndRelease
tsi0 Touch 3 true                    dedo sobre el touch pad (canal 3)
adc0 SetChannelVoltage 2 1.65        tensión en ADC0_A2
machine LoadPlatformDescriptionFromString "sensor: I2C.I2CRegisterDevice @ lpi2c2 0x48"
lpi2c2.sensor SetRegister 0x00 0x19  registro del dispositivo I2C simulado
sysbus FindSymbolAt `cpu PC`         en qué función está el firmware
pause / start / emulation RunFor "0.5"
```

### Depurar en VS Code

En *Run and Debug* elige **Debug (Renode): app** o **Debug (Renode): periph_demo**
y pulsa F5 (usa la extensión C/C++ de Microsoft). Compila, arranca Renode con su
consola serie y se detiene en `Reset_Handler`. Al terminar, cierra Renode.

Hay un breakpoint fijo en `Default_Handler`: si el firmware provoca un fault (por
ejemplo, un periférico sin reloj), se detiene ahí. La línea culpable está en el
panel *Call Stack*, debajo de `<signal handler called>`, y la causa en el terminal
de la tarea *Renode: servidor GDB*.

Solo puede haber una sesión a la vez (puerto 3333). Sin VS Code: carga
`renode/debug.resc` y conecta `arm-none-eabi-gdb build/debug/<elf>` con
`target remote :3333`.

## Escribir un test

```robot
*** Settings ***
Resource            common.resource
Test Setup          Crear Placa    ${BUILD_DIR}${/}periph_demo.elf
Test Teardown       Terminar Prueba                      # falla si hubo accesos sin reloj

*** Test Cases ***
Mi Prueba
    Execute Command    adc0 SetChannelVoltage 2 1.0      # estímulo
    Conectar Consola
    Start Emulation
    Wait For Line On Uart    ready
    Comando    adc 2    adc ch=2 raw=1241 mv=1000        # comando y respuesta esperada
```

Palabras clave de Renode más usadas: `Create LED Tester` / `Assert LED State`,
`Create Terminal Tester` / `Wait For Line On Uart` / `Write Line To Uart`,
`Execute Command` (cualquier comando del monitor). Ver
https://renode.readthedocs.io/en/latest/introduction/testing.html

Para llevar un periférico nuevo a la aplicación, el camino es el de `periph_demo`:
driver en `src/` que toca registros, lógica en un módulo sin hardware probado con
Unity (`tests/`), y comportamiento de punta a punta en Renode (`renode/tests/`).
