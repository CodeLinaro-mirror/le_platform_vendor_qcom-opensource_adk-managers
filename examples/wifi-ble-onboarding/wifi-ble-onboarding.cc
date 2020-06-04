/*
Copyright (c) 2019, The Linux Foundation. All rights reserved.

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

#include "wifi-ble-onboarding.h"
#include <adk/log.h>
#include "wbo-messages.h"

#define LOGTAG "WifiBleOnboarding"

namespace wbo {
  WifiBleOnboarding::WifiBleOnboarding() : adk_message_service_(kServiceName),
                                         wboServer_(this) {}

bool WifiBleOnboarding::Start() {
  ADK_LOG_INFO(LOGTAG " %s", __func__);
  if (!adk_message_service_.Initialise()) {
    ADK_LOG_ERROR(LOGTAG " %s -> Could not initialise message service", __func__);
    return false;
  }
  if (!adk_message_service_.Subscribe(
      AdkMessage::AdkMsgCase::kExampleWifiBleStartAdvertising,
       [this](AdkMessage& message) { HandleStartAdvertising(); })) {
    ADK_LOG_ERROR(LOGTAG " %s -> Could not Subscribe to message", __func__);
    return false;
  }
  if (!adk_message_service_.Subscribe(
      AdkMessage::AdkMsgCase::kExampleWifiBleStopAdvertising,
      [this](AdkMessage& message) { HandleStopAdvertising(); })) {
    ADK_LOG_ERROR(LOGTAG " %s -> Could not Subscribe to message", __func__);
    return false;
  }
  if (!adk_message_service_.Subscribe(
          AdkMessage::AdkMsgCase::kConnectivityBtEnabled,
          [this](AdkMessage& message) { HandleBtEnabled(); })) {
    ADK_LOG_ERROR(LOGTAG " %s -> Could not Subscribe to message", __func__);
    return false;
  }
  if (!adk_message_service_.Subscribe(
      AdkMessage::AdkMsgCase::kConnectivityBtDisabled,
      [this](AdkMessage& message) { HandleBtDisabled(); })) {
    ADK_LOG_ERROR(LOGTAG " %s -> Could not Subscribe to message", __func__);
    return false;
  }
  if (!adk_message_service_.Subscribe(
      AdkMessage::AdkMsgCase::kConnectivityBtState,
      [this](AdkMessage& message) { HandleBtState(message); })) {
    ADK_LOG_ERROR(LOGTAG " %s -> Could not Subscribe to message", __func__);
    return false;
  }
  if (!adk_message_service_.Subscribe(
      AdkMessage::AdkMsgCase::kConnectivityWifiScanresults,
      [this](AdkMessage& message) { HandleWifiScanresults(message); })) {
    ADK_LOG_ERROR(LOGTAG " %s -> Could not Subscribe to message", __func__);
    return false;
  }
  if (!adk_message_service_.Subscribe(
      AdkMessage::AdkMsgCase::kConnectivityWifiConnected,
      [this](AdkMessage& message) { HandleWifiConnected(message); })) {
    ADK_LOG_ERROR(LOGTAG " %s -> Could not Subscribe to message", __func__);
    return false;
  }

  return BtGetState();
}

bool WifiBleOnboarding::Stop() {
  ADK_LOG_INFO(LOGTAG " %s", __func__);
  wbo::OnBoardingEvent *event = new wbo::OnBoardingEvent(wbo::OnBoardingEvent::ADK_EXIT_EVENT);
  wboServer_.QueueBleCb(event);
  if (wboServerThread_.joinable()) {
    wboServerThread_.join();
  }
  return true;
}

bool WifiBleOnboarding::WifiStartScan() {
  ADK_LOG_INFO(LOGTAG " %s", __func__);
  AdkMessage message;
  message.mutable_connectivity_wifi_scan();
  return adk_message_service_.Send(message);
}

bool WifiBleOnboarding::WifiConnectRequest(const std::string& ssid,
                                           const std::string& password) {
  ADK_LOG_INFO(LOGTAG " %s", __func__);
  AdkMessage message;
  auto mutable_message = message.mutable_connectivity_wifi_connect();
  mutable_message->set_ssid(ssid);
  mutable_message->set_password(password);
  return adk_message_service_.Send(message);
}

bool WifiBleOnboarding::BtGetState() {
  ADK_LOG_INFO(LOGTAG " %s", __func__);
  AdkMessage message;
  message.mutable_connectivity_bt_getstate();
  return adk_message_service_.Send(message);
}

void WifiBleOnboarding::HandleBtState(const adk::msg::AdkMessage& adk_message) {
  ADK_LOG_INFO(LOGTAG " %s", __func__);
  if (adk_message.connectivity_bt_state().status() == "enabled" ) {
    // Only start a new thread if the server is idle and not running or starting
    if (wboServer_.ServerState() == WifiBleOnboardingServer::WBOState::kIdle) {
      ADK_LOG_INFO(LOGTAG " %s -> Bluetooth enabled. Starting WBO server...", __func__);
      wboServerThread_ = std::move(std::thread{[this]() { wboServer_.Run(); }});
    }
  }
  // If the server is running or starting queue an event to stop the server
  else if (wboServer_.ServerState() != WifiBleOnboardingServer::WBOState::kIdle) {
    ADK_LOG_INFO(LOGTAG " %s -> Bluetooth is disabled. Stopping WBO server...", __func__);
    Stop();
  }
  else {
    ADK_LOG_INFO(LOGTAG " %s, Bluetooth is disabled and WBO server is idle. Enable Bluetooth to start WBO Server", __func__);
  }
}

void WifiBleOnboarding::HandleStartAdvertising() {
  ADK_LOG_INFO(LOGTAG " %s", __func__);
  wbo::OnBoardingEvent *event = new wbo::OnBoardingEvent(wbo::OnBoardingEvent::ADK_STARTADV_EVENT);
  wboServer_.QueueBleCb(event);
}

void WifiBleOnboarding::HandleStopAdvertising() {
  ADK_LOG_INFO(LOGTAG " %s", __func__);
  wbo::OnBoardingEvent *event = new wbo::OnBoardingEvent(wbo::OnBoardingEvent::ADK_STOPADV_EVENT);
  wboServer_.QueueBleCb(event);
}

void WifiBleOnboarding::HandleBtEnabled() {
  ADK_LOG_INFO(LOGTAG " %s", __func__);
  // Only start a new thread if the server is idle and not running or starting
  ADK_LOG_DEBUG(LOGTAG " %s -> wboServer_.ServerState():%d", __func__, wboServer_.ServerState());
  if (wboServer_.ServerState() == WifiBleOnboardingServer::WBOState::kIdle) {
    wboServerThread_ = std::move(std::thread{[this]() { wboServer_.Run(); }});
  }
}

void WifiBleOnboarding::HandleBtDisabled() {
  ADK_LOG_INFO(LOGTAG " %s", __func__);
  // If the server is running or starting queue an event to stop the server
  if (wboServer_.ServerState() != WifiBleOnboardingServer::WBOState::kIdle) {
    Stop();
  }
}

void WifiBleOnboarding::HandleWifiScanresults(const adk::msg::AdkMessage& adk_message) {
  ADK_LOG_INFO(LOGTAG " %s", __func__);
  // Create a new string for the ssid list. This must be deleted by the server.
  std::string list_string;
  if (adk_message.adk_msg_case() != AdkMessage::kConnectivityWifiScanresults){
    ADK_LOG_ERROR(LOGTAG " %s -> Error, message is not correct", __func__);
    return;
  }

  bool first=true;
  for (adk::msg::connectivity::WifiScanResults_ScanResult scan_result : adk_message.connectivity_wifi_scanresults().scan_result_list()){
    if (!first) {
      list_string += "/";
    } else {
      first = false;
    }
    list_string += scan_result.ssid();
  }
  ADK_LOG_DEBUG(LOGTAG " %s -> ssid list : %s", __func__, list_string.c_str());
  wbo::AdkWifiScanCompleteEvent *event = new wbo::AdkWifiScanCompleteEvent(list_string);
  wboServer_.QueueBleCb(event);
}

void WifiBleOnboarding::HandleWifiConnected(const adk::msg::AdkMessage& adk_message) {
  ADK_LOG_INFO(LOGTAG " %s", __func__);
  wbo::AdkWifiConnectedEvent *event = new wbo::AdkWifiConnectedEvent(adk_message.connectivity_wifi_connected().status());
  wboServer_.QueueBleCb(event);
  AdkMessage message;
  message.mutable_connectivity_wifi_completeonboarding();
  if (!adk_message_service_.Send(message)) {
    ADK_LOG_ERROR(LOGTAG "Failed to send connectivity_wifi_completeonboarding message");
  }
}
}  // namespace wbo