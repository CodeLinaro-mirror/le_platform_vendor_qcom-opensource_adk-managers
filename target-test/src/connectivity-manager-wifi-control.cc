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

using std::cout;
using std::endl;
namespace dbus = core::dbus;
namespace ipc = adk::ipc;

int test_num = 1;

//  ********************* Modify the below for the test environment **********
// Enter the home AP credentials
const char *kHomeAPSSID = "my-home-AP-SSID";
const char *kHomeAPPassword = "my-home-AP-Password";

//  Surround Onboard AP - use a phone hotspot for testing
const char *kSurroundOnboardAPSSID = "my-surround-AP-SSID";

//  MLAN AP SSID - This needs to changed for the device under test
const char *kMLANAPSSID = "my-MLAN-AP-SSID";

//  MLAN AP password - This needs to changed for the device under test
const char *kMLANAPPassword = "my-MLAN-AP-Password";

// ***************************** End of test environment constants **********

// TO-DO: Move the below server and client lambda functions
// in all the tests as a standard function

//  Test: Connectivity Manager::Wi-Fi enable
//  Aim:  Verify if Wi-Fi can be enabled in the platform
//  Pass criteria: Wi-Fi gets enabled successfully
TEST(AdkConnectivityManager,
     AdkWiFiEnable) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::wifi-control::AdkWiFiEnable"
       << endl;

  map_command["key"] = core::dbus::types::Variant::encode<std::string>("");
  auto command_payload =
      std::make_tuple("connectivity", "wifi.enable", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");
  auto expected_signal_payload =
      std::make_tuple("connectivity", "wifi.enabled", map_status);

  ipc::Service::AdkMessageSignalPayload received_signal_payload;

  auto server = [this, command_payload, &server_up, &client_ready]() {
    auto bus = ipc::the_session_bus();
    auto server = dbus::Service::add_service<ipc::Service>(bus);
    auto object = server->add_object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});

    cout << "Server started" << endl;

    server_up.try_signal_ready_for(std::chrono::milliseconds{1000});

    EXPECT_EQ(std::uint32_t(1), client_ready.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{1000}));

    object->emit_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage,
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>(
                        command_payload);
    cout << "Server command sent" << endl;

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  auto client = [this, expected_signal_payload,
                 &received_signal_payload,
                 &server_up,
                 &client_ready]() {
    auto bus = ipc::the_session_bus();
    std::thread t{std::bind(&dbus::Bus::run, bus)};

    cout << "Client started" << endl;

    EXPECT_EQ(std::uint32_t(1), server_up.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{1000}));

    auto stub_server = dbus::Service::use_service(
        bus, dbus::traits::Service<ipc::Service>::interface_name());

    auto object = stub_server->object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});

    auto objectsignal =
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>();

    // Create a generic match rule to listen to all events emitted by a
    // ADK IPC object, independent of sender.
    dbus::MatchRule rule;
    rule.type(dbus::Message::Type::signal)
        .sender("")
        .interface("")
        .member("")
        .path(dbus::types::ObjectPath(
            dbus::traits::Service<ipc::Service>::object_path()));
    // Add this rule to the bus
    // (calls the low level DBus api with this matching rule).
    bus->add_match(rule);

    std::vector<std::pair<std::size_t, std::string>> match_args{{0, "connectivity"},{1, "wifi.enabled"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus signal received \n";
          received_signal_payload = status;
          bus->stop();
        }, match_args);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{1000});

    cout << "Client waiting for signal" << endl;

    if (t.joinable()) t.join();


    EXPECT_EQ(std::get<0>(expected_signal_payload),
              std::get<0>(received_signal_payload));

    EXPECT_EQ(std::get<1>(expected_signal_payload),
              std::get<1>(received_signal_payload));

    auto payload_map = std::get<2>(received_signal_payload);
    EXPECT_EQ(payload_map.find("status")->second.as<std::string>(),
              std::string("success"));

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}


//  Test: Connectivity Manager::Wi-Fi onboarding
//  Aim:  Verify if Wi-Fi onboarding can be started
//  Pass criteria: Wi-Fi onboarding started successfully
TEST(AdkConnectivityManager,
     AdkWiFiOnboarding) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::wifi-control:AdkWiFiOnboarding"
       << endl;

  map_command["key"] = core::dbus::types::Variant::encode<std::string>("");
  auto command_payload =
      std::make_tuple("connectivity", "wifi.onboard", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");

  auto expected_signal_payload =
      std::make_tuple("connectivity", "wifi.onboarding", map_status);

  ipc::Service::AdkMessageSignalPayload received_signal_payload;

  auto server = [this, command_payload, &server_up, &client_ready]() {
    auto bus = ipc::the_session_bus();
    auto server = dbus::Service::add_service<ipc::Service>(bus);
    auto object = server->add_object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});

    cout << "Server started" << endl;

    server_up.try_signal_ready_for(std::chrono::milliseconds{1000});

    EXPECT_EQ(std::uint32_t(1), client_ready.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{1000}));

    object->emit_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage,
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>(
                        command_payload);
    cout << "Server command sent" << endl;

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  auto client = [this, expected_signal_payload,
                 &received_signal_payload,
                 &server_up,
                 &client_ready]() {
    auto bus = ipc::the_session_bus();
    std::thread t{std::bind(&dbus::Bus::run, bus)};

    cout << "Client started" << endl;

    EXPECT_EQ(std::uint32_t(1), server_up.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{1000}));

    auto stub_server = dbus::Service::use_service(
        bus, dbus::traits::Service<ipc::Service>::interface_name());

    auto object = stub_server->object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});

    auto objectsignal =
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>();

    // Create a generic match rule to listen to all events emitted by a
    // ADK IPC object, independent of sender.
    dbus::MatchRule rule;
    rule.type(dbus::Message::Type::signal)
        .sender("")
        .interface("")
        .member("")
        .path(dbus::types::ObjectPath(
            dbus::traits::Service<ipc::Service>::object_path()));
    // Add this rule to the bus
    // (calls the low level DBus api with this matching rule).
    bus->add_match(rule);

    std::vector<std::pair<std::size_t, std::string>> match_args{{0, "connectivity"},{1, "wifi.onboarding"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus signal received \n";
          received_signal_payload = status;
          bus->stop();
        }, match_args);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{1000});

    cout << "Client waiting for signal" << endl;

    if (t.joinable()) t.join();

    EXPECT_EQ(std::get<0>(expected_signal_payload),
              std::get<0>(received_signal_payload));

    EXPECT_EQ(std::get<1>(expected_signal_payload),
              std::get<1>(received_signal_payload));

    auto payload_map = std::get<2>(received_signal_payload);

    EXPECT_EQ(payload_map.find("status")->second.as<std::string>(),
              std::string("success"));

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}

//  Test: Connectivity Manager::Wi-Fi scan
//  Aim:  Verify if Wi-Fi scan can be done
//  Pass criteria: Wi-Fi scan results received which includes the expected AP SSID
TEST(AdkConnectivityManager,
     AdkWiFiScan) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::wifi-control::AdkWiFiScan"
       << endl;

  sleep(5);

  map_command["key"] = core::dbus::types::Variant::encode<std::string>("");
  auto command_payload =
      std::make_tuple("connectivity", "wifi.scan", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");

  auto expected_signal_payload =
      std::make_tuple("connectivity", "wifi.scan_result", map_status);

  ipc::Service::AdkMessageSignalPayload received_signal_payload;

  auto server = [this, command_payload, &server_up, &client_ready]() {
    auto bus = ipc::the_session_bus();
    auto server = dbus::Service::add_service<ipc::Service>(bus);
    auto object = server->add_object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});

    cout << "Server started" << endl;

    server_up.try_signal_ready_for(std::chrono::milliseconds{1000});

    EXPECT_EQ(std::uint32_t(1), client_ready.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{1000}));

    object->emit_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage,
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>(
                        command_payload);
    cout << "Server command sent" << endl;

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  auto client = [this, expected_signal_payload,
                 &received_signal_payload,
                 &server_up,
                 &client_ready]() {
    auto bus = ipc::the_session_bus();
    std::thread t{std::bind(&dbus::Bus::run, bus)};
    typedef std::map<std::string, core::dbus::types::Variant> ScanInfoMapEntry;
    std::string scan_index;
    int index;

    cout << "Client started" << endl;

    EXPECT_EQ(std::uint32_t(1), server_up.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{1000}));

    auto stub_server = dbus::Service::use_service(
        bus, dbus::traits::Service<ipc::Service>::interface_name());

    auto object = stub_server->object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});

    auto objectsignal =
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>();

    // Create a generic match rule to listen to all events emitted by a
    // ADK IPC object, independent of sender.
    dbus::MatchRule rule;
    rule.type(dbus::Message::Type::signal)
        .sender("")
        .interface("")
        .member("")
        .path(dbus::types::ObjectPath(
            dbus::traits::Service<ipc::Service>::object_path()));
    // Add this rule to the bus
    // (calls the low level DBus api with this matching rule).
    bus->add_match(rule);

    std::vector<std::pair<std::size_t, std::string>> match_args{{0, "connectivity"},{1, "wifi.scan_result"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus signal received \n";
          received_signal_payload = status;
          bus->stop();
        }, match_args);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{1000});

    cout << "Client waiting for signal" << endl;

    if (t.joinable()) t.join();

    EXPECT_EQ(std::get<0>(expected_signal_payload),
              std::get<0>(received_signal_payload));

    EXPECT_EQ(std::get<1>(expected_signal_payload),
              std::get<1>(received_signal_payload));

    auto payload_map = std::get<2>(received_signal_payload);
    EXPECT_EQ(payload_map.find("status")->second.as<std::string>(),
              std::string("success"));

    cout << "Received payload size: " << payload_map.size() << endl;
    int max_scan_list = payload_map.size() - 1;

    // There should be at least one scan entry
    EXPECT_GT(max_scan_list, 1);

    for (index = 1; index <= max_scan_list; index++) {
        scan_index = "scan_entry_" + index;
        auto scaninfo1_map =
            payload_map.find(scan_index)->second.as<ScanInfoMapEntry>();
        if (scaninfo1_map.find("ssid")->second.as<std::string>() ==
            std::string(kHomeAPSSID)) {
          cout << "Home AP in scan list" << endl;
          break;
        }
    }
    EXPECT_GT(max_scan_list, index);

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}

