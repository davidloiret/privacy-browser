// Copyright 2024 Privacy Browser Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef MEDIA_CDM_CDM_DEBUG_INTERFACE_H_
#define MEDIA_CDM_CDM_DEBUG_INTERFACE_H_

#include <memory>
#include <string>
#include <vector>

#include "media/base/cdm_context.h"
#include "media/base/decoder_buffer.h"
#include "media/base/decrypt_config.h"

namespace media {

// Debug interface for intercepting CDM operations
class CdmDebugInterface {
 public:
  virtual ~CdmDebugInterface() = default;

  // Called before decryption with encrypted data
  virtual void OnBeforeDecrypt(
      const std::string& session_id,
      const std::string& key_id,
      const scoped_refptr<DecoderBuffer>& encrypted_buffer) {}

  // Called after successful decryption with clear data
  virtual void OnAfterDecrypt(
      const std::string& session_id,
      const std::string& key_id,
      const scoped_refptr<DecoderBuffer>& decrypted_buffer) {}

  // Called when new keys are added to session
  virtual void OnKeysAdded(
      const std::string& session_id,
      const std::vector<std::string>& key_ids) {}

  // Called when license is received
  virtual void OnLicenseReceived(
      const std::string& session_id,
      const std::vector<uint8_t>& license_data) {}
};

// Singleton debug manager for CDM debugging
class CdmDebugManager {
 public:
  static CdmDebugManager* GetInstance();

  void SetDebugInterface(std::unique_ptr<CdmDebugInterface> interface);
  CdmDebugInterface* GetDebugInterface() const;

  bool IsDebuggingEnabled() const;
  void SetDebuggingEnabled(bool enabled);

 private:
  CdmDebugManager() = default;
  ~CdmDebugManager() = default;

  std::unique_ptr<CdmDebugInterface> debug_interface_;
  bool debugging_enabled_ = false;
};

}  // namespace media

// Macros for easy integration into CDM code
#define CDM_DEBUG_BEFORE_DECRYPT(session_id, key_id, buffer) \
  do { \
    auto* debug_mgr = media::CdmDebugManager::GetInstance(); \
    if (debug_mgr->IsDebuggingEnabled() && debug_mgr->GetDebugInterface()) { \
      debug_mgr->GetDebugInterface()->OnBeforeDecrypt(session_id, key_id, buffer); \
    } \
  } while(0)

#define CDM_DEBUG_AFTER_DECRYPT(session_id, key_id, buffer) \
  do { \
    auto* debug_mgr = media::CdmDebugManager::GetInstance(); \
    if (debug_mgr->IsDebuggingEnabled() && debug_mgr->GetDebugInterface()) { \
      debug_mgr->GetDebugInterface()->OnAfterDecrypt(session_id, key_id, buffer); \
    } \
  } while(0)

#define CDM_DEBUG_KEYS_ADDED(session_id, key_ids) \
  do { \
    auto* debug_mgr = media::CdmDebugManager::GetInstance(); \
    if (debug_mgr->IsDebuggingEnabled() && debug_mgr->GetDebugInterface()) { \
      debug_mgr->GetDebugInterface()->OnKeysAdded(session_id, key_ids); \
    } \
  } while(0)

#define CDM_DEBUG_LICENSE_RECEIVED(session_id, license_data) \
  do { \
    auto* debug_mgr = media::CdmDebugManager::GetInstance(); \
    if (debug_mgr->IsDebuggingEnabled() && debug_mgr->GetDebugInterface()) { \
      debug_mgr->GetDebugInterface()->OnLicenseReceived(session_id, license_data); \
    } \
  } while(0)

#endif  // MEDIA_CDM_CDM_DEBUG_INTERFACE_H_