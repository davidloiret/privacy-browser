#!/bin/bash

# DRM Debug Control Panel
# Central control for all DRM debugging operations

set -e

# Configuration
DRM_DEBUG_DIR="/tmp/drm_debug"
BROWSER_DIR="/Users/dlo/code/privacy-browser"
SCRIPTS_DIR="$BROWSER_DIR/scripts"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
CYAN='\033[0;36m'
MAGENTA='\033[0;35m'
NC='\033[0m' # No Color

# Logo
show_logo() {
    echo -e "${BLUE}"
    cat << 'EOF'
    ╔═══════════════════════════════════════════════════════════╗
    ║                                                           ║
    ║            🔐 Privacy Browser DRM Debug Center            ║
    ║                                                           ║
    ╚═══════════════════════════════════════════════════════════╝
EOF
    echo -e "${NC}"
}

# Status display
show_status() {
    echo -e "${CYAN}=== System Status ===${NC}"
    
    # Check if debug directory exists
    if [ -d "$DRM_DEBUG_DIR" ]; then
        local file_count=$(ls -1 "$DRM_DEBUG_DIR" 2>/dev/null | wc -l | tr -d ' ')
        local dir_size=$(du -sh "$DRM_DEBUG_DIR" 2>/dev/null | cut -f1 || echo "0B")
        echo -e "${GREEN}✓${NC} Debug directory: $DRM_DEBUG_DIR ($file_count files, $dir_size)"
    else
        echo -e "${RED}✗${NC} Debug directory: Not found"
    fi
    
    # Check if browser is built
    if [ -f "$BROWSER_DIR/out/Default/chrome" ]; then
        echo -e "${GREEN}✓${NC} Browser build: Available"
    else
        echo -e "${YELLOW}⚠${NC} Browser build: Not found"
    fi
    
    # Check for running Chrome processes
    local chrome_count=$(pgrep -f "chrome.*drm" | wc -l | tr -d ' ')
    if [ "$chrome_count" -gt 0 ]; then
        echo -e "${GREEN}✓${NC} Chrome processes: $chrome_count running with DRM debug"
    else
        echo -e "${YELLOW}⚠${NC} Chrome processes: None with DRM debug"
    fi
    
    # Check dependencies
    local deps_ok=true
    for dep in ffmpeg ffprobe; do
        if command -v "$dep" > /dev/null 2>&1; then
            echo -e "${GREEN}✓${NC} $dep: Available"
        else
            echo -e "${RED}✗${NC} $dep: Not installed"
            deps_ok=false
        fi
    done
    
    echo ""
}

# Menu display
show_menu() {
    echo -e "${MAGENTA}=== Available Operations ===${NC}"
    echo ""
    echo " 📦 SETUP & CONFIGURATION"
    echo "   1) Run initial setup"
    echo "   2) Configure build environment"
    echo "   3) Build browser with DRM debug"
    echo ""
    echo " 🎮 TESTING & DEBUGGING"
    echo "   4) Start browser with DRM debug"
    echo "   5) Test DRM debugging"
    echo "   6) Monitor debug output"
    echo ""
    echo " 📊 ANALYSIS & CONVERSION"
    echo "   7) Analyze captured content"
    echo "   8) Convert content to playable formats"
    echo "   9) View debug statistics"
    echo ""
    echo " 🧹 MAINTENANCE"
    echo "   10) Clean debug files"
    echo "   11) Clean build artifacts"
    echo "   12) Reset environment"
    echo ""
    echo " ❓ HELP & INFO"
    echo "   13) View documentation"
    echo "   14) Show logs"
    echo "   15) System information"
    echo ""
    echo "   q) Quit"
    echo ""
    echo -e "${CYAN}Choose an option:${NC} "
}

# Function implementations
run_setup() {
    echo -e "${YELLOW}Running initial setup...${NC}"
    if [ -f "$SCRIPTS_DIR/setup_drm_debug.sh" ]; then
        "$SCRIPTS_DIR/setup_drm_debug.sh"
    else
        echo -e "${RED}Setup script not found!${NC}"
    fi
}

configure_build() {
    echo -e "${YELLOW}Configuring build environment...${NC}"
    cd "$BROWSER_DIR"
    
    # Ensure depot_tools is in PATH
    export PATH="$BROWSER_DIR/depot_tools:$PATH"
    
    # Generate build files
    echo "Generating build files with DRM debug enabled..."
    gn gen out/Default --args='enable_drm_debug=true is_debug=true symbol_level=2'
    
    echo -e "${GREEN}Build configuration complete!${NC}"
}

