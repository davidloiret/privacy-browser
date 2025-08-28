// Copyright 2024 Privacy Browser Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/content_blocking/ad_block_service.h"

#include "base/logging.h"
#include "base/strings/string_util.h"
#include "chrome/browser/content_blocking/filter_list_manager.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/common/pref_names.h"
#include "components/prefs/pref_service.h"
#include "url/gurl.h"

namespace content_blocking {

namespace {

// Preference keys for ad-blocking settings
const char kAdBlockEnabledPref[] = "privacy_browser.adblock.enabled";
const char kAdBlockDisabledSitesPref[] = "privacy_browser.adblock.disabled_sites";
const char kAdBlockCustomFiltersPref[] = "privacy_browser.adblock.custom_filters";

// Default filter list URLs
const char kEasyListUrl[] = "https://easylist.to/easylist/easylist.txt";
const char kEasyPrivacyUrl[] = "https://easylist.to/easylist/easyprivacy.txt";
const char kUBlockFiltersUrl[] = 
    "https://raw.githubusercontent.com/uBlockOrigin/uAssets/master/filters/filters.txt";

}  // namespace

AdBlockService::AdBlockService(Profile* profile)
    : profile_(profile),
      filter_manager_(std::make_unique<FilterListManager>()),
      enabled_(true),
      blocked_request_count_(0) {
  Initialize();
}

AdBlockService::~AdBlockService() = default;

void AdBlockService::Shutdown() {
  SaveSettings();
  observers_.Clear();
}

void AdBlockService::Initialize() {
  LoadSettings();
  LoadFilterLists();
  
  // Set up default filter lists
  filter_manager_->AddFilterList("EasyList", kEasyListUrl, true);
  filter_manager_->AddFilterList("EasyPrivacy", kEasyPrivacyUrl, true);
  filter_manager_->AddFilterList("uBlock Filters", kUBlockFiltersUrl, true);
  
  // Load custom filters
  for (const auto& filter : custom_filters_) {
    filter_manager_->AddCustomRule(filter);
  }
}

AdBlockResult AdBlockService::ShouldBlockRequest(
    const GURL& url,
    const GURL& document_url,
    const std::string& resource_type,
    bool is_third_party) const {
  
  if (!enabled_) {
    return AdBlockResult(AdBlockDecision::kAllow);
  }
  
  // Check if site is disabled
  if (!IsEnabledForSite(document_url)) {
    return AdBlockResult(AdBlockDecision::kAllow);
  }
  
  // Find matching rule
  const AdBlockRule* rule = FindMatchingRule(url, document_url, 
                                           resource_type, is_third_party);
  
  if (!rule) {
    return AdBlockResult(AdBlockDecision::kAllow);
  }
  
  // Update statistics
  blocked_request_count_++;
  site_block_counts_[document_url.host()]++;
  
  // Notify observers
  for (auto& observer : observers_) {
    observer.OnRequestBlocked(url, rule->GetRuleText());
  }
  
  if (rule->IsException()) {
    return AdBlockResult(AdBlockDecision::kAllow, rule->GetRuleText());
  }
  
  if (rule->HasRedirect()) {
    AdBlockResult result(AdBlockDecision::kRedirect, rule->GetRuleText());
    result.redirect_url = rule->GetRedirectUrl();
    return result;
  }
  
  return AdBlockResult(AdBlockDecision::kBlock, rule->GetRuleText());
}

std::string AdBlockService::GetElementHidingCSS(const GURL& url) const {
  if (!enabled_ || !IsEnabledForSite(url)) {
    return std::string();
  }
  
  return filter_manager_->GetElementHidingCSS(url.host());
}

bool AdBlockService::IsEnabled() const {
  return enabled_;
}

void AdBlockService::SetEnabled(bool enabled) {
  if (enabled_ == enabled) {
    return;
  }
  
  enabled_ = enabled;
  SaveSettings();
  
  for (auto& observer : observers_) {
    observer.OnSettingsChanged();
  }
}

bool AdBlockService::IsEnabledForSite(const GURL& url) const {
  return disabled_sites_.find(url.host()) == disabled_sites_.end();
}

void AdBlockService::SetEnabledForSite(const GURL& url, bool enabled) {
  const std::string host = url.host();
  
  if (enabled) {
    disabled_sites_.erase(host);
  } else {
    disabled_sites_.insert(host);
  }
  
  SaveSettings();
  
  for (auto& observer : observers_) {
    observer.OnSettingsChanged();
  }
}

void AdBlockService::UpdateFilterLists() {
  filter_manager_->UpdateAllLists();
  
  for (auto& observer : observers_) {
    observer.OnFilterListsUpdated();
  }
}

void AdBlockService::AddCustomFilter(const std::string& filter) {
  if (std::find(custom_filters_.begin(), custom_filters_.end(), filter) != 
      custom_filters_.end()) {
    return;  // Already exists
  }
  
  custom_filters_.push_back(filter);
  filter_manager_->AddCustomRule(filter);
  SaveSettings();
}

void AdBlockService::RemoveCustomFilter(const std::string& filter) {
  auto it = std::find(custom_filters_.begin(), custom_filters_.end(), filter);
  if (it != custom_filters_.end()) {
    custom_filters_.erase(it);
    filter_manager_->RemoveCustomRule(filter);
    SaveSettings();
  }
}

std::vector<std::string> AdBlockService::GetCustomFilters() const {
  return custom_filters_;
}

size_t AdBlockService::GetBlockedRequestCount() const {
  return blocked_request_count_;
}

size_t AdBlockService::GetBlockedRequestCountForSite(const GURL& url) const {
  auto it = site_block_counts_.find(url.host());
  return it != site_block_counts_.end() ? it->second : 0;
}

void AdBlockService::ResetStatistics() {
  blocked_request_count_ = 0;
  site_block_counts_.clear();
}

void AdBlockService::AddObserver(AdBlockServiceObserver* observer) {
  observers_.AddObserver(observer);
}

void AdBlockService::RemoveObserver(AdBlockServiceObserver* observer) {
  observers_.RemoveObserver(observer);
}

void AdBlockService::LoadFilterLists() {
  filter_manager_->LoadFromDisk();
}

void AdBlockService::SaveSettings() {
  PrefService* prefs = profile_->GetPrefs();
  
  prefs->SetBoolean(kAdBlockEnabledPref, enabled_);
  
  // Save disabled sites
  base::Value::List disabled_sites_list;
  for (const auto& site : disabled_sites_) {
    disabled_sites_list.Append(site);
  }
  prefs->SetList(kAdBlockDisabledSitesPref, std::move(disabled_sites_list));
  
  // Save custom filters
  base::Value::List custom_filters_list;
  for (const auto& filter : custom_filters_) {
    custom_filters_list.Append(filter);
  }
  prefs->SetList(kAdBlockCustomFiltersPref, std::move(custom_filters_list));
}

void AdBlockService::LoadSettings() {
  PrefService* prefs = profile_->GetPrefs();
  
  enabled_ = prefs->GetBoolean(kAdBlockEnabledPref);
  
  // Load disabled sites
  const base::Value::List& disabled_sites_list = 
      prefs->GetList(kAdBlockDisabledSitesPref);
  for (const auto& value : disabled_sites_list) {
    if (value.is_string()) {
      disabled_sites_.insert(value.GetString());
    }
  }
  
  // Load custom filters
  const base::Value::List& custom_filters_list = 
      prefs->GetList(kAdBlockCustomFiltersPref);
  for (const auto& value : custom_filters_list) {
    if (value.is_string()) {
      custom_filters_.push_back(value.GetString());
    }
  }
}

const AdBlockRule* AdBlockService::FindMatchingRule(
    const GURL& url,
    const GURL& document_url,
    const std::string& resource_type,
    bool is_third_party) const {
  
  return filter_manager_->FindMatchingRule(url, document_url, 
                                         resource_type, is_third_party);
}

}  // namespace content_blocking