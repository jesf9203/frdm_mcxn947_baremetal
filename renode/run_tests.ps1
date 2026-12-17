<#
.SYNOPSIS
  Corre los tests SIL de Renode (Robot Framework) contra el firmware de build/debug.

.EXAMPLE
  .\renode\run_tests.ps1               # todas las suites de renode/tests
  .\renode\run_tests.ps1 app           # solo renode/tests/app.robot
  .\renode\run_tests.ps1 periph_demo

.NOTES
  Requiere haber compilado antes:  cmake --build --preset debug
  Rutas (se pueden cambiar con variables de entorno):
    RENODE_DIR   Renode portable      (por defecto ..\tools\renode junto al repo)
    RENODE_VENV  venv con robot etc.  (por defecto ..\tools\renode-venv)
  Resultados: build\renode-results\report.html y log.html
#>
param([string[]]$Suites)

$ErrorActionPreference = 'Stop'
$repo = Resolve-Path (Join-Path $PSScriptRoot '..')

$renodeDir = $env:RENODE_DIR
if (-not $renodeDir) { $renodeDir = Join-Path $repo '..\tools\renode' }
$venv = $env:RENODE_VENV
if (-not $venv) { $venv = Join-Path $repo '..\tools\renode-venv' }

$runner = Join-Path $renodeDir 'renode-test.bat'
if (-not (Test-Path $runner)) {
    throw "No encuentro Renode en '$renodeDir'. Instala el portable (ver renode\README.md) o define RENODE_DIR."
}
if (-not (Test-Path (Join-Path $venv 'Scripts\python.exe'))) {
    throw "No encuentro el venv de Python en '$venv'. Crealo (ver renode\README.md) o define RENODE_VENV."
}

foreach ($elf in 'frdm_mcxn947_baremetal.elf', 'periph_demo.elf') {
    if (-not (Test-Path (Join-Path $repo "build\debug\$elf"))) {
        throw "Falta build\debug\$elf. Compila primero: cmake --build --preset debug"
    }
}

# Rutas relativas al repo: run_tests.py de Renode corta las rutas en ':' (D:\...).
if ($Suites) {
    $files = @($Suites | ForEach-Object { "renode\tests\$_.robot" })
} else {
    $files = @(Get-ChildItem (Join-Path $repo 'renode\tests\*.robot') | ForEach-Object { "renode\tests\$($_.Name)" })
}

$results = 'build\renode-results'
New-Item -ItemType Directory -Force (Join-Path $repo $results) | Out-Null

# renode-test.bat usa el "python" del PATH; Robot falla con PYTHONIOENCODING raros.
$env:PATH = "$(Join-Path $venv 'Scripts');$env:PATH"
$env:PYTHONIOENCODING = 'utf-8'

Push-Location $repo
try {
    & $runner @files -r $results
    $code = $LASTEXITCODE
} finally {
    Pop-Location
}
Write-Host "Reporte: $(Join-Path $repo "$results\report.html")"
exit $code
