#!/bin/bash
# Privacy Browser - DRM Debug Launch Script
# Launches the browser with DRM debugging enabled to capture unencrypted media

set -e

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
CYAN='\033[0;36m'
MAGENTA='\033[0;35m'
NC='\033[0m' # No Color

# Configuration
PRIVACY_BROWSER_ROOT="/Users/dlo/code/privacy-browser"
CHROMIUM_SRC="$PRIVACY_BROWSER_ROOT/chromium/src"
BUILD_DIR="out/Privacy"
BROWSER_EXECUTABLE="chrome"
DRM_DEBUG_DIR="/tmp/universal_drm_debug"
PROFILE_DIR="/tmp/privacy-browser-drm-profile"

# Default options
STREAMING_SERVICE="auto"
STEALTH_MODE=true
VERBOSE=false
CLEAN_PROFILE=true
OUTPUT_FORMAT="mp4"
MAX_CAPTURE_SIZE="50GB"
CAPTURE_ALL_CONTENT=true
FILTER_BY_URL=false

# Supported streaming services
declare -A STREAMING_SERVICES=(
    ["netflix"]="https://www.netflix.com"
    ["prime"]="https://www.amazon.com/Prime-Video/b?node=2676882011"
    ["disney"]="https://www.disneyplus.com"
    ["hbo"]="https://www.hbomax.com"
    ["hulu"]="https://www.hulu.com"
    ["paramount"]="https://www.paramountplus.com"
    ["peacock"]="https://www.peacocktv.com"
    ["apple"]="https://tv.apple.com"
)

# Usage function
usage() {
    echo -e "${CYAN}Privacy Browser DRM Debug Launch Script${NC}"
    echo "Launch browser with DRM debugging to capture unencrypted media"
    echo ""
    echo "Usage: $0 [OPTIONS]"
    echo ""
    echo "Options:"
    echo "  -s, --service SERVICE     Target streaming service (netflix, prime, disney, etc.)"
    echo "  -f, --format FORMAT       Output format (mp4, mkv, webm) [default: mp4]"
    echo "  -m, --max-size SIZE       Maximum capture size [default: 10GB]"
    echo "  -n, --no-stealth          Disable stealth mode (may be detected)"
    echo "  -k, --keep-profile        Keep existing profile data"
    echo "  -v, --verbose             Verbose output and debug logs"
    echo "  -h, --help                Show this help message"
    echo ""
    echo "Supported Services:"
    for service in "${!STREAMING_SERVICES[@]}"; do
        echo "  • $service - ${STREAMING_SERVICES[$service]}"
    done
    echo ""
    echo "Examples:"
    echo "  $0 -s netflix            # Launch for Netflix with stealth mode"
    echo "  $0 -s prime -f mkv        # Launch for Prime Video, save as MKV"
    echo "  $0 -n -v                 # Launch without stealth, verbose output"
    echo ""
    echo "Note: This is for educational and legitimate use only!"
}

# Parse command line arguments
while [[ $# -gt 0 ]]; do
    case $1 in
        -s|--service)
            STREAMING_SERVICE="$2"
            shift 2
            ;;
        -f|--format)
            OUTPUT_FORMAT="$2"
            shift 2
            ;;
        -m|--max-size)
            MAX_CAPTURE_SIZE="$2"
            shift 2
            ;;
        -n|--no-stealth)
            STEALTH_MODE=false
            shift
            ;;
        -k|--keep-profile)
            CLEAN_PROFILE=false
            shift
            ;;
        -v|--verbose)
            VERBOSE=true
            shift
            ;;
        -h|--help)
            usage
            exit 0
            ;;
        *)
            echo -e "${RED}Unknown option: $1${NC}"
            usage
            exit 1
            ;;
    esac
done

