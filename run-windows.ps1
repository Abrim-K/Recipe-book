$dist = Join-Path $PSScriptRoot "dist\windows"
$exe = Join-Path $dist "RecipeBook.exe"
if (-not (Test-Path $exe)) {
    throw "Не найден $exe"
}
Push-Location $dist
try {
    Start-Process -FilePath $exe
} finally {
    Pop-Location
}
