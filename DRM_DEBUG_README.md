# DRM Debugging Guide for Privacy Browser

This guide explains how to set up and use DRM debugging functionality in Privacy Browser to intercept and save unencrypted content to disk for analysis.

## 🎯 Purpose

The DRM debugging functionality allows you to:
- Intercept unencrypted content after DRM decryption
- Save video/audio streams to disk for analysis
- Debug DRM issues and content protection problems
- Analyze media pipeline behavior

## 📁 Files Created

### Core DRM Debug Service
- `patches/drm_debug_service.h` - Header file for DRM debugging service
- `patches/drm_debug_service.cc` - Implementation of DRM debugging service

### Patches
- `patches/decoder_buffer_drm_debug.patch` - Media pipeline interception
- `patches/widevine_cdm_debug.patch` - CDM-level content interception

### Scripts
- `scripts/setup_drm_debug.sh` - Setup and configuration script
- `scripts/monitor_drm_debug.sh` - Monitor DRM debug output
- `scripts/build_with_drm_debug.sh` - Build with DRM debugging enabled
- `scripts/test_drm_debug.sh` - Test DRM debugging functionality

## 🚀 Quick Start

### 1. Run Setup Script
```bash
cd /Users/dlo/code/privacy-browser
./scripts/setup_drm_debug.sh
```

This will:
- Create output directory `/tmp/drm_debug`
- Configure build arguments
- Create monitoring and test scripts
- Set up DRM debug configuration

### 2. Apply Patches
Apply the patches to your Chromium source code:

```bash
# Apply media pipeline patch
patch -p1 < patches/decoder_buffer_drm_debug.patch

# Apply CDM patch  
patch -p1 < patches/widevine_cdm_debug.patch
```

### 3. Build Browser
```bash
./scripts/build_with_drm_debug.sh
```

### 4. Test DRM Debugging
```bash
./scripts/test_drm_debug.sh
```

## 📊 How It Works

### 1. Content Interception Points

**Media Pipeline (decoder_buffer.cc)**
- Intercepts decrypted content in the DecoderBuffer class
- Captures content after CDM decryption but before rendering
- Saves raw video/audio data

**CDM Level (cdm_wrapper.cc)**
- Intercepts at the Content Decryption Module level
- Captures content immediately after decryption
- Provides session and key information

### 2. Content Saving

**File Naming Convention:**
```
drm_YYYYMMDD_HHMMSS_mmm_hostname_session.ext
```

Example: `drm_20241228_143052_123_netflix_abcd1234.h264`

**File Types:**
- `.h264` - Video content
- `.aac` - Audio content  
- `.bin` - Other data
- `.meta` - Metadata files

### 3. Output Structure
```
/tmp/drm_debug/
├── drm_20241228_143052_123_netflix_abcd1234.h264
├── drm_20241228_143052_123_netflix_abcd1234.h264.meta
├── drm_20241228_143055_456_youtube_efgh5678.aac
└── drm_20241228_143055_456_youtube_efgh5678.aac.meta
```

## 🔧 Configuration

### Build Arguments (args.gn)
```gn
enable_drm_debug = true
is_debug = true
symbol_level = 2
enable_media_drm = true
proprietary_codecs = true
```

### Runtime Configuration
The DRM debug service can be configured programmatically:

```cpp
// Enable DRM debugging
debug_service->SetEnabled(true);

// Set custom output directory
debug_service->SetOutputDirectory("/custom/debug/path");

// Add observer for events
debug_service->AddObserver(my_observer);
```

## 📈 Monitoring

### Real-time Monitoring
```bash
# Monitor file creation
./scripts/monitor_drm_debug.sh

# Manual monitoring
watch -n 2 'ls -la /tmp/drm_debug'
```

### Log Analysis
```bash
# Check browser logs for DRM debug messages
tail -f /tmp/chrome-drm-debug/chrome_debug.log | grep DRM

# View metadata
cat /tmp/drm_debug/*.meta
```

## 🧪 Testing Scenarios

### 1. Netflix Testing
1. Navigate to Netflix
2. Play DRM-protected content
3. Check `/tmp/drm_debug` for saved content

### 2. YouTube Premium Testing
1. Navigate to YouTube Premium content
2. Play protected video
3. Monitor debug output

### 3. Custom DRM Testing
1. Load any DRM-protected site
2. Play media content
3. Verify content interception

## 📝 Metadata Format

Each saved content file includes a `.meta` file with:
```
Source URL: https://netflix.com/watch/12345
Session ID: abcd1234efgh5678
Content Type: video
Size: 2048576 bytes
Timestamp: 20241228_143052_123
```

## ⚠️ Important Notes

### Legal Considerations
- Only use for debugging legitimate content you have rights to
- Respect copyright and DRM licensing terms
- Use only for research and development purposes

### Security
- Debug files contain unencrypted content
- Secure your debug output directory
- Clean up debug files regularly

### Performance
- DRM debugging adds I/O overhead
- Monitor disk space usage
- Consider disabling in production builds

## 🔍 Troubleshooting

### No Content Saved
1. Verify DRM debugging is enabled
2. Check output directory permissions
3. Ensure patches are applied correctly
4. Check browser logs for errors

### Build Issues
1. Verify depot_tools are in PATH
2. Check GN args configuration
3. Ensure all patches apply cleanly
4. Check for missing dependencies

### Runtime Issues
1. Check file system permissions
2. Verify output directory exists
3. Monitor disk space
4. Check browser console for errors

## 🛠️ Advanced Usage

### Custom Content Types
Modify `GetFileExtension()` in `drm_debug_service.cc` to handle custom content types.

### Custom Observers
Implement `DrmDebugObserver` interface to receive real-time notifications:

```cpp
class MyDrmObserver : public drm_debug::DrmDebugObserver {
public:
  void OnDecryptedContentSaved(const std::string& file_path, 
                              size_t buffer_size) override {
    // Handle saved content event
  }
};
```

### Integration with External Tools
- Use with FFmpeg for content analysis
- Integrate with media inspection tools
- Add custom metadata processing

## 📞 Support

For issues or questions:
1. Check browser debug logs
2. Verify patch application
3. Test with known DRM content
4. Monitor file system permissions

This DRM debugging functionality provides comprehensive content interception for debugging DRM issues in Privacy Browser.