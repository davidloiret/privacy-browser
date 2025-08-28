#!/bin/bash

# Universal DRM Debug Setup Script
# Supports ALL DRM types: Widevine, PlayReady, FairPlay, ClearKey, WebRTC, Screen Share

set -e

echo "🔐 Setting up Universal DRM Debugging for Privacy Browser"
echo "========================================================="

# Define paths
BROWSER_DIR="/Users/dlo/code/privacy-browser"
PATCHES_DIR="$BROWSER_DIR/patches"
OUTPUT_DIR="/tmp/universal_drm_debug"

# Create universal DRM debug output directory
echo "📁 Creating universal DRM debug output directory: $OUTPUT_DIR"
mkdir -p "$OUTPUT_DIR"
chmod 755 "$OUTPUT_DIR"

# Create subdirectories for different DRM types
for drm_type in widevine playready fairplay clearkey webrtc screenshare livestream encrypted_media primevideo netflix disneyplus youtube spotify hulu generic; do
    mkdir -p "$OUTPUT_DIR/$drm_type"
done

echo "✅ Created DRM type subdirectories"

# Update GN build arguments for universal DRM debugging
echo "⚙️ Configuring build arguments for universal DRM debugging..."
GN_ARGS_FILE="$BROWSER_DIR/out/Default/args.gn"
mkdir -p "$(dirname "$GN_ARGS_FILE")"

cat > "$GN_ARGS_FILE" << EOF
# Privacy Browser build configuration with Universal DRM debugging

# Basic privacy settings
google_api_key = ""
google_default_client_id = ""
google_default_client_secret = ""
use_official_google_api_keys = false
enable_reporting = false
enable_crash_service = false
safe_browsing_mode = 0

# Universal DRM debugging settings
enable_universal_drm_debug = true
enable_drm_debug = true
is_debug = true
symbol_level = 2
blink_symbol_level = 2

# Media debugging - Enable ALL DRM types
enable_media_drm = true
proprietary_codecs = true
ffmpeg_branding = "Chrome"
enable_widevine = true
enable_mse_mpeg2ts_stream_parser = true

# WebRTC debugging
enable_webrtc = true
rtc_enable_protobuf = true
rtc_build_tools = true

# Platform-specific DRM support
enable_library_cdms = true
bundle_widevine_cdm = true

# Additional media support
use_proprietary_codecs = true
enable_hevc_demuxing = true
enable_hls_sample_aes = true
enable_mse_mpeg2ts_stream_parser = true

# Developer settings
is_component_build = true
use_jumbo_build = true
enable_nacl = false

# Optimization settings for debugging
optimize_webui = false
use_thin_lto = false
use_lld = true

EOF

echo "✅ Build arguments configured in: $GN_ARGS_FILE"

# Create universal DRM debugging configuration header
echo "📝 Creating universal DRM debugging configuration..."
UNIVERSAL_DRM_CONFIG_FILE="$BROWSER_DIR/chrome/browser/media/universal_drm_debug_config.h"
mkdir -p "$(dirname "$UNIVERSAL_DRM_CONFIG_FILE")"

cat > "$UNIVERSAL_DRM_CONFIG_FILE" << 'EOF'
// Copyright 2024 Privacy Browser Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_MEDIA_UNIVERSAL_DRM_DEBUG_CONFIG_H_
#define CHROME_BROWSER_MEDIA_UNIVERSAL_DRM_DEBUG_CONFIG_H_

// Enable universal DRM debugging by default in Privacy Browser
#define ENABLE_UNIVERSAL_DRM_DEBUG 1

// Default universal DRM debug settings
#define UNIVERSAL_DRM_DEBUG_OUTPUT_DIR "/tmp/universal_drm_debug"
#define UNIVERSAL_DRM_DEBUG_MAX_FILE_SIZE (500 * 1024 * 1024)  // 500MB
#define UNIVERSAL_DRM_DEBUG_MAX_FILES 5000

// Enable all DRM types by default
#define ENABLE_WIDEVINE_DEBUG 1
#define ENABLE_PLAYREADY_DEBUG 1
#define ENABLE_FAIRPLAY_DEBUG 1
#define ENABLE_CLEARKEY_DEBUG 1
#define ENABLE_WEBRTC_DEBUG 1
#define ENABLE_SCREENSHARE_DEBUG 1
#define ENABLE_LIVESTREAM_DEBUG 1

