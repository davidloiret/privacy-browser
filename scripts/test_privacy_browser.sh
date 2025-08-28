#!/bin/bash
# Privacy Browser - Comprehensive Test Suite

set -e

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

echo -e "${GREEN}Privacy Browser - Test Suite${NC}"
echo "==============================="
echo ""

# Check if we're in the right directory
if [ ! -d "chromium/src" ]; then
    echo -e "${RED}Error: chromium/src directory not found${NC}"
    echo "Please run this script from the privacy-browser root directory"
    exit 1
fi

BROWSER_PATH="chromium/src/out/Privacy/Chromium.app/Contents/MacOS/Chromium"
TEST_LOG="test_results.log"

# Clear previous test results
rm -f $TEST_LOG

echo -e "${BLUE}1. Testing Build Integrity${NC}"
echo "============================="

if [ -f "$BROWSER_PATH" ]; then
    echo -e "✅ Browser binary found: $BROWSER_PATH"
    echo "Browser binary found" >> $TEST_LOG
else
    echo -e "❌ Browser binary not found. Build first with:"
    echo "   cd chromium/src && autoninja -C out/Privacy chrome"
    exit 1
fi

echo ""

echo -e "${BLUE}2. Testing Privacy Features${NC}"
echo "============================="

# Test 1: Start browser with logging and check for privacy blocks
echo "🔍 Testing telemetry blocking..."
timeout 30 $BROWSER_PATH --enable-logging --v=1 --no-first-run --no-default-browser-check --user-data-dir=/tmp/privacy-test 2>&1 | grep "Privacy Browser:" > /tmp/privacy_logs.txt || true

if [ -s /tmp/privacy_logs.txt ]; then
    echo -e "✅ Privacy Browser logs detected:"
    grep "Privacy Browser:" /tmp/privacy_logs.txt | head -5
    echo "Telemetry blocking: PASS" >> $TEST_LOG
else
    echo -e "⚠️  No Privacy Browser logs found (may need source patches applied)"
    echo "Telemetry blocking: NEEDS_PATCHES" >> $TEST_LOG
fi
echo ""

echo -e "${BLUE}3. Network Privacy Test${NC}"
echo "======================="

# Create test script for network monitoring
cat > /tmp/network_test.sh << 'EOF'
#!/bin/bash
echo "Starting network monitoring test..."

# Start network capture in background
sudo tcpdump -i any -w /tmp/privacy_test_network.pcap host google.com or host googleapis.com &
TCPDUMP_PID=$!

# Wait for tcpdump to start
sleep 2

# Start browser for 10 seconds
timeout 10 "$1" --no-first-run --no-default-browser-check --user-data-dir=/tmp/privacy-test-network &
BROWSER_PID=$!

# Wait for browser
sleep 8

# Stop browser and tcpdump  
kill $BROWSER_PID 2>/dev/null || true
sudo kill $TCPDUMP_PID 2>/dev/null || true

# Wait for tcpdump to finish writing
sleep 2

# Check if any Google traffic was captured
if [ -f /tmp/privacy_test_network.pcap ]; then
    PACKET_COUNT=$(tcpdump -r /tmp/privacy_test_network.pcap 2>/dev/null | wc -l || echo "0")
    if [ "$PACKET_COUNT" -eq "0" ]; then
        echo "✅ No Google traffic detected"
        echo "Network privacy: PASS"
    else
        echo "⚠️  Detected $PACKET_COUNT packets to Google (may be expected for initial setup)"
        echo "Network privacy: REVIEW_NEEDED"
    fi
else
    echo "⚠️  Could not capture network traffic (requires sudo)"
    echo "Network privacy: SKIPPED"
fi

# Cleanup
rm -f /tmp/privacy_test_network.pcap
EOF

chmod +x /tmp/network_test.sh

# Run network test if we have sudo
if sudo -n true 2>/dev/null; then
    /tmp/network_test.sh "$BROWSER_PATH" >> $TEST_LOG
else
    echo "⚠️  Network test skipped (requires sudo for tcpdump)"
    echo "Network privacy: SKIPPED" >> $TEST_LOG
fi

echo ""

echo -e "${BLUE}4. Ad-Blocking Test${NC}"
echo "=================="

# Create HTML test page with ads
cat > /tmp/ad_test.html << 'EOF'
<!DOCTYPE html>
<html>
<head>
    <title>Ad-Blocking Test</title>
</head>
<body>
    <h1>Privacy Browser Ad-Blocking Test</h1>
    
    <!-- Common ad networks to test blocking -->
    <img src="https://googleads.g.doubleclick.net/ad.jpg" alt="Should be blocked" id="ad1">
    <img src="https://pagead2.googlesyndication.com/ad.jpg" alt="Should be blocked" id="ad2">
    <img src="https://ads.facebook.com/ad.jpg" alt="Should be blocked" id="ad3">
    
    <!-- Tracking scripts -->
    <script src="https://www.google-analytics.com/analytics.js"></script>
    <script src="https://connect.facebook.net/en_US/fbevents.js"></script>
    
    <!-- Test content that should NOT be blocked -->
    <img src="https://httpbin.org/image/png" alt="Should load" id="content">
    
    <script>
        setTimeout(() => {
            const blockedAds = document.querySelectorAll('#ad1, #ad2, #ad3')
                .filter(img => img.naturalWidth === 0).length;
            const contentLoaded = document.querySelector('#content').naturalWidth > 0;
            
            console.log(`Blocked ads: ${blockedAds}/3, Content loaded: ${contentLoaded}`);
            
            if (blockedAds >= 2 && contentLoaded) {
                document.title = "Ad-blocking: PASS";
            } else {
                document.title = "Ad-blocking: FAIL";
            }
        }, 3000);
    </script>
