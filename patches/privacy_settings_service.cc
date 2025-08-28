// Copyright 2024 Privacy Browser Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/privacy/privacy_settings_service.h"

#include "base/json/json_reader.h"
#include "base/json/json_writer.h"
#include "base/logging.h"
#include "base/values.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/common/pref_names.h"
#include "components/prefs/pref_service.h"

namespace privacy_browser {

namespace {

// Preference keys for privacy settings
const char kPrivacyLevelPref[] = "privacy_browser.privacy_level";
const char kAdBlockingEnabledPref[] = "privacy_browser.adblocking.enabled";
const char kTrackingProtectionEnabledPref[] = "privacy_browser.tracking_protection.enabled";
const char kStrictTrackingProtectionPref[] = "privacy_browser.tracking_protection.strict";
const char kThirdPartyCookiesBlockedPref[] = "privacy_browser.cookies.third_party_blocked";
const char kSameSiteStrictPref[] = "privacy_browser.cookies.samesite_strict";
const char kDNSOverHTTPSEnabledPref[] = "privacy_browser.dns.doh_enabled";
const char kDNSProviderPref[] = "privacy_browser.dns.provider";
const char kCustomDNSUrlPref[] = "privacy_browser.dns.custom_url";
const char kReferrerPolicyPref[] = "privacy_browser.referrer_policy";
const char kWebRTCIPProtectionPref[] = "privacy_browser.webrtc.ip_protection";
const char kFingerprintingProtectionPref[] = "privacy_browser.fingerprinting.enabled";
const char kCanvasFingerprintingBlockedPref[] = "privacy_browser.fingerprinting.canvas_blocked";
const char kAudioFingerprintingBlockedPref[] = "privacy_browser.fingerprinting.audio_blocked";
const char kGoogleSearchDisabledPref[] = "privacy_browser.search.google_disabled";
const char kDefaultSearchEnginePref[] = "privacy_browser.search.default_engine";
const char kAlwaysUseHTTPSPref[] = "privacy_browser.network.always_https";
const char kInsecureContentBlockedPref[] = "privacy_browser.network.insecure_blocked";
const char kTelemetryDisabledPref[] = "privacy_browser.telemetry.disabled";
const char kUsageStatisticsDisabledPref[] = "privacy_browser.usage_stats.disabled";
const char kCrashReportingDisabledPref[] = "privacy_browser.crash_reporting.disabled";

// Default DNS provider URLs
const char kCloudflareDNS[] = "https://1.1.1.1/dns-query";
const char kQuad9DNS[] = "https://9.9.9.9/dns-query";
const char kAdGuardDNS[] = "https://dns.adguard.com/dns-query";

// Privacy-focused search engines
const char kDuckDuckGoSearch[] = "DuckDuckGo";
const char kStartPageSearch[] = "Startpage";
const char kSearxSearch[] = "SearX";

}  // namespace

PrivacySettingsService::PrivacySettingsService(Profile* profile)
    : profile_(profile), prefs_(profile->GetPrefs()) {
  
  // Initialize with standard privacy level if not set
  if (!prefs_->HasPrefPath(kPrivacyLevelPref)) {
    SetPrivacyLevel(PrivacyLevel::kStandard);
  }
}

PrivacySettingsService::~PrivacySettingsService() = default;

void PrivacySettingsService::Shutdown() {
  observers_.Clear();
}

PrivacyLevel PrivacySettingsService::GetPrivacyLevel() const {
  int level = prefs_->GetInteger(kPrivacyLevelPref);
  return static_cast<PrivacyLevel>(level);
}

void PrivacySettingsService::SetPrivacyLevel(PrivacyLevel level) {
  prefs_->SetInteger(kPrivacyLevelPref, static_cast<int>(level));
  ApplyPrivacyLevel(level);
  NotifyPrivacyLevelChanged();
}

void PrivacySettingsService::ApplyPrivacyLevel(PrivacyLevel level) {
  switch (level) {
    case PrivacyLevel::kMinimal:
      ApplyMinimalPrivacy();
      break;
    case PrivacyLevel::kStandard:
      ApplyStandardPrivacy();
      break;
    case PrivacyLevel::kStrict:
      ApplyStrictPrivacy();
      break;
    case PrivacyLevel::kCustom:
      // Don't override custom settings
      break;
  }
  
  UpdateBrowserSettings();
  UpdateNetworkSettings();
  UpdateContentSettings();
}

void PrivacySettingsService::ApplyMinimalPrivacy() {
  // Basic privacy protection
  SetAdBlockingEnabled(true);
  SetTrackingProtectionEnabled(true);
  SetStrictTrackingProtectionEnabled(false);
  SetThirdPartyCookiesBlocked(false);
  SetDNSOverHTTPSEnabled(true);
  SetDNSProvider(DoHProvider::kCloudflare);
  SetReferrerPolicy(ReferrerPolicy::kStrictOriginWhenCrossOrigin);
  SetWebRTCIPLeakProtectionEnabled(false);
  SetFingerprintingProtectionEnabled(false);
  SetAlwaysUseHTTPS(true);
  SetTelemetryDisabled(true);
  SetUsageStatisticsDisabled(true);
  SetCrashReportingDisabled(true);
}

void PrivacySettingsService::ApplyStandardPrivacy() {
  // Balanced privacy and functionality
  SetAdBlockingEnabled(true);
  SetTrackingProtectionEnabled(true);
  SetStrictTrackingProtectionEnabled(true);
  SetThirdPartyCookiesBlocked(true);
  SetSameSiteStrictEnabled(true);
  SetDNSOverHTTPSEnabled(true);
  SetDNSProvider(DoHProvider::kQuad9);
  SetReferrerPolicy(ReferrerPolicy::kStrictOriginWhenCrossOrigin);
  SetWebRTCIPLeakProtectionEnabled(true);
  SetFingerprintingProtectionEnabled(true);
  SetCanvasFingerprintingBlocked(false);
  SetAudioFingerprintingBlocked(false);
  SetGoogleSearchDisabled(true);
  SetDefaultSearchEngine(kDuckDuckGoSearch);
  SetAlwaysUseHTTPS(true);
  SetInsecureContentBlocked(true);
  SetTelemetryDisabled(true);
  SetUsageStatisticsDisabled(true);
  SetCrashReportingDisabled(true);
}

void PrivacySettingsService::ApplyStrictPrivacy() {
  // Maximum privacy protection
  SetAdBlockingEnabled(true);
  SetTrackingProtectionEnabled(true);
  SetStrictTrackingProtectionEnabled(true);
  SetThirdPartyCookiesBlocked(true);
  SetSameSiteStrictEnabled(true);
  SetDNSOverHTTPSEnabled(true);
  SetDNSProvider(DoHProvider::kAdGuard);
  SetReferrerPolicy(ReferrerPolicy::kNoReferrer);
  SetWebRTCIPLeakProtectionEnabled(true);
  SetFingerprintingProtectionEnabled(true);
  SetCanvasFingerprintingBlocked(true);
  SetAudioFingerprintingBlocked(true);
  SetGoogleSearchDisabled(true);
  SetDefaultSearchEngine(kDuckDuckGoSearch);
  SetAlwaysUseHTTPS(true);
  SetInsecureContentBlocked(true);
  SetTelemetryDisabled(true);
  SetUsageStatisticsDisabled(true);
  SetCrashReportingDisabled(true);
}

// Ad-blocking settings
bool PrivacySettingsService::IsAdBlockingEnabled() const {
  return prefs_->GetBoolean(kAdBlockingEnabledPref);
}

void PrivacySettingsService::SetAdBlockingEnabled(bool enabled) {
  prefs_->SetBoolean(kAdBlockingEnabledPref, enabled);
  NotifyAdBlockingSettingsChanged();
}

bool PrivacySettingsService::IsAdBlockingEnabledForSite(const std::string& site) const {
  // Check site-specific settings
  return IsSiteAllowedForPrivacyFeature(site, "adblocking");
}

void PrivacySettingsService::SetAdBlockingEnabledForSite(const std::string& site, bool enabled) {
  if (enabled) {
    AllowSiteForPrivacyFeature(site, "adblocking");
  } else {
    BlockSiteForPrivacyFeature(site, "adblocking");
  }
  NotifyAdBlockingSettingsChanged();
}

// Tracking protection
bool PrivacySettingsService::IsTrackingProtectionEnabled() const {
  return prefs_->GetBoolean(kTrackingProtectionEnabledPref);
}

void PrivacySettingsService::SetTrackingProtectionEnabled(bool enabled) {
  prefs_->SetBoolean(kTrackingProtectionEnabledPref, enabled);
  NotifyTrackingProtectionChanged();
}

bool PrivacySettingsService::IsStrictTrackingProtectionEnabled() const {
  return prefs_->GetBoolean(kStrictTrackingProtectionPref);
}

void PrivacySettingsService::SetStrictTrackingProtectionEnabled(bool enabled) {
  prefs_->SetBoolean(kStrictTrackingProtectionPref, enabled);
  NotifyTrackingProtectionChanged();
}

// Cookie settings
bool PrivacySettingsService::AreThirdPartyCookiesBlocked() const {
  return prefs_->GetBoolean(kThirdPartyCookiesBlockedPref);
}

void PrivacySettingsService::SetThirdPartyCookiesBlocked(bool blocked) {
  prefs_->SetBoolean(kThirdPartyCookiesBlockedPref, blocked);
}

bool PrivacySettingsService::IsSameSiteStrictEnabled() const {
  return prefs_->GetBoolean(kSameSiteStrictPref);
}

void PrivacySettingsService::SetSameSiteStrictEnabled(bool enabled) {
  prefs_->SetBoolean(kSameSiteStrictPref, enabled);
}

// DNS-over-HTTPS settings
bool PrivacySettingsService::IsDNSOverHTTPSEnabled() const {
  return prefs_->GetBoolean(kDNSOverHTTPSEnabledPref);
}

void PrivacySettingsService::SetDNSOverHTTPSEnabled(bool enabled) {
  prefs_->SetBoolean(kDNSOverHTTPSEnabledPref, enabled);
  NotifyDNSSettingsChanged();
}

DoHProvider PrivacySettingsService::GetDNSProvider() const {
  int provider = prefs_->GetInteger(kDNSProviderPref);
  return static_cast<DoHProvider>(provider);
}

void PrivacySettingsService::SetDNSProvider(DoHProvider provider) {
  prefs_->SetInteger(kDNSProviderPref, static_cast<int>(provider));
  
  // Set the corresponding URL
  std::string url;
  switch (provider) {
    case DoHProvider::kCloudflare:
      url = kCloudflareDNS;
      break;
    case DoHProvider::kQuad9:
      url = kQuad9DNS;
      break;
    case DoHProvider::kAdGuard:
      url = kAdGuardDNS;
      break;
    case DoHProvider::kCustom:
      // Keep existing custom URL
      return;
  }
  
  if (!url.empty()) {
    prefs_->SetString(kCustomDNSUrlPref, url);
  }
  
  NotifyDNSSettingsChanged();
}

std::string PrivacySettingsService::GetCustomDNSUrl() const {
  return prefs_->GetString(kCustomDNSUrlPref);
}

void PrivacySettingsService::SetCustomDNSUrl(const std::string& url) {
  prefs_->SetString(kCustomDNSUrlPref, url);
  prefs_->SetInteger(kDNSProviderPref, static_cast<int>(DoHProvider::kCustom));
  NotifyDNSSettingsChanged();
}

// Referrer policy
ReferrerPolicy PrivacySettingsService::GetReferrerPolicy() const {
  int policy = prefs_->GetInteger(kReferrerPolicyPref);
  return static_cast<ReferrerPolicy>(policy);
}

void PrivacySettingsService::SetReferrerPolicy(ReferrerPolicy policy) {
  prefs_->SetInteger(kReferrerPolicyPref, static_cast<int>(policy));
}

// WebRTC protection
bool PrivacySettingsService::IsWebRTCIPLeakProtectionEnabled() const {
  return prefs_->GetBoolean(kWebRTCIPProtectionPref);
}

void PrivacySettingsService::SetWebRTCIPLeakProtectionEnabled(bool enabled) {
  prefs_->SetBoolean(kWebRTCIPProtectionPref, enabled);
}

// Fingerprinting protection
bool PrivacySettingsService::IsFingerprintingProtectionEnabled() const {
  return prefs_->GetBoolean(kFingerprintingProtectionPref);
}

void PrivacySettingsService::SetFingerprintingProtectionEnabled(bool enabled) {
  prefs_->SetBoolean(kFingerprintingProtectionPref, enabled);
  NotifyFingerprintingProtectionChanged();
}

bool PrivacySettingsService::IsCanvasFingerprintingBlocked() const {
  return prefs_->GetBoolean(kCanvasFingerprintingBlockedPref);
}

void PrivacySettingsService::SetCanvasFingerprintingBlocked(bool blocked) {
  prefs_->SetBoolean(kCanvasFingerprintingBlockedPref, blocked);
  NotifyFingerprintingProtectionChanged();
}

bool PrivacySettingsService::IsAudioFingerprintingBlocked() const {
  return prefs_->GetBoolean(kAudioFingerprintingBlockedPref);
}

void PrivacySettingsService::SetAudioFingerprintingBlocked(bool blocked) {
  prefs_->SetBoolean(kAudioFingerprintingBlockedPref, blocked);
  NotifyFingerprintingProtectionChanged();
}

// Search engine settings
bool PrivacySettingsService::IsGoogleSearchDisabled() const {
  return prefs_->GetBoolean(kGoogleSearchDisabledPref);
}

void PrivacySettingsService::SetGoogleSearchDisabled(bool disabled) {
  prefs_->SetBoolean(kGoogleSearchDisabledPref, disabled);
}

std::string PrivacySettingsService::GetDefaultSearchEngine() const {
  return prefs_->GetString(kDefaultSearchEnginePref);
}

void PrivacySettingsService::SetDefaultSearchEngine(const std::string& engine) {
  prefs_->SetString(kDefaultSearchEnginePref, engine);
}

// Network settings
bool PrivacySettingsService::IsAlwaysUseHTTPS() const {
  return prefs_->GetBoolean(kAlwaysUseHTTPSPref);
}

void PrivacySettingsService::SetAlwaysUseHTTPS(bool enabled) {
  prefs_->SetBoolean(kAlwaysUseHTTPSPref, enabled);
}

bool PrivacySettingsService::IsInsecureContentBlocked() const {
  return prefs_->GetBoolean(kInsecureContentBlockedPref);
}

void PrivacySettingsService::SetInsecureContentBlocked(bool blocked) {
  prefs_->SetBoolean(kInsecureContentBlockedPref, blocked);
}

// Statistics and metrics
bool PrivacySettingsService::IsTelemetryDisabled() const {
  return prefs_->GetBoolean(kTelemetryDisabledPref);
}

void PrivacySettingsService::SetTelemetryDisabled(bool disabled) {
  prefs_->SetBoolean(kTelemetryDisabledPref, disabled);
}

bool PrivacySettingsService::IsUsageStatisticsDisabled() const {
  return prefs_->GetBoolean(kUsageStatisticsDisabledPref);
}

void PrivacySettingsService::SetUsageStatisticsDisabled(bool disabled) {
  prefs_->SetBoolean(kUsageStatisticsDisabledPref, disabled);
}

bool PrivacySettingsService::IsCrashReportingDisabled() const {
  return prefs_->GetBoolean(kCrashReportingDisabledPref);
}

void PrivacySettingsService::SetCrashReportingDisabled(bool disabled) {
  prefs_->SetBoolean(kCrashReportingDisabledPref, disabled);
}

// Site-specific settings
void PrivacySettingsService::AllowSiteForPrivacyFeature(
    const std::string& site, 
    const std::string& feature) {
  std::string pref_key = "privacy_browser.site_settings." + feature + "." + site;
  prefs_->SetBoolean(pref_key, true);
}

void PrivacySettingsService::BlockSiteForPrivacyFeature(
    const std::string& site, 
    const std::string& feature) {
  std::string pref_key = "privacy_browser.site_settings." + feature + "." + site;
  prefs_->SetBoolean(pref_key, false);
}

bool PrivacySettingsService::IsSiteAllowedForPrivacyFeature(
    const std::string& site, 
    const std::string& feature) const {
  std::string pref_key = "privacy_browser.site_settings." + feature + "." + site;
  return prefs_->GetBoolean(pref_key);
}

// Import/Export settings
std::string PrivacySettingsService::ExportSettings() const {
  base::Value::Dict settings;
  
  settings.Set("privacy_level", static_cast<int>(GetPrivacyLevel()));
  settings.Set("adblocking_enabled", IsAdBlockingEnabled());
  settings.Set("tracking_protection", IsTrackingProtectionEnabled());
  settings.Set("dns_provider", static_cast<int>(GetDNSProvider()));
  settings.Set("referrer_policy", static_cast<int>(GetReferrerPolicy()));
  settings.Set("fingerprinting_protection", IsFingerprintingProtectionEnabled());
  
  std::string json;
  base::JSONWriter::Write(settings, &json);
  return json;
}

bool PrivacySettingsService::ImportSettings(const std::string& settings_json) {
  auto parsed_json = base::JSONReader::Read(settings_json);
  if (!parsed_json || !parsed_json->is_dict()) {
    return false;
  }
  
  const auto& settings = parsed_json->GetDict();
  
  if (auto level = settings.FindInt("privacy_level")) {
    SetPrivacyLevel(static_cast<PrivacyLevel>(*level));
  }
  
  if (auto enabled = settings.FindBool("adblocking_enabled")) {
    SetAdBlockingEnabled(*enabled);
  }
  
  // Import other settings...
  
  return true;
}

// Observer management
void PrivacySettingsService::AddObserver(PrivacySettingsObserver* observer) {
  observers_.AddObserver(observer);
}

void PrivacySettingsService::RemoveObserver(PrivacySettingsObserver* observer) {
  observers_.RemoveObserver(observer);
}

// Notification methods
void PrivacySettingsService::NotifyPrivacyLevelChanged() {
  PrivacyLevel level = GetPrivacyLevel();
  for (auto& observer : observers_) {
    observer.OnPrivacyLevelChanged(level);
  }
}

void PrivacySettingsService::NotifyAdBlockingSettingsChanged() {
  for (auto& observer : observers_) {
    observer.OnAdBlockingSettingsChanged();
  }
}

void PrivacySettingsService::NotifyTrackingProtectionChanged() {
  for (auto& observer : observers_) {
    observer.OnTrackingProtectionChanged();
  }
}

void PrivacySettingsService::NotifyDNSSettingsChanged() {
  for (auto& observer : observers_) {
    observer.OnDNSSettingsChanged();
  }
}

void PrivacySettingsService::NotifyFingerprintingProtectionChanged() {
  for (auto& observer : observers_) {
    observer.OnFingerprintingProtectionChanged();
  }
}

void PrivacySettingsService::UpdateBrowserSettings() {
  // Update browser-level settings based on privacy preferences
  // This would integrate with existing Chromium settings
}

void PrivacySettingsService::UpdateNetworkSettings() {
  // Update network-level settings (DNS, HTTPS, etc.)
}

void PrivacySettingsService::UpdateContentSettings() {
  // Update content settings (cookies, scripts, etc.)
}

}  // namespace privacy_browser