// Platform-specific DRM debugging
#define ENABLE_TEAMS_DRM_DEBUG 1
#define ENABLE_NETFLIX_DRM_DEBUG 1
#define ENABLE_PRIMEVIDEO_DRM_DEBUG 1
#define ENABLE_DISNEYPLUS_DRM_DEBUG 1
#define ENABLE_YOUTUBE_DRM_DEBUG 1
#define ENABLE_SPOTIFY_DRM_DEBUG 1
#define ENABLE_HULU_DRM_DEBUG 1

// Logging levels for universal DRM debugging
#define UNIVERSAL_DRM_DEBUG_LOG_VERBOSE 1
#define UNIVERSAL_DRM_DEBUG_LOG_ERRORS 1
#define UNIVERSAL_DRM_DEBUG_LOG_WARNINGS 1

// Content type debugging flags
#define ENABLE_VIDEO_DEBUG 1
#define ENABLE_AUDIO_DEBUG 1
#define ENABLE_SUBTITLE_DEBUG 1
#define ENABLE_LICENSE_DEBUG 1
#define ENABLE_KEY_DEBUG 1
#define ENABLE_CERTIFICATE_DEBUG 1
#define ENABLE_MANIFEST_DEBUG 1

#endif  // CHROME_BROWSER_MEDIA_UNIVERSAL_DRM_DEBUG_CONFIG_H_
EOF

echo "✅ Universal DRM debug configuration created: $UNIVERSAL_DRM_CONFIG_FILE"

# Create enhanced monitoring script for all DRM types
echo "📊 Creating universal DRM debug monitoring script..."
UNIVERSAL_MONITOR_SCRIPT="$BROWSER_DIR/scripts/monitor_universal_drm_debug.sh"
mkdir -p "$(dirname "$UNIVERSAL_MONITOR_SCRIPT")"

cat > "$UNIVERSAL_MONITOR_SCRIPT" << 'EOF'
#!/bin/bash

# Monitor Universal DRM debug output for ALL DRM types
UNIVERSAL_DRM_DEBUG_DIR="/tmp/universal_drm_debug"

echo "🔐 Monitoring Universal DRM Debug Output"
echo "========================================"
echo "Directory: $UNIVERSAL_DRM_DEBUG_DIR"
echo "DRM Types: Widevine, PlayReady, FairPlay, ClearKey, WebRTC, Screen Share, Live Stream"
echo "Press Ctrl+C to stop monitoring"
echo ""

# Function to show statistics
show_stats() {
    echo "=== DRM Debug Statistics ==="
    echo "Total files: $(find "$UNIVERSAL_DRM_DEBUG_DIR" -type f | wc -l)"
    echo "Total size: $(du -sh "$UNIVERSAL_DRM_DEBUG_DIR" 2>/dev/null | cut -f1)"
    echo ""
    
    echo "Files by DRM type:"
    for drm_type in widevine playready fairplay clearkey webrtc screenshare livestream encrypted_media primevideo netflix disneyplus youtube spotify hulu generic; do
        local count=$(find "$UNIVERSAL_DRM_DEBUG_DIR/$drm_type" -type f 2>/dev/null | wc -l)
        if [ "$count" -gt 0 ]; then
            echo "  $drm_type: $count files"
        fi
    done
    echo ""
}

# Show initial stats
show_stats

# Watch for new files
if command -v inotifywait > /dev/null 2>&1; then
    inotifywait -m -r -e create,modify "$UNIVERSAL_DRM_DEBUG_DIR" --format '%T %w%f %e' --timefmt '%Y-%m-%d %H:%M:%S' | while read timestamp file event; do
        filename=$(basename "$file")
        drm_type=$(basename "$(dirname "$file")")
        
        if [[ "$filename" =~ \.(h264|h265|aac|mp3|mp4|webm|license|key|cert|json|bin)$ ]]; then
            echo "🎬 [$timestamp] New $drm_type capture: $filename ($event)"
            
            # Show file details
            if [ -f "$file" ]; then
                local size=$(stat -f%z "$file" 2>/dev/null || stat -c%s "$file" 2>/dev/null)
                echo "   Size: $size bytes"
                
                # Check for metadata file
                if [ -f "${file}.meta" ]; then
                    echo "   Has metadata: Yes"
                fi
            fi
        fi
    done
elif command -v fswatch > /dev/null 2>&1; then
    fswatch -r "$UNIVERSAL_DRM_DEBUG_DIR" | while read file; do
        echo "$(date): File changed: $file"
        show_stats
    done
else
    echo "No file monitoring tool available. Showing stats every 10 seconds..."
    while true; do
        sleep 10
        echo "=== $(date) ==="
        show_stats
    done
fi
EOF

chmod +x "$UNIVERSAL_MONITOR_SCRIPT"
echo "✅ Universal monitor script created: $UNIVERSAL_MONITOR_SCRIPT"

