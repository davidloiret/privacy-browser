// Copyright 2024 Privacy Browser Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "media/cdm/cdm_debug_interface.h"

#include "base/logging.h"
#include "base/no_destructor.h"

namespace media {

// static
CdmDebugManager* CdmDebugManager::GetInstance() {
  static base::NoDestructor<CdmDebugManager> instance;
  return instance.get();
}

void CdmDebugManager::SetDebugInterface(std::unique_ptr<CdmDebugInterface> interface) {
  debug_interface_ = std::move(interface);
  LOG(INFO) << "CDM Debug interface " << (debug_interface_ ? "set" : "cleared");
}

CdmDebugInterface* CdmDebugManager::GetDebugInterface() const {
  return debug_interface_.get();
}

bool CdmDebugManager::IsDebuggingEnabled() const {
  return debugging_enabled_ && debug_interface_;
}

void CdmDebugManager::SetDebuggingEnabled(bool enabled) {
  debugging_enabled_ = enabled;
  LOG(INFO) << "CDM debugging " << (enabled ? "enabled" : "disabled");
}

}  // namespace media