//  Test: Connectivity Manager::Wi-Fi connect
//  Aim:  Verify Wi-Fi can be connected in STA mode to AP (home-AP).
//  Pass criteria: Wi-Fi gets successfully to home-AP
TEST(AdkConnectivityManager,
     AdkWiFiConnect) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::wifi-control::AdkWiFiConnect"
       << endl;

  map_command["ssid"] =
      core::dbus::types::Variant::encode<std::string>(kHomeAPSSID);

  map_command["password"] =
      core::dbus::types::Variant::encode<std::string>(kHomeAPPassword);

  map_command["homeAP"] =
      core::dbus::types::Variant::encode<bool>(1);

  auto command_payload =
      std::make_tuple("connectivity", "wifi.connect", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");

  auto expected_signal_payload_1 =
      std::make_tuple("connectivity", "wifi.connected", map_status);

  ipc::Service::AdkMessageSignalPayload received_signal_payload_1;
  ipc::Service::AdkMessageSignalPayload received_signal_payload_2;

  auto server = [this, command_payload, &server_up, &client_ready]() {
    auto bus = ipc::the_session_bus();
    auto server = dbus::Service::add_service<ipc::Service>(bus);
    auto object = server->add_object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});

    cout << "Server started" << endl;

    server_up.try_signal_ready_for(std::chrono::milliseconds{1000});

    EXPECT_EQ(std::uint32_t(1), client_ready.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{1000}));

    object->emit_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage,
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>(
                        command_payload);
    cout << "Server command sent" << endl;

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  auto client = [this,
                 expected_signal_payload_1,
                 &server_up, &client_ready]() {
    auto bus = ipc::the_session_bus();
    std::thread t{std::bind(&dbus::Bus::run, bus)};

    EXPECT_EQ(std::uint32_t(1), server_up.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{500}));

    auto stub_server = dbus::Service::use_service(
        bus, dbus::traits::Service<ipc::Service>::interface_name());
    auto object = stub_server->object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});
    auto objectsignal =
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>();

    // Create a generic match rule to listen to all events emitted by a
    // ADK IPC object, independent of sender.
    dbus::MatchRule rule;
    rule.type(dbus::Message::Type::signal)
        .sender("")
        .interface("")
        .member("")
        .path(dbus::types::ObjectPath(
            dbus::traits::Service<ipc::Service>::object_path()));
    // Add this rule to the bus
    // (calls the low level DBus api with this matching rule).
    bus->add_match(rule);

    ipc::Service::AdkMessageSignalPayload received_signal_payload_1;
    ipc::Service::AdkMessageSignalPayload received_signal_payload_2;

    std::vector<std::pair<std::size_t, std::string>> match_args_1{{0, "connectivity"},{1, "wifi.connected"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_1](
            ipc::Service::AdkMessageSignalPayload status) {
          std::cout << "AdkStatus signal1 received \n";
          received_signal_payload_1 = status;
          bus->stop();
       }, match_args_1);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{500});

    if (t.joinable()) t.join();

    EXPECT_EQ(std::get<0>(expected_signal_payload_1),
              std::get<0>(received_signal_payload_1));
    EXPECT_EQ(std::get<1>(expected_signal_payload_1),
              std::get<1>(received_signal_payload_1));

    auto payload_map = std::get<2>(received_signal_payload_1);
    EXPECT_EQ(payload_map.find("status")->second.as<std::string>(),
              std::string("success"));

    EXPECT_EQ(payload_map.find("ssid")->second.as<std::string>(),
              std::string(kHomeAPSSID));

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}

//  Test: Connectivity Manager::Wi-Fi scan after connect
//  Aim:  Verify Wi-Fi scan can be performed when the STA mode is connected to AP
//  Pass criteria: Wi-Fi scan results received successfully
TEST(AdkConnectivityManager,
     AdkWiFiScanAfterConnect) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::wifi-control::AdkWiFiScanAfterConnect"
       << endl;

  sleep(5);

  map_command["key"] = core::dbus::types::Variant::encode<std::string>("");
  auto command_payload =
      std::make_tuple("connectivity", "wifi.scan", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");

  auto expected_signal_payload =
      std::make_tuple("connectivity", "wifi.scan_result", map_status);

  ipc::Service::AdkMessageSignalPayload received_signal_payload;

  auto server = [this, command_payload, &server_up, &client_ready]() {
    auto bus = ipc::the_session_bus();
    auto server = dbus::Service::add_service<ipc::Service>(bus);
    auto object = server->add_object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});

    cout << "Server started" << endl;

    server_up.try_signal_ready_for(std::chrono::milliseconds{1000});

    EXPECT_EQ(std::uint32_t(1), client_ready.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{1000}));

    object->emit_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage,
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>(
                        command_payload);
    cout << "Server command sent" << endl;

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  auto client = [this, expected_signal_payload,
                 &received_signal_payload,
                 &server_up,
                 &client_ready]() {
    auto bus = ipc::the_session_bus();
    std::thread t{std::bind(&dbus::Bus::run, bus)};
    typedef std::map<std::string, core::dbus::types::Variant> ScanInfoMapEntry;
    std::string scan_index;
    int index;

    cout << "Client started" << endl;

    EXPECT_EQ(std::uint32_t(1), server_up.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{1000}));

    auto stub_server = dbus::Service::use_service(
        bus, dbus::traits::Service<ipc::Service>::interface_name());

    auto object = stub_server->object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});

    auto objectsignal =
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>();

    // Create a generic match rule to listen to all events emitted by a
    // ADK IPC object, independent of sender.
    dbus::MatchRule rule;
    rule.type(dbus::Message::Type::signal)
        .sender("")
        .interface("")
        .member("")
        .path(dbus::types::ObjectPath(
            dbus::traits::Service<ipc::Service>::object_path()));
    // Add this rule to the bus
    // (calls the low level DBus api with this matching rule).
    bus->add_match(rule);

    std::vector<std::pair<std::size_t, std::string>> match_args{{0, "connectivity"},{1, "wifi.scan_result"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus signal received \n";
          received_signal_payload = status;
          bus->stop();
        }, match_args);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{1000});

    cout << "Client waiting for signal" << endl;

    if (t.joinable()) t.join();

    EXPECT_EQ(std::get<0>(expected_signal_payload),
              std::get<0>(received_signal_payload));

    EXPECT_EQ(std::get<1>(expected_signal_payload),
              std::get<1>(received_signal_payload));

    auto payload_map = std::get<2>(received_signal_payload);
    EXPECT_EQ(payload_map.find("status")->second.as<std::string>(),
              std::string("success"));

    cout << "Received payload size: " << payload_map.size() << endl;
    int max_scan_list = payload_map.size() - 1;

    // There should be at least one scan entry
    EXPECT_GT(max_scan_list, 1);

    for (index = 1; index <= max_scan_list; index++) {
        scan_index = "scan_entry_" + index;
        auto scaninfo1_map =
            payload_map.find(scan_index)->second.as<ScanInfoMapEntry>();
        if (scaninfo1_map.find("ssid")->second.as<std::string>() ==
            std::string(kHomeAPSSID)) {
          cout << "Home AP in scan list" << endl;
          break;
        }
    }
    EXPECT_GT(max_scan_list, index);

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}

//  Test: Connectivity Manager::Wi-Fi complete onboarding
//  Aim:  Verify Wi-Fi onboarding can be completed when the STA mode is connected to AP.
//  Pass criteria: Wi-Fi onboarding completed successfully
TEST(AdkConnectivityManager,
     AdkWiFiCompleteOnboarding) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::wifi-control:AdkWiFiCompleteOnboarding"
       << endl;

  map_command["key"] = core::dbus::types::Variant::encode<std::string>("");
  auto command_payload =
      std::make_tuple("connectivity", "wifi.complete_onboarding", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");

  auto expected_signal_payload =
      std::make_tuple("connectivity", "wifi.onboarded", map_status);

  ipc::Service::AdkMessageSignalPayload received_signal_payload;

  auto server = [this, command_payload, &server_up, &client_ready]() {
    auto bus = ipc::the_session_bus();
    auto server = dbus::Service::add_service<ipc::Service>(bus);
    auto object = server->add_object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});

    cout << "Server started" << endl;

    server_up.try_signal_ready_for(std::chrono::milliseconds{1000});

    EXPECT_EQ(std::uint32_t(1), client_ready.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{1000}));

    object->emit_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage,
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>(
                        command_payload);
    cout << "Server command sent" << endl;

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  auto client = [this, expected_signal_payload,
                 &received_signal_payload,
                 &server_up,
                 &client_ready]() {
    auto bus = ipc::the_session_bus();
    std::thread t{std::bind(&dbus::Bus::run, bus)};

    cout << "Client started" << endl;

    EXPECT_EQ(std::uint32_t(1), server_up.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{1000}));

    auto stub_server = dbus::Service::use_service(
        bus, dbus::traits::Service<ipc::Service>::interface_name());

    auto object = stub_server->object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});

    auto objectsignal =
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>();

    // Create a generic match rule to listen to all events emitted by a
    // ADK IPC object, independent of sender.
    dbus::MatchRule rule;
    rule.type(dbus::Message::Type::signal)
        .sender("")
        .interface("")
        .member("")
        .path(dbus::types::ObjectPath(
            dbus::traits::Service<ipc::Service>::object_path()));
    // Add this rule to the bus
    // (calls the low level DBus api with this matching rule).
    bus->add_match(rule);

    std::vector<std::pair<std::size_t, std::string>> match_args{{0, "connectivity"},{1, "wifi.onboarded"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus signal received \n";
          received_signal_payload = status;
          bus->stop();
        }, match_args);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{1000});

    cout << "Client waiting for signal" << endl;

    if (t.joinable()) t.join();

    EXPECT_EQ(std::get<0>(expected_signal_payload),
              std::get<0>(received_signal_payload));

    EXPECT_EQ(std::get<1>(expected_signal_payload),
              std::get<1>(received_signal_payload));

    auto payload_map = std::get<2>(received_signal_payload);

    EXPECT_EQ(payload_map.find("status")->second.as<std::string>(),
              std::string("success"));

    EXPECT_EQ(payload_map.find("ssid")->second.as<std::string>(),
              std::string(kHomeAPSSID));

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}

