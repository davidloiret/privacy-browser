// Copyright 2024 Privacy Browser Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/media/universal_drm_debug_service.h"

#include <algorithm>
#include <iomanip>
#include <sstream>

#include "base/base64.h"
#include "base/files/file_util.h"
#include "base/json/json_writer.h"
#include "base/logging.h"
#include "base/strings/string_util.h"
#include "base/time/time.h"
#include "chrome/browser/profiles/profile.h"
#include "components/prefs/pref_service.h"
#include "crypto/sha2.h"

namespace universal_drm_debug {

namespace {

// Preference keys for universal DRM debugging
const char kUniversalDrmDebugEnabledPref[] = "privacy_browser.universal_drm_debug.enabled";
const char kUniversalDrmDebugOutputDirPref[] = "privacy_browser.universal_drm_debug.output_dir";
const char kUniversalDrmDebugEnabledTypesPref[] = "privacy_browser.universal_drm_debug.enabled_types";

// Default settings
const char kDefaultDebugDirectory[] = "/tmp/universal_drm_debug";
const size_t kDefaultMaxFileSize = 100 * 1024 * 1024;  // 100MB
const size_t kDefaultMaxFiles = 1000;

// DRM type to string mapping
std::string DrmTypeToString(DrmType type) {
  switch (type) {
    case DrmType::kWidevine: return "widevine";
    case DrmType::kPlayReady: return "playready";
    case DrmType::kFairPlay: return "fairplay";
    case DrmType::kClearKey: return "clearkey";
    case DrmType::kWebRTC: return "webrtc";
    case DrmType::kScreenShare: return "screenshare";
    case DrmType::kLiveStream: return "livestream";
    case DrmType::kEncryptedMedia: return "encrypted_media";
    case DrmType::kPrimeVideo: return "primevideo";
    case DrmType::kNetflix: return "netflix";
    case DrmType::kDisneyPlus: return "disneyplus";
    case DrmType::kYouTube: return "youtube";
    case DrmType::kSpotify: return "spotify";
    case DrmType::kHulu: return "hulu";
    case DrmType::kGeneric: return "generic";
    default: return "unknown";
  }
}

// Content type to string mapping
std::string ContentTypeToString(ContentType type) {
  switch (type) {
    case ContentType::kVideo: return "video";
    case ContentType::kAudio: return "audio";
    case ContentType::kSubtitle: return "subtitle";
    case ContentType::kManifest: return "manifest";
    case ContentType::kLicense: return "license";
    case ContentType::kKey: return "key";
    case ContentType::kCertificate: return "certificate";
    case ContentType::kChallenge: return "challenge";
    case ContentType::kWebRTCVideo: return "webrtc_video";
    case ContentType::kWebRTCAudio: return "webrtc_audio";
    case ContentType::kScreenCapture: return "screen_capture";
    case ContentType::kLiveVideo: return "live_video";
    case ContentType::kLiveAudio: return "live_audio";
    case ContentType::kEncryptedData: return "encrypted_data";
    case ContentType::kDecryptedData: return "decrypted_data";
    case ContentType::kMetadata: return "metadata";
    default: return "unknown";
  }
}

// Get file extension based on content type and format
std::string GetFileExtension(ContentType type, CaptureFormat format) {
  switch (format) {
    case CaptureFormat::kH264: return ".h264";
    case CaptureFormat::kH265: return ".h265";
    case CaptureFormat::kVP8: return ".vp8";
    case CaptureFormat::kVP9: return ".vp9";
    case CaptureFormat::kAV1: return ".av1";
    case CaptureFormat::kAAC: return ".aac";
    case CaptureFormat::kMP3: return ".mp3";
    case CaptureFormat::kOpus: return ".opus";
    case CaptureFormat::kFLAC: return ".flac";
    case CaptureFormat::kMP4: return ".mp4";
    case CaptureFormat::kWebM: return ".webm";
    case CaptureFormat::kMKV: return ".mkv";
    case CaptureFormat::kJSON: return ".json";
    case CaptureFormat::kXML: return ".xml";
    case CaptureFormat::kBase64: return ".b64";
    case CaptureFormat::kHex: return ".hex";
    default:
      switch (type) {
        case ContentType::kVideo: return ".video";
        case ContentType::kAudio: return ".audio";
        case ContentType::kLicense: return ".license";
        case ContentType::kKey: return ".key";
        case ContentType::kCertificate: return ".cert";
        default: return ".bin";
      }
  }
}

}  // namespace

UniversalDrmDebugService::UniversalDrmDebugService(Profile* profile)
    : profile_(profile),
      enabled_(false),
      max_file_size_(kDefaultMaxFileSize),
      max_files_(kDefaultMaxFiles),
      total_captured_size_(0) {
  Initialize();
}

UniversalDrmDebugService::~UniversalDrmDebugService() = default;

void UniversalDrmDebugService::Shutdown() {
  SaveSettings();
  observers_.Clear();
}

void UniversalDrmDebugService::Initialize() {
  LoadSettings();
  
  // Set default output directory
  if (output_directory_.empty()) {
    output_directory_ = base::FilePath(kDefaultDebugDirectory);
  }
  
  // Ensure output directory exists
  if (!base::DirectoryExists(output_directory_)) {
    base::CreateDirectory(output_directory_);
  }
  
  // Enable all DRM types by default
  if (enabled_drm_types_.empty()) {
    enabled_drm_types_[DrmType::kWidevine] = true;
    enabled_drm_types_[DrmType::kPlayReady] = true;
    enabled_drm_types_[DrmType::kFairPlay] = true;
    enabled_drm_types_[DrmType::kClearKey] = true;
    enabled_drm_types_[DrmType::kWebRTC] = true;
    enabled_drm_types_[DrmType::kScreenShare] = true;
    enabled_drm_types_[DrmType::kLiveStream] = true;
    enabled_drm_types_[DrmType::kEncryptedMedia] = true;
    enabled_drm_types_[DrmType::kPrimeVideo] = true;
    enabled_drm_types_[DrmType::kNetflix] = true;
    enabled_drm_types_[DrmType::kDisneyPlus] = true;
    enabled_drm_types_[DrmType::kYouTube] = true;
    enabled_drm_types_[DrmType::kSpotify] = true;
    enabled_drm_types_[DrmType::kHulu] = true;
    enabled_drm_types_[DrmType::kGeneric] = true;
  }
  
  // Enable all content types by default
  if (enabled_content_types_.empty()) {
    enabled_content_types_ = {
      ContentType::kVideo, ContentType::kAudio, ContentType::kSubtitle,
      ContentType::kManifest, ContentType::kLicense, ContentType::kKey,
      ContentType::kCertificate, ContentType::kChallenge,
      ContentType::kWebRTCVideo, ContentType::kWebRTCAudio,
      ContentType::kScreenCapture, ContentType::kLiveVideo,
      ContentType::kLiveAudio, ContentType::kEncryptedData,
      ContentType::kDecryptedData, ContentType::kMetadata
    };
  }
  
  // Initialize I/O thread for background operations
  io_thread_ = std::make_unique<base::Thread>("UniversalDrmDebugIO");
  io_thread_->Start();
  
  LOG(INFO) << "Universal DRM Debug Service initialized. Output: " 
            << output_directory_.AsUTF8Unsafe();
}

void UniversalDrmDebugService::SetEnabled(bool enabled) {
  if (enabled_ == enabled) return;
  
  enabled_ = enabled;
  SaveSettings();
  
  LOG(INFO) << "Universal DRM debugging " << (enabled ? "enabled" : "disabled");
}

void UniversalDrmDebugService::SetDrmTypeEnabled(DrmType type, bool enabled) {
  enabled_drm_types_[type] = enabled;
  SaveSettings();
  
  LOG(INFO) << "DRM type " << DrmTypeToString(type) << " " 
            << (enabled ? "enabled" : "disabled");
}

bool UniversalDrmDebugService::IsDrmTypeEnabled(DrmType type) const {
  auto it = enabled_drm_types_.find(type);
  return it != enabled_drm_types_.end() && it->second;
}

void UniversalDrmDebugService::CaptureWidevineContent(
    const std::string& session_id,
    const std::vector<uint8_t>& data,
    ContentType type,
    const GURL& source_url) {
  
  if (!enabled_ || !IsDrmTypeEnabled(DrmType::kWidevine)) return;
  
  CapturedContent content;
  content.content_type = type;
  content.drm_type = DrmType::kWidevine;
  content.session_id = session_id;
  content.source_url = source_url;
  content.size_bytes = data.size();
  content.timestamp = base::Time::Now();
  content.format = DetermineOptimalFormat(type, DrmType::kWidevine, data);
  content.codec_info = "Widevine protected content";
  
  if (SaveContentToDisk(content, data)) {
    captured_content_.push_back(content);
    capture_stats_by_drm_[DrmType::kWidevine]++;
    capture_stats_by_content_[type]++;
    total_captured_size_ += data.size();
    NotifyObservers(content);
    
    LOG(INFO) << "Captured Widevine " << ContentTypeToString(type) 
              << ": " << data.size() << " bytes";
  }
}

void UniversalDrmDebugService::CapturePlayReadyContent(
    const std::string& session_id,
    const std::vector<uint8_t>& data,
    ContentType type,
    const GURL& source_url) {
  
  if (!enabled_ || !IsDrmTypeEnabled(DrmType::kPlayReady)) return;
  
  CapturedContent content;
  content.content_type = type;
  content.drm_type = DrmType::kPlayReady;
  content.session_id = session_id;
  content.source_url = source_url;
  content.size_bytes = data.size();
  content.timestamp = base::Time::Now();
  content.format = DetermineOptimalFormat(type, DrmType::kPlayReady, data);
  content.codec_info = "PlayReady protected content";
  
  if (SaveContentToDisk(content, data)) {
    captured_content_.push_back(content);
    capture_stats_by_drm_[DrmType::kPlayReady]++;
    capture_stats_by_content_[type]++;
    total_captured_size_ += data.size();
    NotifyObservers(content);
    
    LOG(INFO) << "Captured PlayReady " << ContentTypeToString(type) 
              << ": " << data.size() << " bytes";
  }
}

void UniversalDrmDebugService::CaptureFairPlayContent(
    const std::string& session_id,
    const std::vector<uint8_t>& data,
    ContentType type,
    const GURL& source_url) {
  
  if (!enabled_ || !IsDrmTypeEnabled(DrmType::kFairPlay)) return;
  
  CapturedContent content;
  content.content_type = type;
  content.drm_type = DrmType::kFairPlay;
  content.session_id = session_id;
  content.source_url = source_url;
  content.size_bytes = data.size();
  content.timestamp = base::Time::Now();
  content.format = DetermineOptimalFormat(type, DrmType::kFairPlay, data);
  content.codec_info = "FairPlay protected content";
  
  if (SaveContentToDisk(content, data)) {
    captured_content_.push_back(content);
    capture_stats_by_drm_[DrmType::kFairPlay]++;
    capture_stats_by_content_[type]++;
    total_captured_size_ += data.size();
    NotifyObservers(content);
    
    LOG(INFO) << "Captured FairPlay " << ContentTypeToString(type) 
              << ": " << data.size() << " bytes";
  }
}

void UniversalDrmDebugService::CaptureWebRTCStream(
    const std::string& stream_id,
    const std::vector<uint8_t>& data,
    ContentType type,
    const GURL& source_url) {
  
  if (!enabled_ || !IsDrmTypeEnabled(DrmType::kWebRTC)) return;
  
  CapturedContent content;
  content.content_type = type;
  content.drm_type = DrmType::kWebRTC;
  content.session_id = stream_id;
  content.source_url = source_url;
  content.size_bytes = data.size();
  content.timestamp = base::Time::Now();
  content.format = DetermineOptimalFormat(type, DrmType::kWebRTC, data);
  content.codec_info = "WebRTC stream content";
  
  // WebRTC streams are typically unencrypted at capture point
  if (SaveContentToDisk(content, data)) {
    captured_content_.push_back(content);
    capture_stats_by_drm_[DrmType::kWebRTC]++;
    capture_stats_by_content_[type]++;
    total_captured_size_ += data.size();
    NotifyObservers(content);
    
    // Notify specific WebRTC observer
    for (auto& observer : observers_) {
      observer.OnWebRTCStreamCaptured(stream_id, type, data.size());
    }
    
    LOG(INFO) << "Captured WebRTC " << ContentTypeToString(type) 
              << ": " << data.size() << " bytes";
  }
}

void UniversalDrmDebugService::CaptureScreenShare(
    const std::string& session_id,
    const std::vector<uint8_t>& data,
    const GURL& source_url) {
  
  if (!enabled_ || !IsDrmTypeEnabled(DrmType::kScreenShare)) return;
  
  CapturedContent content;
  content.content_type = ContentType::kScreenCapture;
  content.drm_type = DrmType::kScreenShare;
  content.session_id = session_id;
  content.source_url = source_url;
  content.size_bytes = data.size();
  content.timestamp = base::Time::Now();
  content.format = DetermineOptimalFormat(ContentType::kScreenCapture, DrmType::kScreenShare, data);
  content.codec_info = "Screen sharing content";
  
  if (SaveContentToDisk(content, data)) {
    captured_content_.push_back(content);
    capture_stats_by_drm_[DrmType::kScreenShare]++;
    capture_stats_by_content_[ContentType::kScreenCapture]++;
    total_captured_size_ += data.size();
    NotifyObservers(content);
    
    // Notify specific screen share observer
    for (auto& observer : observers_) {
      observer.OnScreenShareCaptured(session_id, data.size());
    }
    
    LOG(INFO) << "Captured screen share: " << data.size() << " bytes";
  }
}

DrmType UniversalDrmDebugService::DetectDrmType(const GURL& url, const std::string& user_agent) {
  std::string host = url.host();
  std::string url_str = url.spec();
  
  // Detect by URL patterns
  if (host.find("netflix") != std::string::npos) return DrmType::kNetflix;
  if (host.find("primevideo") != std::string::npos || host.find("amazon") != std::string::npos) return DrmType::kPrimeVideo;
  if (host.find("disneyplus") != std::string::npos) return DrmType::kDisneyPlus;
  if (host.find("youtube") != std::string::npos) return DrmType::kYouTube;
  if (host.find("spotify") != std::string::npos) return DrmType::kSpotify;
  if (host.find("hulu") != std::string::npos) return DrmType::kHulu;
  if (host.find("teams.microsoft") != std::string::npos || url_str.find("teams") != std::string::npos) return DrmType::kPlayReady;
  
  // Detect by user agent
  if (user_agent.find("Edge") != std::string::npos) return DrmType::kPlayReady;
  if (user_agent.find("Safari") != std::string::npos && user_agent.find("Chrome") == std::string::npos) return DrmType::kFairPlay;
  
  // Default to Widevine for Chrome-based browsers
  return DrmType::kWidevine;
}

ContentType UniversalDrmDebugService::DetectContentType(const std::vector<uint8_t>& data) {
  if (data.size() < 4) return ContentType::kMetadata;
  
  // Check for video format signatures
  if (data.size() >= 4) {
    uint32_t header = (data[0] << 24) | (data[1] << 16) | (data[2] << 8) | data[3];
    
    // H.264 NAL units
    if ((header & 0xFFFFFF00) == 0x00000100) return ContentType::kVideo;
    
    // MP4/ftyp header
    if (data.size() >= 8 && data[4] == 'f' && data[5] == 't' && data[6] == 'y' && data[7] == 'p') 
      return ContentType::kVideo;
    
    // WebM/Matroska
    if (header == 0x1A45DFA3) return ContentType::kVideo;
  }
  
  // Check for audio format signatures
  if (data.size() >= 2) {
    // AAC ADTS header
    if (data[0] == 0xFF && (data[1] & 0xF0) == 0xF0) return ContentType::kAudio;
    
    // MP3 header
    if (data[0] == 0xFF && (data[1] & 0xE0) == 0xE0) return ContentType::kAudio;
  }
  
  return ContentType::kDecryptedData;
}

CaptureFormat UniversalDrmDebugService::DetermineOptimalFormat(
    ContentType type, DrmType drm_type, const std::vector<uint8_t>& data) {
  
  // For small data, use base64 encoding
  if (data.size() < 1024) {
    return CaptureFormat::kBase64;
  }
  
  switch (type) {
    case ContentType::kVideo:
    case ContentType::kWebRTCVideo:
    case ContentType::kLiveVideo:
    case ContentType::kScreenCapture:
      // Try to detect video codec
      if (data.size() >= 4) {
        uint32_t header = (data[0] << 24) | (data[1] << 16) | (data[2] << 8) | data[3];
        if ((header & 0xFFFFFF00) == 0x00000100) return CaptureFormat::kH264;
        if (header == 0x1A45DFA3) return CaptureFormat::kWebM;
      }
      return CaptureFormat::kRaw;
      
    case ContentType::kAudio:
    case ContentType::kWebRTCAudio:
    case ContentType::kLiveAudio:
      // Try to detect audio codec
      if (data.size() >= 2) {
        if (data[0] == 0xFF && (data[1] & 0xF0) == 0xF0) return CaptureFormat::kAAC;
        if (data[0] == 0xFF && (data[1] & 0xE0) == 0xE0) return CaptureFormat::kMP3;
      }
      return CaptureFormat::kRaw;
      
    case ContentType::kLicense:
    case ContentType::kKey:
    case ContentType::kCertificate:
      return CaptureFormat::kBase64;
      
    case ContentType::kManifest:
    case ContentType::kMetadata:
      return CaptureFormat::kJSON;
      
    default:
      return CaptureFormat::kRaw;
  }
}

base::FilePath UniversalDrmDebugService::GenerateUniqueFilePath(const CapturedContent& content) const {
  std::string timestamp = base::NumberToString(content.timestamp.ToTimeT());
  std::string drm_type = DrmTypeToString(content.drm_type);
  std::string content_type = ContentTypeToString(content.content_type);
  std::string host = content.source_url.host();
  
  // Sanitize host name
  std::replace_if(host.begin(), host.end(), 
                  [](char c) { return !std::isalnum(c); }, '_');
  
  std::string session_short = content.session_id.length() > 8 ? 
                             content.session_id.substr(0, 8) : content.session_id;
  
  std::string extension = GetFileExtension(content.content_type, content.format);
  
  std::stringstream filename;
  filename << drm_type << "_" << content_type << "_" << timestamp 
           << "_" << host << "_" << session_short << extension;
  
  return output_directory_.AppendASCII(filename.str());
}

bool UniversalDrmDebugService::SaveContentToDisk(const CapturedContent& content,
                                                const std::vector<uint8_t>& data) {
  if (data.empty() || data.size() > max_file_size_) {
    return false;
  }
  
  // Check file count limit
  if (captured_content_.size() >= max_files_) {
    LOG(WARNING) << "Max file count reached, skipping capture";
    return false;
  }
  
  base::FilePath file_path = GenerateUniqueFilePath(content);
  
  bool success = false;
  switch (content.format) {
    case CaptureFormat::kRaw:
      success = base::WriteFile(file_path, reinterpret_cast<const char*>(data.data()), data.size()) == static_cast<int>(data.size());
      break;
      
    case CaptureFormat::kBase64: {
      std::string encoded;
      base::Base64Encode(base::span<const uint8_t>(data.data(), data.size()), &encoded);
      success = base::WriteFile(file_path, encoded);
      break;
    }
    
    case CaptureFormat::kHex: {
      std::ostringstream hex_stream;
      hex_stream << std::hex << std::setfill('0');
      for (size_t i = 0; i < data.size(); ++i) {
        hex_stream << std::setw(2) << static_cast<int>(data[i]);
        if ((i + 1) % 16 == 0) hex_stream << "\n";
        else if ((i + 1) % 8 == 0) hex_stream << "  ";
        else hex_stream << " ";
      }
      success = base::WriteFile(file_path, hex_stream.str());
      break;
    }
    
    default:
      // For specific formats like H.264, AAC, etc., write as raw
      success = base::WriteFile(file_path, reinterpret_cast<const char*>(data.data()), data.size()) == static_cast<int>(data.size());
      break;
  }
  
  if (success) {
    // Update the content with the actual file path
    const_cast<CapturedContent&>(content).file_path = file_path;
    
    // Create metadata file
    CreateMetadataFile(content);
    
    LOG(INFO) << "Saved content to: " << file_path.BaseName().AsUTF8Unsafe();
  } else {
    LOG(ERROR) << "Failed to save content to: " << file_path.AsUTF8Unsafe();
  }
  
  return success;
}

void UniversalDrmDebugService::LoadSettings() {
  PrefService* prefs = profile_->GetPrefs();
  enabled_ = prefs->GetBoolean(kUniversalDrmDebugEnabledPref);
  
  std::string output_dir = prefs->GetString(kUniversalDrmDebugOutputDirPref);
  if (!output_dir.empty()) {
    output_directory_ = base::FilePath::FromUTF8Unsafe(output_dir);
  }
}

void UniversalDrmDebugService::SaveSettings() {
  PrefService* prefs = profile_->GetPrefs();
  prefs->SetBoolean(kUniversalDrmDebugEnabledPref, enabled_);
  prefs->SetString(kUniversalDrmDebugOutputDirPref, output_directory_.AsUTF8Unsafe());
}

}  // namespace universal_drm_debug