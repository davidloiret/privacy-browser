# Privacy Browser Patches

This document outlines all the patches needed to remove telemetry, tracking, and Google dependencies from Chromium.

## 📋 Telemetry Removal Patches

### 1. Google Services Integration
**Files to modify:**
- `chrome/browser/google/google_brand.cc`
- `chrome/browser/google/google_util.cc`
- `chrome/common/google_url_loader_throttle.cc`

**Changes:**
- Remove Google API key usage
- Disable Google service endpoints
- Remove brand verification

### 2. Crash Reporting & Error Collection
**Files to modify:**
- `components/crash/core/browser/crash_handler_host_linux.cc`
- `components/crash/core/browser/crash_upload_list.cc`
- `chrome/browser/crash_upload_list/crash_upload_list.cc`

**Changes:**
- Disable automatic crash reporting
- Remove crash upload functionality
- Disable breakpad integration

### 3. Usage Statistics & Metrics
**Files to modify:**
- `chrome/browser/metrics/chrome_metrics_service_accessor.cc`
- `components/metrics/metrics_service.cc`
- `components/metrics/metrics_reporting_default_state.cc`

**Changes:**
- Disable UMA (User Metrics Analysis)
- Remove metric collection endpoints
- Disable field trials reporting

### 4. Safe Browsing Phone Home
**Files to modify:**
- `components/safe_browsing/core/browser/safe_browsing_service_impl.cc`
- `components/safe_browsing/core/browser/db/database_manager.cc`

**Changes:**
- Disable remote safe browsing checks
- Use local lists only
- Remove Google Safe Browsing API calls

### 5. Google Account Sync
**Files to modify:**
- `chrome/browser/signin/signin_manager_factory.cc`
- `components/sync/driver/sync_service_impl.cc`
- `chrome/browser/sync/chrome_sync_client.cc`

**Changes:**
- Disable Google account integration
- Remove sync functionality
- Disable OAuth flows

### 6. Automatic Updates
**Files to modify:**
- `chrome/browser/component_updater/component_updater_service.cc`
- `chrome/updater/updater.cc`

**Changes:**
- Disable automatic component updates
- Remove update check endpoints
- Manual updates only

### 7. DNS-over-HTTPS & Network Service
**Files to modify:**
- `chrome/browser/net/secure_dns_config.cc`
- `services/network/host_resolver.cc`

**Changes:**
- Default to privacy-focused DNS providers
- Remove Google DNS integration
- Enable DoH by default

## 🛡️ Ad-Blocking Engine Patches

### 1. Content Blocker Integration
**New files to create:**
- `chrome/browser/content_blocking/ad_block_service.h`
- `chrome/browser/content_blocking/ad_block_service.cc`
- `chrome/browser/content_blocking/filter_list_manager.h`
- `chrome/browser/content_blocking/filter_list_manager.cc`

### 2. Network Request Interception
**Files to modify:**
- `services/network/url_loader.cc`
- `content/browser/loader/navigation_url_loader_impl.cc`

**Changes:**
- Add filter matching for network requests
- Block requests matching ad-blocking rules
- Implement resource blocking

### 3. Content Settings Integration
**Files to modify:**
- `components/content_settings/core/browser/content_settings_registry.cc`
- `chrome/browser/content_settings/host_content_settings_map_factory.cc`

**Changes:**
- Add ad-blocking content settings
- Integrate with existing privacy controls
- Per-site ad-blocking controls

## 🔧 Privacy Enhancement Patches

### 1. Referrer Policy
**Files to modify:**
- `third_party/blink/renderer/core/loader/base_fetch_context.cc`
- `content/browser/renderer_host/render_frame_host_impl.cc`

**Changes:**
- Default to strict referrer policy
- Remove cross-origin referrer leaks

### 2. WebRTC IP Leak Protection
**Files to modify:**
- `third_party/webrtc/rtc_base/network.cc`
- `content/renderer/media/webrtc/peer_connection_dependency_factory.cc`

**Changes:**
- Disable WebRTC IP enumeration
- Use proxy-only connections

### 3. Enhanced Cookie Controls
**Files to modify:**
- `net/cookies/cookie_monster.cc`
- `chrome/browser/content_settings/cookie_settings_factory.cc`

**Changes:**
- Stricter third-party cookie blocking
- Enhanced SameSite enforcement

## 🔍 DRM Debugging Patches

### 1. DRM Debug Service
**New files to create:**
- `chrome/browser/media/drm_debug_service.h`
- `chrome/browser/media/drm_debug_service.cc`
- `chrome/browser/media/drm_debug_config.h`