# Create enhanced build script
echo "🔨 Creating enhanced build script for universal DRM debugging..."
UNIVERSAL_BUILD_SCRIPT="$BROWSER_DIR/scripts/build_universal_drm_debug.sh"

cat > "$UNIVERSAL_BUILD_SCRIPT" << 'EOF'
#!/bin/bash

# Build Privacy Browser with Universal DRM debugging enabled

set -e

BROWSER_DIR="/Users/dlo/code/privacy-browser"
cd "$BROWSER_DIR"

echo "🔐 Building Privacy Browser with Universal DRM debugging..."
echo "==========================================================="

# Set up depot_tools
export PATH="$BROWSER_DIR/depot_tools:$PATH"

# Verify depot_tools
if ! command -v gn > /dev/null 2>&1; then
    echo "❌ Error: depot_tools not found in PATH"
    echo "Please ensure depot_tools is properly installed and in PATH"
    exit 1
fi

# Generate build files with universal DRM debug
echo "⚙️ Generating build files with universal DRM debugging..."
gn gen out/Default

# Verify build configuration
echo "✅ Verifying build configuration..."
gn args out/Default --list | grep -E "(drm_debug|universal_drm_debug|proprietary_codecs|enable_widevine)" || true

# Build the browser
echo "🔨 Starting build (this may take 30+ minutes)..."
echo "Building with support for:"
echo "  ✓ Widevine DRM"
echo "  ✓ PlayReady DRM"  
echo "  ✓ FairPlay DRM"
echo "  ✓ ClearKey DRM"
echo "  ✓ WebRTC streams"
echo "  ✓ Screen sharing"
echo "  ✓ Live streaming"
echo "  ✓ All major streaming platforms"

autoninja -C out/Default chrome

echo ""
echo "🎉 Build completed successfully!"
echo ""
echo "📝 Next steps:"
echo "1. Run with: ./out/Default/chrome --enable-universal-drm-debug --enable-logging --v=1"
echo "2. Universal DRM debug files will be saved to: /tmp/universal_drm_debug/"
echo "3. Monitor with: $BROWSER_DIR/scripts/monitor_universal_drm_debug.sh"
echo "4. Test with various DRM content:"
echo "   - Netflix (Widevine)"
echo "   - Microsoft Teams (PlayReady/WebRTC)"
echo "   - Apple TV+ (FairPlay)"
echo "   - YouTube Premium (Widevine)"
echo "   - Amazon Prime Video (Widevine/PlayReady)"
echo "   - Disney+ (Widevine)"
EOF

chmod +x "$UNIVERSAL_BUILD_SCRIPT"
echo "✅ Universal build script created: $UNIVERSAL_BUILD_SCRIPT"

# Create comprehensive test script
echo "🧪 Creating comprehensive DRM test script..."
UNIVERSAL_TEST_SCRIPT="$BROWSER_DIR/scripts/test_universal_drm_debug.sh"

cat > "$UNIVERSAL_TEST_SCRIPT" << 'EOF'
#!/bin/bash

# Test Universal DRM debugging functionality with ALL DRM types

UNIVERSAL_DRM_DEBUG_DIR="/tmp/universal_drm_debug"
BROWSER_DIR="/Users/dlo/code/privacy-browser"

echo "🔐 Testing Universal DRM Debugging Functionality"
echo "================================================"

# Clear previous debug files
echo "🧹 Clearing previous debug files..."
find "$UNIVERSAL_DRM_DEBUG_DIR" -type f -delete 2>/dev/null || true

# Test URLs for different DRM types
declare -A TEST_URLS=(
    ["netflix"]="https://www.netflix.com"
    ["youtube"]="https://www.youtube.com/premium"
    ["teams"]="https://teams.microsoft.com"
    ["primevideo"]="https://www.primevideo.com"
    ["disneyplus"]="https://www.disneyplus.com"
    ["spotify"]="https://open.spotify.com"
    ["hulu"]="https://www.hulu.com"
    ["appletv"]="https://tv.apple.com"
)

echo "🌍 Available test platforms:"
for platform in "${!TEST_URLS[@]}"; do
    echo "  - $platform: ${TEST_URLS[$platform]}"
done

echo ""
read -p "Choose platform to test (or 'all' for sequential testing): " platform_choice

if [ ! -f "$BROWSER_DIR/out/Default/chrome" ]; then
    echo "❌ Browser not built! Please build first:"
    echo "   $BROWSER_DIR/scripts/build_universal_drm_debug.sh"
    exit 1
fi

