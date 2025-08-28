// Copyright 2024 Privacy Browser Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_MEDIA_DRM_DEBUG_SERVICE_H_
#define CHROME_BROWSER_MEDIA_DRM_DEBUG_SERVICE_H_

#include <memory>
#include <string>
#include <vector>
#include <fstream>

#include "base/files/file_path.h"
#include "base/memory/weak_ptr.h"
#include "base/observer_list.h"
#include "components/keyed_service/core/keyed_service.h"
#include "url/gurl.h"

class Profile;

namespace drm_debug {

// Observer interface for DRM debugging events
class DrmDebugObserver {
 public:
  virtual ~DrmDebugObserver() = default;
  
  // Called when encrypted content is intercepted
  virtual void OnEncryptedContentIntercepted(const GURL& url, 
                                           size_t buffer_size) {}
  
  // Called when decrypted content is saved
  virtual void OnDecryptedContentSaved(const std::string& file_path,
                                     size_t buffer_size) {}
};

// DRM content information for debugging
struct DrmContentInfo {
  GURL source_url;
  std::string session_id;
  std::string key_id;
  std::vector<uint8_t> encrypted_data;
  std::vector<uint8_t> decrypted_data;
  std::string timestamp;
  std::string content_type;
  
  DrmContentInfo() = default;
  DrmContentInfo(const GURL& url, const std::string& session)
      : source_url(url), session_id(session) {}
};

// Main DRM debugging service
class DrmDebugService {
 public:
  explicit DrmDebugService();
  ~DrmDebugService();

  // Enable/disable DRM debugging
  void SetEnabled(bool enabled);
  bool IsEnabled() const { return enabled_; }

  // Set output directory for saved content
  void SetOutputDirectory(const std::string& directory);
  std::string GetOutputDirectory() const { return output_directory_; }

  // Save decrypted content to disk
  bool SaveDecryptedContent(
      const GURL& source_url,
      const std::string& session_id,
      const std::vector<uint8_t>& decrypted_data,
      const std::string& content_type = "video");

  // Get debugging statistics
  size_t GetSavedContentCount() const;

  // Observer management
  void AddObserver(DrmDebugObserver* observer);
  void RemoveObserver(DrmDebugObserver* observer);

 private:
  // Create unique filename for content
  std::string GenerateContentFilename(const GURL& source_url,
                                    const std::string& session_id,
                                    const std::string& content_type);

  bool enabled_;
  std::string output_directory_;
  size_t saved_count_;
  
  std::vector<DrmDebugObserver*> observers_;
};

}  // namespace drm_debug

#endif  // CHROME_BROWSER_MEDIA_DRM_DEBUG_SERVICE_H_