build_browser() {
    echo -e "${YELLOW}Building browser with DRM debug...${NC}"
    if [ -f "$SCRIPTS_DIR/build_with_drm_debug.sh" ]; then
        "$SCRIPTS_DIR/build_with_drm_debug.sh"
    else
        echo "Running manual build..."
        cd "$BROWSER_DIR"
        export PATH="$BROWSER_DIR/depot_tools:$PATH"
        autoninja -C out/Default chrome
    fi
}

start_browser() {
    echo -e "${YELLOW}Starting browser with DRM debug...${NC}"
    
    if [ ! -f "$BROWSER_DIR/out/Default/chrome" ]; then
        echo -e "${RED}Browser not built! Please build first (option 3).${NC}"
        return
    fi
    
    # Clear previous debug files
    mkdir -p "$DRM_DEBUG_DIR"
    
    echo "Starting Chrome with DRM debugging enabled..."
    echo "Navigate to DRM-protected content to capture data."
    echo "Press Ctrl+C to stop."
    
    "$BROWSER_DIR/out/Default/chrome" \
        --enable-logging \
        --v=1 \
        --disable-web-security \
        --user-data-dir=/tmp/chrome-drm-debug \
        --enable-drm-debug \
        "https://www.netflix.com" &
    
    local chrome_pid=$!
    echo "Chrome started with PID: $chrome_pid"
    
    # Monitor for captured content
    echo "Monitoring for captured content..."
    local timeout=60
    local elapsed=0
    
    while [ $elapsed -lt $timeout ]; do
        if [ -n "$(ls -A "$DRM_DEBUG_DIR" 2>/dev/null)" ]; then
            echo -e "${GREEN}Content captured!${NC}"
            ls -la "$DRM_DEBUG_DIR"
            break
        fi
        sleep 5
        elapsed=$((elapsed + 5))
        echo "Waiting... ($elapsed/$timeout seconds)"
    done
}

test_drm() {
    echo -e "${YELLOW}Testing DRM debugging...${NC}"
    if [ -f "$SCRIPTS_DIR/test_drm_debug.sh" ]; then
        "$SCRIPTS_DIR/test_drm_debug.sh"
    else
        echo -e "${RED}Test script not found!${NC}"
    fi
}

monitor_output() {
    echo -e "${YELLOW}Monitoring debug output...${NC}"
    if [ -f "$SCRIPTS_DIR/monitor_drm_debug.sh" ]; then
        "$SCRIPTS_DIR/monitor_drm_debug.sh"
    else
        echo "Manual monitoring..."
        watch -n 2 "ls -la $DRM_DEBUG_DIR 2>/dev/null || echo 'No files yet'"
    fi
}

analyze_content() {
    echo -e "${YELLOW}Analyzing captured content...${NC}"
    if [ -f "$SCRIPTS_DIR/analyze_drm_content.sh" ]; then
        "$SCRIPTS_DIR/analyze_drm_content.sh"
    else
        echo -e "${RED}Analysis script not found!${NC}"
    fi
}

convert_content() {
    echo -e "${YELLOW}Converting content...${NC}"
    if [ -f "$SCRIPTS_DIR/convert_drm_content.sh" ]; then
        "$SCRIPTS_DIR/convert_drm_content.sh"
    else
        echo -e "${RED}Converter script not found!${NC}"
    fi
}

