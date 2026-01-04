# FC PICO WASM-4 Development Environment Setup (Windows)
#
# Usage:
#   .\scripts\install-deps.ps1          # Install all tools
#   .\scripts\install-deps.ps1 -Check   # Check installed tools only
#
# Run as Administrator for best results
# If you get execution policy error, run:
#   Set-ExecutionPolicy -ExecutionPolicy RemoteSigned -Scope CurrentUser

param(
    [switch]$Check
)

$ErrorActionPreference = "Stop"

# Colors
function Write-ColorOutput($ForegroundColor) {
    $fc = $host.UI.RawUI.ForegroundColor
    $host.UI.RawUI.ForegroundColor = $ForegroundColor
    if ($args) {
        Write-Output $args
    }
    $host.UI.RawUI.ForegroundColor = $fc
}

function Write-Blue($msg) { Write-Host $msg -ForegroundColor Blue }
function Write-Green($msg) { Write-Host $msg -ForegroundColor Green }
function Write-Yellow($msg) { Write-Host $msg -ForegroundColor Yellow }
function Write-Red($msg) { Write-Host $msg -ForegroundColor Red }

Write-Blue "================================"
Write-Blue "FC PICO WASM-4 Setup (Windows)"
Write-Blue "================================"
Write-Host ""

# Check if command exists
function Test-Command($cmd) {
    $null -ne (Get-Command $cmd -ErrorAction SilentlyContinue)
}

# Get command version
function Get-CommandVersion($cmd, $versionArg = "--version") {
    try {
        $output = & $cmd $versionArg 2>&1 | Select-Object -First 1
        return $output
    } catch {
        return ""
    }
}

# Print status
function Print-Status($name, $cmd, $versionArg = "--version") {
    if (Test-Command $cmd) {
        $version = Get-CommandVersion $cmd $versionArg
        Write-Host "  " -NoNewline
        Write-Host "[OK]" -ForegroundColor Green -NoNewline
        Write-Host " $name " -NoNewline
        Write-Host "($version)" -ForegroundColor Yellow
        return $true
    } else {
        Write-Host "  " -NoNewline
        Write-Host "[X]" -ForegroundColor Red -NoNewline
        Write-Host " $name"
        return $false
    }
}

# Check if running as admin
function Test-Admin {
    $currentUser = [Security.Principal.WindowsIdentity]::GetCurrent()
    $principal = New-Object Security.Principal.WindowsPrincipal($currentUser)
    return $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
}

# Install with winget
function Install-WithWinget($package, $id) {
    Write-Blue "  Installing $package..."
    winget install --id $id --accept-package-agreements --accept-source-agreements
}

# Install with Chocolatey
function Install-WithChoco($package) {
    Write-Blue "  Installing $package..."
    choco install $package -y
}

Write-Blue "Checking required tools..."
Write-Host ""

$MissingTools = @()

# ============================================================================
# Package Managers
# ============================================================================
Write-Yellow "[Package Managers]"

$hasWinget = Print-Status "winget" "winget" "--version"
$hasChoco = Print-Status "Chocolatey" "choco" "--version"

if (-not $hasWinget -and -not $hasChoco) {
    $MissingTools += "package-manager"
}

Write-Host ""

# ============================================================================
# Core Tools
# ============================================================================
Write-Yellow "[Core]"

if (-not (Print-Status "Node.js" "node" "--version")) { $MissingTools += "node" }
if (-not (Print-Status "npm" "npm" "--version")) { $MissingTools += "npm" }
if (-not (Print-Status "Git" "git" "--version")) { $MissingTools += "git" }

Write-Host ""

# ============================================================================
# WASM Tools
# ============================================================================
Write-Yellow "[WASM Tools]"

if (-not (Print-Status "wasm2c (wabt)" "wasm2c" "--version")) { $MissingTools += "wabt" }
if (-not (Print-Status "wasm-opt (binaryen)" "wasm-opt" "--version")) { $MissingTools += "binaryen" }

Write-Host ""

# ============================================================================
# Arduino
# ============================================================================
Write-Yellow "[Arduino]"

if (-not (Print-Status "arduino-cli" "arduino-cli" "version")) { $MissingTools += "arduino-cli" }

Write-Host ""

# ============================================================================
# Language-specific Tools
# ============================================================================
Write-Yellow "[Languages]"

# LLVM/Clang
if (-not (Print-Status "LLVM/Clang" "clang" "--version")) { $MissingTools += "llvm" }
if (-not (Print-Status "TinyGo" "tinygo" "version")) { $MissingTools += "tinygo" }
if (-not (Print-Status "Zig" "zig" "version")) { $MissingTools += "zig" }

Write-Host ""

# ============================================================================
# Python Tools
# ============================================================================
Write-Yellow "[Python]"

if (-not (Print-Status "Python" "python" "--version")) { $MissingTools += "python" }
if (-not (Print-Status "uv" "uv" "--version")) { $MissingTools += "uv" }

Write-Host ""

# ============================================================================
# Summary
# ============================================================================

