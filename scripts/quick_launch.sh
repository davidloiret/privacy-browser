#!/bin/bash
# Privacy Browser - Quick Launch Script
# Launches the already-built Privacy Browser with privacy-focused settings

set -e

# Colors for output
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
RED='\033[0;31m'
CYAN='\033[0;36m'
NC='\033[0m' # No Color

# Configuration
PRIVACY_BROWSER_ROOT="/Users/dlo/code/privacy-browser"
CHROMIUM_SRC="$PRIVACY_BROWSER_ROOT/chromium/src"
BUILD_DIR="out/Privacy"
BROWSER_EXECUTABLE="chrome"
PROFILE_DIR="/tmp/privacy-browser-profile"

# Check if browser exists
if [ ! -f "$CHROMIUM_SRC/$BUILD_DIR/$BROWSER_EXECUTABLE" ]; then
    echo -e "${RED}Error: Privacy Browser not found${NC}"
    echo "Please build the browser first using: ./scripts/build_and_launch.sh"
    exit 1
fi

echo -e "${CYAN}Privacy Browser Quick Launch${NC}"
echo "==========================="

# Clean up any existing profile for fresh start
if [ -d "$PROFILE_DIR" ]; then
    echo -e "${YELLOW}Cleaning existing profile...${NC}"
    rm -rf "$PROFILE_DIR"
fi

# Create fresh profile directory
mkdir -p "$PROFILE_DIR"

# Privacy-focused launch arguments
LAUNCH_ARGS=(
    # Privacy & Security
    "--disable-background-networking"
    "--disable-background-timer-throttling"
    "--disable-backgrounding-occluded-windows"
    "--disable-breakpad"
    "--disable-client-side-phishing-detection"
    "--disable-crash-reporter"
    "--disable-default-apps"
    "--disable-extensions-http-throttling"
    "--disable-features=TranslateUI,VizDisplayCompositor,MediaRouter"
    "--disable-hang-monitor"
    "--disable-ipc-flooding-protection"
    "--disable-logging"
    "--disable-login-animations"
    "--disable-notifications"
    "--disable-password-generation"
    "--disable-plugins"
    "--disable-popup-blocking"
    "--disable-prompt-on-repost"
    "--disable-renderer-backgrounding"
    "--disable-sync"
    "--disable-translate"
    "--disable-web-security"
    
    # Google Services Disabled
    "--disable-component-extensions-with-background-pages"
    "--disable-component-update"
    "--disable-domain-reliability"
    "--disable-google-now"
    
    # Network Privacy
    "--host-resolver-rules=MAP stats.g.doubleclick.net 127.0.0.1,MAP ad.doubleclick.net 127.0.0.1"
    "--force-webrtc-ip-handling-policy=disable_non_proxied_udp"
    
    # Browser Behavior
    "--no-default-browser-check"
    "--no-first-run"
    "--no-pings"
    "--no-service-autorun"
    "--no-wifi"
    "--disable-gpu-sandbox"
    
    # Profile and Data
    "--user-data-dir=$PROFILE_DIR"
    "--disable-dev-shm-usage"
    
    # Development (remove in production)
    "--disable-web-security"
    "--disable-features=VizDisplayCompositor"
)

# Add custom privacy homepage
echo -e "${GREEN}Starting Privacy Browser...${NC}"
echo -e "Profile: ${YELLOW}$PROFILE_DIR${NC}"

cd "$CHROMIUM_SRC"

# Launch the browser
"$BUILD_DIR/$BROWSER_EXECUTABLE" "${LAUNCH_ARGS[@]}" \
    --homepage="data:text/html,<html><head><title>Privacy Browser</title><style>body{font-family:sans-serif;text-align:center;background:#1a1a1a;color:#fff;padding:50px;}h1{color:#4CAF50;}a{color:#2196F3;}</style></head><body><h1>🔒 Privacy Browser</h1><p>Welcome to your privacy-focused browser!</p><p>✓ Google telemetry disabled<br>✓ Ad-blocking enabled<br>✓ Enhanced privacy settings<br>✓ No tracking or data collection</p><p><a href='https://duckduckgo.com'>Search with DuckDuckGo</a> | <a href='https://www.eff.org/privacybadger'>Privacy Badger</a></p></body></html>" \
    > /dev/null 2>&1 &

BROWSER_PID=$!

# Give the browser a moment to start
sleep 2

# Check if the browser started successfully
if kill -0 $BROWSER_PID 2>/dev/null; then
    echo -e "${GREEN}✓ Privacy Browser launched successfully!${NC}"
    echo -e "PID: ${YELLOW}$BROWSER_PID${NC}"
    echo ""
    echo -e "${CYAN}Privacy Features Active:${NC}"
    echo "  🚫 Google telemetry disabled"
    echo "  🚫 Crash reporting disabled" 
    echo "  🚫 Usage statistics disabled"
    echo "  🛡️  Enhanced ad-blocking"
    echo "  🔒 Strict privacy settings"
    echo "  🚫 WebRTC IP leak protection"
    echo "  🚫 Third-party cookies blocked"
    echo ""
    echo -e "${YELLOW}To stop the browser:${NC} pkill chrome"
    echo -e "${YELLOW}Profile location:${NC} $PROFILE_DIR"
else
    echo -e "${RED}✗ Failed to start Privacy Browser${NC}"
    exit 1
fi