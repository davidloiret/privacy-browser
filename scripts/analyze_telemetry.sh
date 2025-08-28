#!/bin/bash
# Privacy Browser - Telemetry Analysis Script
# This script identifies all telemetry and tracking code in Chromium

set -e

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

echo -e "${GREEN}Privacy Browser - Telemetry Analysis${NC}"
echo "===================================="
echo ""

# Check if we're in the right directory
if [ ! -d "chromium/src" ]; then
    echo -e "${RED}Error: chromium/src directory not found${NC}"
    echo "Please run this script from the privacy-browser root directory"
    exit 1
fi

cd chromium/src

echo -e "${YELLOW}Analyzing Chromium source for privacy violations...${NC}"
echo ""

# Create analysis output directory
mkdir -p ../../analysis
OUTPUT_DIR="../../analysis"

echo -e "${BLUE}1. Searching for Google API usage...${NC}"
grep -r "google.*api" --include="*.cc" --include="*.h" . > "$OUTPUT_DIR/google_apis.txt" 2>/dev/null || true

echo -e "${BLUE}2. Identifying telemetry endpoints...${NC}"
grep -r -i "telemetry\|metrics\|uma_histogram" --include="*.cc" --include="*.h" . > "$OUTPUT_DIR/telemetry.txt" 2>/dev/null || true

echo -e "${BLUE}3. Finding crash reporting code...${NC}"
grep -r -i "crash.*report\|breakpad\|crashpad" --include="*.cc" --include="*.h" . > "$OUTPUT_DIR/crash_reporting.txt" 2>/dev/null || true

echo -e "${BLUE}4. Locating sync services...${NC}"
grep -r -i "sync.*service\|google.*sync" --include="*.cc" --include="*.h" . > "$OUTPUT_DIR/sync_services.txt" 2>/dev/null || true

echo -e "${BLUE}5. Searching for safe browsing phone-home...${NC}"
grep -r -i "safe.*browsing.*url\|safebrowsing.*api" --include="*.cc" --include="*.h" . > "$OUTPUT_DIR/safe_browsing.txt" 2>/dev/null || true

echo -e "${BLUE}6. Finding automatic update mechanisms...${NC}"
grep -r -i "auto.*update\|component.*update" --include="*.cc" --include="*.h" . > "$OUTPUT_DIR/auto_updates.txt" 2>/dev/null || true

echo -e "${BLUE}7. Identifying network phone-home calls...${NC}"
grep -r "googleapis\|google\.com\|gstatic\.com" --include="*.cc" --include="*.h" . > "$OUTPUT_DIR/google_endpoints.txt" 2>/dev/null || true

echo -e "${BLUE}8. Finding usage statistics collection...${NC}"
grep -r -i "usage.*stat\|user.*metric\|field.*trial" --include="*.cc" --include="*.h" . > "$OUTPUT_DIR/usage_stats.txt" 2>/dev/null || true

echo ""
echo -e "${GREEN}Analysis complete! Results saved to:${NC}"
echo "  $OUTPUT_DIR/google_apis.txt"
echo "  $OUTPUT_DIR/telemetry.txt" 
echo "  $OUTPUT_DIR/crash_reporting.txt"
echo "  $OUTPUT_DIR/sync_services.txt"
echo "  $OUTPUT_DIR/safe_browsing.txt"
echo "  $OUTPUT_DIR/auto_updates.txt"
echo "  $OUTPUT_DIR/google_endpoints.txt"
echo "  $OUTPUT_DIR/usage_stats.txt"
echo ""

# Generate summary report
echo -e "${YELLOW}Generating summary report...${NC}"

cat > "$OUTPUT_DIR/SUMMARY.md" << EOF
# Privacy Analysis Summary

Generated on: $(date)

## 🔍 Analysis Results

### Google API Usage
\`\`\`
$(wc -l "$OUTPUT_DIR/google_apis.txt" | awk '{print $1}') references found
\`\`\`

### Telemetry & Metrics
\`\`\`
$(wc -l "$OUTPUT_DIR/telemetry.txt" | awk '{print $1}') references found
\`\`\`

### Crash Reporting
\`\`\`
$(wc -l "$OUTPUT_DIR/crash_reporting.txt" | awk '{print $1}') references found
\`\`\`

### Sync Services
\`\`\`
$(wc -l "$OUTPUT_DIR/sync_services.txt" | awk '{print $1}') references found
\`\`\`

### Safe Browsing Phone-home
\`\`\`
$(wc -l "$OUTPUT_DIR/safe_browsing.txt" | awk '{print $1}') references found
\`\`\`

### Auto Updates
\`\`\`
$(wc -l "$OUTPUT_DIR/auto_updates.txt" | awk '{print $1}') references found
\`\`\`

### Google Endpoints
\`\`\`
$(wc -l "$OUTPUT_DIR/google_endpoints.txt" | awk '{print $1}') references found
\`\`\`

### Usage Statistics
\`\`\`
$(wc -l "$OUTPUT_DIR/usage_stats.txt" | awk '{print $1}') references found
\`\`\`

## 🎯 Priority Areas for Privacy Enhancement

### High Priority
1. **Telemetry Removal** - $(wc -l "$OUTPUT_DIR/telemetry.txt" | awk '{print $1}') items to address
2. **Google Endpoint Removal** - $(wc -l "$OUTPUT_DIR/google_endpoints.txt" | awk '{print $1}') items to address
3. **Usage Statistics Disable** - $(wc -l "$OUTPUT_DIR/usage_stats.txt" | awk '{print $1}') items to address

### Medium Priority  
1. **Crash Reporting** - $(wc -l "$OUTPUT_DIR/crash_reporting.txt" | awk '{print $1}') items to address
2. **Sync Services** - $(wc -l "$OUTPUT_DIR/sync_services.txt" | awk '{print $1}') items to address

### Lower Priority
1. **Safe Browsing** - $(wc -l "$OUTPUT_DIR/safe_browsing.txt" | awk '{print $1}') items to address
2. **Auto Updates** - $(wc -l "$OUTPUT_DIR/auto_updates.txt" | awk '{print $1}') items to address

## 📋 Next Steps

1. Review each analysis file for specific code locations
2. Create targeted patches for high-priority items
3. Test privacy enhancements incrementally
4. Validate no data is sent to Google services
EOF

echo -e "${GREEN}Summary report generated: $OUTPUT_DIR/SUMMARY.md${NC}"
echo ""
echo -e "${YELLOW}Next: Review the analysis files and start creating privacy patches${NC}"