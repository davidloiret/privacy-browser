// Copyright 2024 Privacy Browser Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/content_blocking/filter_list_manager.h"

#include "base/files/file_path.h"
#include "base/files/file_util.h"
#include "base/json/json_writer.h"
#include "base/logging.h"
#include "base/path_service.h"
#include "base/strings/string_split.h"
#include "base/strings/string_util.h"
#include "base/time/time.h"
#include "chrome/common/chrome_paths.h"
#include "services/network/public/cpp/resource_request.h"
#include "services/network/public/cpp/simple_url_loader.h"

namespace content_blocking {

namespace {

// Update interval for filter lists (24 hours)
constexpr base::TimeDelta kUpdateInterval = base::Hours(24);

// Maximum size for downloaded filter lists (50MB)
constexpr size_t kMaxFilterListSize = 50 * 1024 * 1024;

// Check if a domain matches a domain filter
bool DomainMatches(const std::string& domain, const std::string& filter) {
  if (filter.empty()) return true;
  
  // Exact match
  if (domain == filter) return true;
  
  // Subdomain match (filter starts with .)
  if (filter[0] == '.' && base::EndsWith(domain, filter)) {
    return true;
  }
  
  // Parent domain match
  if (domain.length() > filter.length() && 
      domain.substr(domain.length() - filter.length() - 1) == "." + filter) {
    return true;
  }
  
  return false;
}

// Convert resource type string to internal format
std::string NormalizeResourceType(const std::string& type) {
  if (type == "main_frame" || type == "document") return "document";
  if (type == "sub_frame" || type == "subdocument") return "subdocument";
  if (type == "stylesheet") return "stylesheet";
  if (type == "script") return "script";
  if (type == "image") return "image";
  if (type == "font") return "font";
  if (type == "object" || type == "plugin") return "object";
  if (type == "xmlhttprequest" || type == "xhr") return "xmlhttprequest";
  if (type == "ping") return "ping";
  if (type == "websocket") return "websocket";
  if (type == "webrtc") return "webrtc";
  return "other";
}

}  // namespace

// AdBlockRule implementation
AdBlockRule::AdBlockRule(const std::string& rule_text) 
    : type_(kComment), is_exception_(false), is_third_party_(false), 
      case_sensitive_(false), is_regex_(false) {
  ParseRule(rule_text);
}

AdBlockRule::~AdBlockRule() = default;

bool AdBlockRule::ParseRule(const std::string& rule_text) {
  rule_text_ = rule_text;
  
  // Skip empty lines and comments
  if (rule_text.empty() || rule_text[0] == '!') {
    type_ = kComment;
    return false;
  }
  
  // Exception rules start with @@
  if (base::StartsWith(rule_text, "@@")) {
    is_exception_ = true;
    ParseNetworkFilter(rule_text.substr(2));
    return true;
  }
  
  // Element hiding rules contain ##
  if (rule_text.find("##") != std::string::npos) {
    ParseElementHidingRule(rule_text);
    return true;
  }
  
  // Element hiding exception rules contain #@#
  if (rule_text.find("#@#") != std::string::npos) {
    is_exception_ = true;
    ParseElementHidingRule(rule_text);
    return true;
  }
  
  // Network filter
  ParseNetworkFilter(rule_text);
  return true;
}

void AdBlockRule::ParseNetworkFilter(const std::string& rule) {
  type_ = kNetworkFilter;
  
  std::string working_rule = rule;
  
  // Split rule and options
  size_t options_pos = working_rule.find('$');
  if (options_pos != std::string::npos) {
    ParseOptions(working_rule.substr(options_pos + 1));
    working_rule = working_rule.substr(0, options_pos);
  }
  
  pattern_ = working_rule;
  
  // Check for regex pattern
  if (pattern_.length() > 2 && pattern_[0] == '/' && 
      pattern_.back() == '/') {
    is_regex_ = true;
    pattern_ = pattern_.substr(1, pattern_.length() - 2);
  }
}

void AdBlockRule::ParseElementHidingRule(const std::string& rule) {
  type_ = kElementHiding;
  
  size_t separator_pos = rule.find("##");
  if (separator_pos == std::string::npos) {
    separator_pos = rule.find("#@#");
    if (separator_pos != std::string::npos) {
      is_exception_ = true;
      separator_pos += 3;
    }
  } else {
    separator_pos += 2;
  }
  
  if (separator_pos != std::string::npos) {
    // Domain part
    std::string domain_part = rule.substr(0, separator_pos - 2);
    if (!domain_part.empty()) {
      std::vector<std::string> domain_list = base::SplitString(
          domain_part, ",", base::TRIM_WHITESPACE, base::SPLIT_WANT_NONEMPTY);
      
      for (const auto& domain : domain_list) {
        if (domain[0] == '~') {
          excluded_domains_.insert(domain.substr(1));
        } else {
          domains_.insert(domain);
        }
      }
    }
    
    // Selector part
    selector_ = rule.substr(separator_pos);
  }
}

void AdBlockRule::ParseOptions(const std::string& options) {
  std::vector<std::string> option_list = base::SplitString(
      options, ",", base::TRIM_WHITESPACE, base::SPLIT_WANT_NONEMPTY);
  
  for (const auto& option : option_list) {
    if (option == "third-party") {
      is_third_party_ = true;
    } else if (option == "~third-party") {
      is_third_party_ = false;
    } else if (option == "match-case") {
      case_sensitive_ = true;
    } else if (base::StartsWith(option, "domain=")) {
      std::string domain_list = option.substr(7);
      std::vector<std::string> domains = base::SplitString(
          domain_list, "|", base::TRIM_WHITESPACE, base::SPLIT_WANT_NONEMPTY);
      
      for (const auto& domain : domains) {
        if (domain[0] == '~') {
          excluded_domains_.insert(domain.substr(1));
        } else {
          domains_.insert(domain);
        }
      }
    } else if (base::StartsWith(option, "redirect=")) {
      redirect_url_ = option.substr(9);
    } else {
      // Resource type options
      bool exclude = false;
      std::string type = option;
      if (type[0] == '~') {
        exclude = true;
        type = type.substr(1);
      }
      
      if (!exclude) {
        resource_types_.insert(NormalizeResourceType(type));
      }
    }
  }
}

bool AdBlockRule::Matches(const GURL& url,
                         const GURL& document_url,
                         const std::string& resource_type,
                         bool is_third_party) const {
  if (type_ != kNetworkFilter && type_ != kException) {
    return false;
  }
  
  // Check third-party option
  if (is_third_party_ && !is_third_party) {
    return false;
  }
  
  // Check resource types
  if (!resource_types_.empty()) {
    std::string normalized_type = NormalizeResourceType(resource_type);
    if (resource_types_.find(normalized_type) == resource_types_.end()) {
      return false;
    }
  }
  
  // Check domain restrictions
  if (!domains_.empty() || !excluded_domains_.empty()) {
    std::string domain = document_url.host();
    
    // Check excluded domains
    for (const auto& excluded : excluded_domains_) {
      if (DomainMatches(domain, excluded)) {
        return false;
      }
    }
    
    // Check allowed domains
    if (!domains_.empty()) {
      bool domain_matches = false;
      for (const auto& allowed : domains_) {
        if (DomainMatches(domain, allowed)) {
          domain_matches = true;
          break;
        }
      }
      if (!domain_matches) {
        return false;
      }
    }
  }
  
  // Pattern matching
  std::string url_string = url.spec();
  if (!case_sensitive_) {
    url_string = base::ToLowerASCII(url_string);
    std::string lower_pattern = base::ToLowerASCII(pattern_);
    return url_string.find(lower_pattern) != std::string::npos;
  }
  
  return url_string.find(pattern_) != std::string::npos;
}

// FilterListManager implementation
FilterListManager::FilterListManager() {
  LoadFromDisk();
  StartUpdateTimer();
}

FilterListManager::~FilterListManager() = default;

void FilterListManager::AddFilterList(const std::string& name, 
                                     const std::string& url, 
                                     bool enabled) {
  GURL gurl(url);
  if (!gurl.is_valid()) {
    LOG(ERROR) << "Invalid URL for filter list: " << url;
    return;
  }
  
  filter_lists_[name] = FilterList(name, gurl, enabled);
  
  if (enabled) {
    DownloadFilterList(name);
  }
  
  SaveToDisk();
}

void FilterListManager::RemoveFilterList(const std::string& name) {
  auto it = filter_lists_.find(name);
  if (it != filter_lists_.end()) {
    // Remove associated rules
    // TODO: Implement rule removal by source
    
    filter_lists_.erase(it);
    SaveToDisk();
  }
}

void FilterListManager::SetFilterListEnabled(const std::string& name, bool enabled) {
  auto it = filter_lists_.find(name);
  if (it != filter_lists_.end()) {
    it->second.enabled = enabled;
    
    if (enabled) {
      DownloadFilterList(name);
    } else {
      // TODO: Remove rules from this list
    }
    
    SaveToDisk();
  }
}

std::vector<FilterList> FilterListManager::GetFilterLists() const {
  std::vector<FilterList> result;
  for (const auto& pair : filter_lists_) {
    result.push_back(pair.second);
  }
  return result;
}

void FilterListManager::AddCustomRule(const std::string& rule_text) {
  if (std::find(custom_rules_.begin(), custom_rules_.end(), rule_text) != 
      custom_rules_.end()) {
    return; // Already exists
  }
  
  custom_rules_.push_back(rule_text);
  
  auto rule = std::make_unique<AdBlockRule>(rule_text);
  IndexRule(std::move(rule));
  
  SaveToDisk();
}

void FilterListManager::RemoveCustomRule(const std::string& rule_text) {
  auto it = std::find(custom_rules_.begin(), custom_rules_.end(), rule_text);
  if (it != custom_rules_.end()) {
    custom_rules_.erase(it);
    
    // TODO: Remove rule from indexes
    
    SaveToDisk();
  }
}

std::vector<std::string> FilterListManager::GetCustomRules() const {
  return custom_rules_;
}

void FilterListManager::UpdateAllLists() {
  for (const auto& pair : filter_lists_) {
    if (pair.second.enabled) {
      DownloadFilterList(pair.first);
    }
  }
}

const AdBlockRule* FilterListManager::FindMatchingRule(
    const GURL& url,
    const GURL& document_url,
    const std::string& resource_type,
    bool is_third_party) const {
  
  // Check exception rules first
  for (const auto& rule : exception_rules_) {
    if (rule->Matches(url, document_url, resource_type, is_third_party)) {
      return rule.get();
    }
  }
  
  // Check blocking rules
  for (const auto& rule : network_rules_) {
    if (rule->Matches(url, document_url, resource_type, is_third_party)) {
      return rule.get();
    }
  }
  
  return nullptr;
}

std::string FilterListManager::GetElementHidingCSS(const std::string& domain) const {
  std::string css;
  
  for (const auto& rule : element_hiding_rules_) {
    if (rule->GetType() == AdBlockRule::kElementHiding && !rule->IsException()) {
      // Check if rule applies to this domain
      // TODO: Implement proper domain matching for element hiding rules
      if (!rule->GetSelector().empty()) {
        if (!css.empty()) css += ", ";
        css += rule->GetSelector();
      }
    }
  }
  
  if (!css.empty()) {
    css = css + " { display: none !important; }";
  }
  
  return css;
}

void FilterListManager::DownloadFilterList(const std::string& name) {
  auto it = filter_lists_.find(name);
  if (it == filter_lists_.end()) {
    return;
  }
  
  // Check if already downloading
  if (active_downloads_.find(name) != active_downloads_.end()) {
    return;
  }
  
  auto request = std::make_unique<network::ResourceRequest>();
  request->url = it->second.url;
  request->method = "GET";
  request->credentials_mode = network::mojom::CredentialsMode::kOmit;
  
  auto loader = network::SimpleURLLoader::Create(std::move(request),
      MISSING_TRAFFIC_ANNOTATION);
  loader->SetRetryOptions(3, network::SimpleURLLoader::RETRY_ON_5XX);
  
  auto* loader_ptr = loader.get();
  active_downloads_[name] = std::move(loader);
  
  // TODO: Get proper URLLoaderFactory
  // loader_ptr->DownloadToString(
  //     url_loader_factory_.get(),
  //     base::BindOnce(&FilterListManager::OnFilterListDownloaded,
  //                    weak_factory_.GetWeakPtr(), name),
  //     kMaxFilterListSize);
}

void FilterListManager::OnFilterListDownloaded(
    const std::string& name,
    std::unique_ptr<std::string> response_body) {
  
  active_downloads_.erase(name);
  
  if (!response_body) {
    LOG(ERROR) << "Failed to download filter list: " << name;
    return;
  }
  
  ParseFilterList(name, *response_body);
  SaveFilterListToDisk(name, *response_body);
  
  auto it = filter_lists_.find(name);
  if (it != filter_lists_.end()) {
    it->second.last_updated = base::Time::Now();
  }
  
  SaveToDisk();
}

void FilterListManager::ParseFilterList(const std::string& name, 
                                       const std::string& content) {
  std::vector<std::string> lines = base::SplitString(
      content, "\n", base::TRIM_WHITESPACE, base::SPLIT_WANT_ALL);
  
  size_t rule_count = 0;
  
  for (const auto& line : lines) {
    if (line.empty() || line[0] == '!') {
      continue; // Skip comments and empty lines
    }
    
    auto rule = std::make_unique<AdBlockRule>(line);
    if (rule->GetType() != AdBlockRule::kComment) {
      IndexRule(std::move(rule));
      rule_count++;
    }
  }
  
  auto it = filter_lists_.find(name);
  if (it != filter_lists_.end()) {
    it->second.rule_count = rule_count;
  }
  
  LOG(INFO) << "Parsed " << rule_count << " rules from " << name;
}

void FilterListManager::IndexRule(std::unique_ptr<AdBlockRule> rule) {
  switch (rule->GetType()) {
    case AdBlockRule::kNetworkFilter:
      if (rule->IsException()) {
        exception_rules_.push_back(std::move(rule));
      } else {
        network_rules_.push_back(std::move(rule));
      }
      break;
    case AdBlockRule::kElementHiding:
      element_hiding_rules_.push_back(std::move(rule));
      break;
    default:
      break;
  }
}

void FilterListManager::LoadFromDisk() {
  // TODO: Implement persistence loading
}

void FilterListManager::SaveToDisk() {
  // TODO: Implement persistence saving
}

void FilterListManager::StartUpdateTimer() {
  update_timer_.Start(FROM_HERE, kUpdateInterval, this,
                     &FilterListManager::OnUpdateTimer);
}

void FilterListManager::OnUpdateTimer() {
  UpdateAllLists();
}

size_t FilterListManager::GetTotalRuleCount() const {
  return network_rules_.size() + element_hiding_rules_.size() + 
         exception_rules_.size();
}

size_t FilterListManager::GetEnabledRuleCount() const {
  // TODO: Count only enabled rules
  return GetTotalRuleCount();
}

}  // namespace content_blocking