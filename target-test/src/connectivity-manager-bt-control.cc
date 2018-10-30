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
#include "adk/ipc/traits.h"

#include <map>
#include <string>
#include <tuple>
#include <vector>
#include <iostream>
#include <unistd.h>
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

// Peer device used for testing (update bt name and bt address before running test)
const char* kPeerBTDeviceAddress = "ec:f3:42:80:6e:82";
const char* kPeerBTDeviceName = "bt_name";

// ***************************** End of test environment constants **********


// NOTE: it's required to manually accept the pair request on the peer device!

// TO-DO: Move the below server and client lambda functions
// in all the tests as a standard function
extern AdkMessageService* message_service_ptr;

class AdkBTTests : public ::testing::Test {
 public:
  static void SetUpTestCase() {}
  static void TearDownTestCase() { delete message_service_ptr; }
  void TearDown() {
    for (auto subscription_token : handler_id_list) {
      EXPECT_TRUE(message_service_ptr->Unsubscribe(subscription_token));
    }
  }
  adk::MsgQueue<AdkMessage> message_queue_;
  std::list<adk::msg::SubscriptionToken> handler_id_list;
};


  //  Test1: Connectivity Manager::BT get state
  //  Aim:  GEt BT state
  //  Pass criteria: BT state returned successfully
  TEST_F(AdkBTTests, BTGetState) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityBtState,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    AdkMessage message;
    message.mutable_connectivity_bt_getstate();
    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityBtState, received_message.adk_msg_case());
    EXPECT_EQ(std::string("enabled"), received_message.connectivity_bt_state().status()) << "WARNING: BT get state failed";
  }

  //  Test2: Connectivity Manager::BT disable
  //  Aim:  Verify if BT can be disabled in the platform
  //  Pass criteria: BT gets disabled successfully
  TEST_F(AdkBTTests, BTDisable) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityBtDisabled,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    AdkMessage message;
    message.mutable_connectivity_bt_disable();
    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityBtDisabled, received_message.adk_msg_case());
    EXPECT_EQ(std::string("success"), received_message.connectivity_bt_disabled().status()) << "WARNING: BT disable failed";
  }

  //  Test3: Connectivity Manager::BT get state after BT disable
  //  Aim:  Verify if BT state can be returned
  //  Pass criteria: BT state returned successfully
  TEST_F(AdkBTTests, BTDisableGetState) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityBtState,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    AdkMessage message;
    message.mutable_connectivity_bt_getstate();
    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityBtState, received_message.adk_msg_case());
    EXPECT_EQ(std::string("disabled"), received_message.connectivity_bt_state().status()) << "WARNING: BT get state after BT disable failed";
  }

  //  Test4: Connectivity Manager::BT disable when already disabled
  //  Aim:  Try to disable BT when it's already disabled
  //  Pass criteria: BT disabled successfully
  TEST_F(AdkBTTests, BTReDisable) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityBtDisabled,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    AdkMessage message;
    message.mutable_connectivity_bt_disable();
    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityBtDisabled, received_message.adk_msg_case());
    EXPECT_EQ(std::string("success"), received_message.connectivity_bt_disabled().status()) << "WARNING: BT redisable failed";
  }

  //  Test5: Connectivity Manager::BT enable
  //  Aim:  Verify if BT can be enabled in the platform
  //  Pass criteria: BT enabled successfully
  TEST_F(AdkBTTests, BTEnable) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityBtEnabled,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    AdkMessage message;
    message.mutable_connectivity_bt_enable();
    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityBtEnabled, received_message.adk_msg_case());
    EXPECT_EQ(std::string("success"), received_message.connectivity_bt_enabled().status()) << "WARNING: BT enable failed";
  }

  //  Test6: Connectivity Manager::BT disable
  //  Aim:  Verify if BT can be disabled again
  //  Pass criteria: BT disabled successfully
  TEST_F(AdkBTTests, BTDisableAgain) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityBtDisabled,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    AdkMessage message;
    message.mutable_connectivity_bt_disable();
    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityBtDisabled, received_message.adk_msg_case());
    EXPECT_EQ(std::string("success"), received_message.connectivity_bt_disabled().status()) << "WARNING: BT disable again failed";
  }

  //  Test7: Connectivity Manager::BT enable again
  //  Aim:  Verify if BT can be enabled after a disable
  //  Pass criteria: BT enabled successfully
  TEST_F(AdkBTTests, BTReEnable) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityBtEnabled,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    AdkMessage message;
    message.mutable_connectivity_bt_enable();
    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityBtEnabled, received_message.adk_msg_case());
    EXPECT_EQ(std::string("success"), received_message.connectivity_bt_enabled().status()) << "WARNING: BT reenable failed";
  }

  //  Test8: Connectivity Manager::BT clear paired list
  //  Aim:  Verify if BT paired list can be cleared
  //  Pass criteria: BT paired list cleared successfully
  TEST_F(AdkBTTests, BTClearPairList) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityBtClearpairedliststatus,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    AdkMessage message;
    message.mutable_connectivity_bt_clearpairedlist();
    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityBtClearpairedliststatus, received_message.adk_msg_case());
    EXPECT_EQ(std::string("success"), received_message.connectivity_bt_clearpairedliststatus().status()) << "WARNING: BT clear pair list failed";
  }

  //  Test9: Connectivity Manager::BT scan
  //  Aim:  Verify BT scan
  //  Pass criteria: BT scan list returned successfully with the expected device in the list
  TEST_F(AdkBTTests, BTScan) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityBtScanresult,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    std::cout << "wait for 20sec for BT scan to finish" << endl;
    sleep(20);

    AdkMessage message;
    message.mutable_connectivity_bt_scanstart();
    EXPECT_TRUE(message_service_ptr->Send(message));

    bool BT_DEVICE_FOUND = false;
    for(int x = 0; x <= message_queue_.size(); x++) {
      AdkMessage received_message = message_queue_.remove();
      EXPECT_EQ(AdkMessage::kConnectivityBtScanresult, received_message.adk_msg_case());
      std::cout << "BT Device Address -->  "<< received_message.connectivity_bt_scanresult().address() << endl;
      std::cout << "BT Device Name -->  "<< received_message.connectivity_bt_scanresult().name() << endl;
      if(std::string(kPeerBTDeviceName) == received_message.connectivity_bt_scanresult().name()){
        std::cout << "Expected BT Device Found-->  "<< received_message.connectivity_bt_scanresult().name() << endl;
        BT_DEVICE_FOUND = true;
      }
    }
    EXPECT_TRUE(BT_DEVICE_FOUND) << "WARNING: BT scan failed, device not found";
  }

  //  Test10: Connectivity Manager::BT Pair
  //  Aim:  Verify BT pair
  //  Pass criteria: BT paired successfully with the peer device
  TEST_F(AdkBTTests, BTPair) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityBtPaired,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    AdkMessage message;
    auto bt_pair = message.mutable_connectivity_bt_pair();
    bt_pair->set_address(kPeerBTDeviceAddress);
    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityBtPaired, received_message.adk_msg_case());
    EXPECT_EQ(std::string(kPeerBTDeviceAddress), received_message.connectivity_bt_paired().address()) << "WARNING: BT pair failed";
    std::cout << "Paired Address" << received_message.connectivity_bt_paired().address() << endl;
  }


  //  Test11: Connectivity Manager::BT Connect
  //  Aim:  Verify BT connect
  //  Pass criteria: BT connected successfully with the peer device
  TEST_F(AdkBTTests, BTConnect) {
    adk::msg::SubscriptionToken subscription_token;
    adk::msg::SubscriptionToken subscription_token1;

    message_service_ptr->Subscribe(AdkMessage::kConnectivityBtConnected,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    message_service_ptr->Subscribe(AdkMessage::kConnectivityBtErrorresponse,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token1);
    handler_id_list.push_back(subscription_token1);

    sleep(10);
    AdkMessage message;
    auto bt_connect = message.mutable_connectivity_bt_connect();
    bt_connect->set_address(kPeerBTDeviceAddress);
    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();

    if (received_message.connectivity_bt_errorresponse().IsInitialized())
    {
      std::cout <<"BtErrorresponse Status: " << received_message.connectivity_bt_errorresponse().status() << endl;
      std::cout <<"BtErrorresponse Address: " << received_message.connectivity_bt_errorresponse().address() << endl;
      if (received_message.connectivity_bt_errorresponse().status() == "device_already_connected")
      {
          std::cout << "Device already connected" << endl;
          GTEST_SUCCEED();
      }else{
          GTEST_FAIL();
      }

    } else {
      EXPECT_EQ(AdkMessage::kConnectivityBtConnected, received_message.adk_msg_case());
      EXPECT_EQ(std::string(kPeerBTDeviceAddress), received_message.connectivity_bt_connected().address()) << "WARNING: BT connect failed";
    }
  }

  //  Test12: Connectivity Manager::BT Disconnect
  //  Aim:  Verify BT disconnect
  //  Pass criteria: BT disconnected successfully with the peer device
  TEST_F(AdkBTTests, BTDissconnect) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityBtDisconnected,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    AdkMessage message;
    auto bt_disconnect = message.mutable_connectivity_bt_disconnect();
    bt_disconnect->set_address(kPeerBTDeviceAddress);
    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityBtDisconnected, received_message.adk_msg_case());
    EXPECT_EQ(std::string(kPeerBTDeviceAddress), received_message.connectivity_bt_disconnected().address()) << "WARNING: BT disconnect failed";
  }

  //  Test13: Connectivity Manager::BT Connect again
  //  Aim:  Verify BT connect
  //  Pass criteria: BT connected successfully with the peer device
  TEST_F(AdkBTTests, BTReConnect) {
    adk::msg::SubscriptionToken subscription_token;
    adk::msg::SubscriptionToken subscription_token1;

    message_service_ptr->Subscribe(AdkMessage::kConnectivityBtConnected,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    message_service_ptr->Subscribe(AdkMessage::kConnectivityBtErrorresponse,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token1);
    handler_id_list.push_back(subscription_token1);
    sleep(10);
    AdkMessage message;
    auto bt_connect = message.mutable_connectivity_bt_connect();
    bt_connect->set_address(kPeerBTDeviceAddress);
    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    if (received_message.connectivity_bt_errorresponse().IsInitialized())
    {
      std::cout <<"BtErrorresponse Status: " << received_message.connectivity_bt_errorresponse().status() << endl;
      std::cout <<"BtErrorresponse Address: " << received_message.connectivity_bt_errorresponse().address() << endl;
      if (received_message.connectivity_bt_errorresponse().status() == "device_already_connected")
      {
          std::cout << "Device already connected" << endl;
          GTEST_SUCCEED();
      } else {
          GTEST_FAIL();
      }
    } else {
      EXPECT_EQ(AdkMessage::kConnectivityBtConnected, received_message.adk_msg_case());
      EXPECT_EQ(std::string(kPeerBTDeviceAddress), received_message.connectivity_bt_connected().address()) << "WARNING: BT connect again failed";
    }
  }

  //  Test14: Connectivity Manager::BT Disconnect again
  //  Aim:  Verify BT disconnect
  //  Pass criteria: BT disconnected successfully with the peer device
  TEST_F(AdkBTTests, BTDissconnectAgain) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityBtDisconnected,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    AdkMessage message;
    auto bt_disconnect = message.mutable_connectivity_bt_disconnect();
    bt_disconnect->set_address(kPeerBTDeviceAddress);
    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityBtDisconnected, received_message.adk_msg_case());
    EXPECT_EQ(std::string(kPeerBTDeviceAddress), received_message.connectivity_bt_disconnected().address()) << "WARNING: BT disconnect again failed";
  }

  //  Test15: Connectivity Manager::BT ReConnect again
  //  Aim:  Verify BT connect
  //  Pass criteria: BT connected successfully with the peer device
  TEST_F(AdkBTTests, BTReConnectAgain) {
    adk::msg::SubscriptionToken subscription_token;
    adk::msg::SubscriptionToken subscription_token1;

    message_service_ptr->Subscribe(AdkMessage::kConnectivityBtConnected,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    message_service_ptr->Subscribe(AdkMessage::kConnectivityBtErrorresponse,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token1);
    handler_id_list.push_back(subscription_token1);
    sleep(10);
    AdkMessage message;
    auto bt_connect = message.mutable_connectivity_bt_connect();
    bt_connect->set_address(kPeerBTDeviceAddress);
    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    if (received_message.connectivity_bt_errorresponse().IsInitialized())
    {
      std::cout <<"BtErrorresponse Status: " << received_message.connectivity_bt_errorresponse().status() << endl;
      std::cout <<"BtErrorresponse Address: " << received_message.connectivity_bt_errorresponse().address() << endl;
      if (received_message.connectivity_bt_errorresponse().status() == "device_already_connected")
      {
          std::cout << "Device already connected" << endl;
          GTEST_SUCCEED();
      }else{
          GTEST_FAIL();
      }
    } else {
      EXPECT_EQ(AdkMessage::kConnectivityBtConnected, received_message.adk_msg_case());
      EXPECT_EQ(std::string(kPeerBTDeviceAddress), received_message.connectivity_bt_connected().address()) << "WARNING: BT reconnect failed";
    }
  }

  //  Test16: Connectivity Manager::BT unpair
  //  Aim:  Verify BT unpair
  //  Pass criteria: BT unpaired successfully with the peer device
  TEST_F(AdkBTTests, BTUnpair) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityBtUnpaired,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    AdkMessage message;
    auto bt_unpair = message.mutable_connectivity_bt_unpair();
    bt_unpair->set_address(kPeerBTDeviceAddress);
    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityBtUnpaired, received_message.adk_msg_case());
    EXPECT_EQ(std::string(kPeerBTDeviceAddress), received_message.connectivity_bt_unpaired().address()) << "WARNING: BT unpair failed";
  }

  //  Test17: Connectivity Manager::BT scan
  //  Aim:  Verify BT scan again
  //  Pass criteria: BT scan list returned
  TEST_F(AdkBTTests, BTReScan) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityBtScanresult,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    std::cout << "wait for 20sec for BT scan to finish" << endl;
    sleep(20);

    AdkMessage message;
    message.mutable_connectivity_bt_scanstart();
    EXPECT_TRUE(message_service_ptr->Send(message));

    bool BT_DEVICE_FOUND = false;
    for(int x = 0; x <= message_queue_.size(); x++) {
      AdkMessage received_message = message_queue_.remove();
      EXPECT_EQ(AdkMessage::kConnectivityBtScanresult, received_message.adk_msg_case());
      std::cout << "BT Device Address -->  "<< received_message.connectivity_bt_scanresult().address() << endl;
      std::cout << "BT Device Name -->  "<< received_message.connectivity_bt_scanresult().name() << endl;
      if(std::string(kPeerBTDeviceName) == received_message.connectivity_bt_scanresult().name()){
        std::cout << "Expected BT Device Found-->  "<< received_message.connectivity_bt_scanresult().name() << endl;
        BT_DEVICE_FOUND = true;
      }
    }
    EXPECT_TRUE(BT_DEVICE_FOUND) << "WARNING: BT rescan failed, device not found";
  }

  //  Test18: Connectivity Manager::BT scan
  //  Aim:  Verify BT scan once again
  //  Pass criteria: BT scan list returned with the expected peer device
  TEST_F(AdkBTTests, BTReScanAgain) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityBtScanresult,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    std::cout << "wait for 20sec for BT scan to finish" << endl;
    sleep(20);

    AdkMessage message;
    message.mutable_connectivity_bt_scanstart();
    EXPECT_TRUE(message_service_ptr->Send(message));

    bool BT_DEVICE_FOUND = false;
    for(int x = 0; x <= message_queue_.size(); x++) {
      AdkMessage received_message = message_queue_.remove();
      EXPECT_EQ(AdkMessage::kConnectivityBtScanresult, received_message.adk_msg_case());
      std::cout << "BT Device Address -->  "<< received_message.connectivity_bt_scanresult().address() << endl;
      std::cout << "BT Device Name -->  "<< received_message.connectivity_bt_scanresult().name() << endl;
      if(std::string(kPeerBTDeviceName) == received_message.connectivity_bt_scanresult().name()){
        std::cout << "Expected BT Device Found-->  "<< received_message.connectivity_bt_scanresult().name() << endl;
        BT_DEVICE_FOUND = true;
      }
    }
    EXPECT_TRUE(BT_DEVICE_FOUND) << "WARNING: BT rescan again failed, device not found";
  }

  //  Test19: Connectivity Manager::BT Pair
  //  Aim:  Verify BT pair
  //  Pass criteria: BT paired successfully with the peer device
  TEST_F(AdkBTTests, BTRePair) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityBtPaired,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    AdkMessage message;
    auto bt_pair = message.mutable_connectivity_bt_pair();
    bt_pair->set_address(kPeerBTDeviceAddress);
    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityBtPaired, received_message.adk_msg_case());
    EXPECT_EQ(std::string(kPeerBTDeviceAddress), received_message.connectivity_bt_paired().address()) << "WARNING: BT repair failed";
    std::cout << "Paired Address" << received_message.connectivity_bt_paired().address() << endl;
  }

  //  Test20: Connectivity Manager::BT Connect
  //  Aim:  Verify BT connect
  //  Pass criteria: BT connected successfully with the peer device
  TEST_F(AdkBTTests, BTConnectAfterPair) {
    adk::msg::SubscriptionToken subscription_token;
    adk::msg::SubscriptionToken subscription_token1;

    message_service_ptr->Subscribe(AdkMessage::kConnectivityBtConnected,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    message_service_ptr->Subscribe(AdkMessage::kConnectivityBtErrorresponse,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token1);
    handler_id_list.push_back(subscription_token1);
    sleep(10);
    AdkMessage message;
    auto bt_connect = message.mutable_connectivity_bt_connect();
    bt_connect->set_address(kPeerBTDeviceAddress);
    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    if (received_message.connectivity_bt_errorresponse().IsInitialized())
    {
      std::cout <<"BtErrorresponse Status: " << received_message.connectivity_bt_errorresponse().status() << endl;
      std::cout <<"BtErrorresponse Address: " << received_message.connectivity_bt_errorresponse().address() << endl;
      if (received_message.connectivity_bt_errorresponse().status() == "device_already_connected")
      {
          std::cout << "Device already connected" << endl;
          GTEST_SUCCEED();
      }else{
          GTEST_FAIL();
      }
    } else {
      EXPECT_EQ(AdkMessage::kConnectivityBtConnected, received_message.adk_msg_case());
      EXPECT_EQ(std::string(kPeerBTDeviceAddress), received_message.connectivity_bt_connected().address()) << "WARNING: BT connect after pair failed";
    }
  }

  //  Test21: Connectivity Manager::BT disabled after connect
  //  Aim:  Verify BT disabled when connected
  //  Pass criteria: BT disabled successfully
  TEST_F(AdkBTTests, BTDisableAfterConnect) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityBtDisabled,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    AdkMessage message;
    message.mutable_connectivity_bt_disable();
    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityBtDisabled, received_message.adk_msg_case());
    EXPECT_EQ(std::string("success"), received_message.connectivity_bt_disabled().status()) << "WARNING: BT disable after connect failed";
  }

  //  Test22: Connectivity Manager::AdkBTAutoConnect
  //  Aim:  Verify BT auto-connect feature
  //  Pass criteria: BT connected automatically with the paired device when enabled
  TEST_F(AdkBTTests, BTAutoConnect) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityBtConnected,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    AdkMessage message;
    message.mutable_connectivity_bt_enable();
    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityBtConnected, received_message.adk_msg_case());
    EXPECT_EQ(std::string(kPeerBTDeviceAddress), received_message.connectivity_bt_connected().address()) << "WARNING: BT autoconnect failed";
  }


  //  Test23: Connectivity Manager::BT scan when connected
  //  Aim:  Verify BT scan when connected with another device
  //  Pass criteria: BT scan list returned successfully
  TEST_F(AdkBTTests, BTReScanAfterConnect) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityBtScanresult,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    std::cout << "wait for 20sec for BT scan to finish" << endl;
    sleep(20);

    AdkMessage message;
    message.mutable_connectivity_bt_scanstart();
    EXPECT_TRUE(message_service_ptr->Send(message));

    bool BT_DEVICE_FOUND = false;
    for(int x = 0; x <= message_queue_.size(); x++) {
      AdkMessage received_message = message_queue_.remove();
      EXPECT_EQ(AdkMessage::kConnectivityBtScanresult, received_message.adk_msg_case());
      std::cout << "BT Device Address -->  "<< received_message.connectivity_bt_scanresult().address() << endl;
      std::cout << "BT Device Name -->  "<< received_message.connectivity_bt_scanresult().name() << endl;
      if(std::string(kPeerBTDeviceName) == received_message.connectivity_bt_scanresult().name()){
        std::cout << "Expected BT Device Found-->  "<< received_message.connectivity_bt_scanresult().name() << endl;
        BT_DEVICE_FOUND = true;
      }
    }
    EXPECT_TRUE(BT_DEVICE_FOUND) << "WARNING: BT scan after connect failed, device not found";
  }

  //  Test24: Connectivity Manager::AdkBTEnableWhenEnabled
  //  Aim:  Verify BT can be enabled when it's already enabled
  //  Pass criteria: BT enabled successfully
  TEST_F(AdkBTTests, BTEnableWhenEnable) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityBtEnabled,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    AdkMessage message;
    message.mutable_connectivity_bt_enable();
    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityBtEnabled, received_message.adk_msg_case());
    EXPECT_EQ(std::string("success"), received_message.connectivity_bt_enabled().status()) << "WARNING: BT enable when enable failed";
  }

  //  Test25: Connectivity Manager::BT set discoverable
  //  Aim:  Verify BT can be made discoverable
  //  Pass criteria: BT successfully entered in discoverable mode
  TEST_F(AdkBTTests, BTDiscoverable) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityBtDiscoverable,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    AdkMessage message;
    auto discoverable_msg = message.mutable_connectivity_bt_setdiscoverable();
    discoverable_msg->set_timeout(20);
    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityBtDiscoverable, received_message.adk_msg_case());
    EXPECT_EQ(std::string("success"), received_message.connectivity_bt_discoverable().status()) << "WARNING: BT discoverable failed";
  }

  //  Test26: Connectivity Manager::BT disable before get paired list
  //  Aim:  Verify BT disable
  //  Pass criteria: BT disabled successfully
  TEST_F(AdkBTTests, BTDisableBeforeGetPairList) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityBtDisabled,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    AdkMessage message;
    message.mutable_connectivity_bt_disable();
    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityBtDisabled, received_message.adk_msg_case());
    EXPECT_EQ(std::string("success"), received_message.connectivity_bt_disabled().status()) << "WARNING: BT disable before pair list failed";
  }

  //  Test27: Connectivity Manager::AdkBTEnableBeforeGetPairedList
  //  Aim:  Verify BT disable
  //  Pass criteria: BT enabled successfully
  TEST_F(AdkBTTests, BTEnableBeforeGetPairList) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityBtEnabled,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    AdkMessage message;
    message.mutable_connectivity_bt_enable();
    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityBtEnabled, received_message.adk_msg_case());
    EXPECT_EQ(std::string("success"), received_message.connectivity_bt_enabled().status()) << "WARNING: BT enable before get pair list failed";
  }

  //  Test28: Connectivity Manager::get paired list
  //  Aim:  Verify BT get paired list functionality
  //  Pass criteria: BT paired list returned successfully
  TEST_F(AdkBTTests, BTGetPairedList) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityBtPairlist,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    AdkMessage message;
    message.mutable_connectivity_bt_getpairedlist();
    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityBtPairlist, received_message.adk_msg_case());
    bool PAIR_ADDRESS = false;
    int total_pair_list = received_message.connectivity_bt_pairlist().bt_pair_list().size();
    for (int index = 0; index <= total_pair_list-1; index++) {
      if (received_message.connectivity_bt_pairlist().bt_pair_list(index).address() == std::string(kPeerBTDeviceName)) {
        cout << "Expected BT address in pair list -> " << received_message.connectivity_bt_pairlist().bt_pair_list(index).address() << endl;
        PAIR_ADDRESS = true;
      }
      break;
    }
    EXPECT_TRUE(PAIR_ADDRESS) << "Expected BT address not found in pair list";
  }

  //  Test29: Connectivity Manager::BT exit discoverable mode
  //  Aim:  Verify BT can be exited from discoverable mode after enable
  //  Pass criteria: BT successfully exits discoverable mode
  TEST_F(AdkBTTests, BTExitDiscoverable) {
    adk::msg::SubscriptionToken subscription_token;
    message_service_ptr->Subscribe(AdkMessage::kConnectivityBtDiscoverable,
                                 [this](AdkMessage received_command) {
                                   message_queue_.add(received_command);
                                 },
                                 &subscription_token);
    handler_id_list.push_back(subscription_token);

    AdkMessage message;
    message.mutable_connectivity_bt_exitdiscoverable();
    EXPECT_TRUE(message_service_ptr->Send(message));

    AdkMessage received_message = message_queue_.remove();
    EXPECT_EQ(AdkMessage::kConnectivityBtDiscoverable, received_message.adk_msg_case());
    EXPECT_EQ(std::string("success"), received_message.connectivity_bt_discoverable().status()) << "WARNING: BT exit discoverable failed";
  }