show_statistics() {
    echo -e "${YELLOW}Debug Statistics${NC}"
    echo "=================="
    
    if [ -d "$DRM_DEBUG_DIR" ]; then
        echo "Debug directory: $DRM_DEBUG_DIR"
        echo "Total files: $(ls -1 "$DRM_DEBUG_DIR" 2>/dev/null | wc -l | tr -d ' ')"
        echo "Directory size: $(du -sh "$DRM_DEBUG_DIR" 2>/dev/null | cut -f1 || echo '0B')"
        echo ""
        
        # File type breakdown
        echo "File types:"
        for ext in h264 aac bin meta; do
            local count=$(ls -1 "$DRM_DEBUG_DIR"/*.$ext 2>/dev/null | wc -l | tr -d ' ')
            echo "  .$ext files: $count"
        done
        
        echo ""
        echo "Recent files:"
        ls -lt "$DRM_DEBUG_DIR" 2>/dev/null | head -5 || echo "No files found"
    else
        echo -e "${RED}Debug directory not found${NC}"
    fi
}

clean_debug() {
    echo -e "${YELLOW}Cleaning debug files...${NC}"
    
    if [ -d "$DRM_DEBUG_DIR" ]; then
        local file_count=$(ls -1 "$DRM_DEBUG_DIR" 2>/dev/null | wc -l | tr -d ' ')
        echo "Found $file_count files to clean"
        
        read -p "Are you sure you want to delete all debug files? (y/N): " confirm
        if [[ $confirm =~ ^[Yy]$ ]]; then
            rm -rf "$DRM_DEBUG_DIR"/*
            echo -e "${GREEN}Debug files cleaned!${NC}"
        else
            echo "Cancelled."
        fi
    else
        echo "No debug directory found."
    fi
}

clean_build() {
    echo -e "${YELLOW}Cleaning build artifacts...${NC}"
    
    if [ -d "$BROWSER_DIR/out" ]; then
        echo "Cleaning build directory..."
        rm -rf "$BROWSER_DIR/out"
        echo -e "${GREEN}Build artifacts cleaned!${NC}"
    else
        echo "No build directory found."
    fi
}

reset_environment() {
    echo -e "${YELLOW}Resetting environment...${NC}"
    
    read -p "This will clean all debug files and build artifacts. Continue? (y/N): " confirm
    if [[ $confirm =~ ^[Yy]$ ]]; then
        clean_debug
        clean_build
        echo -e "${GREEN}Environment reset complete!${NC}"
    else
        echo "Cancelled."
    fi
}

show_documentation() {
    echo -e "${YELLOW}Documentation${NC}"
    echo "=============="
    
    if [ -f "$BROWSER_DIR/DRM_DEBUG_README.md" ]; then
        echo "Opening DRM Debug README..."
        less "$BROWSER_DIR/DRM_DEBUG_README.md"
    else
        echo "README not found, showing quick help:"
        echo ""
        echo "DRM Debugging Quick Start:"
        echo "1. Run setup (option 1)"
        echo "2. Build browser (option 3)" 
        echo "3. Test DRM (option 5)"
        echo "4. Analyze content (option 7)"
        echo ""
        echo "Files are saved to: $DRM_DEBUG_DIR"
    fi
}

show_logs() {
    echo -e "${YELLOW}Recent Logs${NC}"
    echo "==========="
    
    # Show Chrome debug logs if available
    if [ -f "/tmp/chrome-drm-debug/chrome_debug.log" ]; then
        echo "Chrome debug log (last 20 lines):"
        tail -20 "/tmp/chrome-drm-debug/chrome_debug.log"
    else
        echo "No Chrome debug logs found."
    fi
    
    echo ""
    
    # Show system logs related to DRM
    echo "System logs (DRM related):"
    if command -v journalctl > /dev/null 2>&1; then
        journalctl --since="1 hour ago" | grep -i drm | tail -10 || echo "No DRM logs found"
    else
        echo "journalctl not available"
    fi
}

show_system_info() {
    echo -e "${YELLOW}System Information${NC}"
    echo "=================="
    
    echo "OS: $(uname -s) $(uname -r)"
    echo "Architecture: $(uname -m)"
    echo "Browser directory: $BROWSER_DIR"
    echo "Debug directory: $DRM_DEBUG_DIR"
    echo ""
    
    echo "Available tools:"
    for tool in git gn ninja ffmpeg ffprobe; do
        if command -v "$tool" > /dev/null 2>&1; then
            echo "  $tool: $(which $tool)"
        else
            echo "  $tool: Not installed"
        fi
    done
    
    echo ""
    echo "Environment variables:"
    echo "  PATH includes depot_tools: $(echo $PATH | grep -q depot_tools && echo "Yes" || echo "No")"
}

# Main loop
main() {
    while true; do
        clear
        show_logo
        show_status
        show_menu
        
        read -r choice
        echo ""
        
        case $choice in
            1) run_setup ;;
            2) configure_build ;;
            3) build_browser ;;
            4) start_browser ;;
            5) test_drm ;;
            6) monitor_output ;;
            7) analyze_content ;;
            8) convert_content ;;
            9) show_statistics ;;
            10) clean_debug ;;
            11) clean_build ;;
            12) reset_environment ;;
            13) show_documentation ;;
            14) show_logs ;;
            15) show_system_info ;;
            q|Q) echo -e "${GREEN}Goodbye!${NC}"; exit 0 ;;
            *) echo -e "${RED}Invalid option. Please try again.${NC}" ;;
        esac
        
        echo ""
        read -p "Press Enter to continue..." 
    done
}

# Run main function
main "$@"