**Purpose:**
- Intercept unencrypted DRM content after decryption
- Save content to disk for debugging analysis
- Provide hooks for CDM and media pipeline interception
- Monitor DRM key exchanges and session information

### 2. Media Pipeline Interception
**Files to modify:**
- `media/base/decoder_buffer.cc`
- `media/cdm/cdm_wrapper.cc`
- `content/renderer/media/webrtc/media_stream_video_track.cc`

**Changes:**
- Add hooks to capture decrypted content in DecoderBuffer
- Intercept content at CDM level before rendering
- Save unencrypted video/audio streams to disk
- Generate metadata files with source and session info

### 3. Build Configuration for DRM Debug
**Files to modify:**
- `BUILD.gn` (add drm_debug flag)
- `chrome/browser/BUILD.gn` (include drm_debug_service)
- `media/BUILD.gn` (add debug hooks)

**Build Arguments:**
```gn
enable_drm_debug = true
is_debug = true
symbol_level = 2
enable_media_drm = true
proprietary_codecs = true
```

### 4. DRM Debug Configuration
**Features:**
- Configurable output directory (/tmp/drm_debug)
- Automatic filename generation with timestamps
- Metadata files with source URL and session info
- Observer pattern for monitoring debug events
- Content type detection (video/audio/data)
- File size and count limits for disk space management

### 5. Debug Scripts and Utilities
**New scripts created:**
- `scripts/setup_drm_debug.sh` - Complete setup and configuration
- `scripts/monitor_drm_debug.sh` - Real-time monitoring
- `scripts/build_with_drm_debug.sh` - Build with debug enabled
- `scripts/test_drm_debug.sh` - Test DRM debugging functionality

## 🔍 DRM Debugging Patches

### 1. DRM Debug Service
**New files to create:**
- `chrome/browser/media/drm_debug_service.h`
- `chrome/browser/media/drm_debug_service.cc`

**Purpose:**
- Capture unencrypted content after DRM decryption
- Save decrypted audio/video streams to disk for analysis
- Log DRM session information and keys
- Provide debugging interface for DRM issues

### 2. CDM Debug Interface
**New files to create:**
- `media/cdm/cdm_debug_interface.h`
- `media/cdm/cdm_debug_interface.cc`

**Files to modify:**
- `media/cdm/aes_decryptor.cc`
- `media/cdm/library_cdm/clear_key_cdm/clear_key_cdm.cc`
- `content/renderer/media/render_media_client.cc`

**Changes:**
- Add hooks before and after content decryption
- Capture decryption keys and license data
- Enable debugging interface in CDM factory

### 3. Media Pipeline Debug
**New files to create:**
- `media/pipeline/media_pipeline_debug.h`
- `media/pipeline/media_pipeline_debug.cc`

**Files to modify:**
- `media/filters/audio_decoder_stream.cc`
- `media/filters/video_decoder_stream.cc`
- `media/renderers/audio_renderer_impl.cc`
- `media/renderers/video_renderer_impl.cc`

**Changes:**
- Intercept decoded media streams
- Capture unencrypted audio/video data
- Add debugging hooks in media pipeline

### 4. Widevine Debug Interface
**New files to create:**
- `media/cdm/widevine_debug.h`
- `media/cdm/widevine_debug.cc`

**Files to modify:**
- `third_party/widevine/cdm/widevine_cdm_adapter.cc`
- `media/cdm/library_cdm/cdm_wrapper.cc`

**Changes:**
- Add Widevine-specific debugging hooks
- Capture license requests and responses
- Extract and save content decryption keys
- Log PSSH (Protection System Specific Header) data

## 📝 Build System Changes

### 1. GN Build Arguments
**File:** `.gn`
```gn
# Privacy Browser specific build arguments
google_api_key = ""
google_default_client_id = ""
google_default_client_secret = ""
use_official_google_api_keys = false
enable_reporting = false
enable_crash_service = false
safe_browsing_mode = 0
```

### 2. Feature Flags
**File:** `chrome/common/chrome_features.cc`
- Disable data collection features by default
- Enable privacy features by default
- Add ad-blocking feature flag

## 🧪 Testing Requirements

### Unit Tests
- Test telemetry removal effectiveness
- Verify no network requests to Google services
- Test ad-blocking functionality

### Integration Tests  
- Full browser functionality without Google services
- Ad-blocking performance tests
- Privacy leak detection tests

## 📦 Distribution

### Packaging
- Remove Google branding
- Custom privacy browser branding
- Privacy-focused default bookmarks and settings