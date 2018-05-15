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

// Enter the home AP credentials
const char *kHomeAPSSID = "BG-DEV-CLOUD-5G";
const char *kHomeAPPassword = "Password";
const char *kHomeAPAuth = "wpa";

//  Surround Onboard AP - use a phone hotspot for testing
const char *kSurroundOnboardAPSSID = "Alcatel 3V";

// TO-DO: Move the below server and client lambda functions
// in all the tests as a standard function

// Connectivity Manager::Wi-Fi enable
TEST(AdkConnectivityManager,
     AdkWiFiEnable) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". qsap-test::connectivity-manager::wifi-control::AdkWiFiEnable"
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

// Connectivity Manager::Wi-Fi onboarding
TEST(AdkConnectivityManager,
     AdkWiFiOnboarding) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". qsap-test::connectivity-manager::wifi-control:AdkWiFiOnboarding"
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

// Connectivity Manager::Wi-Fi scan
TEST(AdkConnectivityManager,
     AdkWiFiScan) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". qsap-test::connectivity-manager::wifi-control::AdkWiFiScan"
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

// Connectivity Manager::Wi-Fi connect
TEST(AdkConnectivityManager,
     AdkWiFiConnect) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". qsap-test::connectivity-manager::wifi-control::AdkWiFiConnect"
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

// Connectivity Manager::Wi-Fi scan after connect
TEST(AdkConnectivityManager,
     AdkWiFiScanAfterConnect) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". qsap-test::connectivity-manager::wifi-control::AdkWiFiScanAfterConnect"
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

// Connectivity Manager::Wi-Fi complete onboarding
TEST(AdkConnectivityManager,
     AdkWiFiCompleteOnboarding) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". qsap-test::connectivity-manager::wifi-control:AdkWiFiCompleteOnboarding"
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

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}

// Connectivity Manager::Wi-Fi scan after onboarded
TEST(AdkConnectivityManager,
     AdkWiFiScanAfterOnboarded) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". qsap-test::connectivity-manager::wifi-control::AdkWiFiScanAfterOnboarded"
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


// Connectivity Manager::Wi-Fi connect when onboarded
TEST(AdkConnectivityManager,
     AdkWiFiConnectWhenOnboarded) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  sleep(15);

  cout << endl << test_num++
       << ". qsap-test::connectivity-manager::wifi-control::AdkWiFiConnectWhenOnboarded" << endl;  // NOLINT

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


// Connectivity Manager::Wi-Fi disable
TEST(AdkConnectivityManager,
     AdkWiFiDisable) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". qsap-test::connectivity-manager::wifi-control::AdkWiFiDisable"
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


// Connectivity Manager::Wi-Fi onboarding when Wi-Fi is disabled
TEST(AdkConnectivityManager,
     AdkWiFiOnboardingWhenDisabled) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". qsap-test::connectivity-manager::wifi-control::AdkWiFiOnboardingWhenDisabled" << endl; // NOLINT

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

// Connectivity Manager::Wi-Fi scan when Wi-Fi is disabled
TEST(AdkConnectivityManager,
     AdkWiFiScanWhenDisabled) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". qsap-test::connectivity-manager::wifi-control::AdkWiFiScanWhenDisabled" << endl; // NOLINT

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

// Connectivity Manager::Wi-Fi connect when disabled
TEST(AdkConnectivityManager,
     AdkWiFiConnectWhenDisabled) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". qsap-test::connectivity-manager::wifi-control::AdkWiFiConnectWhenDisabled" << endl; // NOLINT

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

// Connectivity Manager::Wi-Fi enable after disable
TEST(AdkConnectivityManager,
     AdkWiFiEnableAfterDisable) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". qsap-test::connectivity-manager::wifi-control::AdkWiFiEnableAfterDisable" << endl; // NOLINT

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

// Connectivity Manager::Wi-Fi connect with wrong password
TEST(AdkConnectivityManager,
     AdkWiFiConnectWrongPassword) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". qsap-test::connectivity-manager::wifi-control::AdkWiFiConnectWithWrongPassword" << endl; // NOLINT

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

// Connectivity Manager::Wi-Fi connect when enabled
TEST(AdkConnectivityManager,
     AdkWiFiConnectWhenEnabled) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  sleep(15);

  cout << endl << test_num++
       << ". qsap-test::connectivity-manager::wifi-control::AdkWiFiConnectWhenEnabled" << endl;  // NOLINT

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


// Connectivity Manager::Wi-Fi MLAN Onboarding Start command
TEST(AdkConnectivityManager,
     AdkWiFiMLANOnboardingStart) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". qsap-test::connectivity-manager::wifi-control::AdkWiFiMLANOnboardingStart"
       << endl;

  map_command["ssid"] =
      core::dbus::types::Variant::encode<std::string>(kSurroundOnboardAPSSID);


  auto command_payload =
      std::make_tuple("connectivity", "wifi.mlan_onboarding_start", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");

  auto expected_signal_payload_1 =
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

    std::vector<std::pair<std::size_t, std::string>> match_args_1{{0, "connectivity"},{1, "wifi.mlan_onboarding_started"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_1](
            ipc::Service::AdkMessageSignalPayload status) {
          std::cout << "AdkStatus mlan_onboarding_started received \n";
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
              std::string(kSurroundOnboardAPSSID));

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}


// Connectivity Manager::Wi-Fi MLAN Onboarding Stop command
TEST(AdkConnectivityManager,
     AdkWiFiMLANOnboardingStop) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". qsap-test::connectivity-manager::wifi-control::AdkWiFiMLANOnboardingStop"
       << endl;

  map_command["ssid"] =
      core::dbus::types::Variant::encode<std::string>(kSurroundOnboardAPSSID);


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

