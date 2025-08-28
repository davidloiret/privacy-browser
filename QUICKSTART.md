# Privacy Browser - Quick Start Guide

Get your privacy-focused Chromium fork up and running quickly.

## 🚀 Quick Setup (macOS)

### Prerequisites
Ensure you have at least **100GB free disk space** and **16GB RAM**.

```bash
# Install Xcode command line tools
xcode-select --install

# Verify Python 3 is installed
python3 --version  # Should be 3.6+
```

### 1-Minute Setup

```bash
# Clone and setup
git clone [your-repo] privacy-browser
cd privacy-browser

# The Chromium source is already downloading in the background!
# While it downloads (takes 1-2 hours), you can explore the project structure
```

## 📁 Project Structure

```
privacy-browser/
├── README.md              # Project overview
├── chromium/              # Chromium source (downloading...)
│   └── src/              # Main Chromium code  
├── patches/               # Privacy & ad-blocking patches
│   ├── PATCH_SPECIFICATIONS.md
│   ├── ad_block_service.h
│   └── ad_block_service.cc
├── filters/               # Ad-blocking filter lists
│   └── README.md
├── scripts/               # Build & utility scripts
│   ├── configure_build.sh
│   └── analyze_telemetry.sh
└── docs/                 # Documentation
```

## 🛠️ Build Process

### Automated Build & Launch (Recommended)
```bash
# Complete build and launch in one command
./scripts/build_and_launch.sh

# Options available:
./scripts/build_and_launch.sh -h  # Show help
./scripts/build_and_launch.sh -d  # Debug build
./scripts/build_and_launch.sh -c  # Clean build
./scripts/build_and_launch.sh -t  # Run privacy tests
```

### Quick Launch (After Built)
```bash
# Launch already-built browser with privacy settings
./scripts/quick_launch.sh
```

### Manual Build Process
If you prefer manual control:

#### Step 1: Wait for Download
The Chromium source is currently downloading (~55GB). Progress can be checked:

```bash
# Check download progress
cd chromium && du -sh .
```

#### Step 2: Configure Build (After Download Completes)
```bash
# Configure privacy-focused build
./scripts/configure_build.sh
```

#### Step 3: Build Privacy Browser
```bash
cd chromium/src
autoninja -C out/Privacy chrome
```

**Expected build time:** 2-4 hours for first build

## 🔍 Privacy Analysis

Once the source is downloaded, analyze telemetry:

```bash
# Analyze privacy violations in Chromium
./scripts/analyze_telemetry.sh
```

This will create detailed reports in the `analysis/` directory showing:
- Google API usage locations
- Telemetry collection points  
- Tracking mechanisms
- Privacy violations to fix

## ⚡ Development Workflow

### 1. Identify Privacy Issues
```bash
# Run telemetry analysis
./scripts/analyze_telemetry.sh

# Review generated reports
ls analysis/
cat analysis/SUMMARY.md
```

### 2. Create Privacy Patches
```bash
# Edit source files to remove tracking
# Apply patches from patches/ directory
# Test changes incrementally
```

### 3. Test Privacy Enhancements
```bash
# Build with privacy patches (automated)
./scripts/build_and_launch.sh -t

# Or manual build and test
cd chromium/src
gn gen out/Privacy
autoninja -C out/Privacy chrome

# Launch with privacy settings
./scripts/quick_launch.sh
```

### 4. Verify No Data Leaks
```bash
# Monitor network traffic to ensure no Google connections
# Use tools like Charles Proxy or Wireshark
# Verify all telemetry is disabled
```

## 🎯 Privacy Features Status

### ✅ Completed Setup
- [x] Development environment ready
- [x] Build system configured  
- [x] Analysis tools prepared
- [x] Ad-blocking engine designed

### 🔄 In Progress  
- [ ] Chromium source download (24% complete)
- [ ] Initial privacy analysis
- [ ] Telemetry removal patches

### 📋 Next Steps
- [ ] Google services removal
- [ ] Ad-blocking integration
- [ ] Privacy settings UI
- [ ] Testing and validation

## 🚨 Current Status

**Chromium Download:** In progress (~24% complete)
**Estimated Time Remaining:** 1-2 hours
**Next Action:** Wait for download, then run privacy analysis

## 💡 Quick Tips

### While Waiting for Download
- Review the patch specifications in `patches/PATCH_SPECIFICATIONS.md`
- Study the ad-blocking architecture in `filters/README.md`
- Explore privacy enhancement plans

### After Download Completes
- Run `./scripts/build_and_launch.sh` for automated build and launch
- Or run `./scripts/analyze_telemetry.sh` for manual analysis first
- Use `./scripts/quick_launch.sh` for subsequent launches
- Start with high-priority privacy fixes first
- Test each change incrementally

### Build Optimization
- Use `ccache` for faster rebuilds
- Build only `chrome` target, not full Chromium
- Use `is_component_build=true` for development

## 🔧 Troubleshooting

### Common Issues

**Build Errors:**
```bash
# Clean and retry
gn clean out/Privacy
gn gen out/Privacy
```

**Disk Space:**
```bash
# Check space usage
df -h
du -sh chromium/
```

**Memory Issues:**
```bash
# Limit parallel builds
autoninja -j 4 -C out/Privacy chrome
```

## 📞 Support

- Check `docs/` for detailed guides
- Review existing issues and solutions
- Privacy-focused development guidelines

---

**Next:** Once Chromium download completes, run `./scripts/build_and_launch.sh` to build and launch your privacy browser! 🚀

Or run `./scripts/analyze_telemetry.sh` first if you want to see the privacy analysis! 🔍