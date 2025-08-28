// Copyright 2024 Privacy Browser Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/content_blocking/ad_block_url_loader_throttle.h"

#include "base/logging.h"
#include "base/strings/string_util.h"
#include "chrome/browser/content_blocking/ad_block_service.h"
#include "content/public/browser/browser_thread.h"
#include "content/public/browser/web_contents.h"
#include "net/base/net_errors.h"
#include "services/network/public/cpp/resource_request.h"
#include "url/gurl.h"
#include "url/url_constants.h"

namespace content_blocking {

namespace {

// Convert network destination to resource type string
std::string DestinationToResourceType(network::mojom::RequestDestination destination) {
  switch (destination) {
    case network::mojom::RequestDestination::kDocument:
      return "main_frame";
    case network::mojom::RequestDestination::kIframe:
      return "sub_frame";
    case network::mojom::RequestDestination::kScript:
      return "script";
    case network::mojom::RequestDestination::kStyle:
      return "stylesheet";
    case network::mojom::RequestDestination::kImage:
      return "image";
    case network::mojom::RequestDestination::kFont:
      return "font";
    case network::mojom::RequestDestination::kObject:
    case network::mojom::RequestDestination::kEmbed:
      return "object";
    case network::mojom::RequestDestination::kXhr:
    case network::mojom::RequestDestination::kFetch:
      return "xmlhttprequest";
    case network::mojom::RequestDestination::kWebSocket:
      return "websocket";
    case network::mojom::RequestDestination::kAudio:
    case network::mojom::RequestDestination::kVideo:
    case network::mojom::RequestDestination::kTrack:
      return "media";
    case network::mojom::RequestDestination::kWorker:
    case network::mojom::RequestDestination::kSharedWorker:
    case network::mojom::RequestDestination::kServiceWorker:
      return "script";
    case network::mojom::RequestDestination::kReport:
      return "ping";
    default:
      return "other";
  }
}

// Check if two URLs are from different origins (third-party)
bool IsThirdParty(const GURL& request_url, const GURL& document_url) {
  if (!request_url.is_valid() || !document_url.is_valid()) {
    return false;
  }
  
  // Same scheme, host, and port = first party
  return request_url.scheme() != document_url.scheme() ||
         request_url.host() != document_url.host() ||
         request_url.EffectiveIntPort() != document_url.EffectiveIntPort();
}

}  // namespace

AdBlockURLLoaderThrottle::AdBlockURLLoaderThrottle(
    base::WeakPtr<AdBlockService> ad_block_service,
    int frame_tree_node_id)
    : ad_block_service_(ad_block_service),
      frame_tree_node_id_(frame_tree_node_id) {
}

AdBlockURLLoaderThrottle::~AdBlockURLLoaderThrottle() = default;

void AdBlockURLLoaderThrottle::WillStartRequest(
    network::ResourceRequest* request,
    bool* defer) {
  DCHECK_CURRENTLY_ON(content::BrowserThread::UI);
  
  if (!ad_block_service_ || !request) {
    return;
  }
  
  if (ShouldBlockRequest(*request)) {
    VLOG(1) << "Blocked request to: " << request->url;
    
    // Block the request by failing it
    delegate_->CancelWithError(net::ERR_BLOCKED_BY_CLIENT);
    return;
  }
}

void AdBlockURLLoaderThrottle::WillRedirectRequest(
    net::RedirectInfo* redirect_info,
    const network::mojom::URLResponseHead& response_head,
    bool* defer,
    std::vector<std::string>* to_be_removed_headers,
    net::HttpRequestHeaders* modified_headers,
    net::HttpRequestHeaders* modified_cors_exempt_headers) {
  
  if (!ad_block_service_ || !redirect_info) {
    return;
  }
  
  // Create a synthetic request for the redirect
  network::ResourceRequest redirect_request;
  redirect_request.url = redirect_info->new_url;
  redirect_request.method = redirect_info->new_method;
  redirect_request.referrer = GURL(redirect_info->new_referrer);
  
  if (ShouldBlockRequest(redirect_request)) {
    VLOG(1) << "Blocked redirect to: " << redirect_info->new_url;
    delegate_->CancelWithError(net::ERR_BLOCKED_BY_CLIENT);
    return;
  }
}

void AdBlockURLLoaderThrottle::WillProcessResponse(
    const GURL& response_url,
    network::mojom::URLResponseHead* response_head,
    bool* defer) {
  // Additional processing could be done here
  // For now, we only block at request time
}

const char* AdBlockURLLoaderThrottle::NameForLoggingWillStartRequest() {
  return "AdBlockURLLoaderThrottle";
}

bool AdBlockURLLoaderThrottle::ShouldBlockRequest(
    const network::ResourceRequest& request) {
  
  if (!ad_block_service_) {
    return false;
  }
  
  // Don't block internal Chrome URLs
  if (request.url.SchemeIs(url::kChromeScheme) ||
      request.url.SchemeIs(url::kChromeUIScheme) ||
      request.url.SchemeIs(url::kDataScheme) ||
      request.url.SchemeIs(url::kBlobScheme)) {
    return false;
  }
  
  // Get document URL
  GURL document_url = GetDocumentUrl();
  if (!document_url.is_valid()) {
    return false;
  }
  
  // Get resource type
  std::string resource_type = GetResourceTypeString(request.destination);
  
  // Check if third-party request
  bool is_third_party = IsThirdPartyRequest(request.url, document_url);
  
  // Query ad-blocking service
  AdBlockResult result = ad_block_service_->ShouldBlockRequest(
      request.url, document_url, resource_type, is_third_party);
  
  return result.decision == AdBlockDecision::kBlock;
}

GURL AdBlockURLLoaderThrottle::GetDocumentUrl() const {
  // Get WebContents from frame tree node ID
  content::WebContents* web_contents = 
      content::WebContents::FromFrameTreeNodeId(frame_tree_node_id_);
  
  if (!web_contents) {
    return GURL();
  }
  
  return web_contents->GetLastCommittedURL();
}

std::string AdBlockURLLoaderThrottle::GetResourceTypeString(
    network::mojom::RequestDestination destination) const {
  return DestinationToResourceType(destination);
}

bool AdBlockURLLoaderThrottle::IsThirdPartyRequest(
    const GURL& request_url, 
    const GURL& document_url) const {
  return IsThirdParty(request_url, document_url);
}

}  // namespace content_blocking