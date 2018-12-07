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

#include <gtest/gtest.h>

#include <adk/ipc/service.h>
#include <adk/ipc/session-bus.h>
#include <adk/ipc/traits.h>

#include <map>
#include <string>
#include <tuple>
#include <vector>
#include <iostream>
#include <unistd.h>

#include <core/testing/cross_process_sync.h>
#include <core/testing/fork_and_run.h>

#include <core/dbus/object.h>
#include <core/dbus/service.h>
#include <core/dbus/types/struct.h>

#include <adk/message-service/adk-message-service.h>
using adk::msg::AdkMessageService;
using adk::msg::AdkMessage;
using adk::msg::oneof_id_to_dbus_args;
#include "msgqueue.h"

using std::cout;
using std::endl;
namespace dbus = core::dbus;
namespace ipc = adk::ipc;


//  ********************* Modify the below for the test environment **********
// Enter the home AP credentials
const char *kHomeAPSSID = "ssid";
const char *kHomeAPSSIDAlternate = "alt-ssid";
const char *kHomeAPPassword = "Password";

//  Surround Onboard AP - use a phone hotspot for testing
const char *kSurroundOnboardAPSSID = "onboard_ssid";

//  MLAN AP SSID - This needs to changed for the device under test
const char *kMLANAPSSID = "QSAP-MLAN-AP-SN-1234567890";

//  MLAN AP password - This needs to changed for the device under test
const char *kMLANAPPassword = "1233456789";

//  Time to wait for all the messages from the previous test to get completed
const int kTestCompleteTimeout = 20;

// ***************************** End of test environment constants **********
extern AdkMessageService* message_service_ptr;

int test_num = 1;