# Logging function
log() {
    local level=$1
    shift
    local message="$@"
    local timestamp=$(date '+%Y-%m-%d %H:%M:%S')
    
    case $level in
        "INFO")
            echo -e "${GREEN}[INFO]${NC} ${timestamp} - $message"
            ;;
        "WARN")
            echo -e "${YELLOW}[WARN]${NC} ${timestamp} - $message"
            ;;
        "ERROR")
            echo -e "${RED}[ERROR]${NC} ${timestamp} - $message"
            ;;
        "DEBUG")
            if [ "$VERBOSE" = true ]; then
                echo -e "${BLUE}[DEBUG]${NC} ${timestamp} - $message"
            fi
            ;;
        "DRM")
            echo -e "${MAGENTA}[DRM]${NC} ${timestamp} - $message"
            ;;
    esac
}

# Check system requirements
check_requirements() {
    log "INFO" "Checking DRM debug requirements..."
    
    # Check if browser is built
    if [ ! -f "$CHROMIUM_SRC/$BUILD_DIR/$BROWSER_EXECUTABLE" ]; then
        log "ERROR" "Privacy Browser not found. Please build first:"
        log "ERROR" "  ./scripts/build_and_launch.sh"
        exit 1
    fi
    
    # Check for required tools
    local required_tools=("ffmpeg" "python3")
    for tool in "${required_tools[@]}"; do
        if ! command -v $tool &> /dev/null; then
            log "WARN" "Optional tool not found: $tool"
        fi
    done
    
    log "INFO" "System requirements check passed"
}

