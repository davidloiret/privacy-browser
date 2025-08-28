// Copyright 2024 Privacy Browser Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef MEDIA_CDM_WIDEVINE_DEBUG_H_
#define MEDIA_CDM_WIDEVINE_DEBUG_H_

#include <memory>
#include <string>
#include <vector>

#include "base/files/file_path.h"
#include "url/gurl.h"

namespace media {

// Widevine-specific debugging functionality
class WidevineDebugInterface {
 public:
  virtual ~WidevineDebugInterface() = default;

  // Called when Widevine license is received
  virtual void OnWidevineLicenseReceived(
      const std::string& session_id,
      const std::vector<uint8_t>& license_data,
      const GURL& license_server_url) {}

  // Called when content keys are extracted
  virtual void OnWidevineKeysExtracted(
      const std::string& session_id,
      const std::vector<std::pair<std::string, std::vector<uint8_t>>>& keys) {}

  // Called when encrypted content is about to be decrypted
  virtual void OnWidevineDecryptBegin(
      const std::string& session_id,
      const std::string& key_id,
      const std::vector<uint8_t>& encrypted_data) {}

  // Called after content has been decrypted
  virtual void OnWidevineDecryptComplete(
      const std::string& session_id,
      const std::string& key_id,
      const std::vector<uint8_t>& decrypted_data) {}

  // Called when PSSH (Protection System Specific Header) data is processed
  virtual void OnWidevinePsshProcessed(
      const std::vector<uint8_t>& pssh_data,
      const GURL& media_url) {}
};

// Manager for Widevine debugging
class WidevineDebugManager {
 public:
  static WidevineDebugManager* GetInstance();

  void SetDebugInterface(std::unique_ptr<WidevineDebugInterface> interface);
  WidevineDebugInterface* GetDebugInterface() const;

  bool IsEnabled() const;
  void SetEnabled(bool enabled);

  // Configure output directory for Widevine debug data
  void SetOutputDirectory(const base::FilePath& directory);
  base::FilePath GetOutputDirectory() const;

 private:
  WidevineDebugManager() = default;
  ~WidevineDebugManager() = default;

  std::unique_ptr<WidevineDebugInterface> debug_interface_;
  bool enabled_ = false;
  base::FilePath output_directory_;
};

}  // namespace media

// Macros for Widevine debugging integration
#define WIDEVINE_DEBUG_LICENSE_RECEIVED(session_id, license_data, url) \
  do { \
    auto* debug_mgr = media::WidevineDebugManager::GetInstance(); \
    if (debug_mgr->IsEnabled() && debug_mgr->GetDebugInterface()) { \
      debug_mgr->GetDebugInterface()->OnWidevineLicenseReceived(session_id, license_data, url); \
    } \
  } while(0)

#define WIDEVINE_DEBUG_KEYS_EXTRACTED(session_id, keys) \
  do { \
    auto* debug_mgr = media::WidevineDebugManager::GetInstance(); \
    if (debug_mgr->IsEnabled() && debug_mgr->GetDebugInterface()) { \
      debug_mgr->GetDebugInterface()->OnWidevineKeysExtracted(session_id, keys); \
    } \
  } while(0)

#define WIDEVINE_DEBUG_DECRYPT_BEGIN(session_id, key_id, encrypted_data) \
  do { \
    auto* debug_mgr = media::WidevineDebugManager::GetInstance(); \
    if (debug_mgr->IsEnabled() && debug_mgr->GetDebugInterface()) { \
      debug_mgr->GetDebugInterface()->OnWidevineDecryptBegin(session_id, key_id, encrypted_data); \
    } \
  } while(0)

#define WIDEVINE_DEBUG_DECRYPT_COMPLETE(session_id, key_id, decrypted_data) \
  do { \
    auto* debug_mgr = media::WidevineDebugManager::GetInstance(); \
    if (debug_mgr->IsEnabled() && debug_mgr->GetDebugInterface()) { \
      debug_mgr->GetDebugInterface()->OnWidevineDecryptComplete(session_id, key_id, decrypted_data); \
    } \
  } while(0)

#endif  // MEDIA_CDM_WIDEVINE_DEBUG_H_