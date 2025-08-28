// Copyright 2024 Privacy Browser Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_MEDIA_UNIVERSAL_DRM_DEBUG_SERVICE_H_
#define CHROME_BROWSER_MEDIA_UNIVERSAL_DRM_DEBUG_SERVICE_H_

#include <memory>
#include <string>
#include <vector>
#include <map>
#include <fstream>

#include "base/files/file_path.h"
#include "base/memory/weak_ptr.h"
#include "base/observer_list.h"
#include "base/threading/thread.h"
#include "components/keyed_service/core/keyed_service.h"
#include "url/gurl.h"

class Profile;

namespace universal_drm_debug {

// Comprehensive DRM types supported
enum class DrmType {
  kWidevine,         // Google Widevine (most common)
  kPlayReady,        // Microsoft PlayReady (Teams, Edge)
  kFairPlay,         // Apple FairPlay (Safari, iOS)
  kClearKey,         // W3C Clear Key (unencrypted keys)
  kWebRTC,           // WebRTC streams (Teams calls)
  kScreenShare,      // Screen sharing content
  kLiveStream,       // Live streaming content
  kEncryptedMedia,   // Generic EME content
  kPrimeVideo,       // Amazon Prime Video DRM
  kNetflix,          // Netflix-specific protection
  kDisneyPlus,       // Disney+ protection
  kYouTube,          // YouTube Premium DRM
  kSpotify,          // Spotify DRM
  kHulu,             // Hulu protection
  kGeneric           // Unknown/generic DRM
};

// Content types we can capture
enum class ContentType {
  kVideo,            // Video streams
  kAudio,            // Audio streams
  kSubtitle,         // Subtitle/caption data
  kManifest,         // Playlist/manifest files
  kLicense,          // DRM license data
  kKey,              // Decryption keys
  kCertificate,      // DRM certificates
  kChallenge,        // License challenge/response
  kWebRTCVideo,      // WebRTC video stream
  kWebRTCAudio,      // WebRTC audio stream
  kScreenCapture,    // Screen sharing content
  kLiveVideo,        // Live video stream
  kLiveAudio,        // Live audio stream
  kEncryptedData,    // Encrypted media data
  kDecryptedData,    // Decrypted media data
  kMetadata          // Media metadata
};

// Format for saving captured content
enum class CaptureFormat {
  kRaw,              // Raw binary data
  kBase64,           // Base64 encoded
  kHex,              // Hexadecimal dump
  kH264,             // H.264 video format
  kH265,             // H.265/HEVC video format
  kVP8,              // VP8 video format
  kVP9,              // VP9 video format
  kAV1,              // AV1 video format
  kAAC,              // AAC audio format
  kMP3,              // MP3 audio format
  kOpus,             // Opus audio format
  kFLAC,             // FLAC audio format
  kMP4,              // MP4 container
  kWebM,             // WebM container
  kMKV,              // Matroska container
  kJSON,             // JSON metadata
  kXML               // XML metadata
};

// Universal DRM session information
struct UniversalDrmSession {
  std::string session_id;
  DrmType drm_type;
  std::string key_system;
  std::string user_agent;
  GURL media_url;
  GURL license_server_url;
  std::vector<std::string> supported_codecs;
  std::map<std::string, std::vector<uint8_t>> keys;
  std::map<std::string, std::string> license_data;
  std::vector<uint8_t> certificate_data;
  std::string pssh_data;
  base::Time created_time;
  base::Time last_activity;
  bool is_active;
  bool is_persistent;
  std::string platform_info;
  
  UniversalDrmSession() : drm_type(DrmType::kGeneric), is_active(true), is_persistent(false) {}
};

// Captured content information
struct CapturedContent {
  ContentType content_type;
  DrmType drm_type;
  CaptureFormat format;
  std::string session_id;
  std::string key_id;
  GURL source_url;
  base::FilePath file_path;
  size_t size_bytes;
  base::Time timestamp;
  std::string codec_info;
  std::string metadata;
  std::map<std::string, std::string> properties;
  
  CapturedContent() : content_type(ContentType::kVideo), drm_type(DrmType::kGeneric), 
                     format(CaptureFormat::kRaw), size_bytes(0) {}
};

// Observer interface for universal DRM debugging
class UniversalDrmDebugObserver {
 public:
  virtual ~UniversalDrmDebugObserver() = default;
  