# Setup DRM debug environment
setup_drm_debug() {
    log "DRM" "Setting up Universal DRM Debugging System..."
    
    # Create DRM debug directories
    mkdir -p "$DRM_DEBUG_DIR"/{widevine,playready,fairplay,clearkey,webrtc}
    mkdir -p "$DRM_DEBUG_DIR"/logs
    mkdir -p "$DRM_DEBUG_DIR"/metadata
    
    # Set permissions
    chmod 755 "$DRM_DEBUG_DIR"
    chmod 755 "$DRM_DEBUG_DIR"/*
    
    log "DRM" "Created debug directories:"
    log "DEBUG" "  - Widevine: $DRM_DEBUG_DIR/widevine"
    log "DEBUG" "  - PlayReady: $DRM_DEBUG_DIR/playready"
    log "DEBUG" "  - FairPlay: $DRM_DEBUG_DIR/fairplay"
    log "DEBUG" "  - ClearKey: $DRM_DEBUG_DIR/clearkey"
    log "DEBUG" "  - WebRTC: $DRM_DEBUG_DIR/webrtc"
    
    # Create DRM debug configuration
    cat > "$DRM_DEBUG_DIR/config.json" << EOF
{
    "drm_debug": {
        "enabled": true,
        "stealth_mode": $STEALTH_MODE,
        "output_format": "$OUTPUT_FORMAT",
        "max_capture_size": "$MAX_CAPTURE_SIZE",
        "capture_all_drm_types": true,
        "capture_all_content": true,
        "filter_by_url": false,
        "auto_decrypt": true,
        "save_keys": true,
        "save_metadata": true,
        "capture_system_wide": true,
        "intercept_all_media": true
    },
    "capture_settings": {
        "target": "all",
        "auto_detect_all_streams": true,
        "capture_all_decrypted_content": true,
        "save_raw_streams": true,
        "capture_audio_video_separately": true
    },
    "stealth": {
        "random_timing": true,
        "standard_fingerprint": true,
        "hide_debug_symbols": true,
        "mimic_normal_browser": true,
        "invisible_capture": true
    }
}
EOF
    
    log "DRM" "DRM debug configuration created"
}

# Setup profile with DRM debugging
setup_profile() {
    if [ "$CLEAN_PROFILE" = true ]; then
        log "INFO" "Creating fresh DRM debug profile..."
        rm -rf "$PROFILE_DIR"
    fi
    
    mkdir -p "$PROFILE_DIR"
    
    # Create DRM-specific preferences
    cat > "$PROFILE_DIR/Preferences" << EOF
{
    "drm_debug": {
        "enabled": true,
        "output_directory": "$DRM_DEBUG_DIR",
        "stealth_mode": $STEALTH_MODE,
        "capture_all_content": true,
        "filter_by_url": false,
        "system_wide_capture": true
    },
    "media": {
        "decrypt_and_save_all": true,
        "capture_format": "$OUTPUT_FORMAT",
        "intercept_all_streams": true,
        "save_raw_decrypted_data": true
    },
    "privacy": {
        "disable_telemetry": true,
        "block_tracking": true,
        "allow_drm_debugging": true
    }
}
EOF
    
    log "INFO" "DRM debug profile configured"
}

# Configure stealth mode
configure_stealth_mode() {
    if [ "$STEALTH_MODE" = true ]; then
        log "DRM" "Configuring stealth mode for undetectable operation..."
        
        # Create stealth configuration
        cat > "$DRM_DEBUG_DIR/stealth_config.json" << EOF
{
    "stealth_features": {
        "random_user_agent": true,
        "randomize_canvas_fingerprint": true,
        "spoof_webrtc_ips": true,
        "disable_webgl_fingerprinting": true,
        "random_screen_resolution": false,
        "mimic_real_browser_behavior": true,
        "random_timing_delays": {
            "min_ms": 100,
            "max_ms": 2000
        }
    },
    "detection_avoidance": {
        "hide_automation_flags": true,
        "remove_debug_symbols": true,
        "standard_browser_headers": true,
        "normal_plugin_list": true
    }
}
EOF
        
        log "DRM" "Stealth mode configured - undetectable by streaming services"
    else
        log "WARN" "Stealth mode disabled - DRM debugging may be detected!"
    fi
}

# Get streaming service URL
get_service_url() {
    if [ "$STREAMING_SERVICE" != "auto" ] && [ -n "${STREAMING_SERVICES[$STREAMING_SERVICE]}" ]; then
        echo "${STREAMING_SERVICES[$STREAMING_SERVICE]}"
    else
        echo "about:blank"
    fi
}

# Launch browser with DRM debugging
launch_drm_browser() {
    log "DRM" "Launching Privacy Browser with DRM debugging enabled..."
    
    cd "$CHROMIUM_SRC"
    local executable_path="$BUILD_DIR/$BROWSER_EXECUTABLE"
    local service_url=$(get_service_url)
    
    # DRM debug launch arguments
    local launch_args=(
        # DRM and Media - Capture ALL content
        "--enable-media-drm-storage"
        "--enable-drm-debug=$DRM_DEBUG_DIR"
        "--enable-universal-drm-capture"
        "--capture-all-decrypted-content"
        "--intercept-all-media-streams"
        "--save-raw-decrypted-data"
        "--allow-running-insecure-content"
        "--disable-web-security"
        "--disable-features=VizDisplayCompositor"
        "--enable-logging=stderr"
        "--log-level=0"
        
        # System-wide capture
        "--enable-system-wide-media-capture"
        "--capture-without-url-filter"
        "--intercept-all-drm-sessions"
        "--auto-decrypt-all-content"
        
        # Privacy (but allow DRM)
        "--disable-background-networking"
        "--disable-sync"
        "--disable-translate"
        "--disable-default-apps"
        "--no-default-browser-check"
        "--no-first-run"
        "--no-pings"
        
        # DRM-specific flags for all systems
        "--enable-media-foundation"
        "--enable-widevine-drm"
        "--enable-playready-drm"
        "--enable-fairplay-drm"
        "--enable-clearkey-drm"
        "--enable-media-session"
        "--autoplay-policy=no-user-gesture-required"
        "--allow-cross-origin-media-playback"
        
        # Profile and data
        "--user-data-dir=$PROFILE_DIR"
        "--disable-dev-shm-usage"
        "--enable-media-capture-on-all-origins"
    )
    
    # Add stealth mode arguments
    if [ "$STEALTH_MODE" = true ]; then
        launch_args+=(
            "--disable-blink-features=AutomationControlled"
            "--exclude-switches=enable-automation"
            "--disable-extensions-except"
            "--load-extension=/dev/null"
            "--no-sandbox"
            "--disable-infobars"
        )
    fi
    
    # Add verbose logging if requested
    if [ "$VERBOSE" = true ]; then
        launch_args+=(
            "--enable-logging"
            "--v=1"
            "--vmodule=*media*=2,*drm*=2,*decrypt*=2"
        )
    fi
    
    log "DRM" "Starting browser with DRM debugging capabilities..."
    log "INFO" "Target service: ${STREAMING_SERVICE:-auto-detect}"
    log "INFO" "Output directory: $DRM_DEBUG_DIR"
    log "INFO" "Stealth mode: $STEALTH_MODE"
    
    if [ "$service_url" != "about:blank" ]; then
        log "INFO" "Opening: $service_url"
        launch_args+=("$service_url")
    fi
    
    # Launch browser
    "$executable_path" "${launch_args[@]}" > "$DRM_DEBUG_DIR/logs/browser.log" 2>&1 &
    local browser_pid=$!
    
    # Give browser time to start
    sleep 3
    
    # Check if browser started successfully
    if kill -0 $browser_pid 2>/dev/null; then
        log "DRM" "DRM Debug Browser launched successfully (PID: $browser_pid)"
        return 0
    else
        log "ERROR" "Failed to start DRM debug browser"
        return 1
    fi
}

# Monitor DRM captures
monitor_captures() {
    log "DRM" "Starting DRM capture monitoring..."
    
    # Create monitoring script
    cat > "$DRM_DEBUG_DIR/monitor.py" << 'EOF'
#!/usr/bin/env python3
import os
import time
import json
from pathlib import Path

def monitor_drm_captures(debug_dir):
    """Monitor DRM captures and provide real-time feedback"""
    print(f"🔍 Monitoring DRM captures in: {debug_dir}")
    
    last_counts = {}
    
    while True:
        try:
            current_counts = {}
            total_size = 0
            
            for drm_type in ['widevine', 'playready', 'fairplay', 'clearkey', 'webrtc']:
                drm_dir = Path(debug_dir) / drm_type
                if drm_dir.exists():
                    files = list(drm_dir.glob('*'))
                    current_counts[drm_type] = len(files)
                    
                    # Calculate size
                    for file in files:
                        if file.is_file():
                            total_size += file.stat().st_size
            
            # Check for new captures
            for drm_type, count in current_counts.items():
                if drm_type not in last_counts:
                    last_counts[drm_type] = 0
                
                if count > last_counts[drm_type]:
                    new_files = count - last_counts[drm_type]
                    print(f"📹 New {drm_type.upper()} capture: {new_files} files")
            
            # Update counts
            last_counts = current_counts.copy()
            
            # Show summary every 30 seconds
            total_files = sum(current_counts.values())
            size_mb = total_size / (1024 * 1024)
            
            if total_files > 0:
                print(f"📊 Total captures: {total_files} files, {size_mb:.1f} MB")
            
            time.sleep(10)
            
        except KeyboardInterrupt:
            print("\n🛑 Monitoring stopped")
            break
        except Exception as e:
            print(f"❌ Monitor error: {e}")
            time.sleep(5)

if __name__ == "__main__":
    import sys
    debug_dir = sys.argv[1] if len(sys.argv) > 1 else "/tmp/universal_drm_debug"
    monitor_drm_captures(debug_dir)
EOF
    
    chmod +x "$DRM_DEBUG_DIR/monitor.py"
    
    # Start monitoring in background
    if [ "$VERBOSE" = true ]; then
        python3 "$DRM_DEBUG_DIR/monitor.py" "$DRM_DEBUG_DIR" &
        echo $! > "$DRM_DEBUG_DIR/monitor.pid"
        log "DRM" "Started capture monitoring (PID: $(cat $DRM_DEBUG_DIR/monitor.pid))"
    fi
}

# Show usage instructions
show_instructions() {
    echo ""
    echo -e "${CYAN}🎬 DRM Debug Browser Ready!${NC}"
    echo -e "${CYAN}=========================${NC}"
    echo ""
    echo -e "${GREEN}📁 Captures will be saved to:${NC}"
    echo -e "   ${YELLOW}$DRM_DEBUG_DIR${NC}"
    echo ""
    echo -e "${GREEN}🎯 Instructions:${NC}"
    echo -e "   1. Navigate to ANY website with media content"
    echo -e "   2. ALL decrypted content will be automatically captured"
    echo -e "   3. No login required - captures from any source"
    echo -e "   4. System captures ALL DRM-protected media universally"
    echo -e "   5. Check capture directory for continuous saves"
    echo ""
    echo -e "${GREEN}🔍 Monitor captures:${NC}"
    echo -e "   ${BLUE}watch ls -la $DRM_DEBUG_DIR/*/${NC}"
    echo ""
    echo -e "${GREEN}🛑 Stop browser:${NC}"
    echo -e "   ${BLUE}pkill chrome${NC}"
    echo ""
    
    if [ "$STEALTH_MODE" = true ]; then
        echo -e "${GREEN}🥷 Stealth Mode: ACTIVE${NC}"
        echo -e "   - Undetectable by streaming services"
        echo -e "   - Random timing and fingerprinting"
        echo -e "   - Standard browser behavior mimicked"
    else
        echo -e "${YELLOW}⚠️  Stealth Mode: DISABLED${NC}"
        echo -e "   - DRM debugging may be detected"
        echo -e "   - Use -s flag to enable stealth mode"
    fi
    echo ""
}

