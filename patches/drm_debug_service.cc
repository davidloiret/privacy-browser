// Copyright 2024 Privacy Browser Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/media/drm_debug_service.h"

#include <algorithm>
#include <iomanip>
#include <sstream>

#include "base/base64.h"
#include "base/files/file_util.h"
#include "base/json/json_writer.h"
#include "base/logging.h"
#include "base/strings/string_util.h"
#include "chrome/browser/profiles/profile.h"
#include "components/prefs/pref_service.h"
#include "crypto/sha2.h"

namespace drm_debug {

namespace {
// Preference keys
const char kDrmDebugEnabledPref[] = "privacy_browser.drm_debug.enabled";
const char kDrmDebugOutputDirPref[] = "privacy_browser.drm_debug.output_dir";

const char* GetFileExtension(ContentType type) {
  switch (type) {
    case ContentType::kAudio: return ".audio";
    case ContentType::kVideo: return ".video";
    case ContentType::kLicense: return ".license";
    case ContentType::kKeyData: return ".key";
    default: return ".data";
  }
}

std::string ContentTypeToString(ContentType type) {
  switch (type) {
    case ContentType::kAudio: return "audio";
    case ContentType::kVideo: return "video";
    case ContentType::kLicense: return "license";
    case ContentType::kKeyData: return "key";
    default: return "unknown";
  }
}
}  // namespace

DrmDebugService::DrmDebugService(Profile* profile)
    : profile_(profile), enabled_(false), total_captured_size_(0) {
  Initialize();
}

DrmDebugService::~DrmDebugService() = default;

void DrmDebugService::Initialize() {
  LoadSettings();
  if (output_directory_.empty()) {
    output_directory_ = profile_->GetPath().Append("drm_debug_captures");
  }
  if (!base::DirectoryExists(output_directory_)) {
    base::CreateDirectory(output_directory_);
  }
  LOG(INFO) << "DRM Debug Service initialized";
}

void DrmDebugService::SetEnabled(bool enabled) {
  enabled_ = enabled;
  SaveSettings();
  LOG(INFO) << "DRM Debug " << (enabled ? "enabled" : "disabled");
}

void DrmDebugService::CaptureDecryptedBuffer(
    const std::string& session_id,
    const std::string& key_id,
    const media::DecoderBuffer& buffer,
    ContentType type,
    const GURL& source_url) {
  
  if (!enabled_ || !ShouldCaptureType(type)) return;
  
  const uint8_t* data = buffer.data();
  size_t size = buffer.data_size();
  if (!data || size == 0) return;
  
  CapturedContent content(type, source_url.spec());
  content.session_id = session_id;
  content.size_bytes = size;
  content.file_path = GenerateUniqueFilePath(type, session_id, GetFileExtension(type));
  
  if (WriteContentToFile(content.file_path, data, size, CaptureFormat::kRaw)) {
    total_captured_size_ += size;
    captured_content_.push_back(content);
    
    for (auto& observer : observers_) {
      observer.OnContentCaptured(content);
    }
    
    LOG(INFO) << "Captured " << ContentTypeToString(type) << ": " << size << " bytes";
  }
}

void DrmDebugService::CaptureLicenseData(
    const std::string& session_id,
    const std::vector<uint8_t>& license_data,
    const GURL& license_url) {
  
  if (!enabled_) return;
  
  CapturedContent content(ContentType::kLicense, license_url.spec());
  content.session_id = session_id;
  content.size_bytes = license_data.size();
  content.file_path = GenerateUniqueFilePath(ContentType::kLicense, session_id, ".license");
  
  if (WriteContentToFile(content.file_path, license_data.data(), 
                        license_data.size(), CaptureFormat::kBase64)) {
    captured_content_.push_back(content);
    LOG(INFO) << "Captured license: " << license_data.size() << " bytes";
  }
}

void DrmDebugService::RegisterDrmSession(const std::string& session_id,
                                        const std::string& key_system,
                                        const GURL& media_url) {
  DrmSessionInfo session(session_id, key_system);
  session.media_url = media_url;
  active_sessions_[session_id] = session;
  
  for (auto& observer : observers_) {
    observer.OnDrmSessionCreated(session);
  }
}

bool DrmDebugService::ShouldCaptureType(ContentType type) const {
  return std::find(capture_types_.begin(), capture_types_.end(), type) != 
         capture_types_.end();
}

base::FilePath DrmDebugService::GenerateUniqueFilePath(
    ContentType type, const std::string& session_id, const std::string& extension) const {
  std::string base_name = ContentTypeToString(type);
  if (!session_id.empty()) {
    base_name += "_" + session_id.substr(0, 8);
  }
  base_name += "_" + base::NumberToString(base::Time::Now().ToTimeT());
  return output_directory_.AppendASCII(base_name + extension);
}

bool DrmDebugService::WriteContentToFile(const base::FilePath& file_path,
                                        const uint8_t* data, size_t size,
                                        CaptureFormat format) const {
  switch (format) {
    case CaptureFormat::kRaw:
      return base::WriteFile(file_path, reinterpret_cast<const char*>(data), size) == static_cast<int>(size);
    case CaptureFormat::kBase64: {
      std::string encoded;
      base::Base64Encode(base::span<const uint8_t>(data, size), &encoded);
      return base::WriteFile(file_path, encoded);
    }
    default:
      return base::WriteFile(file_path, reinterpret_cast<const char*>(data), size) == static_cast<int>(size);
  }
}

void DrmDebugService::LoadSettings() {
  PrefService* prefs = profile_->GetPrefs();
  enabled_ = prefs->GetBoolean(kDrmDebugEnabledPref);
  std::string output_dir = prefs->GetString(kDrmDebugOutputDirPref);
  if (!output_dir.empty()) {
    output_directory_ = base::FilePath::FromUTF8Unsafe(output_dir);
  }
}

void DrmDebugService::SaveSettings() {
  PrefService* prefs = profile_->GetPrefs();
  prefs->SetBoolean(kDrmDebugEnabledPref, enabled_);
  prefs->SetString(kDrmDebugOutputDirPref, output_directory_.AsUTF8Unsafe());
}

// Utility functions
namespace debug_utils {
std::string GenerateContentFingerprint(const uint8_t* data, size_t size) {
  return crypto::SHA256HashString(std::string(reinterpret_cast<const char*>(data), size));
}
}  // namespace debug_utils

}  // namespace drm_debug