//  Test: Connectivity Manager::Wi-Fi scan after onboarded
//  Aim:  Verify Wi-Fi scan can be performed once onboarded
//  Pass criteria: Wi-Fi scan results received
TEST(AdkConnectivityManager,
     AdkWiFiScanAfterOnboarded) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::wifi-control::AdkWiFiScanAfterOnboarded"
       << endl;

  sleep(5);

  map_command["key"] = core::dbus::types::Variant::encode<std::string>("");
  auto command_payload =
      std::make_tuple("connectivity", "wifi.scan", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");

  auto expected_signal_payload =
      std::make_tuple("connectivity", "wifi.scan_result", map_status);

  ipc::Service::AdkMessageSignalPayload received_signal_payload;

  auto server = [this, command_payload, &server_up, &client_ready]() {
    auto bus = ipc::the_session_bus();
    auto server = dbus::Service::add_service<ipc::Service>(bus);
    auto object = server->add_object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});

    cout << "Server started" << endl;

    server_up.try_signal_ready_for(std::chrono::milliseconds{1000});

    EXPECT_EQ(std::uint32_t(1), client_ready.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{1000}));

    object->emit_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage,
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>(
                        command_payload);
    cout << "Server command sent" << endl;

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  auto client = [this, expected_signal_payload,
                 &received_signal_payload,
                 &server_up,
                 &client_ready]() {
    auto bus = ipc::the_session_bus();
    std::thread t{std::bind(&dbus::Bus::run, bus)};
    typedef std::map<std::string, core::dbus::types::Variant> ScanInfoMapEntry;
    std::string scan_index;
    int index;

    cout << "Client started" << endl;

    EXPECT_EQ(std::uint32_t(1), server_up.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{1000}));

    auto stub_server = dbus::Service::use_service(
        bus, dbus::traits::Service<ipc::Service>::interface_name());

    auto object = stub_server->object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});

    auto objectsignal =
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>();

    // Create a generic match rule to listen to all events emitted by a
    // ADK IPC object, independent of sender.
    dbus::MatchRule rule;
    rule.type(dbus::Message::Type::signal)
        .sender("")
        .interface("")
        .member("")
        .path(dbus::types::ObjectPath(
            dbus::traits::Service<ipc::Service>::object_path()));
    // Add this rule to the bus
    // (calls the low level DBus api with this matching rule).
    bus->add_match(rule);

    std::vector<std::pair<std::size_t, std::string>> match_args{{0, "connectivity"},{1, "wifi.scan_result"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus signal received \n";
          received_signal_payload = status;
          bus->stop();
        }, match_args);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{1000});

    cout << "Client waiting for signal" << endl;

    if (t.joinable()) t.join();

    EXPECT_EQ(std::get<0>(expected_signal_payload),
              std::get<0>(received_signal_payload));

    EXPECT_EQ(std::get<1>(expected_signal_payload),
              std::get<1>(received_signal_payload));

    auto payload_map = std::get<2>(received_signal_payload);
    EXPECT_EQ(payload_map.find("status")->second.as<std::string>(),
              std::string("success"));

    cout << "Received payload size: " << payload_map.size() << endl;
    int max_scan_list = payload_map.size() - 1;

    // There should be at least one scan entry
    EXPECT_GT(max_scan_list, 1);

    for (index = 1; index <= max_scan_list; index++) {
        scan_index = "scan_entry_" + index;
        auto scaninfo1_map =
            payload_map.find(scan_index)->second.as<ScanInfoMapEntry>();
        if (scaninfo1_map.find("ssid")->second.as<std::string>() ==
            std::string(kHomeAPSSID)) {
          cout << "Home AP in scan list" << endl;
          break;
        }
    }
    EXPECT_GT(max_scan_list, index);

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}

//  Test: Connectivity Manager::Wi-Fi connect when onboarded
//  Aim:  Verify Wi-Fi connect (to another AP) be performed once onboarded
//  Pass criteria: Wi-Fi connected successfully
TEST(AdkConnectivityManager,
     AdkWiFiConnectWhenOnboarded) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  sleep(15);

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::wifi-control::AdkWiFiConnectWhenOnboarded" << endl;  // NOLINT

  map_command["ssid"] =
      core::dbus::types::Variant::encode<std::string>(kHomeAPSSID);

  map_command["password"] =
      core::dbus::types::Variant::encode<std::string>(kHomeAPPassword);

  map_command["homeAP"] =
      core::dbus::types::Variant::encode<bool>(1);

  auto command_payload =
      std::make_tuple("connectivity", "wifi.connect", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");

  auto expected_signal_payload =
      std::make_tuple("connectivity", "wifi.connected", map_status);


  ipc::Service::AdkMessageSignalPayload received_signal_payload;

  auto server = [this, command_payload, &server_up, &client_ready]() {
    auto bus = ipc::the_session_bus();
    auto server = dbus::Service::add_service<ipc::Service>(bus);
    auto object = server->add_object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});

    cout << "Server started" << endl;

    server_up.try_signal_ready_for(std::chrono::milliseconds{1000});

    EXPECT_EQ(std::uint32_t(1), client_ready.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{1000}));

    object->emit_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage,
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>(
                        command_payload);
    cout << "Server command sent" << endl;

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  auto client = [this,
                 expected_signal_payload,
                 &server_up, &client_ready]() {
    auto bus = ipc::the_session_bus();
    std::thread t{std::bind(&dbus::Bus::run, bus)};

    EXPECT_EQ(std::uint32_t(1), server_up.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{500}));

    auto stub_server = dbus::Service::use_service(
        bus, dbus::traits::Service<ipc::Service>::interface_name());
    auto object = stub_server->object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});
    auto objectsignal =
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>();

    // Create a generic match rule to listen to all events emitted by a
    // ADK IPC object, independent of sender.
    dbus::MatchRule rule;
    rule.type(dbus::Message::Type::signal)
        .sender("")
        .interface("")
        .member("")
        .path(dbus::types::ObjectPath(
            dbus::traits::Service<ipc::Service>::object_path()));
    // Add this rule to the bus
    // (calls the low level DBus api with this matching rule).
    bus->add_match(rule);

    ipc::Service::AdkMessageSignalPayload received_signal_payload;

    std::vector<std::pair<std::size_t, std::string>> match_args{{0, "connectivity"},{1, "wifi.connected"}};  // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus signal received \n";
          received_signal_payload = status;
          bus->stop();
        }, match_args);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{500});

    if (t.joinable()) t.join();
    EXPECT_EQ(std::get<0>(expected_signal_payload),
              std::get<0>(received_signal_payload));

    EXPECT_EQ(std::get<1>(expected_signal_payload),
              std::get<1>(received_signal_payload));

    auto payload_map = std::get<2>(received_signal_payload);
    EXPECT_EQ(payload_map.find("status")->second.as<std::string>(),
              std::string("success"));

    EXPECT_EQ(payload_map.find("ssid")->second.as<std::string>(),
              std::string(kHomeAPSSID));

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}


//  Test: Connectivity Manager::Wi-Fi disable
//  Aim:  Verify Wi-Fi can be disabled
//  Pass criteria: Wi-Fi disabled successfully
TEST(AdkConnectivityManager,
     AdkWiFiDisable) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::wifi-control::AdkWiFiDisable"
       << endl;

  map_command["key"] = core::dbus::types::Variant::encode<std::string>("");

  auto command_payload =
      std::make_tuple("connectivity", "wifi.disable", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");

  auto expected_signal_payload =
      std::make_tuple("connectivity", "wifi.disabled", map_status);

  ipc::Service::AdkMessageSignalPayload received_signal_payload;


  auto server = [this, command_payload, &server_up, &client_ready]() {
    auto bus = ipc::the_session_bus();
    auto server = dbus::Service::add_service<ipc::Service>(bus);
    auto object = server->add_object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});

    cout << "Server started" << endl;

    server_up.try_signal_ready_for(std::chrono::milliseconds{1000});

    EXPECT_EQ(std::uint32_t(1), client_ready.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{1000}));

    object->emit_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage,
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>(
                        command_payload);
    cout << "Server command sent" << endl;

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  auto client = [this, expected_signal_payload,
                 &received_signal_payload,
                 &server_up,
                 &client_ready]() {
    auto bus = ipc::the_session_bus();
    std::thread t{std::bind(&dbus::Bus::run, bus)};

    cout << "Client started" << endl;

    EXPECT_EQ(std::uint32_t(1), server_up.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{1000}));

    auto stub_server = dbus::Service::use_service(
        bus, dbus::traits::Service<ipc::Service>::interface_name());

    auto object = stub_server->object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});

    auto objectsignal =
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>();

    // Create a generic match rule to listen to all events emitted by a
    // ADK IPC object, independent of sender.
    dbus::MatchRule rule;
    rule.type(dbus::Message::Type::signal)
        .sender("")
        .interface("")
        .member("")
        .path(dbus::types::ObjectPath(
            dbus::traits::Service<ipc::Service>::object_path()));
    // Add this rule to the bus
    // (calls the low level DBus api with this matching rule).
    bus->add_match(rule);

    std::vector<std::pair<std::size_t, std::string>> match_args{{0, "connectivity"},{1, "wifi.disabled"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus signal received \n";
          received_signal_payload = status;
          bus->stop();
        }, match_args);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{1000});

    cout << "Client waiting for signal" << endl;

    if (t.joinable()) t.join();

    EXPECT_EQ(std::get<0>(expected_signal_payload),
              std::get<0>(received_signal_payload));

    EXPECT_EQ(std::get<1>(expected_signal_payload),
              std::get<1>(received_signal_payload));

    auto payload_map = std::get<2>(received_signal_payload);
    EXPECT_EQ(payload_map.find("status")->second.as<std::string>(),
              std::string("success"));

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}

