// Copyright 2024 Privacy Browser Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_CONTENT_BLOCKING_FILTER_LIST_MANAGER_H_
#define CHROME_BROWSER_CONTENT_BLOCKING_FILTER_LIST_MANAGER_H_

#include <memory>
#include <string>
#include <vector>
#include <map>
#include <set>

#include "base/memory/weak_ptr.h"
#include "base/timer/timer.h"
#include "url/gurl.h"

namespace network {
class SimpleURLLoader;
}

namespace content_blocking {

// Represents a single ad-blocking rule
class AdBlockRule {
 public:
  enum Type {
    kNetworkFilter,      // Block network requests
    kElementHiding,      // Hide DOM elements  
    kException,          // Allow exceptions
    kComment            // Comment line
  };
  
  explicit AdBlockRule(const std::string& rule_text);
  ~AdBlockRule();

  // Parse the rule from text
  bool ParseRule(const std::string& rule_text);
  
  // Check if this rule matches a request
  bool Matches(const GURL& url, 
               const GURL& document_url,
               const std::string& resource_type,
               bool is_third_party) const;
  
  // Getters
  Type GetType() const { return type_; }
  const std::string& GetRuleText() const { return rule_text_; }
  const std::string& GetSelector() const { return selector_; }
  const std::string& GetRedirectUrl() const { return redirect_url_; }
  bool IsException() const { return is_exception_; }
  bool HasRedirect() const { return !redirect_url_.empty(); }
  
 private:
  void ParseNetworkFilter(const std::string& rule);
  void ParseElementHidingRule(const std::string& rule);
  void ParseOptions(const std::string& options);
  
  Type type_;
  std::string rule_text_;
  std::string pattern_;
  std::string selector_;
  std::string redirect_url_;
  std::set<std::string> domains_;
  std::set<std::string> excluded_domains_;
  std::set<std::string> resource_types_;
  bool is_exception_;
  bool is_third_party_;
  bool case_sensitive_;
  bool is_regex_;
};

// Represents a filter list (EasyList, etc.)
struct FilterList {
  std::string name;
  GURL url;
  std::string local_path;
  bool enabled;
  base::Time last_updated;
  size_t rule_count;
  
  FilterList(const std::string& n, const GURL& u, bool e = true)
      : name(n), url(u), enabled(e), rule_count(0) {}
};

// Manages all filter lists and rules
class FilterListManager {
 public:
  FilterListManager();
  ~FilterListManager();

  // Filter list management
  void AddFilterList(const std::string& name, const std::string& url, bool enabled = true);
  void RemoveFilterList(const std::string& name);
  void SetFilterListEnabled(const std::string& name, bool enabled);
  std::vector<FilterList> GetFilterLists() const;
  
  // Rule management
  void AddCustomRule(const std::string& rule_text);
  void RemoveCustomRule(const std::string& rule_text);
  std::vector<std::string> GetCustomRules() const;
  
  // Update operations
  void UpdateAllLists();
  void UpdateFilterList(const std::string& name);
  
  // Rule matching
  const AdBlockRule* FindMatchingRule(const GURL& url,
                                     const GURL& document_url,
                                     const std::string& resource_type,
                                     bool is_third_party) const;
  
  // Element hiding
  std::string GetElementHidingCSS(const std::string& domain) const;
  
  // Persistence
  void LoadFromDisk();
  void SaveToDisk();
  
  // Statistics
  size_t GetTotalRuleCount() const;
  size_t GetEnabledRuleCount() const;
  
 private:
  // Download and parsing
  void DownloadFilterList(const std::string& name);
  void OnFilterListDownloaded(const std::string& name,
                             std::unique_ptr<std::string> response_body);
  void ParseFilterList(const std::string& name, const std::string& content);
  
  // Rule storage and indexing
  void IndexRule(std::unique_ptr<AdBlockRule> rule);
  void BuildDomainIndex();
  void BuildPatternIndex();
  
  // File operations
  std::string GetFilterListPath(const std::string& name) const;
  bool LoadFilterListFromDisk(const std::string& name);
  void SaveFilterListToDisk(const std::string& name, const std::string& content);
  
  // Auto-update timer
  void StartUpdateTimer();
  void OnUpdateTimer();
  
  std::map<std::string, FilterList> filter_lists_;
  std::vector<std::unique_ptr<AdBlockRule>> network_rules_;
  std::vector<std::unique_ptr<AdBlockRule>> element_hiding_rules_;
  std::vector<std::unique_ptr<AdBlockRule>> exception_rules_;
  std::vector<std::string> custom_rules_;
  
  // Performance optimization indexes
  std::map<std::string, std::vector<AdBlockRule*>> domain_index_;
  std::map<std::string, std::vector<AdBlockRule*>> pattern_index_;
  
  // Network downloading
  std::map<std::string, std::unique_ptr<network::SimpleURLLoader>> active_downloads_;
  
  // Auto-update
  base::RepeatingTimer update_timer_;
  
  base::WeakPtrFactory<FilterListManager> weak_factory_{this};
};

}  // namespace content_blocking

#endif  // CHROME_BROWSER_CONTENT_BLOCKING_FILTER_LIST_MANAGER_H_