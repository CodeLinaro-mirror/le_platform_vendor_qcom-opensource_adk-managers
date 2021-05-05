/*
Copyright (c) 2018-2020, The Linux Foundation. All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are
met:
    * Redistributions of source code must retain the above copyright
      notice, this list of conditions and the following disclaimer.
    * Redistributions in binary form must reproduce the above
      copyright notice, this list of conditions and the following
      disclaimer in the documentation and/or other materials provided
      with the distribution.
    * Neither the name of The Linux Foundation nor the names of its
      contributors may be used to endorse or promote products derived
      from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED "AS IS" AND ANY EXPRESS OR IMPLIED
WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT
ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS
BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR
BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE
OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN
IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/

#include "button-config.h"

#include <chrono>
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <algorithm>
#ifdef HAVE_UEVENT_BUTTONS
#include <vector>
#endif

#include "adk/config/config.h"
#include "adk/log.h"
#include "config-keys.h"


namespace adk {
namespace button {

using adk::config::Config;
using std::string;

using ButtonId = unsigned int;

#ifdef HAVE_UEVENT_BUTTONS
typedef struct {
  std::string input_button_name;
  int input_button_enum;
} name_to_enum_map_;
#endif  //  HAVE_UEVENT_BUTTONS
// Private implementation methods and variables
struct ButtonConfig::Private {
  std::map<KeyCombo, ButtonId> logical_button_map_;
  std::map<ButtonId, string> ipc_button_names_;
  std::chrono::milliseconds long_press_duration_;
  std::chrono::milliseconds very_long_press_duration_;
#ifdef HAVE_UEVENT_BUTTONS
  std::vector<name_to_enum_map_> input_button_names_;
#else   // HAVE_UEVENT_BUTTONS
  std::set<std::string> input_device_paths_;
#endif  // HAVE_UEVENT_BUTTONS
  int input_device_count_;
};

// Template function to read a config item of type T and return its value,
// automatically returning a given default value if the read fails.
template <typename T>
static T ReadWithDefault(const T& default_value, const Config& config,
                         const std::string& key) {
  T result;
  if (!config.Read(&result, key)) {
    result = default_value;
  }
  return result;
}

// Overloaded version for reading config array items with an index.
template <typename T>
static T ReadWithDefault(const T& default_value, const Config& config,
                         int index, const std::string& key,
                         const std::string& subkey) {
  T result;
  if (!config.Read(&result, index, key, subkey)) {
    result = default_value;
  }
  return result;
}

// Constructor - Create private implementation instance
ButtonConfig::ButtonConfig() : self_(new Private()) {}

// Destructor - Must be in same compilation unit as self_ is constructed
ButtonConfig::~ButtonConfig() {}

void ButtonConfig::LoadConfigFrom(const std::string& database_file) {
  std::unique_ptr<Config> config = adk::config::Config::Create(database_file);
  if (config == nullptr) {
    ADK_LOG_ERROR("Button Manager::Failed to open db file %s\n",
                  database_file.c_str());
    return;
  }
#ifdef HAVE_UEVENT_BUTTONS
  auto count = ReadWithDefault<int>(0, *config, keys::kInputButtonsCount);
  ADK_LOG_DEBUG("Read key %s, answer %d\n", keys::kInputButtonsCount, count);
  // Loop over each input device
  for (int i = 0; i < count; i++) {
    name_to_enum_map_ temp;
    // Read logical button ID for mapping, if it exists add name to names table
    std::string name;
    if (config->Read(&temp.input_button_name, i, keys::kInputButton,
                     keys::kInputButtonName)) {
      if (config->Read(&temp.input_button_enum, i, keys::kInputButton,
                       keys::kInputButtonEnum)) {
        ADK_LOG_DEBUG("Add mapping %s to enum %d\n",
                      temp.input_button_name.c_str(), temp.input_button_enum);
        self_->input_button_names_.emplace(self_->input_button_names_.begin(),
                                           temp);
      }
    }
  }
#else   // HAVE_UEVENT_BUTTONS
  auto count = ReadWithDefault<int>(0, *config, keys::kInputDevicesCount);
  // Loop over each input device
  for (int i = 0; i < count; i++) {
    // Read logical button ID for mapping, if it exists add name to names table
    std::string path;
    if (config->Read(&path, i, keys::kInputDevices,
                     keys::kInputDevicesSubPath)) {
      self_->input_device_paths_.insert(path);
    }
  }
#endif  // HAVE_UEVENT_BUTTONS
  self_->long_press_duration_ = std::chrono::milliseconds(
      ReadWithDefault<int>(1000, *config, keys::kLongPressDuration));
  self_->very_long_press_duration_ = std::chrono::milliseconds(
      ReadWithDefault<int>(3000, *config, keys::kVeryLongPressDuration));

  // Read number of entries in combinations table
  count = ReadWithDefault<int>(0, *config, keys::kCombinationsCount);
  // Loop over each combination
  for (int i = 0; i < count; i++) {
    KeyCombo key_combo;
    // Read number of keys in combo, assume max 5 if no entry in config
    auto key_count = ReadWithDefault<int>(5, *config, i, keys::kCombinations,
                                          keys::kCombinationsSubKeyCount);
    // Loop over each key
    for (int j = 0; j < key_count; j++) {
      // Read key code, only add to combo if entry exists in config
      int key;
      if (config->Read(&key, i, keys::kCombinations,
                       keys::kCombinationsSubKey + std::to_string(j)) &&
          key > 0) {
        key_combo.insert(key);
      }
    }
    // Only add combo to button map if not empty, and logical button ID entry
    // exists in config
    if (key_combo.size() > 0) {
      int button_id;
      if (config->Read(&button_id, i, keys::kCombinations,
                       keys::kCombinationsLogicalButton)) {
        self_->logical_button_map_[key_combo] = button_id;
      }
    }
  }

  // Read Read number of entries in IPC mapping table
  count = ReadWithDefault<int>(0, *config, keys::kMappingsCount);
  // Loop over each mapping
  for (int i = 0; i < count; i++) {
    // Read logical button ID for mapping, if it exists add name to names table
    int button_id;
    if (config->Read(&button_id, i, keys::kMappings,
                     keys::kMappingsSubButtonID)) {
      self_->ipc_button_names_[button_id] =
          ReadWithDefault<string>(std::to_string(button_id), *config, i,
                                  keys::kMappings, keys::kMappingsSubIPCName);
    }
  }
}

bool ButtonConfig::MapContains(const KeyCombo& key_combo) const {
  // check if input key_combo is subset of any configured key combo
  for (auto it:self_->logical_button_map_) {
    if (it.first.size() >= key_combo.size()) {
      if (std::includes(it.first.begin(),it.first.end(),key_combo.begin(),key_combo.end())){
        return true;
      }
    }
  }
  return false;
}

bool ButtonConfig::MapContains(uint16_t key_code) const {
  bool key_in_map = false;
  for (auto& pair : self_->logical_button_map_) {
    if ((pair.first.count(key_code) > 0) &&
        (self_->ipc_button_names_.count(pair.second) > 0)) {
      key_in_map = true;
    }
  }
  return key_in_map;
}

std::chrono::milliseconds ButtonConfig::GetLongPressDuration() const {
  return self_->long_press_duration_;
}

std::chrono::milliseconds ButtonConfig::GetVeryLongPressDuration() const {
  return self_->very_long_press_duration_;
}

ButtonEvent ButtonConfig::GetButtonEvent(
    const std::chrono::milliseconds& press_duration) const {
  ButtonEvent event_type;

  if (press_duration >= self_->very_long_press_duration_) {
    event_type = kButtonEventVeryLong;
  } else if (press_duration >= self_->long_press_duration_) {
    event_type = kButtonEventLong;
  } else {
    event_type = kButtonEventShort;
  }

  return event_type;
}

string ButtonConfig::GetButtonName(const KeyCombo& key_combo) const {
  if (self_->logical_button_map_.count(key_combo) > 0) {
    auto button_id = self_->logical_button_map_.at(key_combo);
    if (self_->ipc_button_names_.count(button_id) > 0) {
      return self_->ipc_button_names_.at(button_id);
    }
  }
  return "";
}

#ifdef HAVE_UEVENT_BUTTONS
unsigned int ButtonConfig::GetInputButtonsCount() const {
  return self_->input_button_names_.size();
}

bool ButtonConfig::GetButtonEnum(std::string& button_name,
                                 unsigned int& enum_number) {
  bool ret = false;

  for (std::vector<name_to_enum_map_>::iterator it =
           self_->input_button_names_.begin();
       it != self_->input_button_names_.end(); ++it) {
    if ((*it).input_button_name == button_name) {
      enum_number = (*it).input_button_enum;
      ret = true;
      break;
    }
  }
  return ret;
}
#else   // HAVE_UEVENT_BUTTONS
unsigned int ButtonConfig::GetInputDeviceCount() const {
  return self_->input_device_paths_.size();
}

std::set<std::string> ButtonConfig::GetInputDevicePaths() const {
  return self_->input_device_paths_;
}
#endif  // HAVE_UEVENT_BUTTONS
}  // namespace button
}  // namespace adk