//  Test: Connectivity Manager::Wi-Fi onboarding when Wi-Fi is disabled
//  Aim:  Verify Wi-Fi onboarding cannot be done when Wi-Fi is disabled
//  Pass criteria: Wi-Fi onboarding request failed
TEST(AdkConnectivityManager,
     AdkWiFiOnboardingWhenDisabled) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::wifi-control::AdkWiFiOnboardingWhenDisabled" << endl; // NOLINT

  map_command["key"] =
      core::dbus::types::Variant::encode<std::string>("");

  auto command_payload =
      std::make_tuple("connectivity", "wifi.onboard", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("fail");

  auto expected_signal_payload =
      std::make_tuple("connectivity", "wifi.onboarding", map_status);

  ipc::Service::AdkMessageSignalPayload received_signal_payload;

  auto server = [this, command_payload, &server_up, &client_ready]() {
    auto bus = ipc::the_session_bus();
    auto server = dbus::Service::add_service<ipc::Service>(bus);
    auto object = server->add_object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});

    cout << "Server started" << endl;

    server_up.try_signal_ready_for(std::chrono::milliseconds{1000});

    EXPECT_EQ(std::uint32_t(1), client_ready.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{1000}));

    object->emit_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage,
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>(
                        command_payload);
    cout << "Server command sent" << endl;

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };
  auto client = [this, expected_signal_payload,
                 &received_signal_payload,
                 &server_up,
                 &client_ready]() {
    auto bus = ipc::the_session_bus();
    std::thread t{std::bind(&dbus::Bus::run, bus)};

    cout << "Client started" << endl;

    EXPECT_EQ(std::uint32_t(1), server_up.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{1000}));

    auto stub_server = dbus::Service::use_service(
        bus, dbus::traits::Service<ipc::Service>::interface_name());

    auto object = stub_server->object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});

    auto objectsignal =
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>();

    // Create a generic match rule to listen to all events emitted by a
    // ADK IPC object, independent of sender.
    dbus::MatchRule rule;
    rule.type(dbus::Message::Type::signal)
        .sender("")
        .interface("")
        .member("")
        .path(dbus::types::ObjectPath(
            dbus::traits::Service<ipc::Service>::object_path()));
    // Add this rule to the bus
    // (calls the low level DBus api with this matching rule).
    bus->add_match(rule);

    std::vector<std::pair<std::size_t, std::string>> match_args{{0, "connectivity"},{1, "wifi.onboarding"}};  // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus signal received \n";
          received_signal_payload = status;
          bus->stop();
        }, match_args);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{1000});

    cout << "Client waiting for signal" << endl;

    if (t.joinable()) t.join();

    EXPECT_EQ(std::get<0>(expected_signal_payload),
              std::get<0>(received_signal_payload));

    EXPECT_EQ(std::get<1>(expected_signal_payload),
              std::get<1>(received_signal_payload));

    auto payload_map = std::get<2>(received_signal_payload);
    EXPECT_EQ(payload_map.find("status")->second.as<std::string>(),
              std::string("fail"));

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}

//  Test: Connectivity Manager::Wi-Fi scan when Wi-Fi is disabled
//  Aim:  Verify Wi-Fi scan cannot be done when Wi-Fi is disabled
//  Pass criteria: Wi-Fi scan request failed
TEST(AdkConnectivityManager,
     AdkWiFiScanWhenDisabled) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::wifi-control::AdkWiFiScanWhenDisabled" << endl; // NOLINT

  sleep(5);
  map_command["key"] = core::dbus::types::Variant::encode<std::string>("");
  auto command_payload =
      std::make_tuple("connectivity", "wifi.scan", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("fail");

  auto expected_signal_payload =
      std::make_tuple("connectivity", "wifi.scan_result", map_status);

  ipc::Service::AdkMessageSignalPayload received_signal_payload;

  auto server = [this, command_payload, &server_up, &client_ready]() {
    auto bus = ipc::the_session_bus();
    auto server = dbus::Service::add_service<ipc::Service>(bus);
    auto object = server->add_object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});

    cout << "Server started" << endl;

    server_up.try_signal_ready_for(std::chrono::milliseconds{1000});

    EXPECT_EQ(std::uint32_t(1), client_ready.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{1000}));

    object->emit_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage,
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>(
                        command_payload);
    cout << "Server command sent" << endl;

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  auto client = [this, expected_signal_payload,
                 &received_signal_payload,
                 &server_up,
                 &client_ready]() {
    auto bus = ipc::the_session_bus();
    std::thread t{std::bind(&dbus::Bus::run, bus)};

    cout << "Client started" << endl;

    EXPECT_EQ(std::uint32_t(1), server_up.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{1000}));

    auto stub_server = dbus::Service::use_service(
        bus, dbus::traits::Service<ipc::Service>::interface_name());

    auto object = stub_server->object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});

    auto objectsignal =
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>();

    // Create a generic match rule to listen to all events emitted by a
    // ADK IPC object, independent of sender.
    dbus::MatchRule rule;
    rule.type(dbus::Message::Type::signal)
        .sender("")
        .interface("")
        .member("")
        .path(dbus::types::ObjectPath(
            dbus::traits::Service<ipc::Service>::object_path()));
    // Add this rule to the bus
    // (calls the low level DBus api with this matching rule).
    bus->add_match(rule);

    std::vector<std::pair<std::size_t, std::string>> match_args{{0, "connectivity"},{1, "wifi.scan_result"}};  // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus signal received \n";
          received_signal_payload = status;
          bus->stop();
        }, match_args);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{1000});

    cout << "Client waiting for signal" << endl;

    if (t.joinable()) t.join();

    EXPECT_EQ(std::get<0>(expected_signal_payload),
              std::get<0>(received_signal_payload));

    EXPECT_EQ(std::get<1>(expected_signal_payload),
              std::get<1>(received_signal_payload));

    auto payload_map = std::get<2>(received_signal_payload);
    EXPECT_EQ(payload_map.find("status")->second.as<std::string>(),
              std::string("fail"));

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}

//  Test: Connectivity Manager::Wi-Fi connect when disabled
//  Aim:  Verify Wi-Fi connect cannot be done when Wi-Fi is disabled
//  Pass criteria: Wi-Fi connect request failed
TEST(AdkConnectivityManager,
     AdkWiFiConnectWhenDisabled) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::wifi-control::AdkWiFiConnectWhenDisabled" << endl; // NOLINT

  map_command["ssid"] =
      core::dbus::types::Variant::encode<std::string>(kHomeAPSSID);

  map_command["password"] =
      core::dbus::types::Variant::encode<std::string>(kHomeAPPassword);

  map_command["homeAP"] =
      core::dbus::types::Variant::encode<bool>(1);

  auto command_payload =
      std::make_tuple("connectivity", "wifi.connect", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("fail");

  auto expected_signal_payload =
      std::make_tuple("connectivity", "wifi.connected", map_status);

  ipc::Service::AdkMessageSignalPayload received_signal_payload;

  auto server = [this, command_payload, &server_up, &client_ready]() {
    auto bus = ipc::the_session_bus();
    auto server = dbus::Service::add_service<ipc::Service>(bus);
    auto object = server->add_object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});

    cout << "Server started" << endl;

    server_up.try_signal_ready_for(std::chrono::milliseconds{1000});

    EXPECT_EQ(std::uint32_t(1), client_ready.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{1000}));

    object->emit_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage,
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>(
                        command_payload);
    cout << "Server command sent" << endl;

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };
  auto client = [this,
                 expected_signal_payload,
                 &server_up, &client_ready]() {
    auto bus = ipc::the_session_bus();
    std::thread t{std::bind(&dbus::Bus::run, bus)};

    EXPECT_EQ(std::uint32_t(1), server_up.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{500}));

    auto stub_server = dbus::Service::use_service(
        bus, dbus::traits::Service<ipc::Service>::interface_name());
    auto object = stub_server->object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});
    auto objectsignal =
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>();

    // Create a generic match rule to listen to all events emitted by a
    // ADK IPC object, independent of sender.
    dbus::MatchRule rule;
    rule.type(dbus::Message::Type::signal)
        .sender("")
        .interface("")
        .member("")
        .path(dbus::types::ObjectPath(
            dbus::traits::Service<ipc::Service>::object_path()));
    // Add this rule to the bus
    // (calls the low level DBus api with this matching rule).
    bus->add_match(rule);

    ipc::Service::AdkMessageSignalPayload received_signal_payload;

    std::vector<std::pair<std::size_t, std::string>> match_args{{0, "connectivity"},{1, "wifi.connected"}};  // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus signal received \n";
          received_signal_payload = status;
          bus->stop();
        }, match_args);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{500});

    if (t.joinable()) t.join();

    EXPECT_EQ(std::get<0>(expected_signal_payload),
              std::get<0>(received_signal_payload));

    EXPECT_EQ(std::get<1>(expected_signal_payload),
              std::get<1>(received_signal_payload));

    auto payload_map = std::get<2>(received_signal_payload);
    EXPECT_EQ(payload_map.find("status")->second.as<std::string>(),
              std::string("fail"));

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}