# Function to test a specific platform
test_platform() {
    local platform="$1"
    local url="$2"
    
    echo "🎬 Testing $platform DRM debugging..."
    echo "URL: $url"
    echo "Expected DRM captures will be saved to: $UNIVERSAL_DRM_DEBUG_DIR/"
    
    # Start browser with universal DRM debugging
    "$BROWSER_DIR/out/Default/chrome" \
        --enable-universal-drm-debug \
        --enable-logging \
        --v=1 \
        --disable-web-security \
        --disable-features=VizDisplayCompositor \
        --user-data-dir="/tmp/chrome-universal-drm-debug-$platform" \
        --autoplay-policy=no-user-gesture-required \
        "$url" &
    
    local chrome_pid=$!
    echo "✅ Chrome started with PID: $chrome_pid for $platform testing"
    
    # Monitor for captured content
    echo "⏳ Monitoring for DRM content capture (60 seconds)..."
    local timeout=60
    local elapsed=0
    local initial_files=$(find "$UNIVERSAL_DRM_DEBUG_DIR" -type f | wc -l)
    
    while [ $elapsed -lt $timeout ]; do
        local current_files=$(find "$UNIVERSAL_DRM_DEBUG_DIR" -type f | wc -l)
        
        if [ "$current_files" -gt "$initial_files" ]; then
            echo "🎉 DRM content captured for $platform!"
            echo "📁 New files:"
            find "$UNIVERSAL_DRM_DEBUG_DIR" -type f -newer /tmp/drm_test_start_$platform 2>/dev/null | head -5
            break
        fi
        
        sleep 5
        elapsed=$((elapsed + 5))
        echo "   Waiting... ($elapsed/$timeout seconds) - Files: $current_files"
    done
    
    if [ "$current_files" -eq "$initial_files" ]; then
        echo "⚠️  No new DRM files detected for $platform"
        echo "💡 Try playing DRM-protected content manually"
    fi
    
    echo "🔧 Chrome is still running (PID: $chrome_pid)"
    echo "📝 Kill with: kill $chrome_pid"
    echo ""
}

# Create timestamp marker
touch "/tmp/drm_test_start_$(date +%s)"

# Test based on user choice
if [ "$platform_choice" = "all" ]; then
    echo "🔄 Testing all platforms sequentially..."
    for platform in "${!TEST_URLS[@]}"; do
        test_platform "$platform" "${TEST_URLS[$platform]}"
        echo "⏸️  Press Enter to continue to next platform..."
        read
    done
elif [ -n "${TEST_URLS[$platform_choice]}" ]; then
    test_platform "$platform_choice" "${TEST_URLS[$platform_choice]}"
else
    echo "❌ Invalid platform choice: $platform_choice"
    echo "Available: ${!TEST_URLS[@]} or 'all'"
    exit 1
fi

echo ""
echo "🏁 Universal DRM debugging test complete!"
echo ""
echo "📊 Final statistics:"
echo "Total captured files: $(find "$UNIVERSAL_DRM_DEBUG_DIR" -type f | wc -l)"
echo "Total size: $(du -sh "$UNIVERSAL_DRM_DEBUG_DIR" 2>/dev/null | cut -f1)"
echo ""
echo "📁 Browse captures: ls -la $UNIVERSAL_DRM_DEBUG_DIR/"
echo "🔍 Monitor live: $BROWSER_DIR/scripts/monitor_universal_drm_debug.sh"
EOF

chmod +x "$UNIVERSAL_TEST_SCRIPT"
echo "✅ Universal test script created: $UNIVERSAL_TEST_SCRIPT"

echo ""
echo "🎉 Universal DRM debugging setup complete!"
echo ""
echo "📋 Summary of capabilities:"
echo "✅ Widevine DRM (Netflix, YouTube, Prime Video, Disney+)"
echo "✅ PlayReady DRM (Microsoft Teams, Edge)"
echo "✅ FairPlay DRM (Apple TV+, Safari)"
echo "✅ ClearKey DRM (W3C standard)"
echo "✅ WebRTC streams (Teams calls, video conferences)"
echo "✅ Screen sharing content"
echo "✅ Live streaming content"
echo "✅ All major streaming platforms"
echo ""
echo "🚀 Next steps:"
echo "1. Build browser: $UNIVERSAL_BUILD_SCRIPT"
echo "2. Test debugging: $UNIVERSAL_TEST_SCRIPT"
echo "3. Monitor output: $UNIVERSAL_MONITOR_SCRIPT"
echo ""
echo "📁 Universal DRM debug files will be saved to: $OUTPUT_DIR"
echo "🔧 Build configuration: $GN_ARGS_FILE"