  // Called when new DRM session is detected
  virtual void OnDrmSessionCreated(const UniversalDrmSession& session) {}
  
  // Called when content is successfully captured
  virtual void OnContentCaptured(const CapturedContent& content) {}
  
  // Called when decryption keys are intercepted
  virtual void OnKeysIntercepted(const std::string& session_id,
                               const std::map<std::string, std::vector<uint8_t>>& keys) {}
  
  // Called when license data is received
  virtual void OnLicenseReceived(const std::string& session_id,
                               const std::vector<uint8_t>& license_data) {}
  
  // Called when WebRTC stream is captured
  virtual void OnWebRTCStreamCaptured(const std::string& stream_id,
                                    ContentType type, size_t size) {}
  
  // Called when screen share is captured
  virtual void OnScreenShareCaptured(const std::string& session_id,
                                   size_t size) {}
  
  // Called when live stream is captured
  virtual void OnLiveStreamCaptured(const GURL& stream_url,
                                  ContentType type, size_t size) {}
  
  // Called when DRM type is detected
  virtual void OnDrmTypeDetected(DrmType type, const std::string& session_id) {}
  
  // Called on decryption errors
  virtual void OnDecryptionError(const std::string& session_id,
                               const std::string& error_message) {}
};

// Universal DRM debugging service - supports ALL DRM types
class UniversalDrmDebugService : public KeyedService {
 public:
  explicit UniversalDrmDebugService(Profile* profile);
  ~UniversalDrmDebugService() override;

  // KeyedService implementation
  void Shutdown() override;

  // Enable/disable debugging for all DRM types
  void SetEnabled(bool enabled);
  bool IsEnabled() const { return enabled_; }

  // Enable/disable specific DRM types
  void SetDrmTypeEnabled(DrmType type, bool enabled);
  bool IsDrmTypeEnabled(DrmType type) const;

  // Set content type filters
  void SetContentTypesEnabled(const std::vector<ContentType>& types);
  std::vector<ContentType> GetEnabledContentTypes() const;

  // Configuration
  void SetOutputDirectory(const base::FilePath& directory);
  base::FilePath GetOutputDirectory() const { return output_directory_; }

  void SetMaxFileSize(size_t max_size) { max_file_size_ = max_size; }
  void SetMaxFiles(size_t max_files) { max_files_ = max_files; }

  // Core capture functions for all DRM types
  
  // Widevine content capture
  void CaptureWidevineContent(const std::string& session_id,
                            const std::vector<uint8_t>& data,
                            ContentType type, const GURL& source_url);

  // PlayReady content capture
  void CapturePlayReadyContent(const std::string& session_id,
                             const std::vector<uint8_t>& data,
                             ContentType type, const GURL& source_url);

  // FairPlay content capture
  void CaptureFairPlayContent(const std::string& session_id,
                            const std::vector<uint8_t>& data,
                            ContentType type, const GURL& source_url);

  // ClearKey content capture
  void CaptureClearKeyContent(const std::string& session_id,
                            const std::vector<uint8_t>& data,
                            ContentType type, const GURL& source_url);

  // WebRTC stream capture
  void CaptureWebRTCStream(const std::string& stream_id,
                         const std::vector<uint8_t>& data,
                         ContentType type, const GURL& source_url);

  // Screen share capture
  void CaptureScreenShare(const std::string& session_id,
                        const std::vector<uint8_t>& data,
                        const GURL& source_url);

  // Live stream capture
  void CaptureLiveStream(const GURL& stream_url,
                       const std::vector<uint8_t>& data,
                       ContentType type);

  // Generic encrypted media capture
  void CaptureEncryptedMedia(const std::string& session_id,
                           const std::vector<uint8_t>& encrypted_data,
                           const std::vector<uint8_t>& decrypted_data,
                           ContentType type, const GURL& source_url);

  // License and key management
  void RegisterDrmSession(const UniversalDrmSession& session);
  void UpdateSessionKeys(const std::string& session_id,
                       const std::map<std::string, std::vector<uint8_t>>& keys);
  void CaptureLicenseData(const std::string& session_id,
                        const std::vector<uint8_t>& license_data,
                        const GURL& license_url);
  void CaptureCertificateData(const std::string& session_id,
                            const std::vector<uint8_t>& cert_data);