//  Test: Connectivity Manager::Wi-Fi enable after disable
//  Aim:  Verify Wi-Fi enable when disabled
//  Pass criteria: Wi-Fi enabled successfully
TEST(AdkConnectivityManager,
     AdkWiFiEnableAfterDisable) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::wifi-control::AdkWiFiEnableAfterDisable" << endl; // NOLINT

  map_command["key"] =
      core::dbus::types::Variant::encode<std::string>("");

  auto command_payload =
      std::make_tuple("connectivity", "wifi.enable", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");

  auto expected_signal_payload_1 =
      std::make_tuple("connectivity", "wifi.enabled", map_status);

  ipc::Service::AdkMessageSignalPayload received_signal_payload_1;

  auto expected_signal_payload_2 =
      std::make_tuple("connectivity", "wifi.connected", map_status);

  ipc::Service::AdkMessageSignalPayload received_signal_payload_2;

  auto server = [this, command_payload, &server_up, &client_ready]() {
    auto bus = ipc::the_session_bus();
    auto server = dbus::Service::add_service<ipc::Service>(bus);
    auto object = server->add_object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});

    cout << "Server started" << endl;

    server_up.try_signal_ready_for(std::chrono::milliseconds{1000});

    EXPECT_EQ(std::uint32_t(1), client_ready.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{1000}));

    object->emit_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage,
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>(
                        command_payload);
    cout << "Server command sent" << endl;

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  auto client = [this, expected_signal_payload_1,
                 &received_signal_payload_1,
                 expected_signal_payload_2,
                 &received_signal_payload_2,
                 &server_up,
                 &client_ready]() {
    auto bus = ipc::the_session_bus();
    std::thread t{std::bind(&dbus::Bus::run, bus)};

    cout << "Client started" << endl;

    EXPECT_EQ(std::uint32_t(1), server_up.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{1000}));

    auto stub_server = dbus::Service::use_service(
        bus, dbus::traits::Service<ipc::Service>::interface_name());

    auto object = stub_server->object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});

    auto objectsignal =
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>();

    // Create a generic match rule to listen to all events emitted by a
    // ADK IPC object, independent of sender.
    dbus::MatchRule rule;
    rule.type(dbus::Message::Type::signal)
        .sender("")
        .interface("")
        .member("")
        .path(dbus::types::ObjectPath(
            dbus::traits::Service<ipc::Service>::object_path()));
    // Add this rule to the bus
    // (calls the low level DBus api with this matching rule).
    bus->add_match(rule);

    std::vector<std::pair<std::size_t, std::string>> match_args_1{{0, "connectivity"},{1, "wifi.enabled"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_1](
            ipc::Service::AdkMessageSignalPayload status) {
          std::cout << "AdkStatus signal1 received \n";
          received_signal_payload_1 = status;
          // bus->stop();
       }, match_args_1);

    std::vector<std::pair<std::size_t, std::string>> match_args_2{{0, "connectivity"},{1, "wifi.connected"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_2](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus signal2 received \n";
          received_signal_payload_2 = status;
          bus->stop();
        }, match_args_2);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{1000});

    cout << "Client waiting for signal" << endl;

    if (t.joinable()) t.join();

    EXPECT_EQ(std::get<0>(expected_signal_payload_1),
              std::get<0>(received_signal_payload_1));

    EXPECT_EQ(std::get<1>(expected_signal_payload_1),
              std::get<1>(received_signal_payload_1));

    auto payload_map = std::get<2>(received_signal_payload_1);
    EXPECT_EQ(payload_map.find("status")->second.as<std::string>(),
              std::string("success"));


    EXPECT_EQ(std::get<0>(expected_signal_payload_2),
              std::get<0>(received_signal_payload_2));

    EXPECT_EQ(std::get<1>(expected_signal_payload_2),
              std::get<1>(received_signal_payload_2));

    payload_map = std::get<2>(received_signal_payload_2);
    EXPECT_EQ(payload_map.find("status")->second.as<std::string>(),
              std::string("success"));

    EXPECT_EQ(payload_map.find("ssid")->second.as<std::string>(),
              std::string(kHomeAPSSID));

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}

//  Test: Connectivity Manager::Wi-Fi connect with wrong password
//  Aim:  Verify Wi-Fi connect with wrong password
//  Pass criteria: Wi-Fi connect failed
TEST(AdkConnectivityManager,
     AdkWiFiConnectWrongPassword) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::wifi-control::AdkWiFiConnectWithWrongPassword" << endl; // NOLINT

  map_command["ssid"] =
      core::dbus::types::Variant::encode<std::string>(kHomeAPSSID);

  map_command["password"] =
      core::dbus::types::Variant::encode<std::string>("test123");

  map_command["homeAP"] =
      core::dbus::types::Variant::encode<bool>(1);

  auto command_payload =
      std::make_tuple("connectivity", "wifi.connect", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");

  auto expected_signal_payload =
      std::make_tuple("connectivity", "wifi.connected", map_status);

  ipc::Service::AdkMessageSignalPayload received_signal_payload;

  auto server = [this, command_payload, &server_up, &client_ready]() {
    auto bus = ipc::the_session_bus();
    auto server = dbus::Service::add_service<ipc::Service>(bus);
    auto object = server->add_object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});

    cout << "Server started" << endl;

    server_up.try_signal_ready_for(std::chrono::milliseconds{1000});

    EXPECT_EQ(std::uint32_t(1), client_ready.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{1000}));

    object->emit_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage,
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>(
                        command_payload);
    cout << "Server command sent" << endl;

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  auto client = [this,
                 expected_signal_payload,
                 &server_up, &client_ready]() {
    auto bus = ipc::the_session_bus();
    std::thread t{std::bind(&dbus::Bus::run, bus)};

    EXPECT_EQ(std::uint32_t(1), server_up.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{500}));

    auto stub_server = dbus::Service::use_service(
        bus, dbus::traits::Service<ipc::Service>::interface_name());
    auto object = stub_server->object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});
    auto objectsignal =
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>();

    // Create a generic match rule to listen to all events emitted by a
    // ADK IPC object, independent of sender.
    dbus::MatchRule rule;
    rule.type(dbus::Message::Type::signal)
        .sender("")
        .interface("")
        .member("")
        .path(dbus::types::ObjectPath(
            dbus::traits::Service<ipc::Service>::object_path()));
    // Add this rule to the bus
    // (calls the low level DBus api with this matching rule).
    bus->add_match(rule);

    ipc::Service::AdkMessageSignalPayload received_signal_payload_1;
    std::vector<std::pair<std::size_t, std::string>> match_args_1{{0, "connectivity"},{1, "wifi.connected"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_1](
            ipc::Service::AdkMessageSignalPayload status) {
          std::cout << "AdkStatus signal1 received \n";
          received_signal_payload_1 = status;
          bus->stop();
       }, match_args_1);


    client_ready.try_signal_ready_for(std::chrono::milliseconds{1000});

    cout << "Client waiting for signal" << endl;

    if (t.joinable()) t.join();

    EXPECT_EQ(std::get<0>(expected_signal_payload),
              std::get<0>(received_signal_payload_1));

    EXPECT_EQ(std::get<1>(expected_signal_payload),
              std::get<1>(received_signal_payload_1));

    auto payload_map = std::get<2>(received_signal_payload_1);
    EXPECT_EQ(payload_map.find("status")->second.as<std::string>(),
              std::string("fail"));

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}

//  Test: Connectivity Manager::Wi-Fi connect when enabled
//  Aim:  Verify Wi-Fi connect when enabled
//  Pass criteria: Wi-Fi connect successfully
TEST(AdkConnectivityManager,
     AdkWiFiConnectWhenEnabled) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  sleep(15);

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::wifi-control::AdkWiFiConnectWhenEnabled" << endl;  // NOLINT

  map_command["ssid"] =
      core::dbus::types::Variant::encode<std::string>(kHomeAPSSID);

  map_command["password"] =
      core::dbus::types::Variant::encode<std::string>(kHomeAPPassword);

  map_command["homeAP"] =
      core::dbus::types::Variant::encode<bool>(1);

  auto command_payload =
      std::make_tuple("connectivity", "wifi.connect", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");

  auto expected_signal_payload =
      std::make_tuple("connectivity", "wifi.connected", map_status);


  ipc::Service::AdkMessageSignalPayload received_signal_payload;

  auto server = [this, command_payload, &server_up, &client_ready]() {
    auto bus = ipc::the_session_bus();
    auto server = dbus::Service::add_service<ipc::Service>(bus);
    auto object = server->add_object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});

    cout << "Server started" << endl;

    server_up.try_signal_ready_for(std::chrono::milliseconds{1000});

    EXPECT_EQ(std::uint32_t(1), client_ready.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{1000}));

    object->emit_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage,
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>(
                        command_payload);
    cout << "Server command sent" << endl;

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  auto client = [this,
                 expected_signal_payload,
                 &server_up, &client_ready]() {
    auto bus = ipc::the_session_bus();
    std::thread t{std::bind(&dbus::Bus::run, bus)};

    EXPECT_EQ(std::uint32_t(1), server_up.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{500}));

    auto stub_server = dbus::Service::use_service(
        bus, dbus::traits::Service<ipc::Service>::interface_name());
    auto object = stub_server->object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});
    auto objectsignal =
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>();

    // Create a generic match rule to listen to all events emitted by a
    // ADK IPC object, independent of sender.
    dbus::MatchRule rule;
    rule.type(dbus::Message::Type::signal)
        .sender("")
        .interface("")
        .member("")
        .path(dbus::types::ObjectPath(
            dbus::traits::Service<ipc::Service>::object_path()));
    // Add this rule to the bus
    // (calls the low level DBus api with this matching rule).
    bus->add_match(rule);

    ipc::Service::AdkMessageSignalPayload received_signal_payload;

    std::vector<std::pair<std::size_t, std::string>> match_args{{0, "connectivity"},{1, "wifi.connected"}};  // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus signal received \n";
          received_signal_payload = status;
          bus->stop();
        }, match_args);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{500});

    if (t.joinable()) t.join();
    EXPECT_EQ(std::get<0>(expected_signal_payload),
              std::get<0>(received_signal_payload));

    EXPECT_EQ(std::get<1>(expected_signal_payload),
              std::get<1>(received_signal_payload));

    auto payload_map = std::get<2>(received_signal_payload);
    EXPECT_EQ(payload_map.find("status")->second.as<std::string>(),
              std::string("success"));

    EXPECT_EQ(payload_map.find("ssid")->second.as<std::string>(),
              std::string(kHomeAPSSID));

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}

