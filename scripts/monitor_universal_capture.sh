#!/bin/bash
# Universal DRM Content Monitor
# Monitors and reports all captured unencrypted content

set -e

# Colors
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
CYAN='\033[0;36m'
MAGENTA='\033[0;35m'
NC='\033[0m'

DRM_DEBUG_DIR="/tmp/universal_drm_debug"

# Monitor all captures
monitor_all_captures() {
    echo -e "${CYAN}🔍 Universal DRM Content Monitor${NC}"
    echo -e "${CYAN}================================${NC}"
    echo ""
    
    while true; do
        clear
        echo -e "${CYAN}📊 Live Capture Statistics${NC}"
        echo -e "${CYAN}=========================${NC}"
        echo ""
        
        total_files=0
        total_size=0
        
        for drm_type in widevine playready fairplay clearkey webrtc; do
            if [ -d "$DRM_DEBUG_DIR/$drm_type" ]; then
                count=$(find "$DRM_DEBUG_DIR/$drm_type" -type f -name "*.mp4" -o -name "*.mkv" -o -name "*.webm" | wc -l)
                size=$(du -sh "$DRM_DEBUG_DIR/$drm_type" 2>/dev/null | cut -f1 || echo "0B")
                
                echo -e "${YELLOW}$drm_type:${NC} $count files ($size)"
                total_files=$((total_files + count))
            fi
        done
        
        echo ""
        echo -e "${GREEN}Total Captured: $total_files files${NC}"
        echo -e "${GREEN}Location: $DRM_DEBUG_DIR${NC}"
        echo ""
        echo -e "${BLUE}Press Ctrl+C to stop monitoring${NC}"
        
        sleep 5
    done
}

monitor_all_captures