  // Auto-detection and intelligent capture
  DrmType DetectDrmType(const GURL& url, const std::string& user_agent);
  ContentType DetectContentType(const std::vector<uint8_t>& data);
  CaptureFormat DetermineOptimalFormat(ContentType type, DrmType drm_type,
                                     const std::vector<uint8_t>& data);

  // Query and analysis
  std::vector<CapturedContent> GetCapturedContent() const;
  std::vector<CapturedContent> GetContentByDrmType(DrmType type) const;
  std::vector<CapturedContent> GetContentByUrl(const GURL& url) const;
  std::vector<UniversalDrmSession> GetActiveSessions() const;
  
  // Statistics
  size_t GetTotalCapturedSize() const;
  size_t GetCapturedFileCount() const;
  std::map<DrmType, size_t> GetCaptureStatsByDrmType() const;
  std::map<ContentType, size_t> GetCaptureStatsByContentType() const;

  // Export and reporting
  bool ExportSessionData(const std::string& session_id, 
                        const base::FilePath& export_path) const;
  std::string GenerateComprehensiveReport() const;
  bool CreatePlayableContent(const std::string& session_id,
                           const base::FilePath& output_path) const;

  // Cleanup and maintenance
  void ClearCapturedContent();
  void CleanupOldFiles(const base::TimeDelta& max_age);
  void RotateLogFiles();

  // Observer management
  void AddObserver(UniversalDrmDebugObserver* observer);
  void RemoveObserver(UniversalDrmDebugObserver* observer);

 private:
  // Internal helper functions
  void Initialize();
  base::FilePath GenerateUniqueFilePath(const CapturedContent& content) const;
  bool SaveContentToDisk(const CapturedContent& content,
                        const std::vector<uint8_t>& data);
  bool CreateMetadataFile(const CapturedContent& content);
  std::string GenerateContentFingerprint(const std::vector<uint8_t>& data) const;
  void NotifyObservers(const CapturedContent& content);
  void LoadSettings();
  void SaveSettings();

  Profile* profile_;
  bool enabled_;
  base::FilePath output_directory_;
  
  // Configuration
  std::map<DrmType, bool> enabled_drm_types_;
  std::vector<ContentType> enabled_content_types_;
  size_t max_file_size_;
  size_t max_files_;
  
  // Active sessions and captured content
  std::map<std::string, UniversalDrmSession> active_sessions_;
  std::vector<CapturedContent> captured_content_;
  
  // Statistics
  mutable std::map<DrmType, size_t> capture_stats_by_drm_;
  mutable std::map<ContentType, size_t> capture_stats_by_content_;
  mutable size_t total_captured_size_;
  
  // Thread for background I/O operations
  std::unique_ptr<base::Thread> io_thread_;
  
  base::ObserverList<UniversalDrmDebugObserver> observers_;
  base::WeakPtrFactory<UniversalDrmDebugService> weak_factory_{this};
};

// Utility functions for DRM type detection and content analysis
namespace drm_utils {

// DRM type detection
DrmType DetectDrmTypeFromUrl(const GURL& url);
DrmType DetectDrmTypeFromUserAgent(const std::string& user_agent);
DrmType DetectDrmTypeFromKeySystem(const std::string& key_system);

// Content type detection
ContentType DetectContentTypeFromData(const std::vector<uint8_t>& data);
ContentType DetectContentTypeFromMimeType(const std::string& mime_type);

// Format detection and conversion
CaptureFormat DetectOptimalFormat(const std::vector<uint8_t>& data);
std::string GetFileExtension(ContentType type, CaptureFormat format);
std::string GetMimeType(ContentType type, CaptureFormat format);

// Content validation
bool ValidateVideoContent(const std::vector<uint8_t>& data);
bool ValidateAudioContent(const std::vector<uint8_t>& data);
bool ValidateKeyData(const std::vector<uint8_t>& data);

// Conversion utilities
bool ConvertToPlayableFormat(const base::FilePath& input_path,
                           const base::FilePath& output_path,
                           ContentType type);

}  // namespace drm_utils

}  // namespace universal_drm_debug

#endif  // CHROME_BROWSER_MEDIA_UNIVERSAL_DRM_DEBUG_SERVICE_H_