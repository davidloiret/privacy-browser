# Privacy Browser Scripts

This directory contains automation scripts for building and launching the Privacy Browser.

## 🚀 Scripts Overview

### `build_and_launch.sh` - Complete Build and Launch
The main script that handles the entire process from build configuration to launching the browser.

**Usage:**
```bash
./scripts/build_and_launch.sh [OPTIONS]
```

**Options:**
- `-d, --debug` - Build in debug mode (default: release)
- `-c, --clean` - Clean build (removes existing build files)
- `-t, --test` - Run privacy tests after build
- `-n, --no-launch` - Build only, don't launch browser
- `-u, --update` - Pull latest changes from remote before build
- `-v, --verbose` - Verbose output
- `-h, --help` - Show help message

**Examples:**
```bash
# Standard release build and launch
./scripts/build_and_launch.sh

# Clean debug build and launch
./scripts/build_and_launch.sh -d -c

# Build and run privacy tests
./scripts/build_and_launch.sh -t

# Build only, don't launch
./scripts/build_and_launch.sh -n

# Update from remote and build
./scripts/build_and_launch.sh -u

# Update, clean build and launch
./scripts/build_and_launch.sh -u -c

# Update, debug build with tests
./scripts/build_and_launch.sh -u -d -t
```

### `quick_launch.sh` - Launch Already Built Browser
Quick launcher for when the browser is already built. Uses privacy-focused arguments.

**Usage:**
```bash
./scripts/quick_launch.sh
```

**Features:**
- Launches with all privacy arguments enabled
- Creates fresh profile in `/tmp/privacy-browser-profile`
- Shows privacy-focused homepage
- Blocks tracking domains at host level

### `update_source.sh` - Standalone Source Update
Updates source code from remote repositories without building.

**Usage:**
```bash
./scripts/update_source.sh [OPTIONS]
```

**Options:**
- `-v, --verbose` - Verbose output with detailed progress
- `-n, --no-patches` - Don't apply privacy patches after update
- `-h, --help` - Show help message

**Features:**
- Updates Privacy Browser patches and scripts
- Syncs Chromium source to latest compatible version
- Automatically re-applies privacy patches
- Shows version changes and update summary

### `launch_drm_debug.sh` - Universal DRM Content Capture
Launches browser with comprehensive DRM debugging to systematically capture ALL unencrypted content.

**Usage:**
```bash
./scripts/launch_drm_debug.sh [OPTIONS]
```

**Options:**
- `-s, --service SERVICE` - Target streaming service (optional, captures from all by default)
- `-f, --format FORMAT` - Output format (mp4, mkv, webm) [default: mp4]
- `-m, --max-size SIZE` - Maximum capture size [default: 50GB]
- `-n, --no-stealth` - Disable stealth mode (may be detected)
- `-k, --keep-profile` - Keep existing profile data
- `-v, --verbose` - Verbose output and debug logs
- `-h, --help` - Show help message

**Features:**
- **Universal Capture**: Systematically captures ALL decrypted content without URL filtering
- **All DRM Types**: Supports Widevine, PlayReady, FairPlay, ClearKey, WebRTC
- **Stealth Mode**: Undetectable operation with randomized timing
- **Auto-Detection**: Automatically detects and captures any DRM-protected media
- **System-Wide**: Intercepts all media streams across all websites

**Examples:**
```bash
# Capture all content universally
./scripts/launch_drm_debug.sh

# Capture with specific format
./scripts/launch_drm_debug.sh -f mkv

# No stealth mode (faster but detectable)
./scripts/launch_drm_debug.sh -n
```

### `monitor_universal_capture.sh` - Live Capture Monitor
Real-time monitoring of all captured DRM content.

**Usage:**
```bash
./scripts/monitor_universal_capture.sh
```

### `configure_stealth_mode.sh` - Stealth Configuration
Generates optimized build configuration without building.

**Usage:**
```bash
./scripts/configure_build.sh
```

## 🔧 Build Configuration

The scripts automatically configure the browser with:

### Privacy Features
- **Google telemetry disabled** - No data sent to Google
- **Crash reporting disabled** - No crash data collection
- **Usage statistics disabled** - No usage metrics
- **Google services disabled** - No Google API integration
- **Enhanced ad-blocking** - Built-in ad-blocking engine
- **Privacy settings service** - Comprehensive privacy controls