if ($MissingTools.Count -eq 0) {
    Write-Green "All tools are installed!"
    Write-Host ""

    # Setup CLI
    Write-Blue "Setting up CLI..."
    $ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
    $ProjectRoot = Split-Path -Parent $ScriptDir

    Push-Location "$ProjectRoot\cli"
    if (-not (Test-Path "node_modules")) {
        Write-Host "  Installing CLI dependencies..."
        npm install
    } else {
        Write-Host "  " -NoNewline
        Write-Host "[OK]" -ForegroundColor Green -NoNewline
        Write-Host " CLI dependencies already installed"
    }
    Pop-Location

    # Setup Python
    Push-Location $ProjectRoot
    if (-not (Test-Path ".venv")) {
        Write-Host "  Setting up Python environment..."
        uv sync
    } else {
        Write-Host "  " -NoNewline
        Write-Host "[OK]" -ForegroundColor Green -NoNewline
        Write-Host " Python environment already set up"
    }
    Pop-Location

    Write-Host ""
    Write-Green "Setup complete!"
    Write-Host ""
    Write-Host "Next steps:"
    Write-Host "  cd workspace"
    Write-Host "  .\wfc new myproject --c    # Create a C project"
    Write-Host "  .\wfc new myproject --go   # Create a Go project"
    Write-Host ""
    exit 0
}

if ($Check) {
    Write-Yellow "Missing tools: $($MissingTools -join ', ')"
    Write-Host ""
    Write-Host "Run without -Check to install missing tools."
    exit 1
}

# ============================================================================
# Installation
# ============================================================================
Write-Blue "Installing missing tools..."
Write-Host ""

# Check for package manager
if (-not $hasWinget -and -not $hasChoco) {
    Write-Yellow "No package manager found. Installing Chocolatey..."
    Write-Host ""

    if (-not (Test-Admin)) {
        Write-Red "Please run this script as Administrator to install Chocolatey."
        Write-Host "Or install manually from: https://chocolatey.org/install"
        exit 1
    }

    Set-ExecutionPolicy Bypass -Scope Process -Force
    [System.Net.ServicePointManager]::SecurityProtocol = [System.Net.ServicePointManager]::SecurityProtocol -bor 3072
    Invoke-Expression ((New-Object System.Net.WebClient).DownloadString('https://community.chocolatey.org/install.ps1'))

    # Refresh environment
    $env:Path = [System.Environment]::GetEnvironmentVariable("Path","Machine") + ";" + [System.Environment]::GetEnvironmentVariable("Path","User")
    $hasChoco = $true
}

# Prefer winget, fallback to choco
$useWinget = $hasWinget

foreach ($tool in $MissingTools) {
    switch ($tool) {
        "node" {
            if ($useWinget) {
                Install-WithWinget "Node.js" "OpenJS.NodeJS.LTS"
            } else {
                Install-WithChoco "nodejs-lts"
            }
        }
        "git" {
            if ($useWinget) {
                Install-WithWinget "Git" "Git.Git"
            } else {
                Install-WithChoco "git"
            }
        }
        "wabt" {
            if ($useWinget) {
                Install-WithWinget "wabt" "WebAssembly.Wabt"
            } else {
                Install-WithChoco "wabt"
            }
        }
        "binaryen" {
            # binaryen is not in winget, use choco or manual
            if ($hasChoco) {
                Install-WithChoco "binaryen"
            } else {
                Write-Yellow "  Please install binaryen manually from:"
                Write-Host "  https://github.com/WebAssembly/binaryen/releases"
            }
        }
        "arduino-cli" {
            if ($useWinget) {
                Install-WithWinget "arduino-cli" "Arduino.Arduino-CLI"
            } else {
                Install-WithChoco "arduino-cli"
            }
        }
        "llvm" {
            if ($useWinget) {
                Install-WithWinget "LLVM" "LLVM.LLVM"
            } else {
                Install-WithChoco "llvm"
            }
        }
        "tinygo" {
            if ($hasChoco) {
                Install-WithChoco "tinygo"
            } else {
                Write-Yellow "  Please install TinyGo manually from:"
                Write-Host "  https://tinygo.org/getting-started/install/windows/"
            }
        }
        "zig" {
            if ($useWinget) {
                Install-WithWinget "Zig" "zig.zig"
            } else {
                Install-WithChoco "zig"
            }
        }
        "python" {
            if ($useWinget) {
                Install-WithWinget "Python" "Python.Python.3.12"
            } else {
                Install-WithChoco "python"
            }
        }
        "uv" {
            Write-Blue "  Installing uv..."
            Invoke-RestMethod https://astral.sh/uv/install.ps1 | Invoke-Expression
        }
    }
}

# Setup Arduino for Pico 2
if (Test-Command "arduino-cli") {
    Write-Host ""
    Write-Blue "Setting up Arduino for Raspberry Pi Pico 2..."
    arduino-cli config init 2>$null
    arduino-cli config add board_manager.additional_urls https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json
    arduino-cli core update-index
    arduino-cli core install rp2040:rp2040
    Write-Host "  " -NoNewline
    Write-Host "[OK]" -ForegroundColor Green -NoNewline
    Write-Host " Arduino Pico core installed"
}

Write-Host ""
Write-Green "Installation complete!"
Write-Host ""
Write-Host "Please restart your terminal to refresh PATH."
Write-Host "Then run this script again to verify: .\scripts\install-deps.ps1 -Check"
Write-Host ""