//  Test: Connectivity Manager::Wi-Fi MLAN Onboarding Start command
//  Aim:  Verify Wi-Fi MLAN onboarding can be started
//  Pass criteria: Wi-Fi MLAN onboarding started successfully
TEST(AdkConnectivityManager,
     AdkWiFiMLANOnboardingStart) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::wifi-control::AdkWiFiMLANOnboardingStart"
       << endl;

  map_command["ssid"] =
      core::dbus::types::Variant::encode<std::string>(kSurroundOnboardAPSSID);


  auto command_payload =
      std::make_tuple("connectivity", "wifi.mlan_onboarding_start", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");

  auto expected_signal_payload_2 =
      std::make_tuple("connectivity", "wifi.mlan_onboarding_started", map_status);

  ipc::Service::AdkMessageSignalPayload received_signal_payload_1;
  ipc::Service::AdkMessageSignalPayload received_signal_payload_2;

  auto server = [this, command_payload, &server_up, &client_ready]() {
    auto bus = ipc::the_session_bus();
    auto server = dbus::Service::add_service<ipc::Service>(bus);
    auto object = server->add_object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});

    cout << "Server started" << endl;

    server_up.try_signal_ready_for(std::chrono::milliseconds{1000});

    EXPECT_EQ(std::uint32_t(1), client_ready.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{1000}));

    object->emit_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage,
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>(
                        command_payload);
    cout << "Server command sent" << endl;

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  auto client = [this,
                 &server_up, &client_ready]() {
    auto bus = ipc::the_session_bus();
    std::thread t{std::bind(&dbus::Bus::run, bus)};

    EXPECT_EQ(std::uint32_t(1), server_up.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{500}));

    auto stub_server = dbus::Service::use_service(
        bus, dbus::traits::Service<ipc::Service>::interface_name());
    auto object = stub_server->object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});
    auto objectsignal =
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>();

    // Create a generic match rule to listen to all events emitted by a
    // ADK IPC object, independent of sender.
    dbus::MatchRule rule;
    rule.type(dbus::Message::Type::signal)
        .sender("")
        .interface("")
        .member("")
        .path(dbus::types::ObjectPath(
            dbus::traits::Service<ipc::Service>::object_path()));
    // Add this rule to the bus
    // (calls the low level DBus api with this matching rule).
    bus->add_match(rule);

    ipc::Service::AdkMessageSignalPayload received_signal_payload_1;
    ipc::Service::AdkMessageSignalPayload received_signal_payload_2;

    std::vector<std::pair<std::size_t, std::string>> match_args_1{{0, "connectivity"},{1, "wifi.connected"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_1](
            ipc::Service::AdkMessageSignalPayload status) {
          std::cout << "AdkStatus wifi connected received \n";
          received_signal_payload_1 = status;
       }, match_args_1);

    std::vector<std::pair<std::size_t, std::string>> match_args_2{{0, "connectivity"},{1, "wifi.mlan_onboarding_started"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_2](
            ipc::Service::AdkMessageSignalPayload status) {
          std::cout << "AdkStatus mlan_onboarding_started received \n";
          received_signal_payload_2 = status;
          bus->stop();
       }, match_args_2);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{500});

    if (t.joinable()) t.join();


    auto payload_map = std::get<2>(received_signal_payload_1);
    EXPECT_EQ(payload_map.find("status")->second.as<std::string>(),
              std::string("success"));

    EXPECT_EQ(payload_map.find("ssid")->second.as<std::string>(),
              std::string(kSurroundOnboardAPSSID));

    payload_map = std::get<2>(received_signal_payload_2);
    EXPECT_EQ(payload_map.find("status")->second.as<std::string>(),
              std::string("success"));

    EXPECT_EQ(payload_map.find("ssid")->second.as<std::string>(),
              std::string(kSurroundOnboardAPSSID));

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}

//  Test: Connectivity Manager::Wi-Fi disable when onboarding started
//  Aim:  Verify Wi-Fi can be disabled when MLAN onboarding has been started
//  Pass criteria: Wi-Fi disabled successfully
TEST(AdkConnectivityManager,
     AdkWiFiDisableWhenOnboardingStarted) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::wifi-control::AdkWiFiDisableWhenOnboardingStarted"
       << endl;

  map_command["key"] = core::dbus::types::Variant::encode<std::string>("");

  auto command_payload =
      std::make_tuple("connectivity", "wifi.disable", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");

  auto expected_signal_payload =
      std::make_tuple("connectivity", "wifi.disabled", map_status);

  ipc::Service::AdkMessageSignalPayload received_signal_payload;


  auto server = [this, command_payload, &server_up, &client_ready]() {
    auto bus = ipc::the_session_bus();
    auto server = dbus::Service::add_service<ipc::Service>(bus);
    auto object = server->add_object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});

    cout << "Server started" << endl;

    server_up.try_signal_ready_for(std::chrono::milliseconds{1000});

    EXPECT_EQ(std::uint32_t(1), client_ready.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{1000}));

    object->emit_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage,
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>(
                        command_payload);
    cout << "Server command sent" << endl;

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  auto client = [this, expected_signal_payload,
                 &received_signal_payload,
                 &server_up,
                 &client_ready]() {
    auto bus = ipc::the_session_bus();
    std::thread t{std::bind(&dbus::Bus::run, bus)};

    cout << "Client started" << endl;

    EXPECT_EQ(std::uint32_t(1), server_up.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{1000}));

    auto stub_server = dbus::Service::use_service(
        bus, dbus::traits::Service<ipc::Service>::interface_name());

    auto object = stub_server->object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});

    auto objectsignal =
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>();

    // Create a generic match rule to listen to all events emitted by a
    // ADK IPC object, independent of sender.
    dbus::MatchRule rule;
    rule.type(dbus::Message::Type::signal)
        .sender("")
        .interface("")
        .member("")
        .path(dbus::types::ObjectPath(
            dbus::traits::Service<ipc::Service>::object_path()));
    // Add this rule to the bus
    // (calls the low level DBus api with this matching rule).
    bus->add_match(rule);

    std::vector<std::pair<std::size_t, std::string>> match_args{{0, "connectivity"},{1, "wifi.disabled"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus signal received \n";
          received_signal_payload = status;
          bus->stop();
        }, match_args);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{1000});

    cout << "Client waiting for signal" << endl;

    if (t.joinable()) t.join();

    EXPECT_EQ(std::get<0>(expected_signal_payload),
              std::get<0>(received_signal_payload));

    EXPECT_EQ(std::get<1>(expected_signal_payload),
              std::get<1>(received_signal_payload));

    auto payload_map = std::get<2>(received_signal_payload);
    EXPECT_EQ(payload_map.find("status")->second.as<std::string>(),
              std::string("success"));

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}

//  Test: Connectivity Manager::Wi-Fi enable after onboarding started
//  Aim:  Verify Wi-Fi gets enabled and connects to the previous AP auomatically when enabled
//  Pass criteria: Wi-Fi gets connected to kSurroundOnboardAPSSID AP when enabled
TEST(AdkConnectivityManager,
     AdkWiFiEnableAfterOnboardingStarted) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::wifi-control::AdkWiFiEnableAfterOnboardingStarted" << endl; // NOLINT

  map_command["key"] =
      core::dbus::types::Variant::encode<std::string>("");

  auto command_payload =
      std::make_tuple("connectivity", "wifi.enable", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");

  auto expected_signal_payload_1 =
      std::make_tuple("connectivity", "wifi.enabled", map_status);

  ipc::Service::AdkMessageSignalPayload received_signal_payload_1;

  auto expected_signal_payload_2 =
      std::make_tuple("connectivity", "wifi.connected", map_status);

  ipc::Service::AdkMessageSignalPayload received_signal_payload_2;

  auto server = [this, command_payload, &server_up, &client_ready]() {
    auto bus = ipc::the_session_bus();
    auto server = dbus::Service::add_service<ipc::Service>(bus);
    auto object = server->add_object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});

    cout << "Server started" << endl;

    server_up.try_signal_ready_for(std::chrono::milliseconds{1000});

    EXPECT_EQ(std::uint32_t(1), client_ready.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{1000}));

    object->emit_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage,
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>(
                        command_payload);
    cout << "Server command sent" << endl;

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  auto client = [this, expected_signal_payload_1,
                 &received_signal_payload_1,
                 expected_signal_payload_2,
                 &received_signal_payload_2,
                 &server_up,
                 &client_ready]() {
    auto bus = ipc::the_session_bus();
    std::thread t{std::bind(&dbus::Bus::run, bus)};

    cout << "Client started" << endl;

    EXPECT_EQ(std::uint32_t(1), server_up.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{1000}));

    auto stub_server = dbus::Service::use_service(
        bus, dbus::traits::Service<ipc::Service>::interface_name());

    auto object = stub_server->object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});

    auto objectsignal =
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>();

    // Create a generic match rule to listen to all events emitted by a
    // ADK IPC object, independent of sender.
    dbus::MatchRule rule;
    rule.type(dbus::Message::Type::signal)
        .sender("")
        .interface("")
        .member("")
        .path(dbus::types::ObjectPath(
            dbus::traits::Service<ipc::Service>::object_path()));
    // Add this rule to the bus
    // (calls the low level DBus api with this matching rule).
    bus->add_match(rule);

    std::vector<std::pair<std::size_t, std::string>> match_args_1{{0, "connectivity"},{1, "wifi.enabled"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_1](
            ipc::Service::AdkMessageSignalPayload status) {
          std::cout << "AdkStatus signal1 received \n";
          received_signal_payload_1 = status;
          // bus->stop();
       }, match_args_1);

    std::vector<std::pair<std::size_t, std::string>> match_args_2{{0, "connectivity"},{1, "wifi.connected"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_2](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus signal2 received \n";
          received_signal_payload_2 = status;
          bus->stop();
        }, match_args_2);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{1000});

    cout << "Client waiting for signal" << endl;

    if (t.joinable()) t.join();

    EXPECT_EQ(std::get<0>(expected_signal_payload_1),
              std::get<0>(received_signal_payload_1));

    EXPECT_EQ(std::get<1>(expected_signal_payload_1),
              std::get<1>(received_signal_payload_1));

    auto payload_map = std::get<2>(received_signal_payload_1);
    EXPECT_EQ(payload_map.find("status")->second.as<std::string>(),
              std::string("success"));


    EXPECT_EQ(std::get<0>(expected_signal_payload_2),
              std::get<0>(received_signal_payload_2));

    EXPECT_EQ(std::get<1>(expected_signal_payload_2),
              std::get<1>(received_signal_payload_2));

    payload_map = std::get<2>(received_signal_payload_2);
    EXPECT_EQ(payload_map.find("status")->second.as<std::string>(),
              std::string("success"));

    EXPECT_EQ(payload_map.find("ssid")->second.as<std::string>(),
              std::string(kSurroundOnboardAPSSID));

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}