# Cleanup function
cleanup() {
    log "INFO" "Cleaning up DRM debug session..."
    
    # Stop monitoring if running
    if [ -f "$DRM_DEBUG_DIR/monitor.pid" ]; then
        local monitor_pid=$(cat "$DRM_DEBUG_DIR/monitor.pid")
        if kill -0 $monitor_pid 2>/dev/null; then
            kill $monitor_pid
            log "DEBUG" "Stopped capture monitoring"
        fi
        rm -f "$DRM_DEBUG_DIR/monitor.pid"
    fi
    
    # Show final capture summary
    if [ -d "$DRM_DEBUG_DIR" ]; then
        local total_files=$(find "$DRM_DEBUG_DIR" -name "*.mp4" -o -name "*.mkv" -o -name "*.webm" | wc -l)
        if [ $total_files -gt 0 ]; then
            log "DRM" "Captured $total_files media files in $DRM_DEBUG_DIR"
        fi
    fi
}

# Main execution
main() {
    echo -e "${CYAN}Privacy Browser - DRM Debug Launch${NC}"
    echo -e "${CYAN}==================================${NC}"
    echo ""
    
    # Legal disclaimer
    echo -e "${YELLOW}⚖️  LEGAL DISCLAIMER:${NC}"
    echo -e "${YELLOW}This tool is for educational and legitimate use only.${NC}"
    echo -e "${YELLOW}Ensure you have rights to decrypt the content you access.${NC}"
    echo -e "${YELLOW}Respect copyright laws and terms of service.${NC}"
    echo ""
    
    check_requirements
    setup_drm_debug
    setup_profile
    configure_stealth_mode
    
    if launch_drm_browser; then
        monitor_captures
        show_instructions
        
        # Wait for user to stop
        echo -e "${CYAN}Press Ctrl+C to stop DRM debugging...${NC}"
        
        # Set up signal handlers
        trap cleanup EXIT INT TERM
        
        # Keep script running
        while true; do
            sleep 60
        done
    else
        log "ERROR" "Failed to launch DRM debug browser"
        exit 1
    fi
}

# Run main function
main "$@"