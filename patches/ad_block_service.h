// Copyright 2024 Privacy Browser Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_CONTENT_BLOCKING_AD_BLOCK_SERVICE_H_
#define CHROME_BROWSER_CONTENT_BLOCKING_AD_BLOCK_SERVICE_H_

#include <memory>
#include <string>
#include <vector>

#include "base/memory/weak_ptr.h"
#include "base/observer_list.h"
#include "components/keyed_service/core/keyed_service.h"
#include "url/gurl.h"

class Profile;

namespace content_blocking {

class FilterListManager;
class AdBlockRule;

// Result of an ad-blocking decision
enum class AdBlockDecision {
  kAllow,      // Request should be allowed
  kBlock,      // Request should be blocked
  kRedirect,   // Request should be redirected
  kModify      // Request should be modified
};

// Information about an ad-blocking decision
struct AdBlockResult {
  AdBlockDecision decision;
  std::string matched_rule;
  std::string redirect_url;
  
  AdBlockResult(AdBlockDecision d, const std::string& rule = "")
      : decision(d), matched_rule(rule) {}
};

// Observer interface for ad-blocking events
class AdBlockServiceObserver {
 public:
  virtual ~AdBlockServiceObserver() = default;
  
  // Called when a request is blocked
  virtual void OnRequestBlocked(const GURL& url, 
                               const std::string& rule) {}
  
  // Called when filter lists are updated
  virtual void OnFilterListsUpdated() {}
  
  // Called when settings change
  virtual void OnSettingsChanged() {}
};

// Main ad-blocking service
class AdBlockService : public KeyedService {
 public:
  explicit AdBlockService(Profile* profile);
  ~AdBlockService() override;

  // KeyedService implementation
  void Shutdown() override;

  // Check if a request should be blocked
  AdBlockResult ShouldBlockRequest(
      const GURL& url,
      const GURL& document_url,
      const std::string& resource_type,
      bool is_third_party) const;

  // Element hiding CSS rules for a given domain
  std::string GetElementHidingCSS(const GURL& url) const;

  // Settings
  bool IsEnabled() const;
  void SetEnabled(bool enabled);
  
  bool IsEnabledForSite(const GURL& url) const;
  void SetEnabledForSite(const GURL& url, bool enabled);

  // Filter list management
  void UpdateFilterLists();
  void AddCustomFilter(const std::string& filter);
  void RemoveCustomFilter(const std::string& filter);
  std::vector<std::string> GetCustomFilters() const;

  // Statistics
  size_t GetBlockedRequestCount() const;
  size_t GetBlockedRequestCountForSite(const GURL& url) const;
  void ResetStatistics();

  // Observer management
  void AddObserver(AdBlockServiceObserver* observer);
  void RemoveObserver(AdBlockServiceObserver* observer);

 private:
  // Initialize the service
  void Initialize();
  
  // Load filter lists from disk
  void LoadFilterLists();
  
  // Save settings to preferences
  void SaveSettings();
  
  // Load settings from preferences
  void LoadSettings();

  // Match a URL against filter rules
  const AdBlockRule* FindMatchingRule(
      const GURL& url,
      const GURL& document_url,
      const std::string& resource_type,
      bool is_third_party) const;

  Profile* profile_;
  std::unique_ptr<FilterListManager> filter_manager_;
  
  bool enabled_;
  std::set<std::string> disabled_sites_;
  std::vector<std::string> custom_filters_;
  
  mutable size_t blocked_request_count_;
  mutable std::map<std::string, size_t> site_block_counts_;
  
  base::ObserverList<AdBlockServiceObserver> observers_;
  base::WeakPtrFactory<AdBlockService> weak_factory_{this};
};

}  // namespace content_blocking

#endif  // CHROME_BROWSER_CONTENT_BLOCKING_AD_BLOCK_SERVICE_H_