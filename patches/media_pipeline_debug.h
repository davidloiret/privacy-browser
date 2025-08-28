// Copyright 2024 Privacy Browser Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef MEDIA_PIPELINE_MEDIA_PIPELINE_DEBUG_H_
#define MEDIA_PIPELINE_MEDIA_PIPELINE_DEBUG_H_

#include <memory>
#include <string>

#include "base/memory/weak_ptr.h"
#include "media/base/decoder_buffer.h"
#include "media/base/demuxer_stream.h"
#include "url/gurl.h"

namespace media {

// Interface for capturing media pipeline data for debugging
class MediaPipelineDebugInterface {
 public:
  virtual ~MediaPipelineDebugInterface() = default;

  // Called when audio data is decoded/decrypted
  virtual void OnAudioDataDecoded(
      const scoped_refptr<DecoderBuffer>& buffer,
      const GURL& source_url) {}

  // Called when video data is decoded/decrypted  
  virtual void OnVideoDataDecoded(
      const scoped_refptr<DecoderBuffer>& buffer,
      const GURL& source_url) {}

  // Called when subtitle data is available
  virtual void OnSubtitleData(
      const std::string& subtitle_data,
      const GURL& source_url) {}
};

// Singleton for managing media pipeline debugging
class MediaPipelineDebugManager {
 public:
  static MediaPipelineDebugManager* GetInstance();

  void SetDebugInterface(std::unique_ptr<MediaPipelineDebugInterface> interface);
  MediaPipelineDebugInterface* GetDebugInterface() const;

  bool IsEnabled() const;
  void SetEnabled(bool enabled);

 private:
  MediaPipelineDebugManager() = default;
  ~MediaPipelineDebugManager() = default;

  std::unique_ptr<MediaPipelineDebugInterface> debug_interface_;
  bool enabled_ = false;
};

}  // namespace media

// Convenience macros for pipeline debugging
#define MEDIA_DEBUG_AUDIO_DECODED(buffer, url) \
  do { \
    auto* debug_mgr = media::MediaPipelineDebugManager::GetInstance(); \
    if (debug_mgr->IsEnabled() && debug_mgr->GetDebugInterface()) { \
      debug_mgr->GetDebugInterface()->OnAudioDataDecoded(buffer, url); \
    } \
  } while(0)

#define MEDIA_DEBUG_VIDEO_DECODED(buffer, url) \
  do { \
    auto* debug_mgr = media::MediaPipelineDebugManager::GetInstance(); \
    if (debug_mgr->IsEnabled() && debug_mgr->GetDebugInterface()) { \
      debug_mgr->GetDebugInterface()->OnVideoDataDecoded(buffer, url); \
    } \
  } while(0)

#endif  // MEDIA_PIPELINE_MEDIA_PIPELINE_DEBUG_H_