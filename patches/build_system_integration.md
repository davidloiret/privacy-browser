# Privacy Browser - Build System Integration

This file contains the GN build file modifications needed to integrate privacy features into Chromium.

## New BUILD.gn for Privacy Features

### File: chrome/browser/content_blocking/BUILD.gn

```gn
# Copyright 2024 Privacy Browser Authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import("//build/config/features.gni")

# Ad-blocking and content filtering component
component("content_blocking") {
  sources = [
    "ad_block_service.cc",
    "ad_block_service.h", 
    "ad_block_url_loader_throttle.cc",
    "ad_block_url_loader_throttle.h",
    "filter_list_manager.cc",
    "filter_list_manager.h",
  ]

  deps = [
    "//base",
    "//chrome/browser/profiles:profile",
    "//chrome/common",
    "//components/keyed_service/core",
    "//components/prefs",
    "//content/public/browser",
    "//net",
    "//services/network/public/cpp",
    "//third_party/blink/public/common",
    "//url",
  ]

  public_deps = [
    "//base",
    "//url",
  ]

  defines = [ "PRIVACY_BROWSER_CONTENT_BLOCKING_IMPLEMENTATION" ]
}

# Privacy settings service
source_set("privacy_settings") {
  sources = [
    "privacy_settings_service.cc",
    "privacy_settings_service.h",
  ]

  deps = [
    "//base",
    "//chrome/browser/profiles:profile", 
    "//chrome/common",
    "//components/keyed_service/core",
    "//components/prefs",
  ]
}
```

## Modified Chrome Browser BUILD.gn

### File: chrome/browser/BUILD.gn

Add these lines to the main chrome/browser BUILD.gn:

```gn
# Privacy Browser additions
deps += [
  "//chrome/browser/content_blocking",
  "//chrome/browser/content_blocking:privacy_settings",
]

sources += [
  # Privacy Browser files
  "privacy/privacy_settings_service_factory.cc",
  "privacy/privacy_settings_service_factory.h",
  "content_blocking/ad_block_service_factory.cc", 
  "content_blocking/ad_block_service_factory.h",
]
```

## Privacy Build Args

### File: build/config/privacy_browser.gni

```gn
# Privacy Browser build configuration

declare_args() {
  # Enable Privacy Browser features
  enable_privacy_browser_features = true
  
  # Disable Google services completely
  enable_google_apis = false
  
  # Disable telemetry and metrics
  enable_reporting = false
  enable_crash_service = false
  
  # Privacy-focused defaults
  safe_browsing_mode = 0  # Disabled
  enable_one_click_signin = false
  enable_remoting = false
  
  # Ad-blocking engine
  enable_builtin_adblock = true
  
  # Enhanced privacy features
  enable_webrtc_ip_protection = true
  enable_fingerprinting_protection = true
  enable_strict_referrer_policy = true
}

# Privacy Browser feature flags
privacy_browser_defines = []

if (enable_privacy_browser_features) {
  privacy_browser_defines += [
    "PRIVACY_BROWSER_ENABLED=1",
  ]
}

if (enable_builtin_adblock) {
  privacy_browser_defines += [
    "PRIVACY_BROWSER_BUILTIN_ADBLOCK=1", 
  ]
}

if (enable_webrtc_ip_protection) {
  privacy_browser_defines += [
    "PRIVACY_BROWSER_WEBRTC_IP_PROTECTION=1",
  ]
}
```

## Main Chrome Target Modifications

### File: chrome/BUILD.gn

```gn
# Import privacy configuration
import("//build/config/privacy_browser.gni")

# Apply privacy browser defines globally
defines += privacy_browser_defines

# Conditional privacy features
if (enable_privacy_browser_features) {
  deps += [
    "//chrome/browser/content_blocking",
  ]
}
```

## Component Dependencies

### File: chrome/browser/ui/BUILD.gn

Add privacy settings UI integration:

```gn
# Privacy Browser UI components  
if (enable_privacy_browser_features) {
  sources += [
    "webui/privacy_browser/privacy_browser_ui.cc",
    "webui/privacy_browser/privacy_browser_ui.h", 
    "webui/privacy_browser/privacy_browser_handler.cc",
    "webui/privacy_browser/privacy_browser_handler.h",
  ]

  deps += [
    "//chrome/browser/content_blocking:privacy_settings",
  ]
}
```

## Network Service Integration

### File: services/network/BUILD.gn

Add ad-blocking throttle integration:

```gn
# Privacy Browser network modifications
if (enable_builtin_adblock) {
  deps += [
    "//chrome/browser/content_blocking",
  ]
  
  sources += [
    "privacy_browser_url_loader_throttle_provider.cc",
    "privacy_browser_url_loader_throttle_provider.h",
  ]
}
```