//  Test: Connectivity Manager::Wi-Fi MLAN Onboarding Stop command
//  Aim:  Verify Wi-Fi MLAN onboarding can be stopped
//  Pass criteria: Wi-Fi MLAN onboarding stopped successfully
TEST(AdkConnectivityManager,
     AdkWiFiMLANOnboardingStop) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::wifi-control::AdkWiFiMLANOnboardingStop"
       << endl;


  auto command_payload =
      std::make_tuple("connectivity", "wifi.mlan_onboarding_stop", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");

  auto expected_signal_payload_1 =
      std::make_tuple("connectivity", "wifi.mlan_onboarding_stopped", map_status);

  ipc::Service::AdkMessageSignalPayload received_signal_payload_1;
  ipc::Service::AdkMessageSignalPayload received_signal_payload_2;

  auto server = [this, command_payload, &server_up, &client_ready]() {
    auto bus = ipc::the_session_bus();
    auto server = dbus::Service::add_service<ipc::Service>(bus);
    auto object = server->add_object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});

    cout << "Server started" << endl;

    server_up.try_signal_ready_for(std::chrono::milliseconds{1000});

    EXPECT_EQ(std::uint32_t(1), client_ready.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{1000}));

    object->emit_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage,
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>(
                        command_payload);
    cout << "Server command sent" << endl;

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  auto client = [this,
                 expected_signal_payload_1,
                 &server_up, &client_ready]() {
    auto bus = ipc::the_session_bus();
    std::thread t{std::bind(&dbus::Bus::run, bus)};

    EXPECT_EQ(std::uint32_t(1), server_up.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{500}));

    auto stub_server = dbus::Service::use_service(
        bus, dbus::traits::Service<ipc::Service>::interface_name());
    auto object = stub_server->object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});
    auto objectsignal =
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>();

    // Create a generic match rule to listen to all events emitted by a
    // ADK IPC object, independent of sender.
    dbus::MatchRule rule;
    rule.type(dbus::Message::Type::signal)
        .sender("")
        .interface("")
        .member("")
        .path(dbus::types::ObjectPath(
            dbus::traits::Service<ipc::Service>::object_path()));
    // Add this rule to the bus
    // (calls the low level DBus api with this matching rule).
    bus->add_match(rule);

    ipc::Service::AdkMessageSignalPayload received_signal_payload_1;
    ipc::Service::AdkMessageSignalPayload received_signal_payload_2;

    std::vector<std::pair<std::size_t, std::string>> match_args_1{{0, "connectivity"},{1, "wifi.connected"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_1](
            ipc::Service::AdkMessageSignalPayload status) {
          std::cout << "AdkStatus wifi connected received \n";
          received_signal_payload_1 = status;
       }, match_args_1);

    std::vector<std::pair<std::size_t, std::string>> match_args_2{{0, "connectivity"},{1, "wifi.mlan_onboarding_stopped"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_2](
            ipc::Service::AdkMessageSignalPayload status) {
          std::cout << "AdkStatus mlan_onboarding_stopped received \n";
          received_signal_payload_2 = status;
          bus->stop();
       }, match_args_2);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{500});

    if (t.joinable()) t.join();


    auto payload_map = std::get<2>(received_signal_payload_1);
    EXPECT_EQ(payload_map.find("status")->second.as<std::string>(),
              std::string("success"));

    EXPECT_EQ(payload_map.find("ssid")->second.as<std::string>(),
              std::string(kHomeAPSSID));

    payload_map = std::get<2>(received_signal_payload_2);
    EXPECT_EQ(payload_map.find("status")->second.as<std::string>(),
              std::string("success"));


    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}

//  Test: Connectivity Manager::Wi-Fi MLAN start lead
//  Aim:  Verify Wi-Fi MLAN lead can be started
//  Pass criteria: Wi-Fi MLAN lead started successfully
TEST(AdkConnectivityManager,
     AdkWiFiMLANStartLead) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::wifi-control::AdkWiFiMLANStartLead"
       << endl;

  auto command_payload =
      std::make_tuple("connectivity", "wifi.mlan_start_lead", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");

  auto expected_signal_payload_1 =
      std::make_tuple("connectivity", "wifi.mlan_lead_started", map_status);

  ipc::Service::AdkMessageSignalPayload received_signal_payload_1;
  ipc::Service::AdkMessageSignalPayload received_signal_payload_2;

  auto server = [this, command_payload, &server_up, &client_ready]() {
    auto bus = ipc::the_session_bus();
    auto server = dbus::Service::add_service<ipc::Service>(bus);
    auto object = server->add_object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});

    cout << "Server started" << endl;

    server_up.try_signal_ready_for(std::chrono::milliseconds{1000});

    EXPECT_EQ(std::uint32_t(1), client_ready.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{1000}));

    object->emit_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage,
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>(
                        command_payload);
    cout << "Server command sent" << endl;

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  auto client = [this,
                 expected_signal_payload_1,
                 &server_up, &client_ready]() {
    auto bus = ipc::the_session_bus();
    std::thread t{std::bind(&dbus::Bus::run, bus)};

    EXPECT_EQ(std::uint32_t(1), server_up.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{500}));

    auto stub_server = dbus::Service::use_service(
        bus, dbus::traits::Service<ipc::Service>::interface_name());
    auto object = stub_server->object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});
    auto objectsignal =
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>();

    // Create a generic match rule to listen to all events emitted by a
    // ADK IPC object, independent of sender.
    dbus::MatchRule rule;
    rule.type(dbus::Message::Type::signal)
        .sender("")
        .interface("")
        .member("")
        .path(dbus::types::ObjectPath(
            dbus::traits::Service<ipc::Service>::object_path()));
    // Add this rule to the bus
    // (calls the low level DBus api with this matching rule).
    bus->add_match(rule);

    ipc::Service::AdkMessageSignalPayload received_signal_payload_1;
    ipc::Service::AdkMessageSignalPayload received_signal_payload_2;

    std::vector<std::pair<std::size_t, std::string>> match_args_1{{0, "connectivity"},{1, "wifi.mlan_lead_started"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_1](
            ipc::Service::AdkMessageSignalPayload status) {
          std::cout << "AdkStatus mlan_lead_started received \n";
          received_signal_payload_1 = status;
          bus->stop();
       }, match_args_1);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{500});

    if (t.joinable()) t.join();

    EXPECT_EQ(std::get<0>(expected_signal_payload_1),
              std::get<0>(received_signal_payload_1));
    EXPECT_EQ(std::get<1>(expected_signal_payload_1),
              std::get<1>(received_signal_payload_1));

    auto payload_map = std::get<2>(received_signal_payload_1);
    EXPECT_EQ(payload_map.find("status")->second.as<std::string>(),
              std::string("success"));

    EXPECT_EQ(payload_map.find("ssid")->second.as<std::string>(),
              std::string(kMLANAPSSID));

    EXPECT_EQ(payload_map.find("password")->second.as<std::string>(),
              std::string(kMLANAPPassword));

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}

