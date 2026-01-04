#!/usr/bin/env bash
# FC PICO WASM-4 Development Environment Setup
#
# Usage:
#   ./scripts/install-deps.sh          # Install all tools
#   ./scripts/install-deps.sh --check  # Check installed tools only
#
# Supported: macOS (Homebrew)

set -e

# Colors
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[0;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Check mode
CHECK_ONLY=false
if [[ "$1" == "--check" ]]; then
    CHECK_ONLY=true
fi

echo -e "${BLUE}================================${NC}"
echo -e "${BLUE}FC PICO WASM-4 Setup${NC}"
echo -e "${BLUE}================================${NC}"
echo

# Detect OS
if [[ "$OSTYPE" == "darwin"* ]]; then
    OS="macos"
elif [[ "$OSTYPE" == "linux-gnu"* ]]; then
    OS="linux"
else
    echo -e "${RED}Unsupported OS: $OSTYPE${NC}"
    exit 1
fi

# Check if command exists
check_cmd() {
    command -v "$1" &> /dev/null
}

# Print status
print_status() {
    local name="$1"
    local cmd="$2"
    local version_cmd="$3"

    if check_cmd "$cmd"; then
        local version=""
        if [[ -n "$version_cmd" ]]; then
            version=$($version_cmd 2>&1 | head -1)
        fi
        echo -e "  ${GREEN}✓${NC} $name ${YELLOW}($version)${NC}"
        return 0
    else
        echo -e "  ${RED}✗${NC} $name"
        return 1
    fi
}

# Install with Homebrew (macOS)
brew_install() {
    local name="$1"
    local package="${2:-$1}"

    if ! check_cmd "$name"; then
        echo -e "  ${BLUE}Installing $package...${NC}"
        brew install "$package"
    fi
}

# Install with Homebrew tap
brew_tap_install() {
    local tap="$1"
    local package="$2"
    local cmd="$3"

    if ! check_cmd "$cmd"; then
        echo -e "  ${BLUE}Installing $package from $tap...${NC}"
        brew tap "$tap" 2>/dev/null || true
        brew install "$package"
    fi
}

echo -e "${BLUE}Checking required tools...${NC}"
echo

# ============================================================================
# Core Tools
# ============================================================================
echo -e "${YELLOW}[Core]${NC}"

MISSING_CORE=()

print_status "Homebrew" "brew" "brew --version" || MISSING_CORE+=("brew")
print_status "Node.js" "node" "node --version" || MISSING_CORE+=("node")

echo

# ============================================================================
# WASM Tools
# ============================================================================
echo -e "${YELLOW}[WASM Tools]${NC}"

MISSING_WASM=()

print_status "wasm2c (wabt)" "wasm2c" "wasm2c --version" || MISSING_WASM+=("wabt")
print_status "wasm-opt (binaryen)" "wasm-opt" "wasm-opt --version" || MISSING_WASM+=("binaryen")

echo

# ============================================================================
# Arduino
# ============================================================================
echo -e "${YELLOW}[Arduino]${NC}"

MISSING_ARDUINO=()

print_status "arduino-cli" "arduino-cli" "arduino-cli version" || MISSING_ARDUINO+=("arduino-cli")

echo

# ============================================================================
# Language-specific Tools
# ============================================================================
echo -e "${YELLOW}[Languages]${NC}"

MISSING_LANG=()

# C/C++ (LLVM with wasm32 support)
if check_cmd "/opt/homebrew/opt/llvm/bin/clang"; then
    version=$(/opt/homebrew/opt/llvm/bin/clang --version 2>&1 | head -1)
    echo -e "  ${GREEN}✓${NC} LLVM/Clang (wasm32) ${YELLOW}($version)${NC}"
else
    echo -e "  ${RED}✗${NC} LLVM/Clang (wasm32)"
    MISSING_LANG+=("llvm")
fi

print_status "wasm-ld" "wasm-ld" "wasm-ld --version" || MISSING_LANG+=("wasm-ld")
print_status "TinyGo" "tinygo" "tinygo version" || MISSING_LANG+=("tinygo")
print_status "Zig" "zig" "zig version" || MISSING_LANG+=("zig")

echo

# ============================================================================
# Python Tools
# ============================================================================
echo -e "${YELLOW}[Python]${NC}"

MISSING_PYTHON=()

print_status "uv" "uv" "uv --version" || MISSING_PYTHON+=("uv")

echo

# ============================================================================
# Summary
# ============================================================================
ALL_MISSING=("${MISSING_CORE[@]}" "${MISSING_WASM[@]}" "${MISSING_ARDUINO[@]}" "${MISSING_LANG[@]}" "${MISSING_PYTHON[@]}")

if [[ ${#ALL_MISSING[@]} -eq 0 ]]; then
    echo -e "${GREEN}All tools are installed!${NC}"
    echo

    # Setup CLI
    echo -e "${BLUE}Setting up CLI...${NC}"
    SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
    PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"

    cd "$PROJECT_ROOT/cli"
    if [[ ! -d "node_modules" ]]; then
        echo "  Installing CLI dependencies..."
        npm install
    else
        echo -e "  ${GREEN}✓${NC} CLI dependencies already installed"
    fi

    # Setup Python
    cd "$PROJECT_ROOT"
    if [[ ! -d ".venv" ]]; then
        echo "  Setting up Python environment..."
        uv sync
    else
        echo -e "  ${GREEN}✓${NC} Python environment already set up"
    fi

    echo
    echo -e "${GREEN}Setup complete!${NC}"
    echo
    echo "Next steps:"
    echo "  cd workspace"
    echo "  ./wfc new myproject --c    # Create a C project"
    echo "  ./wfc new myproject --go   # Create a Go project"
    echo "  ./wfc new myproject --as   # Create an AssemblyScript project"
    echo
    exit 0
fi

if $CHECK_ONLY; then
    echo -e "${YELLOW}Missing tools: ${ALL_MISSING[*]}${NC}"
    echo
    echo "Run without --check to install missing tools."
    exit 1
fi

# ============================================================================
# Installation
# ============================================================================
echo -e "${BLUE}Installing missing tools...${NC}"
echo

if [[ "$OS" == "macos" ]]; then
    # Install Homebrew if not present
    if ! check_cmd brew; then
        echo -e "${BLUE}Installing Homebrew...${NC}"
        /bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"

        # Add Homebrew to PATH for this session
        if [[ -f "/opt/homebrew/bin/brew" ]]; then
            eval "$(/opt/homebrew/bin/brew shellenv)"
        elif [[ -f "/usr/local/bin/brew" ]]; then
            eval "$(/usr/local/bin/brew shellenv)"
        fi
    fi

    # Core
    brew_install "node" "node"

    # WASM
    brew_install "wasm2c" "wabt"
    brew_install "wasm-opt" "binaryen"

    # Arduino
    brew_install "arduino-cli" "arduino-cli"

    # C/C++ (LLVM)
    if [[ " ${MISSING_LANG[*]} " =~ " llvm " ]] || [[ " ${MISSING_LANG[*]} " =~ " wasm-ld " ]]; then
        echo -e "  ${BLUE}Installing LLVM (for C/C++ wasm32 support)...${NC}"
        brew install llvm
        echo
        echo -e "${YELLOW}Note: Add to your shell profile:${NC}"
        echo '  export PATH="/opt/homebrew/opt/llvm/bin:$PATH"'
        echo
    fi

    # TinyGo
    if [[ " ${MISSING_LANG[*]} " =~ " tinygo " ]]; then
        brew_tap_install "tinygo-org/tools" "tinygo" "tinygo"
    fi

    # Zig
    brew_install "zig" "zig"

    # Python (uv)
    if [[ " ${MISSING_PYTHON[*]} " =~ " uv " ]]; then
        echo -e "  ${BLUE}Installing uv...${NC}"
        curl -LsSf https://astral.sh/uv/install.sh | sh
    fi

    # Arduino core for Pico 2
    if check_cmd arduino-cli; then
        echo
        echo -e "${BLUE}Setting up Arduino for Raspberry Pi Pico 2...${NC}"
        arduino-cli config init 2>/dev/null || true
        arduino-cli config add board_manager.additional_urls https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json
        arduino-cli core update-index
        arduino-cli core install rp2040:rp2040
        echo -e "  ${GREEN}✓${NC} Arduino Pico core installed"
    fi

elif [[ "$OS" == "linux" ]]; then
    echo -e "${YELLOW}Linux installation:${NC}"
    echo "Please install the following packages using your package manager:"
    echo
    echo "  # Debian/Ubuntu:"
    echo "  sudo apt install nodejs npm wabt binaryen"
    echo "  # Install arduino-cli from: https://arduino.github.io/arduino-cli/"
    echo "  # Install TinyGo from: https://tinygo.org/getting-started/install/"
    echo "  # Install Zig from: https://ziglang.org/download/"
    echo "  # Install uv: curl -LsSf https://astral.sh/uv/install.sh | sh"
    echo
fi

echo
echo -e "${GREEN}Installation complete!${NC}"
echo
echo "Run this script again to verify: $0 --check"
echo
