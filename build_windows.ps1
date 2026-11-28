# Builds Luin v2.6 for Windows (MinGW-w64 g++).
# Usage:  powershell -ExecutionPolicy Bypass -File .\build_windows.ps1
$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot

$CXX = if ($env:CXX) { $env:CXX } else { "g++" }
$CXXFLAGS = @("-std=c++17", "-O2", "-Wall", "-Wextra", "-Wno-unused-parameter", "-Ithird_party/raylib/include")
$LDFLAGS = @(
  "-Lthird_party/raylib/lib", "-lraylib",
  "-lopengl32", "-lgdi32", "-lwinmm",
  "-static-libgcc", "-static-libstdc++", "-static"
)

# NOTE: do NOT add src\ via -I (math.h / time.h would shadow system headers).

$Sources = @(
  "main.cpp", "AST.cpp", "Lexer.cpp", "Token.cpp", "Parser.cpp", "Interpreter.cpp",
  "math.cpp", "time.cpp", "string_module.cpp", "random_module.cpp", "arrays_module.cpp",
  "os_module.cpp", "app_module.cpp", "gui.cpp", "pkg_module.cpp", "sxc.cpp", "version.cpp"
)

New-Item -ItemType Directory -Force -Path "bin\windows" | Out-Null
Push-Location src
try {
  $res = @()
  if (Test-Path "..\resources\resource.res") { $res = @("..\resources\resource.res") }
  Write-Host "Compiling Luin v2.6 for Windows ..."
  & $CXX @CXXFLAGS -o "..\bin\windows\Luin_v2.6.exe" @Sources @res @LDFLAGS
  if ($LASTEXITCODE -ne 0) { throw "Build FAILED (exit $LASTEXITCODE)" }
} finally {
  Pop-Location
}
Write-Host "Built .\bin\windows\Luin_v2.6.exe"
Get-Item "bin\windows\Luin_v2.6.exe" | Format-List Name, Length, LastWriteTime
