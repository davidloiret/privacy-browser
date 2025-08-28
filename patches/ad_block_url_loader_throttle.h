// Copyright 2024 Privacy Browser Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_CONTENT_BLOCKING_AD_BLOCK_URL_LOADER_THROTTLE_H_
#define CHROME_BROWSER_CONTENT_BLOCKING_AD_BLOCK_URL_LOADER_THROTTLE_H_

#include "base/memory/weak_ptr.h"
#include "third_party/blink/public/common/loader/url_loader_throttle.h"

class GURL;

namespace content_blocking {

class AdBlockService;

// URLLoaderThrottle that blocks requests based on ad-blocking rules
class AdBlockURLLoaderThrottle : public blink::URLLoaderThrottle {
 public:
  explicit AdBlockURLLoaderThrottle(
      base::WeakPtr<AdBlockService> ad_block_service,
      int frame_tree_node_id);
  
  ~AdBlockURLLoaderThrottle() override;

  // blink::URLLoaderThrottle implementation:
  void WillStartRequest(network::ResourceRequest* request,
                       bool* defer) override;
  void WillRedirectRequest(
      net::RedirectInfo* redirect_info,
      const network::mojom::URLResponseHead& response_head,
      bool* defer,
      std::vector<std::string>* to_be_removed_headers,
      net::HttpRequestHeaders* modified_headers,
      net::HttpRequestHeaders* modified_cors_exempt_headers) override;
  void WillProcessResponse(const GURL& response_url,
                          network::mojom::URLResponseHead* response_head,
                          bool* defer) override;
  const char* NameForLoggingWillStartRequest() override;

 private:
  // Check if request should be blocked
  bool ShouldBlockRequest(const network::ResourceRequest& request);
  
  // Get the document URL for the request
  GURL GetDocumentUrl() const;
  
  // Get resource type string
  std::string GetResourceTypeString(
      network::mojom::RequestDestination destination) const;
  
  // Check if request is third-party
  bool IsThirdPartyRequest(const GURL& request_url, const GURL& document_url) const;

  base::WeakPtr<AdBlockService> ad_block_service_;
  int frame_tree_node_id_;
  
  base::WeakPtrFactory<AdBlockURLLoaderThrottle> weak_factory_{this};
};

}  // namespace content_blocking

#endif  // CHROME_BROWSER_CONTENT_BLOCKING_AD_BLOCK_URL_LOADER_THROTTLE_H_