//  Test: Connectivity Manager::Wi-Fi MLAN AP get credentials
//  Aim:  Verify Wi-Fi MLAN AP credentials can be received
//  Pass criteria: Wi-Fi MLAN AP credentials received successfully
TEST(AdkConnectivityManager,
     AdkWiFiMLANAPGetCredentials) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::wifi-control::AdkWiFiMLANAPGetCredentials"
       << endl;

  auto command_payload =
      std::make_tuple("connectivity", "wifi.mlan_get_credentials", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");

  auto expected_signal_payload_1 =
      std::make_tuple("connectivity", "wifi.mlan_credentials", map_status);

  ipc::Service::AdkMessageSignalPayload received_signal_payload_1;
  ipc::Service::AdkMessageSignalPayload received_signal_payload_2;

  auto server = [this, command_payload, &server_up, &client_ready]() {
    auto bus = ipc::the_session_bus();
    auto server = dbus::Service::add_service<ipc::Service>(bus);
    auto object = server->add_object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});

    cout << "Server started" << endl;

    server_up.try_signal_ready_for(std::chrono::milliseconds{1000});

    EXPECT_EQ(std::uint32_t(1), client_ready.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{1000}));

    object->emit_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage,
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>(
                        command_payload);
    cout << "Server command sent" << endl;

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  auto client = [this,
                 expected_signal_payload_1,
                 &server_up, &client_ready]() {
    auto bus = ipc::the_session_bus();
    std::thread t{std::bind(&dbus::Bus::run, bus)};

    EXPECT_EQ(std::uint32_t(1), server_up.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{500}));

    auto stub_server = dbus::Service::use_service(
        bus, dbus::traits::Service<ipc::Service>::interface_name());
    auto object = stub_server->object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});
    auto objectsignal =
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>();

    // Create a generic match rule to listen to all events emitted by a
    // ADK IPC object, independent of sender.
    dbus::MatchRule rule;
    rule.type(dbus::Message::Type::signal)
        .sender("")
        .interface("")
        .member("")
        .path(dbus::types::ObjectPath(
            dbus::traits::Service<ipc::Service>::object_path()));
    // Add this rule to the bus
    // (calls the low level DBus api with this matching rule).
    bus->add_match(rule);

    ipc::Service::AdkMessageSignalPayload received_signal_payload_1;
    ipc::Service::AdkMessageSignalPayload received_signal_payload_2;

    std::vector<std::pair<std::size_t, std::string>> match_args_1{{0, "connectivity"},{1, "wifi.mlan_credentials"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_1](
            ipc::Service::AdkMessageSignalPayload status) {
          std::cout << "AdkStatus mlan get credentials received \n";
          received_signal_payload_1 = status;
          bus->stop();
       }, match_args_1);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{500});

    if (t.joinable()) t.join();

    EXPECT_EQ(std::get<0>(expected_signal_payload_1),
              std::get<0>(received_signal_payload_1));
    EXPECT_EQ(std::get<1>(expected_signal_payload_1),
              std::get<1>(received_signal_payload_1));

    auto payload_map = std::get<2>(received_signal_payload_1);
    EXPECT_EQ(payload_map.find("status")->second.as<std::string>(),
              std::string("success"));

    EXPECT_EQ(payload_map.find("ssid")->second.as<std::string>(),
              std::string(kMLANAPSSID));

    EXPECT_EQ(payload_map.find("password")->second.as<std::string>(),
              std::string(kMLANAPPassword));

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}

//  Test: Connectivity Manager::Wi-Fi MLAN slave start
//  Aim:  Verify Wi-Fi MLAN slave can be started
//  Pass criteria: Wi-Fi MLAN slave started successfully and gets connected to the AP
TEST(AdkConnectivityManager,
     AdkWiFiMLANAPStartSlave) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::wifi-control::AdkWiFiMLANAPStartSlave"
       << endl;

  //  For testing with only one device - connect to home-AP instead of MLAN AP
  map_command["ssid"] =
      core::dbus::types::Variant::encode<std::string>(kHomeAPSSID);

  map_command["password"] =
      core::dbus::types::Variant::encode<std::string>(kHomeAPPassword);


  auto command_payload =
      std::make_tuple("connectivity", "wifi.mlan_start_slave", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");

  auto expected_signal_payload_1 =
      std::make_tuple("connectivity", "wifi.mlan_slave_started", map_status);

  ipc::Service::AdkMessageSignalPayload received_signal_payload_1;
  ipc::Service::AdkMessageSignalPayload received_signal_payload_2;

  auto server = [this, command_payload, &server_up, &client_ready]() {
    auto bus = ipc::the_session_bus();
    auto server = dbus::Service::add_service<ipc::Service>(bus);
    auto object = server->add_object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});

    cout << "Server started" << endl;

    server_up.try_signal_ready_for(std::chrono::milliseconds{1000});

    EXPECT_EQ(std::uint32_t(1), client_ready.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{1000}));

    object->emit_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage,
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>(
                        command_payload);
    cout << "Server command sent" << endl;

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  auto client = [this,
                 expected_signal_payload_1,
                 &server_up, &client_ready]() {
    auto bus = ipc::the_session_bus();
    std::thread t{std::bind(&dbus::Bus::run, bus)};

    EXPECT_EQ(std::uint32_t(1), server_up.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{500}));

    auto stub_server = dbus::Service::use_service(
        bus, dbus::traits::Service<ipc::Service>::interface_name());
    auto object = stub_server->object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});
    auto objectsignal =
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>();

    // Create a generic match rule to listen to all events emitted by a
    // ADK IPC object, independent of sender.
    dbus::MatchRule rule;
    rule.type(dbus::Message::Type::signal)
        .sender("")
        .interface("")
        .member("")
        .path(dbus::types::ObjectPath(
            dbus::traits::Service<ipc::Service>::object_path()));
    // Add this rule to the bus
    // (calls the low level DBus api with this matching rule).
    bus->add_match(rule);

    ipc::Service::AdkMessageSignalPayload received_signal_payload_1;
    ipc::Service::AdkMessageSignalPayload received_signal_payload_2;

    std::vector<std::pair<std::size_t, std::string>> match_args_1{{0, "connectivity"},{1, "wifi.connected"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_1](
            ipc::Service::AdkMessageSignalPayload status) {
          std::cout << "AdkStatus wifi connected received \n";
          received_signal_payload_1 = status;
       }, match_args_1);

    std::vector<std::pair<std::size_t, std::string>> match_args_2{{0, "connectivity"},{1, "wifi.mlan_slave_started"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_2](
            ipc::Service::AdkMessageSignalPayload status) {
          std::cout << "AdkStatus mlan slave started received \n";
          received_signal_payload_2 = status;
          bus->stop();
       }, match_args_2);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{500});

    if (t.joinable()) t.join();


    auto payload_map = std::get<2>(received_signal_payload_1);
    EXPECT_EQ(payload_map.find("status")->second.as<std::string>(),
              std::string("success"));

    EXPECT_EQ(payload_map.find("ssid")->second.as<std::string>(),
              std::string(kHomeAPSSID));

    payload_map = std::get<2>(received_signal_payload_2);
    EXPECT_EQ(payload_map.find("status")->second.as<std::string>(),
              std::string("success"));

    EXPECT_EQ(payload_map.find("ssid")->second.as<std::string>(),
              std::string(kHomeAPSSID));

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}

//  Test: Connectivity Manager::Wi-Fi MLAN stop
//  Aim:  Verify Wi-Fi MLAN can be stopped
//  Pass criteria: Wi-Fi MLAN stopped successfully
TEST(AdkConnectivityManager,
     AdkWiFiMLANStop) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::wifi-control::AdkWiFiMLANStop"
       << endl;

  auto command_payload =
      std::make_tuple("connectivity", "wifi.mlan_stop", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");

  auto expected_signal_payload_1 =
      std::make_tuple("connectivity", "wifi.mlan_stopped", map_status);

  ipc::Service::AdkMessageSignalPayload received_signal_payload_1;
  ipc::Service::AdkMessageSignalPayload received_signal_payload_2;

  auto server = [this, command_payload, &server_up, &client_ready]() {
    auto bus = ipc::the_session_bus();
    auto server = dbus::Service::add_service<ipc::Service>(bus);
    auto object = server->add_object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});

    cout << "Server started" << endl;

    server_up.try_signal_ready_for(std::chrono::milliseconds{1000});

    EXPECT_EQ(std::uint32_t(1), client_ready.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{1000}));

    object->emit_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage,
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>(
                        command_payload);
    cout << "Server command sent" << endl;

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  auto client = [this,
                 expected_signal_payload_1,
                 &server_up, &client_ready]() {
    auto bus = ipc::the_session_bus();
    std::thread t{std::bind(&dbus::Bus::run, bus)};

    EXPECT_EQ(std::uint32_t(1), server_up.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{500}));

    auto stub_server = dbus::Service::use_service(
        bus, dbus::traits::Service<ipc::Service>::interface_name());
    auto object = stub_server->object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});
    auto objectsignal =
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>();

    // Create a generic match rule to listen to all events emitted by a
    // ADK IPC object, independent of sender.
    dbus::MatchRule rule;
    rule.type(dbus::Message::Type::signal)
        .sender("")
        .interface("")
        .member("")
        .path(dbus::types::ObjectPath(
            dbus::traits::Service<ipc::Service>::object_path()));
    // Add this rule to the bus
    // (calls the low level DBus api with this matching rule).
    bus->add_match(rule);

    ipc::Service::AdkMessageSignalPayload received_signal_payload_1;
    ipc::Service::AdkMessageSignalPayload received_signal_payload_2;

    std::vector<std::pair<std::size_t, std::string>> match_args_1{{0, "connectivity"},{1, "wifi.connected"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_1](
            ipc::Service::AdkMessageSignalPayload status) {
          std::cout << "AdkStatus wifi connected received \n";
          received_signal_payload_1 = status;
       }, match_args_1);

    std::vector<std::pair<std::size_t, std::string>> match_args_2{{0, "connectivity"},{1, "wifi.mlan_stopped"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_2](
            ipc::Service::AdkMessageSignalPayload status) {
          std::cout << "AdkStatus mlan slave stopped received \n";
          received_signal_payload_2 = status;
          bus->stop();
       }, match_args_2);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{500});

    if (t.joinable()) t.join();

    auto payload_map = std::get<2>(received_signal_payload_1);
    EXPECT_EQ(payload_map.find("status")->second.as<std::string>(),
              std::string("success"));

    EXPECT_EQ(payload_map.find("ssid")->second.as<std::string>(),
              std::string(kHomeAPSSID));

    payload_map = std::get<2>(received_signal_payload_2);
    EXPECT_EQ(payload_map.find("status")->second.as<std::string>(),
              std::string("success"));

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}