class AdkWiFiTests : public ::testing::Test {
 public:
  static void SetUpTestCase() {}
  void TearDown() {
    for (auto subscription_token : handler_id_list) {
      EXPECT_TRUE(message_service_ptr->Unsubscribe(subscription_token));
    }
  }
  adk::MsgQueue<AdkMessage> message_queue_;
  std::list<adk::msg::SubscriptionToken> handler_id_list;
};

  //  Test1: Connectivity Manager::Wi-Fi enable
  //  Aim:  Verify if Wi-Fi can be enabled in the platform
  //  Pass criteria: Wi-Fi gets enabled successfully
  TEST_F(AdkWiFiTests, WifiEnable) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityWifiEnabled,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    cout << endl << test_num++
         << ". adk-test::connectivity-manager::wifi-control::WifiEnable"
         << endl;

    AdkMessage message;
    message.mutable_connectivity_wifi_enable();
    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityWifiEnabled, received_message.adk_msg_case());
    EXPECT_EQ(std::string("success"), received_message.connectivity_wifi_enabled().status()) << "WARNING: WiFi failed to enabled";

    //  Wait for all messages of the test to get completed
    sleep(kTestCompleteTimeout);
  }

  //  Test2: Connectivity Manager::Wi-Fi onboarding
  //  Aim:  Verify if Wi-Fi onboarding can be started
  //  Pass criteria: Wi-Fi onboarding started successfully
  TEST_F(AdkWiFiTests, WifiOnBoard) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityWifiOnboarding,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    cout << endl << test_num++
         << ". adk-test::connectivity-manager::wifi-control::WifiOnBoard"
         << endl;

    AdkMessage message;
    message.mutable_connectivity_wifi_onboard();
    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityWifiOnboarding, received_message.adk_msg_case());
    EXPECT_EQ(std::string("success"), received_message.connectivity_wifi_onboarding().status()) << "WARNING: WiFi failed to onboard";

    //  Wait for all messages of the test to get completed
    sleep(kTestCompleteTimeout);
  }


  //  Test3: Connectivity Manager::Wi-Fi scan
  //  Aim:  Verify if Wi-Fi scan can be done
  //  Pass criteria: Wi-Fi scan results received which includes the expected AP SSID
  TEST_F(AdkWiFiTests, WifiScan) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityWifiScanresults,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    cout << endl << test_num++
         << ". adk-test::connectivity-manager::wifi-control::WifiScan"
         << endl;

    AdkMessage message;
    message.mutable_connectivity_wifi_scan();
    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityWifiScanresults, received_message.adk_msg_case());
    EXPECT_EQ(std::string("success"), received_message.connectivity_wifi_scanresults().status());
    bool ssid_flag = false;
    int total_ssid = received_message.connectivity_wifi_scanresults().scan_result_list().size();

    cout << "Number of devices in the scan list: " << total_ssid << endl;

    for (int index = 0; index <= total_ssid-1; index++) {
      if (received_message.connectivity_wifi_scanresults().scan_result_list(index).ssid() == std::string(kHomeAPSSID)) {
        cout << "Home AP in scan list -> " << received_message.connectivity_wifi_scanresults().scan_result_list(index).ssid() << endl;
        ssid_flag = true;
        break;
      }
    }
    EXPECT_EQ(true, ssid_flag) << "Expected HomeAP SSID not found in scan list";

    //  Wait for all messages of the test to get completed
    sleep(kTestCompleteTimeout);
  }


  //  Test4: Connectivity Manager::Wi-Fi connect
  //  Aim:  Verify Wi-Fi can be connected in STA mode to AP (home-AP).
  //  Pass criteria: Wi-Fi gets successfully to home-AP
  TEST_F(AdkWiFiTests, WifiConnect) {
    adk::msg::SubscriptionToken subscription_token;
    adk::msg::SubscriptionToken subscription_token2;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityWifiConnected,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    message_service_ptr->Subscribe(AdkMessage::kConnectivityWifiConnecting,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token2);
    handler_id_list.push_back(subscription_token2);

    cout << endl << test_num++
         << ". adk-test::connectivity-manager::wifi-control::WifiConnect"
         << endl;

    AdkMessage message;
    auto wifi_connect_message = message.mutable_connectivity_wifi_connect();
    wifi_connect_message->set_ssid(kHomeAPSSID);
    wifi_connect_message->set_password(kHomeAPPassword);
    wifi_connect_message->set_homeap(true);

    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityWifiConnecting, received_message.adk_msg_case());
    EXPECT_EQ(std::string(kHomeAPSSID), received_message.connectivity_wifi_connecting().ssid()) << "WARNING: Unexpected Wi-Fi SSID in connecting";


    received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityWifiConnected, received_message.adk_msg_case());
    EXPECT_EQ(std::string("success"), received_message.connectivity_wifi_connected().status()) << "WARNING: WiFi failed to connect";
    EXPECT_EQ(std::string(kHomeAPSSID), received_message.connectivity_wifi_connected().ssid()) << "WARNING: Unexpected Wi-Fi SSID";

    //  Wait for all messages of the test to get completed
    sleep(kTestCompleteTimeout);
  }

  //  Test5: Connectivity Manager::Wi-Fi scan after connect
  //  Aim:  Verify Wi-Fi scan can be performed when the STA mode is connected to AP
  //  Pass criteria: Wi-Fi scan results received successfully
  TEST_F(AdkWiFiTests, WifiScanAfterConnect) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityWifiScanresults,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    cout << endl << test_num++
         << ". adk-test::connectivity-manager::wifi-control::WifiScanAfterConnect"
         << endl;

    AdkMessage message;
    message.mutable_connectivity_wifi_scan();
    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityWifiScanresults, received_message.adk_msg_case());
    EXPECT_EQ(std::string("success"), received_message.connectivity_wifi_scanresults().status());
    bool ssid_flag = false;
    int total_ssid = received_message.connectivity_wifi_scanresults().scan_result_list().size();
    for (int index = 0; index <= total_ssid-1; index++) {
      if (received_message.connectivity_wifi_scanresults().scan_result_list(index).ssid() == std::string(kHomeAPSSID)) {
        cout << "Home AP in scan list -> " << received_message.connectivity_wifi_scanresults().scan_result_list(index).ssid() << endl;
        ssid_flag = true;
        break;
      }
    }
    EXPECT_EQ(true, ssid_flag) << "Expected HomeAP SSID not found in scan list after WiFi connect";

    //  Wait for all messages of the test to get completed
    sleep(kTestCompleteTimeout);
  }

  //  Test6: Connectivity Manager::Wi-Fi complete onboarding
  //  Aim:  Verify Wi-Fi onboarding can be completed when the STA mode is connected to AP.
  //  Pass criteria: Wi-Fi onboarding completed successfully
  TEST_F(AdkWiFiTests, WifiCompleteOnBoarding) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityWifiOnboarded,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    cout << endl << test_num++
         << ". adk-test::connectivity-manager::wifi-control::WifiCompleteOnBoarding"
         << endl;

    AdkMessage message;
    message.mutable_connectivity_wifi_completeonboarding();
    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityWifiOnboarded, received_message.adk_msg_case());
    EXPECT_EQ(std::string("success"), received_message.connectivity_wifi_onboarded().status()) << "WARNING: WiFi failed to complete onboarding";

    //  Wait for all messages of the test to get completed
    sleep(kTestCompleteTimeout);
  }

  //  Test7: Connectivity Manager::Wi-Fi scan after onboarded
  //  Aim:  Verify Wi-Fi scan can be performed once onboarded
  //  Pass criteria: Wi-Fi scan results received
  TEST_F(AdkWiFiTests, WifiScanAfterOnboarded) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityWifiScanresults,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    cout << endl << test_num++
         << ". adk-test::connectivity-manager::wifi-control::WifiScanAfterOnboarded"
         << endl;

    AdkMessage message;
    message.mutable_connectivity_wifi_scan();
    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityWifiScanresults, received_message.adk_msg_case());
    EXPECT_EQ(std::string("success"), received_message.connectivity_wifi_scanresults().status());
    bool ssid_flag = false;
    int total_ssid = received_message.connectivity_wifi_scanresults().scan_result_list().size();
    for (int index = 0; index <= total_ssid-1; index++) {
      if (received_message.connectivity_wifi_scanresults().scan_result_list(index).ssid() == std::string(kHomeAPSSID)) {
        cout << "Home AP in scan list -> " << received_message.connectivity_wifi_scanresults().scan_result_list(index).ssid() << endl;
        ssid_flag = true;
        break;
      }
    }
    EXPECT_EQ(true, ssid_flag) << "WARNING: Expected HomeAP SSID not found in scan list after WiFi Onboarded";

    //  Wait for all messages of the test to get completed
    sleep(kTestCompleteTimeout);;
  }

  //  Test8: Connectivity Manager::Wi-Fi connect when onboarded
  //  Aim:  Verify Wi-Fi connect (to another AP) be performed once onboarded
  //  Pass criteria: Wi-Fi connected successfully
  TEST_F(AdkWiFiTests, WifiReConnectAfterOnboarded) {
    adk::msg::SubscriptionToken subscription_token;
    adk::msg::SubscriptionToken subscription_token2;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityWifiConnected,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    message_service_ptr->Subscribe(AdkMessage::kConnectivityWifiConnecting,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token2);
    handler_id_list.push_back(subscription_token2);

    cout << endl << test_num++
         << ". adk-test::connectivity-manager::wifi-control::WifiReConnectAfterOnboarded"
         << endl;

    AdkMessage message;
    auto wifi_connect_message = message.mutable_connectivity_wifi_connect();
    wifi_connect_message->set_ssid(kHomeAPSSID);
    wifi_connect_message->set_password(kHomeAPPassword);
    wifi_connect_message->set_homeap(true);

    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityWifiConnecting, received_message.adk_msg_case());
    EXPECT_EQ(std::string(kHomeAPSSID), received_message.connectivity_wifi_connecting().ssid()) << "WARNING: Unexpected Wi-Fi SSID in connecting";

    received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityWifiConnected, received_message.adk_msg_case());
    EXPECT_EQ(std::string("success"), received_message.connectivity_wifi_connected().status()) << "WARNING: WiFi failed to reconnect after onboarded";
    EXPECT_EQ(std::string(kHomeAPSSID), received_message.connectivity_wifi_connected().ssid()) << "WARNING: Unexpected Wi-Fi SSID";

    //  Wait for all messages of the test to get completed
    sleep(kTestCompleteTimeout);
  }

  //  Test9: Connectivity Manager::Wi-Fi connect with wrong password
  //  Aim:  Verify Wi-Fi connect with wrong password
  //  Pass criteria: Wi-Fi connect failed
  TEST_F(AdkWiFiTests, WifiWrongPasswordConnect) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityWifiConnected,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    cout << endl << test_num++
         << ". adk-test::connectivity-manager::wifi-control::WifiWrongPasswordConnect"
         << endl;

    AdkMessage message;
    auto wifi_connect_message = message.mutable_connectivity_wifi_connect();
    wifi_connect_message->set_ssid(kHomeAPSSID);
    wifi_connect_message->set_password("test123");
    wifi_connect_message->set_homeap(true);

    EXPECT_TRUE(message_service_ptr->Send(message));
    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityWifiConnected, received_message.adk_msg_case());
    EXPECT_EQ(std::string("fail"), received_message.connectivity_wifi_connected().status()) << "WARNING: WiFi connected with wrong password";

    //  Wait for all messages of the test to get completed
    sleep(kTestCompleteTimeout);
  }


  //  Test10: Connectivity Manager::Wi-Fi disable
  //  Aim:  Verify Wi-Fi can be disabled
  //  Pass criteria: Wi-Fi disabled successfully
  TEST_F(AdkWiFiTests, WifiDisable) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityWifiDisabled,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);

    cout << endl << test_num++
         << ". adk-test::connectivity-manager::wifi-control::WifiDisable"
         << endl;

    handler_id_list.push_back(subscription_token);

    AdkMessage message;
    message.mutable_connectivity_wifi_disable();
    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityWifiDisabled, received_message.adk_msg_case());
    EXPECT_EQ(std::string("success"), received_message.connectivity_wifi_disabled().status()) << "WARNING: WiFi failed to disabled";

    //  Wait for all messages of the test to get completed
    sleep(kTestCompleteTimeout);
  }

  //  Test11: Connectivity Manager::Wi-Fi onboarding when Wi-Fi is disabled
  //  Aim:  Verify Wi-Fi onboarding cannot be done when Wi-Fi is disabled
  //  Pass criteria: Wi-Fi onboarding request failed
  TEST_F(AdkWiFiTests, WifiDisabledOnboarding) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityWifiOnboarding,
                                     [this](AdkMessage received_command) {
                                       message_queue_.add(received_command);
                                     },
                                     &subscription_token);
    handler_id_list.push_back(subscription_token);

    cout << endl << test_num++
         << ". adk-test::connectivity-manager::wifi-control::WifiDisabledOnboarding"
         << endl;

    AdkMessage message;
    message.mutable_connectivity_wifi_onboard();
    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityWifiOnboarding, received_message.adk_msg_case());
    EXPECT_EQ(std::string("fail"), received_message.connectivity_wifi_onboarding().status()) << "WARNING: WiFi completed onboarding when wifi disabled";

    //  Wait for all messages of the test to get completed
    sleep(kTestCompleteTimeout);;
  }


  //  Test12: Connectivity Manager::Wi-Fi scan when Wi-Fi is disabled
  //  Aim:  Verify Wi-Fi scan cannot be done when Wi-Fi is disabled
  //  Pass criteria: Wi-Fi scan request failed
  TEST_F(AdkWiFiTests, WifiScanAfterDisabled) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityWifiScanresults,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    cout << endl << test_num++
         << ". adk-test::connectivity-manager::wifi-control::WifiScanAfterDisabled"
         << endl;

    AdkMessage message;
    message.mutable_connectivity_wifi_scan();
    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityWifiScanresults, received_message.adk_msg_case());
    EXPECT_EQ(std::string("fail"), received_message.connectivity_wifi_scanresults().status()) << "WARNING: WiFi scan successed when wifi is disabled";

    //  Wait for all messages of the test to get completed
    sleep(kTestCompleteTimeout);
  }

  //  Test13: Connectivity Manager::Wi-Fi connect when disabled
  //  Aim:  Verify Wi-Fi connect cannot be done when Wi-Fi is disabled
  //  Pass criteria: Wi-Fi connect request failed
  TEST_F(AdkWiFiTests, WifiDisableConnect) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityWifiConnected,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    cout << endl << test_num++
         << ". adk-test::connectivity-manager::wifi-control::WifiDisableConnect"
         << endl;

    AdkMessage message;
    auto wifi_connect_message = message.mutable_connectivity_wifi_connect();
    wifi_connect_message->set_ssid(kHomeAPSSID);
    wifi_connect_message->set_password(kHomeAPPassword);
    wifi_connect_message->set_homeap(true);

    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityWifiConnected, received_message.adk_msg_case());
    EXPECT_EQ(std::string("fail"), received_message.connectivity_wifi_connected().status()) << "WARNING: WiFi connected when disabled";

    //  Wait for all messages of the test to get completed
    sleep(kTestCompleteTimeout);
  }

  //  Test14: Connectivity Manager::Wi-Fi enable after disable
  //  Aim:  Verify Wi-Fi enable when disabled
  //  Pass criteria: Wi-Fi enabled successfully
  TEST_F(AdkWiFiTests, WifiEnableAfterDisable) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityWifiEnabled,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    cout << endl << test_num++
         << ". adk-test::connectivity-manager::wifi-control::WifiEnableAfterDisable"
         << endl;

    AdkMessage message;
    message.mutable_connectivity_wifi_enable();
    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityWifiEnabled, received_message.adk_msg_case());
    EXPECT_EQ(std::string("success"), received_message.connectivity_wifi_enabled().status()) << "WARNING: WiFi failed to enabled from disable state";

    //  Wait for all messages of the test to get completed
    sleep(kTestCompleteTimeout);
  }


  //  Test15: Connectivity Manager::Wi-Fi connect when enabled
  //  Aim:  Verify Wi-Fi connect when enabled
  //  Pass criteria: Wi-Fi connect successfully
  TEST_F(AdkWiFiTests, WifiConnectAfterEnabled) {
    adk::msg::SubscriptionToken subscription_token;
    adk::msg::SubscriptionToken subscription_token2;

    message_service_ptr->Subscribe(AdkMessage::kConnectivityWifiConnected,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    message_service_ptr->Subscribe(AdkMessage::kConnectivityWifiConnecting,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token2);
    handler_id_list.push_back(subscription_token2);

    cout << endl << test_num++
         << ". adk-test::connectivity-manager::wifi-control::WifiConnectAfterEnabled"
         << endl;

    AdkMessage message;
    auto wifi_connect_message = message.mutable_connectivity_wifi_connect();
    wifi_connect_message->set_ssid(kHomeAPSSID);
    wifi_connect_message->set_password(kHomeAPPassword);
    wifi_connect_message->set_homeap(true);

    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityWifiConnecting, received_message.adk_msg_case());
    EXPECT_EQ(std::string(kHomeAPSSID), received_message.connectivity_wifi_connecting().ssid()) << "WARNING: Unexpected Wi-Fi SSID in connecting";

    received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityWifiConnected, received_message.adk_msg_case());
    EXPECT_EQ(std::string("success"), received_message.connectivity_wifi_connected().status()) << "WARNING: WiFi failed to connect";
    EXPECT_EQ(std::string(kHomeAPSSID), received_message.connectivity_wifi_connected().ssid()) << "WARNING: Unexpected Wi-Fi SSID";

    //  Wait for all messages of the test to get completed
    sleep(kTestCompleteTimeout);
  }

  //  Test16: Connectivity Manager::Wi-Fi MLAN Onboarding Start command
  //  Aim:  Verify Wi-Fi MLAN onboarding can be started
  //  Pass criteria: Wi-Fi MLAN onboarding started successfully
  TEST_F(AdkWiFiTests, WifiMlanOnboardingStart) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityWifiMlanonboardingstarted,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    cout << endl << test_num++
         << ". adk-test::connectivity-manager::wifi-control::WifiMlanOnboardingStart"
         << endl;

    AdkMessage message;
    auto wifi_message = message.mutable_connectivity_wifi_mlanonboardingstart();
    wifi_message->set_ssid(kSurroundOnboardAPSSID);

    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityWifiMlanonboardingstarted, received_message.adk_msg_case());
    EXPECT_EQ(std::string("success"), received_message.connectivity_wifi_mlanonboardingstarted().status()) << "WARNING: Mlan WiFi Onboarding failed";

    //  Wait for all messages of the test to get completed
    sleep(kTestCompleteTimeout);
  }

  //  Test17: Connectivity Manager::Wi-Fi disable when onboarding started
  //  Aim:  Verify Wi-Fi can be disabled when MLAN onboarding has been started
  //  Pass criteria: Wi-Fi disabled successfully
  TEST_F(AdkWiFiTests, WifiDisableAfterMlanOnboardingStarted) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityWifiDisabled,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    cout << endl << test_num++
         << ". adk-test::connectivity-manager::wifi-control::WifiDisableAfterMlanOnboardingStarted"
         << endl;

    AdkMessage message;
    message.mutable_connectivity_wifi_disable();
    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityWifiDisabled, received_message.adk_msg_case());
    EXPECT_EQ(std::string("success"), received_message.connectivity_wifi_disabled().status()) << "WARNING: WiFi failed to disabled after MLAN onbarding started";

    //  Wait for all messages of the test to get completed
    sleep(20);
  }

  //  Test18: Connectivity Manager::Wi-Fi enable after Mlan Onboarding onboarding started
  //  Aim:  Verify Wi-Fi gets enabled and connects to the previous AP auomatically when enabled
  //  Pass criteria: Wi-Fi gets connected to kSurroundOnboardAPSSID AP when enabled
  TEST_F(AdkWiFiTests, WifiEnableAfterMlanOnboardingStarted) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityWifiEnabled,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    cout << endl << test_num++
         << ". adk-test::connectivity-manager::wifi-control::WifiEnableAfterMlanOnboardingStarted"
         << endl;

    AdkMessage message;
    message.mutable_connectivity_wifi_enable();
    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityWifiEnabled, received_message.adk_msg_case());
    EXPECT_EQ(std::string("success"), received_message.connectivity_wifi_enabled().status()) << "WARNING: WiFi failed to enabled after MLAN onboarding started";

    //  Wait for all messages of the test to get completed
    sleep(kTestCompleteTimeout);
  }

  //  Test19: Connectivity Manager::Wi-Fi MLAN start lead
  //  Aim:  Verify Wi-Fi MLAN lead can be started
  //  Pass criteria: Wi-Fi MLAN lead started successfully
  TEST_F(AdkWiFiTests, WifiMlanLeadStart) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityWifiMlanleadstarted,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    cout << endl << test_num++
         << ". adk-test::connectivity-manager::wifi-control::WifiMlanLeadStart"
         << endl;

    AdkMessage message;
    message.mutable_connectivity_wifi_mlanstartlead();

    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityWifiMlanleadstarted, received_message.adk_msg_case());
    EXPECT_EQ(std::string("success"), received_message.connectivity_wifi_mlanleadstarted().status()) << "WARNING: Mlan Lead Start failed";
    EXPECT_EQ(std::string(kMLANAPSSID), received_message.connectivity_wifi_mlanleadstarted().ssid()) << "WARNING: Mlan Lead Start SSID match failed";
    EXPECT_EQ(std::string(kMLANAPPassword), received_message.connectivity_wifi_mlanleadstarted().password()) << "WARNING: Mlan Lead Start Password match failed";

    //  Wait for all messages of the test to get completed
    sleep(kTestCompleteTimeout);
  }

  //  Test20: Connectivity Manager::Wi-Fi MLAN AP get credentials
  //  Aim:  Verify Wi-Fi MLAN AP credentials can be received
  //  Pass criteria: Wi-Fi MLAN AP credentials received successfully
  TEST_F(AdkWiFiTests, WifiMlanAPGetCredentials) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityWifiMlanapgetcredentialsstatus,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    cout << endl << test_num++
         << ". adk-test::connectivity-manager::wifi-control::WifiMlanAPGetCredentials"
         << endl;

    AdkMessage message;
    message.mutable_connectivity_wifi_mlangetcredentials();

    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityWifiMlanapgetcredentialsstatus, received_message.adk_msg_case());
    EXPECT_EQ(std::string("success"), received_message.connectivity_wifi_mlanapgetcredentialsstatus().status()) << "WARNING: MLAN AP get credentials failed";
    EXPECT_EQ(std::string(kMLANAPSSID), received_message.connectivity_wifi_mlanapgetcredentialsstatus().ssid()) << "WARNING: MLAN AP get credentials SSID match failed";
    EXPECT_EQ(std::string(kMLANAPPassword), received_message.connectivity_wifi_mlanapgetcredentialsstatus().password()) << "WARNING: MLAN AP get credentials Password match failed";

    //  Wait for all messages of the test to get completed
    sleep(kTestCompleteTimeout);
  }


  //  Test21: Connectivity Manager::Wi-Fi MLAN slave start
  //  Aim:  Verify Wi-Fi MLAN slave can be started
  //  Pass criteria: Wi-Fi MLAN slave started successfully and gets connected to the AP
  TEST_F(AdkWiFiTests, WifiMlanSlaveStart) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityWifiMlanslavestarted,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    cout << endl << test_num++
         << ". adk-test::connectivity-manager::wifi-control::WifiMlanSlaveStart"
         << endl;

    AdkMessage message;
    auto wifi_connect_message = message.mutable_connectivity_wifi_mlanstartslave();
    wifi_connect_message->set_ssid(kHomeAPSSID);
    wifi_connect_message->set_password(kHomeAPPassword);

    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityWifiMlanslavestarted, received_message.adk_msg_case());
    EXPECT_EQ(std::string("success"), received_message.connectivity_wifi_mlanslavestarted().status()) << "WARNING: WiFi Mlan Slave start failed";

    //  Wait for all messages of the test to get completed
    sleep(kTestCompleteTimeout);
  }

  //  Test22: Connectivity Manager::Wi-Fi MLAN AP stop
  //  Aim:  Verify Wi-Fi MLAN slave can be stopped
  //  Pass criteria: Wi-Fi MLAN slave stopped successfully and gets connected back with the home-AP
  TEST_F(AdkWiFiTests, WifiMlanStop) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityWifiMlanstopped,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    cout << endl << test_num++
         << ". adk-test::connectivity-manager::wifi-control::WifiMlanStop"
         << endl;

    AdkMessage message;
    message.mutable_connectivity_wifi_mlanstop();

    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityWifiMlanstopped, received_message.adk_msg_case());
    EXPECT_EQ(std::string("success"), received_message.connectivity_wifi_mlanstopped().status()) << "WARNING: WiFi Mlan stop failed";

    //  Wait for all messages of the test to get completed
    sleep(kTestCompleteTimeout);
  }


  //  Tes23: Connectivity Manager::Wi-Fi onboarding again
  //  Aim:  Verify if Wi-Fi onboarding can be started again
  //  Pass criteria: Wi-Fi onboarding started successfully
  TEST_F(AdkWiFiTests, WifiReOnBoard) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityWifiOnboarding,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    cout << endl << test_num++
         << ". adk-test::connectivity-manager::wifi-control::WifiReOnBoard"
         << endl;

    AdkMessage message;
    message.mutable_connectivity_wifi_onboard();
    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityWifiOnboarding, received_message.adk_msg_case());
    EXPECT_EQ(std::string("success"), received_message.connectivity_wifi_onboarding().status()) << "WARNING: WiFi failed to onboard";

    //  Wait for all messages of the test to get completed
    sleep(kTestCompleteTimeout);
  }


  //  Test24: Connectivity Manager::Wi-Fi WPS connect
  //  Aim:  Verify Wi-Fi can be connected in STA mode to WPS enabled AP (home-AP).
  //  Pass criteria: Wi-Fi gets successfully to home-AP
  TEST_F(AdkWiFiTests, WifiConnectWPS) {
    adk::msg::SubscriptionToken subscription_token;

    adk::msg::SubscriptionToken subscription_token2;

    message_service_ptr->Subscribe(AdkMessage::kConnectivityWifiConnected,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    message_service_ptr->Subscribe(AdkMessage::kConnectivityWifiConnecting,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token2);
    handler_id_list.push_back(subscription_token2);

    cout << endl << test_num++
         << ". adk-test::connectivity-manager::wifi-control::WifiConnectWPS"
         << endl;

    cout << "**** Enable WPS in the router *********" << endl;
    sleep(10);

    AdkMessage message;
    auto wifi_connect_message = message.mutable_connectivity_wifi_connect();
    wifi_connect_message->set_wps(true);
    wifi_connect_message->set_homeap(true);

    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityWifiConnecting, received_message.adk_msg_case());
    EXPECT_EQ(std::string(""), received_message.connectivity_wifi_connecting().ssid()) << "WARNING: Unexpected Wi-Fi SSID in WPS connecting";

    received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityWifiConnected, received_message.adk_msg_case());
    EXPECT_EQ(std::string("success"), received_message.connectivity_wifi_connected().status()) << "WARNING: WiFi failed to connect";

    if (received_message.connectivity_wifi_connected().status() == std::string("success")) {

      cout << "WPS SSID:" << received_message.connectivity_wifi_connected().ssid() << endl;
      //  The SSID returned could be any current WPS enabled router
      //  2.4GHz or 5GHz version of the same AP
      if (received_message.connectivity_wifi_connected().ssid() != std::string(kHomeAPSSID) &&
          received_message.connectivity_wifi_connected().ssid() != std::string(kHomeAPSSIDAlternate)) {
        // Fail the test
        EXPECT_EQ(1, 0);
      }
    }

    //  Wait for all messages of the test to get completed
    sleep(kTestCompleteTimeout);
  }

  //  Test25: Connectivity Manager::Wi-Fi disable after connecting to WPS router
  //  Aim:  Verify Wi-Fi can be disabled
  //  Pass criteria: Wi-Fi disabled successfully
  TEST_F(AdkWiFiTests, WifiDisableAfterWPSConnect) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityWifiDisabled,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    cout << endl << test_num++
         << ". adk-test::connectivity-manager::wifi-control::WifiDisableAfterWPSConnect"
         << endl;

    AdkMessage message;
    message.mutable_connectivity_wifi_disable();
    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityWifiDisabled, received_message.adk_msg_case());
    EXPECT_EQ(std::string("success"), received_message.connectivity_wifi_disabled().status()) << "WARNING: WiFi failed to disabled";

    //  Wait for all messages of the test to get completed
    sleep(kTestCompleteTimeout);
  }


  //  Test26: Connectivity Manager::Wi-Fi enable after a disable
  //  Aim:  Verify if Wi-Fi gets auto connected to previous enabled WPS router
  //  Pass criteria: Wi-Fi gets enabled successfully
  TEST_F(AdkWiFiTests, WifiEnableAfterWPS) {
    adk::msg::SubscriptionToken subscription_token;

    message_service_ptr->Subscribe(AdkMessage::kConnectivityWifiConnected,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    cout << endl << test_num++
         << ". adk-test::connectivity-manager::wifi-control::WifiEnableAfterWPS"
         << endl;
    AdkMessage message;
    message.mutable_connectivity_wifi_enable();
    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityWifiConnected, received_message.adk_msg_case());
    EXPECT_EQ(std::string("success"), received_message.connectivity_wifi_connected().status()) << "WARNING: WiFi failed to connect";

    if (received_message.connectivity_wifi_connected().status() == std::string("success")) {
      //  The SSID returned could be any current WPS enabled router
      //  2.4GHz or 5GHz version of the same AP
      if (received_message.connectivity_wifi_connected().ssid() != std::string(kHomeAPSSID) &&
          received_message.connectivity_wifi_connected().ssid() != std::string(kHomeAPSSIDAlternate)) {
        // Fail the test
        EXPECT_EQ(1, 0);
      }
    }

    //  Wait for all messages of the test to get completed
    sleep(kTestCompleteTimeout);
  }
