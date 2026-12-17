# Cierra el Renode que lanzaron las tareas "Renode: servidor GDB" de VS Code.
# Solo ese: usa el PID que guardó Renode y comprueba que siga siendo Renode.
$pidFile = Join-Path $PSScriptRoot '..\build\renode-gdb.pid'
if (Test-Path $pidFile) {
    $id = [int](Get-Content $pidFile -TotalCount 1)
    $p = Get-Process -Id $id -ErrorAction SilentlyContinue
    if ($p -and $p.ProcessName -eq 'renode') { $p | Stop-Process -Force }
    Remove-Item $pidFile -ErrorAction SilentlyContinue
}
exit 0