## Feature Flags Header

### File: chrome/common/privacy_browser_features.h

```cpp
// Copyright 2024 Privacy Browser Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_COMMON_PRIVACY_BROWSER_FEATURES_H_
#define CHROME_COMMON_PRIVACY_BROWSER_FEATURES_H_

#include "base/feature_list.h"

namespace privacy_browser {

// Feature flags for Privacy Browser functionality
extern const base::Feature kPrivacyBrowserAdBlocking;
extern const base::Feature kPrivacyBrowserTrackingProtection;
extern const base::Feature kPrivacyBrowserFingerprintingProtection;
extern const base::Feature kPrivacyBrowserWebRTCIPProtection;
extern const base::Feature kPrivacyBrowserStrictReferrerPolicy;
extern const base::Feature kPrivacyBrowserDNSOverHTTPS;

}  // namespace privacy_browser

#endif  // CHROME_COMMON_PRIVACY_BROWSER_FEATURES_H_
```

### File: chrome/common/privacy_browser_features.cc

```cpp
#include "chrome/common/privacy_browser_features.h"

namespace privacy_browser {

// Ad-blocking engine
const base::Feature kPrivacyBrowserAdBlocking{
    "PrivacyBrowserAdBlocking", base::FEATURE_ENABLED_BY_DEFAULT};

// Enhanced tracking protection  
const base::Feature kPrivacyBrowserTrackingProtection{
    "PrivacyBrowserTrackingProtection", base::FEATURE_ENABLED_BY_DEFAULT};

// Fingerprinting protection
const base::Feature kPrivacyBrowserFingerprintingProtection{
    "PrivacyBrowserFingerprintingProtection", base::FEATURE_ENABLED_BY_DEFAULT};

// WebRTC IP leak protection
const base::Feature kPrivacyBrowserWebRTCIPProtection{
    "PrivacyBrowserWebRTCIPProtection", base::FEATURE_ENABLED_BY_DEFAULT};

// Strict referrer policy
const base::Feature kPrivacyBrowserStrictReferrerPolicy{
    "PrivacyBrowserStrictReferrerPolicy", base::FEATURE_ENABLED_BY_DEFAULT};

// DNS-over-HTTPS by default
const base::Feature kPrivacyBrowserDNSOverHTTPS{
    "PrivacyBrowserDNSOverHTTPS", base::FEATURE_ENABLED_BY_DEFAULT};

}  // namespace privacy_browser
```

## Updated Build Script

### File: scripts/build_privacy_browser.sh

```bash
#!/bin/bash
# Privacy Browser Build Script

set -e

echo "Building Privacy Browser..."

# Navigate to Chromium source
cd chromium/src

# Configure privacy-focused build
gn gen out/PrivacyBrowser --args='
# Privacy Browser Configuration
import("//build/config/privacy_browser.gni")

# Build settings  
is_official_build = true
is_debug = false
symbol_level = 1
target_cpu = "x64"

# Privacy settings
enable_privacy_browser_features = true
enable_google_apis = false
enable_reporting = false
enable_crash_service = false
safe_browsing_mode = 0
enable_one_click_signin = false
enable_remoting = false

# Enhanced privacy
enable_builtin_adblock = true
enable_webrtc_ip_protection = true
enable_fingerprinting_protection = true
enable_strict_referrer_policy = true

# Branding
chrome_pgo_phase = 0
is_component_build = false
enable_nacl = false
'

echo "Building Privacy Browser (this may take several hours)..."
autoninja -C out/PrivacyBrowser chrome

echo "Privacy Browser build complete!"
echo "Binary location: out/PrivacyBrowser/Chromium.app"
```

## Integration Instructions

1. **Create directory structure:**
   ```bash
   cd chromium/src
   mkdir -p chrome/browser/content_blocking
   mkdir -p chrome/browser/privacy
   mkdir -p build/config
   ```

2. **Copy privacy browser files:**
   ```bash
   cp ../../patches/*.h chrome/browser/content_blocking/
   cp ../../patches/*.cc chrome/browser/content_blocking/
   ```

3. **Create BUILD.gn files:**
   - Add the BUILD.gn content above to appropriate locations
   - Modify existing BUILD.gn files as indicated

4. **Configure and build:**
   ```bash
   gn gen out/PrivacyBrowser --args='enable_privacy_browser_features=true'
   autoninja -C out/PrivacyBrowser chrome
   ```

This integration ensures that Privacy Browser features are properly built into the Chromium binary with all privacy enhancements enabled by default.