// Copyright 2024 Privacy Browser Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_PRIVACY_PRIVACY_SETTINGS_SERVICE_H_
#define CHROME_BROWSER_PRIVACY_PRIVACY_SETTINGS_SERVICE_H_

#include <string>
#include <vector>

#include "base/observer_list.h"
#include "components/keyed_service/core/keyed_service.h"

class PrefService;
class Profile;

namespace privacy_browser {

// Privacy levels for different features
enum class PrivacyLevel {
  kMinimal,    // Basic privacy protection
  kStandard,   // Balanced privacy/functionality
  kStrict,     // Maximum privacy protection
  kCustom      // User-defined settings
};

// DNS-over-HTTPS provider options
enum class DoHProvider {
  kCloudflare,     // 1.1.1.1 (privacy-focused)
  kQuad9,          // 9.9.9.9 (security + privacy)
  kAdGuard,        // AdGuard DNS (blocks ads)
  kCustom          // User-defined DNS
};

// Referrer policy options
enum class ReferrerPolicy {
  kNoReferrer,                    // Never send referrer
  kNoReferrerWhenDowngrade,       // No referrer on HTTPS -> HTTP
  kOrigin,                        // Only send origin
  kOriginWhenCrossOrigin,         // Full referrer same-origin, origin cross-origin
  kSameOrigin,                    // Only send referrer for same-origin
  kStrictOrigin,                  // Send origin, no referrer on downgrade
  kStrictOriginWhenCrossOrigin,   // Full same-origin, origin cross-origin, none on downgrade
  kUnsafeUrl                      // Always send full referrer (least private)
};

// Observer interface for privacy settings changes
class PrivacySettingsObserver {
 public:
  virtual ~PrivacySettingsObserver() = default;
  
  // Called when privacy level changes
  virtual void OnPrivacyLevelChanged(PrivacyLevel level) {}
  
  // Called when specific settings change
  virtual void OnAdBlockingSettingsChanged() {}
  virtual void OnTrackingProtectionChanged() {}
  virtual void OnDNSSettingsChanged() {}
  virtual void OnFingerprintingProtectionChanged() {}
};

// Service that manages privacy-focused browser settings
class PrivacySettingsService : public KeyedService {
 public:
  explicit PrivacySettingsService(Profile* profile);
  ~PrivacySettingsService() override;

  // KeyedService implementation
  void Shutdown() override;

  // Privacy level management
  PrivacyLevel GetPrivacyLevel() const;
  void SetPrivacyLevel(PrivacyLevel level);
  void ApplyPrivacyLevel(PrivacyLevel level);

  // Ad-blocking settings
  bool IsAdBlockingEnabled() const;
  void SetAdBlockingEnabled(bool enabled);
  bool IsAdBlockingEnabledForSite(const std::string& site) const;
  void SetAdBlockingEnabledForSite(const std::string& site, bool enabled);

  // Tracking protection
  bool IsTrackingProtectionEnabled() const;
  void SetTrackingProtectionEnabled(bool enabled);
  bool IsStrictTrackingProtectionEnabled() const;
  void SetStrictTrackingProtectionEnabled(bool enabled);

  // Cookie settings
  bool AreThirdPartyCookiesBlocked() const;
  void SetThirdPartyCookiesBlocked(bool blocked);
  bool IsSameSiteStrictEnabled() const;
  void SetSameSiteStrictEnabled(bool enabled);

  // DNS-over-HTTPS settings
  bool IsDNSOverHTTPSEnabled() const;
  void SetDNSOverHTTPSEnabled(bool enabled);
  DoHProvider GetDNSProvider() const;
  void SetDNSProvider(DoHProvider provider);
  std::string GetCustomDNSUrl() const;
  void SetCustomDNSUrl(const std::string& url);

  // Referrer policy
  ReferrerPolicy GetReferrerPolicy() const;
  void SetReferrerPolicy(ReferrerPolicy policy);

  // WebRTC protection
  bool IsWebRTCIPLeakProtectionEnabled() const;
  void SetWebRTCIPLeakProtectionEnabled(bool enabled);

  // Fingerprinting protection
  bool IsFingerprintingProtectionEnabled() const;
  void SetFingerprintingProtectionEnabled(bool enabled);
  bool IsCanvasFingerprintingBlocked() const;
  void SetCanvasFingerprintingBlocked(bool blocked);
  bool IsAudioFingerprintingBlocked() const;
  void SetAudioFingerprintingBlocked(bool blocked);

  // Search engine settings
  bool IsGoogleSearchDisabled() const;
  void SetGoogleSearchDisabled(bool disabled);
  std::string GetDefaultSearchEngine() const;
  void SetDefaultSearchEngine(const std::string& engine);

  // Network settings
  bool IsAlwaysUseHTTPS() const;
  void SetAlwaysUseHTTPS(bool enabled);
  bool IsInsecureContentBlocked() const;
  void SetInsecureContentBlocked(bool blocked);

  // Statistics and metrics
  bool IsTelemetryDisabled() const;
  void SetTelemetryDisabled(bool disabled);
  bool IsUsageStatisticsDisabled() const;
  void SetUsageStatisticsDisabled(bool disabled);
  bool IsCrashReportingDisabled() const;
  void SetCrashReportingDisabled(bool disabled);

  // Site-specific settings
  void AllowSiteForPrivacyFeature(const std::string& site, const std::string& feature);
  void BlockSiteForPrivacyFeature(const std::string& site, const std::string& feature);
  bool IsSiteAllowedForPrivacyFeature(const std::string& site, const std::string& feature) const;

  // Import/Export settings
  std::string ExportSettings() const;
  bool ImportSettings(const std::string& settings_json);

  // Observer management
  void AddObserver(PrivacySettingsObserver* observer);
  void RemoveObserver(PrivacySettingsObserver* observer);

 private:
  // Apply predefined privacy levels
  void ApplyMinimalPrivacy();
  void ApplyStandardPrivacy();
  void ApplyStrictPrivacy();

  // Notify observers of changes
  void NotifyPrivacyLevelChanged();
  void NotifyAdBlockingSettingsChanged();
  void NotifyTrackingProtectionChanged();
  void NotifyDNSSettingsChanged();
  void NotifyFingerprintingProtectionChanged();

  // Helper methods
  void UpdateBrowserSettings();
  void UpdateNetworkSettings();
  void UpdateContentSettings();

  Profile* profile_;
  PrefService* prefs_;
  
  base::ObserverList<PrivacySettingsObserver> observers_;
};

}  // namespace privacy_browser

#endif  // CHROME_BROWSER_PRIVACY_PRIVACY_SETTINGS_SERVICE_H_