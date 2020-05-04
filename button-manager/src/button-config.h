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

#ifndef BUTTON_MANAGER_SRC_BUTTON_CONFIG_H_
#define BUTTON_MANAGER_SRC_BUTTON_CONFIG_H_

#include <chrono>
#include <memory>
#ifdef HAVE_UEVENT_BUTTONS
#include <vector>
#endif
#include <set>
#include <string>

namespace adk {
namespace button {

/** A set of keys, just an alias for user convenience */
using KeyCombo = std::set<uint16_t>;

/** Represents different types of button events */
enum ButtonEvent {
  kButtonEventShort = 0,
  kButtonEventLong,
  kButtonEventVeryLong,
  kButtonEventMax,
};

/**
 * @class ButtonConfig
 * @brief Represents the button manager configuration file, from which values
 * are loaded using the ADK Config library. Contains button and ADK message
 * mapping tables, along with other configurable values. Used by the Button
 * Manager to convert keys and press durations to ADK messages.
 */
class ButtonConfig {
 public:
  ButtonConfig();
  ~ButtonConfig();

  /**
   * @brief Read in values from specified config file, populate map tables etc.
   * @param[in] database_file Config database from which to load values.
   */
  void LoadConfigFrom(const std::string& database_file);

  /**
   * @brief Check if a specific key combination has a button mapping.
   * @param[in] key_combo Set of keys to check for.
   * @returns True if the combination exists in the button map, false if not.
   */
  bool MapContains(const KeyCombo& key_combo) const;

  /**
   * @brief Check if a single key exists anwhere in the button map (including as
   * part of any combination).
   * @param[in] key_code Code of single key to check for.
   * @returns True if the key is used in any combination, false if not.
   */
  bool MapContains(uint16_t key_code) const;

  /**
   * @brief Get the minimum time a button must be held down for in order to
   * trigger a long press event.
   * @returns Length of time above which a press is considered "long".
   */
  std::chrono::milliseconds GetLongPressDuration() const;

  /**
   * @brief Get the minimum time a button must be held down for in order to
   * trigger a very long press event.
   * @returns Length of time above which a press is considered "very long".
   */
  std::chrono::milliseconds GetVeryLongPressDuration() const;

  /**
   * @brief Work out button event type from a press duration.
   * @param[in] press_duration Length of time button held down for.
   * @returns The ButtonEvent corresponding to the given press duration.
   */
  ButtonEvent GetButtonEvent(
      const std::chrono::milliseconds& press_duration) const;
  /**
   * @brief Look up a key combination in the button map and get the
   * corresponding virtual button name used on the ADK IPC bus.
   * @param[in] key_combo Set of keys to look up.
   * @returns The button name for the ADK button_*_press message.
   */
  std::string GetButtonName(const KeyCombo& key_combo) const;

#ifdef HAVE_UEVENT_BUTTONS
  /**
   * @brief Get the number of buttons with defined names.
   * @returns Number of named buttons to react to.
   */
  unsigned int GetInputButtonsCount() const;

  /**
   * @Brief Look up the configured identifier for the given button name
   *
   */
  bool GetButtonEnum(std::string& button_name, unsigned int &enum_number);

#else // HAVE_UEVENT_BUTTONS
  /**
   * @brief Get the number of devices to read input events from.
   * @returns Number of input event devices.
   */
  unsigned int GetInputDeviceCount() const;

  /**
   * @brief Get the paths to the devices to read input events from.
   * @returns Paths to input event devices.
   */
  std::set<std::string> GetInputDevicePaths() const;
#endif // HAVE_UEVENT_BUTTONS

 private:
  struct Private;
  std::unique_ptr<Private> self_;
};

}  // namespace button
}  // namespace adk

#endif  // BUTTON_MANAGER_SRC_BUTTON_CONFIG_H_
