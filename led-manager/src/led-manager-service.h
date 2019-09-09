/*
Copyright (c) 2018, The Linux Foundation. All rights reserved.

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

#ifndef LED_MANAGER_SRC_LED_MANAGER_SERVICE_H_
#define LED_MANAGER_SRC_LED_MANAGER_SERVICE_H_

#include "ledconfig.h"

#include <map>
#include <memory>
#include <string>

#include <adk/config/config.h>
#include "adk/message-service/adk-message-service.h"

using adk::msg::AdkMessageService;
using adk::msg::AdkMessage;
namespace adk {
namespace led {

// Wakelock names
const std::string kWakelockMain = "adk.led-manager.main";
const std::string kWakelockGroup = "adk.led-manager.group";
const std::string kWakelockMessage = "adk.led-manager.message";

/**
  * @class LedManager
  *
  * @brief LedManager is the main LED manager class
  */

class LedManager {
 public:
  LedManager();
  ~LedManager();
  // configuration file
  std::shared_ptr<LedConfig>
      led_config_; /**< LED configuration used by LED Manager */
  AdkMessageService message_service_;
};

/**
  * @class LedMgrService
  *
  * @brief LedMgrService is the main LED manager service
  *
  * Provides LED functionality from the ADK bus via the following messages:
  *
  * <tt>start_pattern "pattern=\<Pattern>"</tt> where \a pattern has previously
 * been defined
  *    using the config database.\n
  *    Calling <tt>start_pattern</tt> will stop a pattern currently running on
 * the same
  *    'group' of LEDs.\n
  * <tt>stop_pattern "pattern=\<Pattern>"</tt> stops any pattern currently
 * running on the pattern's LED group.
  */

class LedMgrService {
 public:
  typedef std::unique_ptr<LedMgrService>
      Ptr;  //!< Needed by resolve_service_on_bus()
  LedMgrService();
  ~LedMgrService();
  bool Start();

  void Stop();  //!< Stop the LED Manager service

 private:
  const int default_pattern_priority = 1;  //< Default unless LED message has priority field
 
  typedef void (adk::led::LedMgrService::*handler)(const AdkMessage &command);
  // From Listener
  void HandleStartPattern(const AdkMessage &command);
  void HandleStopPattern(const AdkMessage &command);
  void HandleDirectionPattern(const AdkMessage &command);
  void HandleReverseDirectionPattern(const AdkMessage &command);
  void HandleIndicatePercentPattern(const AdkMessage &command);
  std::shared_ptr<LedManager> priv_;

  std::map<AdkMessage::AdkMsgCase, handler> led_messages_;

  // map of pattern groups to directions
  std::map<std::shared_ptr<AppFunctionInterface>, int> doa_indication_map_t;


};
}  // namespace led
}  // namespace adk

#endif  // LED_MANAGER_SRC_LED_MANAGER_SERVICE_H_
