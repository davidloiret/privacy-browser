#!/bin/bash
# Privacy Browser Build Configuration

set -e

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

echo -e "${GREEN}Privacy Browser Build Configuration${NC}"
echo "=================================="

# Check if we're in the right directory
if [ ! -d "chromium/src" ]; then
    echo -e "${RED}Error: chromium/src directory not found${NC}"
    echo "Please run this script from the privacy-browser root directory"
    exit 1
fi

cd chromium/src

echo -e "${YELLOW}Generating build configuration...${NC}"

# Create optimized build configuration
gn gen out/Privacy --args='
# Privacy Browser Configuration
# Enable optimization for performance
is_official_build = true
is_debug = false
symbol_level = 1

# Privacy-focused settings  
google_api_key = ""
google_default_client_id = ""
google_default_client_secret = ""

# Disable Google services
enable_google_now = false
enable_one_click_signin = false
enable_remoting = false
safe_browsing_mode = 0
enable_reporting = false

# Disable data collection
enable_crash_service = false
enable_error_reporting = false
fieldtrial_testing_like_official_build = false

# Security enhancements
use_official_google_api_keys = false
proprietary_codecs = false

# Build optimizations
target_cpu = "x64"
is_component_build = false
enable_nacl = false

# Disable unnecessary features for privacy
enable_extensions = true
enable_plugins = false
enable_print_preview = true
enable_basic_printing = true

# Media optimizations
ffmpeg_branding = "Chrome"
'

echo -e "${GREEN}Build configuration generated successfully${NC}"
echo ""
echo "To build Privacy Browser:"
echo "  cd chromium/src"
echo "  autoninja -C out/Privacy chrome"
echo ""
echo -e "${YELLOW}Note: First build will take 2-4 hours depending on your system${NC}"