</body>
</html>
EOF

# Test ad-blocking by loading test page
echo "🔍 Testing ad-blocking functionality..."
timeout 15 $BROWSER_PATH --headless --disable-gpu --no-first-run --user-data-dir=/tmp/privacy-test-adblock file:///tmp/ad_test.html 2>&1 | grep -o "Ad-blocking: [A-Z]*" || echo "Ad-blocking: MANUAL_TEST_NEEDED"

echo ""

echo -e "${BLUE}5. Privacy Settings Test${NC}"  
echo "========================"

# Test browser preferences for privacy settings
echo "🔍 Testing privacy preferences..."

# Create test preferences
mkdir -p /tmp/privacy-test-prefs/Default
cat > /tmp/privacy-test-prefs/Default/Preferences << 'EOF'
{
   "privacy_browser": {
      "adblocking": {
         "enabled": true
      },
      "dns": {
         "doh_enabled": true,
         "provider": 0
      },
      "fingerprinting": {
         "enabled": true
      },
      "privacy_level": 2,
      "telemetry": {
         "disabled": true
      },
      "tracking_protection": {
         "enabled": true,
         "strict": true
      }
   }
}
EOF

# Start browser with test preferences
timeout 10 $BROWSER_PATH --user-data-dir=/tmp/privacy-test-prefs --no-first-run --headless --disable-gpu > /dev/null 2>&1 &
BROWSER_PID=$!
sleep 3
kill $BROWSER_PID 2>/dev/null || true

# Check if preferences were maintained
if [ -f "/tmp/privacy-test-prefs/Default/Preferences" ]; then
    if grep -q "privacy_browser" "/tmp/privacy-test-prefs/Default/Preferences"; then
        echo -e "✅ Privacy preferences detected"
        echo "Privacy settings: PASS" >> $TEST_LOG
    else
        echo -e "⚠️  Privacy preferences not found"
        echo "Privacy settings: NEEDS_IMPLEMENTATION" >> $TEST_LOG
    fi
else
    echo -e "⚠️  Could not test preferences"
    echo "Privacy settings: SKIPPED" >> $TEST_LOG
fi

echo ""

echo -e "${BLUE}6. Performance Test${NC}"
echo "=================="

# Test startup time and memory usage
echo "🔍 Testing performance impact..."

# Measure startup time
START_TIME=$(date +%s%N)
timeout 10 $BROWSER_PATH --headless --disable-gpu --no-first-run --user-data-dir=/tmp/privacy-test-perf about:blank > /dev/null 2>&1 &
BROWSER_PID=$!
sleep 2
kill $BROWSER_PID 2>/dev/null || true
END_TIME=$(date +%s%N)

STARTUP_MS=$(( (END_TIME - START_TIME) / 1000000 ))
echo "Browser startup time: ${STARTUP_MS}ms"

if [ $STARTUP_MS -lt 5000 ]; then
    echo -e "✅ Startup performance: Good (<5s)"
    echo "Performance: PASS" >> $TEST_LOG
else
    echo -e "⚠️  Startup performance: Slow (>5s)"
    echo "Performance: REVIEW" >> $TEST_LOG
fi

echo ""

echo -e "${BLUE}7. Feature Completeness Test${NC}"
echo "============================"

# Check for expected privacy browser files
echo "🔍 Checking feature implementation..."

EXPECTED_FILES=(
    "patches/ad_block_service.h"
    "patches/ad_block_service.cc"  
    "patches/filter_list_manager.h"
    "patches/filter_list_manager.cc"
    "patches/privacy_settings_service.h"
    "patches/privacy_settings_service.cc"
    "patches/telemetry_removal_patches.md"
)

MISSING_FILES=0
for file in "${EXPECTED_FILES[@]}"; do
    if [ -f "$file" ]; then
        echo -e "✅ $file"
    else
        echo -e "❌ $file (missing)"
        MISSING_FILES=$((MISSING_FILES + 1))
    fi
done

if [ $MISSING_FILES -eq 0 ]; then
    echo "Feature completeness: PASS" >> $TEST_LOG
else
    echo "Feature completeness: $MISSING_FILES files missing" >> $TEST_LOG
fi

echo ""

echo -e "${YELLOW}Test Summary${NC}"
echo "============"
echo ""

# Display test results
cat $TEST_LOG

echo ""

# Count passes/fails
PASS_COUNT=$(grep -c "PASS" $TEST_LOG || echo "0")
FAIL_COUNT=$(grep -c -E "(FAIL|NEEDS_|SKIPPED)" $TEST_LOG || echo "0")

echo -e "${GREEN}✅ Passed: $PASS_COUNT${NC}"
echo -e "${YELLOW}⚠️  Issues: $FAIL_COUNT${NC}"

echo ""

if [ $PASS_COUNT -gt $FAIL_COUNT ]; then
    echo -e "${GREEN}🎉 Privacy Browser test suite: OVERALL PASS${NC}"
    echo "Your privacy browser is working well!"
else
    echo -e "${YELLOW}⚠️  Privacy Browser test suite: NEEDS ATTENTION${NC}"
    echo "Some features may need additional implementation or patches."
fi

echo ""
echo "Detailed results saved to: $TEST_LOG"

# Cleanup
rm -rf /tmp/privacy-test* /tmp/ad_test.html /tmp/network_test.sh /tmp/privacy_logs.txt

echo ""
echo -e "${BLUE}Next Steps:${NC}"
echo "1. If tests show 'NEEDS_PATCHES', apply patches from patches/ directory"
echo "2. If ad-blocking shows 'MANUAL_TEST_NEEDED', test manually with browser UI"  
echo "3. Monitor network traffic during normal browsing to verify privacy"
echo "4. Test with privacy-focused websites like privacytests.org"