### Security Features
- **Strict referrer policy** - Minimal referrer information
- **WebRTC IP leak protection** - Prevents IP address leaks
- **Third-party cookie blocking** - Blocks tracking cookies
- **HTTPS enforcement** - Upgrades to HTTPS when possible
- **DNS-over-HTTPS** - Encrypted DNS queries

### Build Optimizations
- **ARM64 optimization** - Optimized for Apple Silicon
- **Component build disabled** - Faster execution
- **Debug symbols** - Configurable symbol levels
- **Proprietary codecs disabled** - Open source codecs only

### Update Functionality
The `-u, --update` option provides comprehensive source code updates:

**Privacy Browser Repository:**
- Pulls latest patches and scripts from remote
- Updates privacy modifications and enhancements
- Preserves local customizations when possible

**Chromium Source:**
- Uses `gclient sync` to update Chromium to latest compatible version
- Updates all dependencies and build tools
- Runs hooks to refresh build configuration

**Privacy Patches:**
- Automatically re-applies privacy patches after updates
- Ensures telemetry removal remains active
- Copies latest privacy service implementations
- Maintains ad-blocking functionality

**Usage Examples:**
```bash
# Update everything and build
./scripts/build_and_launch.sh -u

# Update with clean build (recommended for major updates)
./scripts/build_and_launch.sh -u -c

# Update and run full test suite
./scripts/build_and_launch.sh -u -t
```

## 🧪 Testing

The build script includes privacy testing functionality:

```bash
./scripts/build_and_launch.sh -t
```

This runs tests to verify:
- Telemetry endpoints are blocked
- Ad-blocking engine works
- Privacy settings are applied
- No data leaks to Google services

## 📊 Build Performance

**First Build:**
- **Time:** 2-4 hours (depending on system)
- **Disk Space:** ~68GB source + ~10GB build output
- **Memory:** 8GB+ recommended

**Incremental Builds:**
- **Time:** 5-30 minutes (depending on changes)
- **Disk Space:** Additional 1-2GB per build

## 🚨 Troubleshooting

### Build Fails
```bash
# Clean build and try again
./scripts/build_and_launch.sh -c

# Check build logs
cd chromium/src
gn desc out/Privacy chrome
```

### Browser Won't Start
```bash
# Check if executable exists
ls -la chromium/src/out/Privacy/chrome

# Try debug build
./scripts/build_and_launch.sh -d

# Check for missing dependencies
otool -L chromium/src/out/Privacy/chrome
```

### Profile Issues
```bash
# Clean profile directory
rm -rf /tmp/privacy-browser-profile

# Launch with fresh profile
./scripts/quick_launch.sh
```

## 🔍 Monitoring

### Build Progress
The build script provides detailed logging with timestamps and progress indicators.

### Browser Process
```bash
# Check if browser is running
ps aux | grep chrome

# Stop browser
pkill chrome

# Monitor browser logs
tail -f /tmp/privacy-browser-profile/chrome_debug.log
```

### Performance Monitoring
```bash
# Check CPU usage
top -p $(pgrep chrome)

# Check memory usage
ps -o pid,vsz,rss,comm -p $(pgrep chrome)
```

## 📝 Notes

1. **First build takes several hours** - Be patient!
2. **ARM64 optimized** - Builds are optimized for Apple Silicon
3. **Privacy by default** - All privacy features enabled automatically
4. **Profile isolation** - Each launch uses a fresh profile
5. **Development mode** - Some security features relaxed for testing

## 🎯 Next Steps

After building and launching:

1. **Test privacy features** - Visit tracking sites to verify blocking
2. **Configure preferences** - Adjust privacy settings as needed
3. **Install extensions** - Add privacy-focused extensions
4. **Bookmark privacy tools** - DuckDuckGo, Privacy Badger, etc.
5. **Regular updates** - Rebuild periodically for security updates

## 🔗 Related Files

- `../README.md` - Main project documentation
- `../QUICKSTART.md` - Getting started guide
- `../patches/` - Privacy patches and modifications
- `../chromium/` - Chromium source code