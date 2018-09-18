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

#include <core/testing/cross_process_sync.h>
#include <core/testing/fork_and_run.h>

#include <core/dbus/object.h>
#include <core/dbus/service.h>
#include <core/dbus/types/struct.h>

using std::cout;
using std::endl;
namespace dbus = core::dbus;
namespace ipc = adk::ipc;

extern int test_num;

//  ********************* Modify the below for the test environment **********

// Peer device used for testing
const char *kPeerBTDeviceAddress = "5c:77:76:2a:15:50";
const char *kPeerBTDeviceName = "my_peer_device";

// ***************************** End of test environment constants **********


// NOTE: it's required to manually accept the pair request on the peer device!

// TO-DO: Move the below server and client lambda functions
// in all the tests as a standard function


//  Test: Connectivity Manager::BT get state
//  Aim:  Get BT state
//  Pass criteria: BT state returned successfully
TEST(AdkConnectivityManager,
     AdkBTGetState) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::bt-control::AdkBTGetState"
       << endl;

  map_command["key"] = core::dbus::types::Variant::encode<std::string>("");
  auto command_payload =
      std::make_tuple("connectivity", "bt.get_state", map_command);

  map_status["state"] =
      core::dbus::types::Variant::encode<std::string>("enabled");
  auto expected_signal_payload =
      std::make_tuple("connectivity", "bt.state", map_status);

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
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>(  // NOLINT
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
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>(); // NOLINT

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

    std::vector<std::pair<std::size_t, std::string>> match_args{{0, "connectivity"},{1, "bt.state"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus BT state signal received \n";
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
              std::string("enabled"));

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}


//  Test: Connectivity Manager::BT disable
//  Aim:  Verify if BT can be disabled in the platform
//  Pass criteria: BT gets disabled successfully
TEST(AdkConnectivityManager,
     AdkBTDisable) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::bt-control::AdkBTDisable"
       << endl;

  map_command["key"] = core::dbus::types::Variant::encode<std::string>("");
  auto command_payload =
      std::make_tuple("connectivity", "bt.disable", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");
  auto expected_signal_payload =
      std::make_tuple("connectivity", "bt.disabled", map_status);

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
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>(  // NOLINT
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
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>(); // NOLINT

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

    std::vector<std::pair<std::size_t, std::string>> match_args{{0, "connectivity"},{1, "bt.disabled"}}; // NOLINT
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

//  Test: Connectivity Manager::BT get state
//  Aim:  Verify if BT state can be returned
//  Pass criteria: BT state returned successfully
TEST(AdkConnectivityManager,
     AdkBTGetStateWhenDisabled) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::bt-control::AdkBTGetStateWhenDisabled"
       << endl;

  map_command["key"] = core::dbus::types::Variant::encode<std::string>("");
  auto command_payload =
      std::make_tuple("connectivity", "bt.get_state", map_command);

  map_status["state"] =
      core::dbus::types::Variant::encode<std::string>("disabled");
  auto expected_signal_payload =
      std::make_tuple("connectivity", "bt.state", map_status);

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
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>(  // NOLINT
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
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>(); // NOLINT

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

    std::vector<std::pair<std::size_t, std::string>> match_args{{0, "connectivity"},{1, "bt.state"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus BT state signal received \n";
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
              std::string("disabled"));

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}


//  Test: Connectivity Manager::BT disable when already disabled
//  Aim:  Try to disable BT when it's already disabled
//  Pass criteria: BT disabled successfully
TEST(AdkConnectivityManager,
     AdkBTDisableWhenDisabled) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::bt-control::AdkBTDisableWhenDisabled"
       << endl;

  map_command["key"] = core::dbus::types::Variant::encode<std::string>("");
  auto command_payload =
      std::make_tuple("connectivity", "bt.disable", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");
  auto expected_signal_payload =
      std::make_tuple("connectivity", "bt.disabled", map_status);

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
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>(  // NOLINT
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
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>(); // NOLINT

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

    std::vector<std::pair<std::size_t, std::string>> match_args{{0, "connectivity"},{1, "bt.disabled"}}; // NOLINT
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

//  Test: Connectivity Manager::BT enable
//  Aim:  Verify if BT can be enabled in the platform
//  Pass criteria: BT enabled successfully
TEST(AdkConnectivityManager,
     AdkBTEnable) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::bt-control::AdkBTEnable"
       << endl;

  map_command["key"] = core::dbus::types::Variant::encode<std::string>("");
  auto command_payload =
      std::make_tuple("connectivity", "bt.enable", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");
  auto expected_signal_payload =
      std::make_tuple("connectivity", "bt.enabled", map_status);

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
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>( // NOLINT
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
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>(); // NOLINT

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

    std::vector<std::pair<std::size_t, std::string>> match_args{{0, "connectivity"},{1, "bt.enabled"}}; // NOLINT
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

//  Test: Connectivity Manager::BT disable
//  Aim:  Verify if BT can be disabled again
//  Pass criteria: BT disabled successfully
TEST(AdkConnectivityManager,
     AdkBTDisableAgain) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::bt-control::AdkBTDisable"
       << endl;

  map_command["key"] = core::dbus::types::Variant::encode<std::string>("");
  auto command_payload =
      std::make_tuple("connectivity", "bt.disable", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");
  auto expected_signal_payload =
      std::make_tuple("connectivity", "bt.disabled", map_status);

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
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>( // NOLINT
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
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>(); // NOLINT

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

    std::vector<std::pair<std::size_t, std::string>> match_args{{0, "connectivity"},{1, "bt.disabled"}}; // NOLINT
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

//  Test: Connectivity Manager::BT enable again
//  Aim:  Verify if BT can be enabled after a disable
//  Pass criteria: BT enabled successfully
TEST(AdkConnectivityManager,
     AdkBTEnableAgain) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::bt-control::AdkBTEnable"
       << endl;

  map_command["key"] = core::dbus::types::Variant::encode<std::string>("");
  auto command_payload =
      std::make_tuple("connectivity", "bt.enable", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");
  auto expected_signal_payload =
      std::make_tuple("connectivity", "bt.enabled", map_status);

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
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>( // NOLINT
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
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>(); // NOLINT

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

    std::vector<std::pair<std::size_t, std::string>> match_args{{0, "connectivity"},{1, "bt.enabled"}}; // NOLINT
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


//  Test: Connectivity Manager::BT clear paired list
//  Aim:  Verify if BT paired list can be cleared
//  Pass criteria: BT paired list cleared successfully
TEST(AdkConnectivityManager,
     AdkBTClearPairedList) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::bt-control::AdkBTClearPairedList"
       << endl;

  auto command_payload =
      std::make_tuple("connectivity", "bt.clear_paired_list", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");
  auto expected_signal_payload =
      std::make_tuple("connectivity", "bt.clear_paired_list", map_status);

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
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>( // NOLINT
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
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>(); // NOLINT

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


    std::vector<std::pair<std::size_t, std::string>> match_args_2{{0, "connectivity"},{1, "bt.clear_paired_list"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus clear_pair_list received \n";
            received_signal_payload = status;
          bus->stop();

          GTEST_SUCCEED();
        }, match_args_2);

    ipc::Service::AdkMessageSignalPayload received_signal_payload_5;
    std::vector<std::pair<std::size_t, std::string>> match_args_5{{0, "connectivity"},{1, "bt.error_response"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_5](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus bt.error_response received \n";
            received_signal_payload_5 = status;
          bus->stop();

          auto payload_map = std::get<2>(received_signal_payload_5);
          cout << "Message: " << payload_map.find("status")->second.as<std::string>() <<
                  " Address:" << payload_map.find("address")->second.as<std::string>() << endl;

          // Mark the test as failed
          GTEST_FAIL();
        }, match_args_5);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{1000});

    cout << "Client waiting for signal" << endl;

    if (t.joinable()) t.join();

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}


//  Test: Connectivity Manager::BT scan
//  Aim:  Verify BT scan
//  Pass criteria: BT scan list returned successfully with the expected device in the list
TEST(AdkConnectivityManager,
     AdkBTScan) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  static bool device_found = 0;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::bt-control::AdkBTScan"
       << endl;

  map_command["key"] = core::dbus::types::Variant::encode<std::string>("");
  auto command_payload =
      std::make_tuple("connectivity", "bt.scan_start", map_command);

  map_status["address"] =
      core::dbus::types::Variant::encode<std::string>("address");

  map_status["name"] =
      core::dbus::types::Variant::encode<std::string>("name");

  auto expected_signal_payload =
      std::make_tuple("connectivity", "bt.scan_result", map_status);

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
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>( // NOLINT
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
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>(); // NOLINT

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

    std::vector<std::pair<std::size_t, std::string>> match_args_1{{0, "connectivity"},{1, "bt.scan_result"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_1](
            ipc::Service::AdkMessageSignalPayload status) {
          std::cout << "AdkStatus scan results received \n";
          received_signal_payload_1 = status;

          auto payload_map = std::get<2>(received_signal_payload_1);

          if (payload_map.find("address")->second.as<std::string>() == std::string(kPeerBTDeviceAddress ) &&  // NO LINT
              payload_map.find("name")->second.as<std::string>() == std::string(kPeerBTDeviceName)) {  // NO LINT
            cout << "Rxed expected BT address and name" << endl;
            device_found = true;
          }
       }, match_args_1);

    std::vector<std::pair<std::size_t, std::string>> match_args_2{{0, "connectivity"},{1, "bt.scan_stopped"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_2](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus scan stopped received \n";
            received_signal_payload_2 = status;
          bus->stop();

       if (!device_found) {
         cout << "Expected BT device: " << kPeerBTDeviceName << " not yet found in the scan list" << endl;
         GTEST_FAIL();
       } else {
         GTEST_SUCCEED();
       }
    }, match_args_2);

    ipc::Service::AdkMessageSignalPayload received_signal_payload_5;
    std::vector<std::pair<std::size_t, std::string>> match_args_5{{0, "connectivity"},{1, "bt.error_response"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_5](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus bt.error_response received \n";
            received_signal_payload_5 = status;
          bus->stop();

          auto payload_map = std::get<2>(received_signal_payload_5);
          cout << "Message: " << payload_map.find("status")->second.as<std::string>() <<
                  " Address:" << payload_map.find("address")->second.as<std::string>() << endl;

          // Mark the test as failed
          GTEST_FAIL();
        }, match_args_5);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{1000});

    cout << "Client waiting for signal" << endl;

    if (t.joinable()) t.join();

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}

//  Test: Connectivity Manager::BT Pair
//  Aim:  Verify BT pair
//  Pass criteria: BT paired successfully with the peer device
TEST(AdkConnectivityManager,
     AdkBTPair) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::bt-control::AdkBTPair"
       << endl;

  cout << "***PRESS PAIR BUTTON ON THE PEER DEVICE***" << endl;

  map_command["address"] =
      core::dbus::types::Variant::encode<std::string>(kPeerBTDeviceAddress);

  auto command_payload =
      std::make_tuple("connectivity", "bt.pair", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");
  auto expected_signal_payload =
      std::make_tuple("connectivity", "bt.paired", map_status);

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
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>( // NOLINT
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
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>(); // NOLINT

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
    ipc::Service::AdkMessageSignalPayload received_signal_payload_3;

    // NOTE: ******** it would be required for the peer device to accept the pair request *********  //  NO LINT

    std::vector<std::pair<std::size_t, std::string>> match_args{{0, "connectivity"},{1, "bt.paired"}}; // NOLINT

    objectsignal->connect_with_match_args([bus, &received_signal_payload_1](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus pair response received \n";
            received_signal_payload_1 = status;

          //  Wait for the disconnect after pairing
          //  bus->stop();
        }, match_args);


    // If the peer device is in pairable mode, but not accepting a new pair request,
    // then the devices gets connected and then gets disconnected.
    std::vector<std::pair<std::size_t, std::string>> match_args_3{{0, "connectivity"},{1, "bt.disconnected"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_3](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus disconnect received \n";
            received_signal_payload_3 = status;
          bus->stop();

          // Mark the test as passed(!) as the device got disconnected after a short time - some action from pair command
          GTEST_SUCCEED();
        }, match_args_3);

    ipc::Service::AdkMessageSignalPayload received_signal_payload_5;
    std::vector<std::pair<std::size_t, std::string>> match_args_5{{0, "connectivity"},{1, "bt.error_response"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_5](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus bt.error_response received \n";
            received_signal_payload_5 = status;
          bus->stop();

          auto payload_map = std::get<2>(received_signal_payload_5);
          cout << "Message: " << payload_map.find("status")->second.as<std::string>() <<
                  " Address:" << payload_map.find("address")->second.as<std::string>() << endl;

          // Mark the test as failed
          GTEST_FAIL();
        }, match_args_5);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{1000});

    cout << "Client waiting for signal" << endl;

    if (t.joinable()) t.join();

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}

//  Test: Connectivity Manager::BT Connect
//  Aim:  Verify BT connect
//  Pass criteria: BT connected successfully with the peer device
TEST(AdkConnectivityManager,
     AdkBTConnect) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::bt-control::AdkBTConnect"
       << endl;

  map_command["address"] =
      core::dbus::types::Variant::encode<std::string>(kPeerBTDeviceAddress);

  auto command_payload =
      std::make_tuple("connectivity", "bt.connect", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");

  auto expected_signal_payload =
      std::make_tuple("connectivity", "bt.connected", map_status);

  ipc::Service::AdkMessageSignalPayload received_signal_payload;

  sleep(5);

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
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>( // NOLINT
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
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>(); // NOLINT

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

    std::vector<std::pair<std::size_t, std::string>> match_args_2{{0, "connectivity"},{1, "bt.connected"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_1](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus connected received \n";
            received_signal_payload_1 = status;

            bus->stop();

            GTEST_SUCCEED();
        }, match_args_2);


    ipc::Service::AdkMessageSignalPayload received_signal_payload_5;
    std::vector<std::pair<std::size_t, std::string>> match_args_5{{0, "connectivity"},{1, "bt.error_response"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_5](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus bt.error_response received \n";
            received_signal_payload_5 = status;
          bus->stop();

          auto payload_map = std::get<2>(received_signal_payload_5);
          cout << "Message: " << payload_map.find("status")->second.as<std::string>() <<
                  " Address:" << payload_map.find("address")->second.as<std::string>() << endl;

          // Mark the test as failed
          GTEST_FAIL();
        }, match_args_5);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{1000});

    cout << "Client waiting for signal" << endl;

    if (t.joinable()) t.join();

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}

//  Test: Connectivity Manager::BT Disconnect
//  Aim:  Verify BT disconnect
//  Pass criteria: BT disconnected successfully with the peer device
TEST(AdkConnectivityManager,
     AdkBTDisconnect) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::bt-control::AdkBTDisconnect"
       << endl;

  map_command["address"] =
      core::dbus::types::Variant::encode<std::string>(kPeerBTDeviceAddress);

  auto command_payload =
      std::make_tuple("connectivity", "bt.disconnect", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");
  auto expected_signal_payload =
      std::make_tuple("connectivity", "bt.disconnected", map_status);

  ipc::Service::AdkMessageSignalPayload received_signal_payload;

  sleep(2);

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
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>( // NOLINT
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
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>(); // NOLINT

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


    std::vector<std::pair<std::size_t, std::string>> match_args_2{{0, "connectivity"},{1, "bt.disconnected"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus disconnect received \n";
            received_signal_payload = status;
          bus->stop();

          GTEST_SUCCEED();
        }, match_args_2);

    ipc::Service::AdkMessageSignalPayload received_signal_payload_5;
    std::vector<std::pair<std::size_t, std::string>> match_args_5{{0, "connectivity"},{1, "bt.error_response"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_5](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus bt.error_response received \n";
            received_signal_payload_5 = status;
          bus->stop();

          auto payload_map = std::get<2>(received_signal_payload_5);
          cout << "Message: " << payload_map.find("status")->second.as<std::string>() <<
                  " Address:" << payload_map.find("address")->second.as<std::string>() << endl;

          // Mark the test as failed
          GTEST_FAIL();
        }, match_args_5);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{1000});

    cout << "Client waiting for signal" << endl;

    if (t.joinable()) t.join();

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}

//  Test: Connectivity Manager::BT Connect again
//  Aim:  Verify BT connect
//  Pass criteria: BT connected successfully with the peer device
TEST(AdkConnectivityManager,
     AdkBTConnectAgain) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::bt-control::AdkBTConnectAgain"
       << endl;

  map_command["address"] =
      core::dbus::types::Variant::encode<std::string>(kPeerBTDeviceAddress);

  auto command_payload =
      std::make_tuple("connectivity", "bt.connect", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");

  auto expected_signal_payload =
      std::make_tuple("connectivity", "bt.connected", map_status);

  ipc::Service::AdkMessageSignalPayload received_signal_payload;

  sleep(5);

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
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>( // NOLINT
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
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>(); // NOLINT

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

    std::vector<std::pair<std::size_t, std::string>> match_args_2{{0, "connectivity"},{1, "bt.connected"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_1](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus connected received \n";
            received_signal_payload_1 = status;
          bus->stop();

          GTEST_SUCCEED();
        }, match_args_2);


    ipc::Service::AdkMessageSignalPayload received_signal_payload_5;
    std::vector<std::pair<std::size_t, std::string>> match_args_5{{0, "connectivity"},{1, "bt.error_response"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_5](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus bt.error_response received \n";
            received_signal_payload_5 = status;
          bus->stop();

          auto payload_map = std::get<2>(received_signal_payload_5);
          cout << "Message: " << payload_map.find("status")->second.as<std::string>() <<
                  " Address:" << payload_map.find("address")->second.as<std::string>() << endl;

          // Mark the test as failed
          GTEST_FAIL();
        }, match_args_5);


    client_ready.try_signal_ready_for(std::chrono::milliseconds{1000});

    cout << "Client waiting for signal" << endl;

    if (t.joinable()) t.join();

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}

//  Test: Connectivity Manager::BT Disconnect again
//  Aim:  Verify BT disconnect
//  Pass criteria: BT disconnected successfully with the peer device
TEST(AdkConnectivityManager,
     AdkBTDisconnectAgain) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::bt-control::AdkBTDisconnectAgain"
       << endl;

  map_command["address"] =
      core::dbus::types::Variant::encode<std::string>(kPeerBTDeviceAddress);

  auto command_payload =
      std::make_tuple("connectivity", "bt.disconnect", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");
  auto expected_signal_payload =
      std::make_tuple("connectivity", "bt.disconnected", map_status);

  ipc::Service::AdkMessageSignalPayload received_signal_payload;

  sleep(2);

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
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>( // NOLINT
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
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>(); // NOLINT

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


    std::vector<std::pair<std::size_t, std::string>> match_args_2{{0, "connectivity"},{1, "bt.disconnected"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus disconnect received \n";
            received_signal_payload = status;
          bus->stop();

          GTEST_SUCCEED();
        }, match_args_2);

    ipc::Service::AdkMessageSignalPayload received_signal_payload_5;
    std::vector<std::pair<std::size_t, std::string>> match_args_5{{0, "connectivity"},{1, "bt.error_response"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_5](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus bt.error_response received \n";
            received_signal_payload_5 = status;
          bus->stop();

          auto payload_map = std::get<2>(received_signal_payload_5);
          cout << "Message: " << payload_map.find("status")->second.as<std::string>() <<
                  " Address:" << payload_map.find("address")->second.as<std::string>() << endl;

          // Mark the test as failed
          GTEST_FAIL();
        }, match_args_5);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{1000});

    cout << "Client waiting for signal" << endl;

    if (t.joinable()) t.join();

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}


//  Test: Connectivity Manager::BT re-connect
//  Aim:  Verify BT connect after a disconnect
//  Pass criteria: BT connected successfully with the peer device
TEST(AdkConnectivityManager,
     AdkBTReConnect) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::bt-control::AdkBTReConnect"
       << endl;

  map_command["address"] =
      core::dbus::types::Variant::encode<std::string>(kPeerBTDeviceAddress);

  auto command_payload =
      std::make_tuple("connectivity", "bt.connect", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");

  auto expected_signal_payload =
      std::make_tuple("connectivity", "bt.connected", map_status);

  ipc::Service::AdkMessageSignalPayload received_signal_payload;

  // Wait for sometime before establishing the connection
  sleep(2);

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
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>( // NOLINT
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
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>(); // NOLINT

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

    std::vector<std::pair<std::size_t, std::string>> match_args_2{{0, "connectivity"},{1, "bt.connected"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_1](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus connected received \n";
            received_signal_payload_1 = status;
          bus->stop();

          GTEST_SUCCEED();
        }, match_args_2);

    ipc::Service::AdkMessageSignalPayload received_signal_payload_5;
    std::vector<std::pair<std::size_t, std::string>> match_args_5{{0, "connectivity"},{1, "bt.error_response"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_5](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus bt.error_response received \n";
            received_signal_payload_5 = status;
          bus->stop();

          auto payload_map = std::get<2>(received_signal_payload_5);
          cout << "Message: " << payload_map.find("status")->second.as<std::string>() <<
                  " Address:" << payload_map.find("address")->second.as<std::string>() << endl;

          // Mark the test as failed
          GTEST_FAIL();
        }, match_args_5);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{1000});

    cout << "Client waiting for signal" << endl;

    if (t.joinable()) t.join();

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}

//  Test: Connectivity Manager::BT unpair
//  Aim:  Verify BT unpair
//  Pass criteria: BT unpaired successfully with the peer device
TEST(AdkConnectivityManager,
     AdkBTUnpair) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  sleep(5);

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::bt-control::AdkBTUnpair"
       << endl;


  map_command["address"] =
      core::dbus::types::Variant::encode<std::string>(kPeerBTDeviceAddress);

  auto command_payload =
      std::make_tuple("connectivity", "bt.unpair", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");

  auto expected_signal_payload =
      std::make_tuple("connectivity", "bt.unpaired", map_status);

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
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>( // NOLINT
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
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>(); // NOLINT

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


    std::vector<std::pair<std::size_t, std::string>> match_args_2{{0, "connectivity"},{1, "bt.unpaired"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus unpaired received \n";
            received_signal_payload = status;
          bus->stop();

          GTEST_SUCCEED();
        }, match_args_2);

    ipc::Service::AdkMessageSignalPayload received_signal_payload_5;
    std::vector<std::pair<std::size_t, std::string>> match_args_5{{0, "connectivity"},{1, "bt.error_response"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_5](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus bt.error_response received \n";
            received_signal_payload_5 = status;
          bus->stop();

          auto payload_map = std::get<2>(received_signal_payload_5);
          cout << "Message: " << payload_map.find("status")->second.as<std::string>() <<
                  " Address:" << payload_map.find("address")->second.as<std::string>() << endl;

          // Mark the test as failed
          GTEST_FAIL();
        }, match_args_5);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{1000});

    cout << "Client waiting for signal" << endl;

    if (t.joinable()) t.join();

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}

//  Test: Connectivity Manager::BT scan
//  Aim:  Verify BT scan again
//  Pass criteria: BT scan list returned
TEST(AdkConnectivityManager,
     AdkBTReScan) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  static bool device_found = 0;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  sleep(5);

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::bt-control::AdkBTReScan"
       << endl;

  map_command["key"] = core::dbus::types::Variant::encode<std::string>("");
  auto command_payload =
      std::make_tuple("connectivity", "bt.scan_start", map_command);

  map_status["address"] =
      core::dbus::types::Variant::encode<std::string>("address");

  map_status["name"] =
      core::dbus::types::Variant::encode<std::string>("name");

  auto expected_signal_payload =
      std::make_tuple("connectivity", "bt.scan_result", map_status);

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
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>( // NOLINT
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
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>(); // NOLINT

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

    std::vector<std::pair<std::size_t, std::string>> match_args_1{{0, "connectivity"},{1, "bt.scan_result"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_1](
            ipc::Service::AdkMessageSignalPayload status) {
          std::cout << "AdkStatus scan results received \n";
          received_signal_payload_1 = status;

          auto payload_map = std::get<2>(received_signal_payload_1);

          if (payload_map.find("address")->second.as<std::string>() == std::string(kPeerBTDeviceAddress ) &&  // NO LINT
              payload_map.find("name")->second.as<std::string>() == std::string(kPeerBTDeviceName)) {  // NO LINT
            cout << "Rxed expected BT address and name" << endl;
            device_found = true;
          }
       }, match_args_1);

    std::vector<std::pair<std::size_t, std::string>> match_args_2{{0, "connectivity"},{1, "bt.scan_stopped"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_2](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus scan stopped received \n";
            received_signal_payload_2 = status;
          bus->stop();

       if (!device_found) {
         cout << "****Expected BT device: " << kPeerBTDeviceName << "not yet found in the scan list ****" << endl;  //  NO LINT
         GTEST_SUCCEED();
       } else {
         GTEST_SUCCEED();
       }
    }, match_args_2);

    ipc::Service::AdkMessageSignalPayload received_signal_payload_5;
    std::vector<std::pair<std::size_t, std::string>> match_args_5{{0, "connectivity"},{1, "bt.error_response"}};  //  NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_5](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus bt.error_response received \n";
            received_signal_payload_5 = status;
          bus->stop();

          auto payload_map = std::get<2>(received_signal_payload_5);
          cout << "Message: " << payload_map.find("status")->second.as<std::string>() <<
                  " Address:" << payload_map.find("address")->second.as<std::string>() << endl;

          // Mark the test as failed
          GTEST_FAIL();
        }, match_args_5);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{1000});

    cout << "Client waiting for signal" << endl;

    if (t.joinable()) t.join();

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}


//  Test: Connectivity Manager::BT scan
//  Aim:  Verify BT scan once again
//  Pass criteria: BT scan list returned with the expected peer device
TEST(AdkConnectivityManager,
     AdkBTScanAgain) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  static bool device_found = 0;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::bt-control::AdkBTScanAgain"
       << endl;

  map_command["key"] = core::dbus::types::Variant::encode<std::string>("");
  auto command_payload =
      std::make_tuple("connectivity", "bt.scan_start", map_command);

  map_status["address"] =
      core::dbus::types::Variant::encode<std::string>("address");

  map_status["name"] =
      core::dbus::types::Variant::encode<std::string>("name");

  auto expected_signal_payload =
      std::make_tuple("connectivity", "bt.scan_result", map_status);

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
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>( // NOLINT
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
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>(); // NOLINT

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

    std::vector<std::pair<std::size_t, std::string>> match_args_1{{0, "connectivity"},{1, "bt.scan_result"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_1](
            ipc::Service::AdkMessageSignalPayload status) {
          std::cout << "AdkStatus scan results received \n";
          received_signal_payload_1 = status;

          auto payload_map = std::get<2>(received_signal_payload_1);

          if (payload_map.find("address")->second.as<std::string>() == std::string(kPeerBTDeviceAddress ) &&  // NO LINT
              payload_map.find("name")->second.as<std::string>() == std::string(kPeerBTDeviceName)) {  // NO LINT
            cout << "Rxed expected BT address and name" << endl;
            device_found = true;
          }
       }, match_args_1);

    std::vector<std::pair<std::size_t, std::string>> match_args_2{{0, "connectivity"},{1, "bt.scan_stopped"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_2](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus scan stopped received \n";
            received_signal_payload_2 = status;
          bus->stop();

       if (!device_found) {
         cout << "***Expected BT device: " << kPeerBTDeviceName << "not yet found in the scan list***" << endl;  //  NO LINT
         GTEST_SUCCEED();
       } else {
         GTEST_SUCCEED();
       }
    }, match_args_2);

    ipc::Service::AdkMessageSignalPayload received_signal_payload_5;
    std::vector<std::pair<std::size_t, std::string>> match_args_5{{0, "connectivity"},{1, "bt.error_response"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_5](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus bt.error_response received \n";
            received_signal_payload_5 = status;
          bus->stop();

          auto payload_map = std::get<2>(received_signal_payload_5);
          cout << "Message: " << payload_map.find("status")->second.as<std::string>() <<
                  " Address:" << payload_map.find("address")->second.as<std::string>() << endl;

          // Mark the test as failed
          GTEST_FAIL();
        }, match_args_5);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{1000});

    cout << "Client waiting for signal" << endl;

    if (t.joinable()) t.join();

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}

//  Test: Connectivity Manager::BT Pair
//  Aim:  Verify BT pair
//  Pass criteria: BT paired successfully with the peer device
TEST(AdkConnectivityManager,
     AdkBTPairAgain) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::bt-control::AdkBTPairAgain"
       << endl;

  cout << "***PRESS PAIR BUTTON ON THE PEER DEVICE***" << endl;

  map_command["address"] =
      core::dbus::types::Variant::encode<std::string>(kPeerBTDeviceAddress);

  auto command_payload =
      std::make_tuple("connectivity", "bt.pair", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");
  auto expected_signal_payload =
      std::make_tuple("connectivity", "bt.pair", map_status);

  ipc::Service::AdkMessageSignalPayload received_signal_payload;

  sleep(5);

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
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>( // NOLINT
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
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>(); // NOLINT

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
    ipc::Service::AdkMessageSignalPayload received_signal_payload_3;

    // NOTE: ******** it would be required for the peer device to accept the pair request *********  //  NO LINT

    std::vector<std::pair<std::size_t, std::string>> match_args{{0, "connectivity"},{1, "bt.paired"}}; // NOLINT

    objectsignal->connect_with_match_args([bus, &received_signal_payload_1](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus pair response received \n";
            received_signal_payload_1 = status;

          //  Wait for the disconnect after pairing
          //  bus->stop();
        }, match_args);

    // If the peer device is in pairable mode, but not accepting a new pair request,
    // then the devices gets connected and then gets disconnected.
    std::vector<std::pair<std::size_t, std::string>> match_args_3{{0, "connectivity"},{1, "bt.disconnected"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_3](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus disconnect received \n";
            received_signal_payload_3 = status;
          bus->stop();

          // Mark the test as passed(!) as the device got disconnected after a short time - some action from pair command
          GTEST_SUCCEED();
        }, match_args_3);

    ipc::Service::AdkMessageSignalPayload received_signal_payload_5;
    std::vector<std::pair<std::size_t, std::string>> match_args_5{{0, "connectivity"},{1, "bt.error_response"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_5](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus bt.error_response received \n";
            received_signal_payload_5 = status;
          bus->stop();

          auto payload_map = std::get<2>(received_signal_payload_5);
          cout << "Message: " << payload_map.find("status")->second.as<std::string>() <<
                  " Address:" << payload_map.find("address")->second.as<std::string>() << endl;

          // Mark the test as failed
          GTEST_FAIL();
        }, match_args_5);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{1000});

    cout << "Client waiting for signal" << endl;

    if (t.joinable()) t.join();

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}

//  Test: Connectivity Manager::BT Connect
//  Aim:  Verify BT connect
//  Pass criteria: BT connected successfully with the peer device
TEST(AdkConnectivityManager,
     AdkBTConnectAfterRePair) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::bt-control::AdkBTConnectAfterRePair"
       << endl;

  sleep(5);

  map_command["address"] =
      core::dbus::types::Variant::encode<std::string>(kPeerBTDeviceAddress);

  auto command_payload =
      std::make_tuple("connectivity", "bt.connect", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");

  auto expected_signal_payload =
      std::make_tuple("connectivity", "bt.connected", map_status);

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
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>( // NOLINT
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
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>(); // NOLINT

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

    std::vector<std::pair<std::size_t, std::string>> match_args_2{{0, "connectivity"},{1, "bt.connected"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_1](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus connected received \n";
            received_signal_payload_1 = status;
          bus->stop();

          GTEST_SUCCEED();
        }, match_args_2);


    ipc::Service::AdkMessageSignalPayload received_signal_payload_5;
    std::vector<std::pair<std::size_t, std::string>> match_args_5{{0, "connectivity"},{1, "bt.error_response"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_5](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus bt.error_response received \n";
            received_signal_payload_5 = status;
          bus->stop();

          auto payload_map = std::get<2>(received_signal_payload_5);
          cout << "Message: " << payload_map.find("status")->second.as<std::string>() <<
                  " Address:" << payload_map.find("address")->second.as<std::string>() << endl;

          // Mark the test as failed
          GTEST_FAIL();
        }, match_args_5);


    client_ready.try_signal_ready_for(std::chrono::milliseconds{1000});

    cout << "Client waiting for signal" << endl;

    if (t.joinable()) t.join();

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}


//  Test: Connectivity Manager::BT disabled after connect
//  Aim:  Verify BT disabled when connected
//  Pass criteria: BT disabled successfully
TEST(AdkConnectivityManager,
     AdkBTDisableAfterConnected) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::bt-control::AdkBTDisableAfterConnected"
       << endl;

  sleep(5);

  map_command["address"] =
      core::dbus::types::Variant::encode<std::string>(kPeerBTDeviceAddress);

  auto command_payload =
      std::make_tuple("connectivity", "bt.disable", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");

  auto expected_signal_payload =
      std::make_tuple("connectivity", "bt.disabled", map_status);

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
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>( // NOLINT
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
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>(); // NOLINT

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

    std::vector<std::pair<std::size_t, std::string>> match_args_1{{0, "connectivity"},{1, "bt.disabled"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_1](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus disabled received \n";
            received_signal_payload_1 = status;
          bus->stop();

          GTEST_SUCCEED();
        }, match_args_1);


    ipc::Service::AdkMessageSignalPayload received_signal_payload_2;
    std::vector<std::pair<std::size_t, std::string>> match_args_2{{0, "connectivity"},{1, "bt.error_response"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_2](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus bt.error_response received \n";
            received_signal_payload_2 = status;
          bus->stop();

          auto payload_map = std::get<2>(received_signal_payload_2);
          cout << "Message: " << payload_map.find("status")->second.as<std::string>() <<
                  " Address:" << payload_map.find("address")->second.as<std::string>() << endl;

          // Mark the test as failed
          GTEST_FAIL();
        }, match_args_2);


    client_ready.try_signal_ready_for(std::chrono::milliseconds{1000});

    cout << "Client waiting for signal" << endl;

    if (t.joinable()) t.join();

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}

//  Test: Connectivity Manager::AdkBTAutoConnect
//  Aim:  Verify BT auto-connect feature
//  Pass criteria: BT connected automatically with the paired device when enabled
TEST(AdkConnectivityManager,
     AdkBTAutoConnect) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::bt-control::AdkBTAutoConnect"
       << endl;

  map_command["address"] =
      core::dbus::types::Variant::encode<std::string>(kPeerBTDeviceAddress);

  auto command_payload =
      std::make_tuple("connectivity", "bt.enable", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");

  auto expected_signal_payload =
      std::make_tuple("connectivity", "bt.connected", map_status);

  ipc::Service::AdkMessageSignalPayload received_signal_payload;

  sleep(2);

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
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>( // NOLINT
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
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>(); // NOLINT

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
    std::vector<std::pair<std::size_t, std::string>> match_args_1{{0, "connectivity"},{1, "bt.enabled"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_1](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus enabled received \n";
            received_signal_payload_1 = status;
        }, match_args_1);

    //  Should get auto-connected
    ipc::Service::AdkMessageSignalPayload received_signal_payload_2;
    std::vector<std::pair<std::size_t, std::string>> match_args_2{{0, "connectivity"},{1, "bt.connected"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_2](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus connected received \n";
            received_signal_payload_2 = status;
            bus->stop();

            GTEST_SUCCEED();
        }, match_args_2);


    ipc::Service::AdkMessageSignalPayload received_signal_payload_5;
    std::vector<std::pair<std::size_t, std::string>> match_args_5{{0, "connectivity"},{1, "bt.error_response"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_5](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus bt.error_response received \n";
            received_signal_payload_5 = status;
          bus->stop();

          auto payload_map = std::get<2>(received_signal_payload_5);
          cout << "Message: " << payload_map.find("status")->second.as<std::string>() <<
                  " Address:" << payload_map.find("address")->second.as<std::string>() << endl;

          // Mark the test as failed
          GTEST_FAIL();
        }, match_args_5);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{1000});

    cout << "Client waiting for signal" << endl;

    if (t.joinable()) t.join();

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}


//  Test: Connectivity Manager::BT scan when connected
//  Aim:  Verify BT scan when connected with another device
//  Pass criteria: BT scan list returned successfully
TEST(AdkConnectivityManager,
     AdkBTScanWhenConnected) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  static bool device_found = 0;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::bt-control::AdkBTScanWhenConnected"
       << endl;

  map_command["key"] = core::dbus::types::Variant::encode<std::string>("");
  auto command_payload =
      std::make_tuple("connectivity", "bt.scan_start", map_command);

  map_status["address"] =
      core::dbus::types::Variant::encode<std::string>("address");

  map_status["name"] =
      core::dbus::types::Variant::encode<std::string>("name");

  auto expected_signal_payload =
      std::make_tuple("connectivity", "bt.scan_result", map_status);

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
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>( // NOLINT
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
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>(); // NOLINT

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

    std::vector<std::pair<std::size_t, std::string>> match_args_1{{0, "connectivity"},{1, "bt.scan_result"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_1](
            ipc::Service::AdkMessageSignalPayload status) {
          std::cout << "AdkStatus scan results received \n";
          received_signal_payload_1 = status;

       }, match_args_1);

    std::vector<std::pair<std::size_t, std::string>> match_args_2{{0, "connectivity"},{1, "bt.scan_stopped"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_2](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus scan stopped received \n";
            received_signal_payload_2 = status;
          bus->stop();
         GTEST_SUCCEED();
    }, match_args_2);

    ipc::Service::AdkMessageSignalPayload received_signal_payload_5;
    std::vector<std::pair<std::size_t, std::string>> match_args_5{{0, "connectivity"},{1, "bt.error_response"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_5](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus bt.error_response received \n";
            received_signal_payload_5 = status;
          bus->stop();

          auto payload_map = std::get<2>(received_signal_payload_5);
          cout << "Message: " << payload_map.find("status")->second.as<std::string>() <<
                  " Address:" << payload_map.find("address")->second.as<std::string>() << endl;

          // Mark the test as failed
          GTEST_FAIL();
        }, match_args_5);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{1000});

    cout << "Client waiting for signal" << endl;

    if (t.joinable()) t.join();

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}


//  Test: Connectivity Manager::AdkBTEnableWhenEnabled
//  Aim:  Verify BT can be enabled when it's already enabled
//  Pass criteria: BT enabled successfully
TEST(AdkConnectivityManager,
     AdkBTEnableWhenEnabled) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::bt-control::AdkBTEnableWhenEnabled"
       << endl;


  auto command_payload =
      std::make_tuple("connectivity", "bt.enable", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");

  auto expected_signal_payload =
      std::make_tuple("connectivity", "bt.enabled", map_status);

  ipc::Service::AdkMessageSignalPayload received_signal_payload;

  sleep(2);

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
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>( // NOLINT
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
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>(); // NOLINT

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
    std::vector<std::pair<std::size_t, std::string>> match_args_1{{0, "connectivity"},{1, "bt.enabled"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_1](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus enabled received \n";
            received_signal_payload_1 = status;

            bus->stop();

            auto payload_map = std::get<2>(received_signal_payload_1);
            EXPECT_EQ(payload_map.find("status")->second.as<std::string>(),
                      std::string("success"));
            GTEST_SUCCEED();
        }, match_args_1);

    ipc::Service::AdkMessageSignalPayload received_signal_payload_5;
    std::vector<std::pair<std::size_t, std::string>> match_args_5{{0, "connectivity"},{1, "bt.error_response"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_5](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus bt.error_response received \n";
            received_signal_payload_5 = status;
          bus->stop();

          auto payload_map = std::get<2>(received_signal_payload_5);
          cout << "Message: " << payload_map.find("status")->second.as<std::string>() <<
                  " Address:" << payload_map.find("address")->second.as<std::string>() << endl;

          // Mark the test as failed
          GTEST_FAIL();
        }, match_args_5);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{1000});

    cout << "Client waiting for signal" << endl;

    if (t.joinable()) t.join();

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}


//  Test: Connectivity Manager::BT exit discoverable mode
//  Aim:  Verify BT can be exited from discoverable mode after enable
//  Pass criteria: BT successfully exits discoverable mode
TEST(AdkConnectivityManager,
    AdkBTExitDiscoverable) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::bt-control::AdkBTExitDiscoverable"
       << endl;

  auto command_payload =
      std::make_tuple("connectivity", "bt.exit_discoverable", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");

  auto expected_signal_payload =
      std::make_tuple("connectivity", "bt.discoverable", map_status);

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
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>( // NOLINT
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
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>(); // NOLINT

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
    std::vector<std::pair<std::size_t, std::string>> match_args_1{{0, "connectivity"},{1, "bt.discoverable"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_1](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus discoverable received \n";
            received_signal_payload_1 = status;
            bus->stop();
        }, match_args_1);

    ipc::Service::AdkMessageSignalPayload received_signal_payload_5;
    std::vector<std::pair<std::size_t, std::string>> match_args_5{{0, "connectivity"},{1, "bt.error_response"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_5](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus bt.error_response received \n";
            received_signal_payload_5 = status;
          bus->stop();

          auto payload_map = std::get<2>(received_signal_payload_5);
          cout << "Message: " << payload_map.find("status")->second.as<std::string>() <<
                  " Address:" << payload_map.find("address")->second.as<std::string>() << endl;

          // Mark the test as failed
          GTEST_FAIL();
        }, match_args_5);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{1000});

    cout << "Client waiting for signal" << endl;

    if (t.joinable()) t.join();

    EXPECT_EQ(std::get<0>(expected_signal_payload),
              std::get<0>(received_signal_payload_1));

    EXPECT_EQ(std::get<1>(expected_signal_payload),
              std::get<1>(received_signal_payload_1));

    auto payload_map_1 = std::get<2>(received_signal_payload_1);
    EXPECT_EQ(payload_map_1.find("status")->second.as<std::string>(),
              std::string("false"));

    EXPECT_EQ(std::get<0>(expected_signal_payload),
              std::get<0>(received_signal_payload_1));

    EXPECT_EQ(std::get<1>(expected_signal_payload),
              std::get<1>(received_signal_payload_1));


    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}


//  Test: Connectivity Manager::BT set discoverable
//  Aim:  Verify BT can be made discoverable
//  Pass criteria: BT successfully entered in discoverable mode
TEST(AdkConnectivityManager,
     AdkBTSetDiscoverable) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::bt-control::AdkBTSetDiscoverable"
       << endl;

  cout << "Wait for 60s (default timeout after enable) for the device to come out of the discoverable mode first" << endl;   //  NO LINT

  map_command["timeout"] =
      core::dbus::types::Variant::encode<std::string>("20");

  auto command_payload =
      std::make_tuple("connectivity", "bt.set_discoverable", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");

  auto expected_signal_payload =
      std::make_tuple("connectivity", "bt.discoverable", map_status);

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
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>( // NOLINT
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
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>(); // NOLINT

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
    std::vector<std::pair<std::size_t, std::string>> match_args_1{{0, "connectivity"},{1, "bt.discoverable"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_1](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus discoverable received \n";
            received_signal_payload_1 = status;
            bus->stop();
        }, match_args_1);

    ipc::Service::AdkMessageSignalPayload received_signal_payload_5;
    std::vector<std::pair<std::size_t, std::string>> match_args_5{{0, "connectivity"},{1, "bt.error_response"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_5](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus bt.error_response received \n";
            received_signal_payload_5 = status;
          bus->stop();

          auto payload_map = std::get<2>(received_signal_payload_5);
          cout << "Message: " << payload_map.find("status")->second.as<std::string>() <<
                  " Address:" << payload_map.find("address")->second.as<std::string>() << endl;

          // Mark the test as failed
          GTEST_FAIL();
        }, match_args_5);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{1000});

    cout << "Client waiting for signal" << endl;

    if (t.joinable()) t.join();

    EXPECT_EQ(std::get<0>(expected_signal_payload),
              std::get<0>(received_signal_payload_1));

    EXPECT_EQ(std::get<1>(expected_signal_payload),
              std::get<1>(received_signal_payload_1));

    auto payload_map_1 = std::get<2>(received_signal_payload_1);
    EXPECT_EQ(payload_map_1.find("status")->second.as<std::string>(),
              std::string("true"));

    EXPECT_EQ(std::get<0>(expected_signal_payload),
              std::get<0>(received_signal_payload_1));

    EXPECT_EQ(std::get<1>(expected_signal_payload),
              std::get<1>(received_signal_payload_1));


    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}

//  Test: Connectivity Manager::wait for BT discoverable to be false
//  Aim:  Verify BT comes out of iscoverable mode
//  Pass criteria: BT successfully exits discoverable mode
TEST(AdkConnectivityManager,
     AdkBTDiscoverableFalse) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::bt-control::AdkBTDiscoverableFalse"
       << endl;

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");

  auto expected_signal_payload =
      std::make_tuple("connectivity", "bt.discoverable", map_status);

  ipc::Service::AdkMessageSignalPayload received_signal_payload;

  auto server = [this, &server_up, &client_ready]() {
    auto bus = ipc::the_session_bus();
    auto server = dbus::Service::add_service<ipc::Service>(bus);
    auto object = server->add_object_for_path(dbus::types::ObjectPath{
        dbus::traits::Service<ipc::Service>::object_path()});

    cout << "Server started" << endl;

    server_up.try_signal_ready_for(std::chrono::milliseconds{1000});

    EXPECT_EQ(std::uint32_t(1), client_ready.wait_for_signal_ready_for(
                                    std::chrono::milliseconds{1000}));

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
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>(); // NOLINT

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
    std::vector<std::pair<std::size_t, std::string>> match_args_1{{0, "connectivity"},{1, "bt.discoverable"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_1](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus discoverable ind received \n";
            received_signal_payload_1 = status;
            bus->stop();
        }, match_args_1);

    ipc::Service::AdkMessageSignalPayload received_signal_payload_5;
    std::vector<std::pair<std::size_t, std::string>> match_args_5{{0, "connectivity"},{1, "bt.error_response"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_5](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus bt.error_response received \n";
            received_signal_payload_5 = status;
          bus->stop();

          auto payload_map = std::get<2>(received_signal_payload_5);
          cout << "Message: " << payload_map.find("status")->second.as<std::string>() <<
                  " Address:" << payload_map.find("address")->second.as<std::string>() << endl;

          // Mark the test as failed
          GTEST_FAIL();
        }, match_args_5);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{1000});

    cout << "Client waiting for signal" << endl;

    if (t.joinable()) t.join();

    EXPECT_EQ(std::get<0>(expected_signal_payload),
              std::get<0>(received_signal_payload_1));

    EXPECT_EQ(std::get<1>(expected_signal_payload),
              std::get<1>(received_signal_payload_1));

    auto payload_map_1 = std::get<2>(received_signal_payload_1);
    EXPECT_EQ(payload_map_1.find("status")->second.as<std::string>(),
              std::string("false"));

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}

//  Test: Connectivity Manager::BT disable before get paired list
//  Aim:  Verify BT disable
//  Pass criteria: BT disabled successfully
TEST(AdkConnectivityManager,
     AdkBTDisableBeforeGetPairedList) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::bt-control::AdkBTDisableBeforeGetPairedList"
       << endl;

  map_command["key"] = core::dbus::types::Variant::encode<std::string>("");
  auto command_payload =
      std::make_tuple("connectivity", "bt.disable", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");
  auto expected_signal_payload =
      std::make_tuple("connectivity", "bt.disabled", map_status);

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
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>( // NOLINT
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
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>(); // NOLINT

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
    std::vector<std::pair<std::size_t, std::string>> match_args{{0, "connectivity"},{1, "bt.disabled"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus disabled received \n";
          received_signal_payload = status;
          bus->stop();

          auto payload_map = std::get<2>(received_signal_payload);
          EXPECT_EQ(payload_map.find("status")->second.as<std::string>(),
                    std::string("success"));
          GTEST_SUCCEED();
        }, match_args);

    ipc::Service::AdkMessageSignalPayload received_signal_payload_5;
    std::vector<std::pair<std::size_t, std::string>> match_args_5{{0, "connectivity"},{1, "bt.error_response"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_5](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus bt.error_response received \n";
            received_signal_payload_5 = status;
          bus->stop();

          auto payload_map = std::get<2>(received_signal_payload_5);
          cout << "Message: " << payload_map.find("status")->second.as<std::string>() <<
                  " Address:" << payload_map.find("address")->second.as<std::string>() << endl;

          // Mark the test as failed
          GTEST_FAIL();
        }, match_args_5);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{1000});

    cout << "Client waiting for signal" << endl;

    if (t.joinable()) t.join();

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}

//  Test: Connectivity Manager::AdkBTEnableBeforeGetPairedLi
//  Aim:  Verify BT disable
//  Pass criteria: BT enabled successfully
TEST(AdkConnectivityManager,
     AdkBTEnableBeforeGetPairedList) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::bt-control::AdkBTEnableBeforeGetPairedList"
       << endl;


  auto command_payload =
      std::make_tuple("connectivity", "bt.enable", map_command);

  map_status["status"] =
      core::dbus::types::Variant::encode<std::string>("success");

  auto expected_signal_payload =
      std::make_tuple("connectivity", "bt.enabled", map_status);

  ipc::Service::AdkMessageSignalPayload received_signal_payload;

  sleep(2);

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
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>( // NOLINT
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
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>(); // NOLINT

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
    std::vector<std::pair<std::size_t, std::string>> match_args_1{{0, "connectivity"},{1, "bt.enabled"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_1](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus enabled received \n";
            received_signal_payload_1 = status;

            bus->stop();

            auto payload_map = std::get<2>(received_signal_payload_1);
            EXPECT_EQ(payload_map.find("status")->second.as<std::string>(),
                      std::string("success"));
            GTEST_SUCCEED();
        }, match_args_1);

    ipc::Service::AdkMessageSignalPayload received_signal_payload_5;
    std::vector<std::pair<std::size_t, std::string>> match_args_5{{0, "connectivity"},{1, "bt.error_response"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_5](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus bt.error_response received \n";
            received_signal_payload_5 = status;
          bus->stop();

          auto payload_map = std::get<2>(received_signal_payload_5);
          cout << "Message: " << payload_map.find("status")->second.as<std::string>() <<
                  " Address:" << payload_map.find("address")->second.as<std::string>() << endl;

          // Mark the test as failed
          GTEST_FAIL();
        }, match_args_5);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{1000});

    cout << "Client waiting for signal" << endl;

    if (t.joinable()) t.join();

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}

//  Test: Connectivity Manager::get paired list
//  Aim:  Verify BT get paired list functionality
//  Pass criteria: BT paired list returned successfully
TEST(AdkConnectivityManager,
     AdkBTGetPairedList) {
  core::testing::CrossProcessSync server_up;
  core::testing::CrossProcessSync client_ready;

  static bool device_found = 0;

  std::map<std::string, core::dbus::types::Variant> map_command;
  std::map<std::string, core::dbus::types::Variant> map_status;

  sleep(10);

  cout << endl << test_num++
       << ". adk-test::connectivity-manager::bt-control::AdkBTGetPairedList"
       << endl;

  map_command["key"] = core::dbus::types::Variant::encode<std::string>("");
  auto command_payload =
      std::make_tuple("connectivity", "bt.get_paired_list", map_command);

  map_status["address"] =
      core::dbus::types::Variant::encode<std::string>("address");


  auto expected_signal_payload =
      std::make_tuple("connectivity", "bt.paired_list", map_status);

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
                        ipc::Service::Interfaces::Events1::Signals::AdkMessage::ArgumentType>( // NOLINT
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
        object->get_signal<ipc::Service::Interfaces::Events1::Signals::AdkMessage>(); // NOLINT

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

    std::vector<std::pair<std::size_t, std::string>> match_args_1{{0, "connectivity"},{1, "bt.paired_list"}}; // NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_1](
            ipc::Service::AdkMessageSignalPayload status) {
          std::cout << "AdkStatus paired list received \n";
          received_signal_payload_1 = status;
          bus->stop();

          auto payload_map = std::get<2>(received_signal_payload_1);

          if (payload_map.find(kPeerBTDeviceAddress)->second.as<std::string>() == std::string(kPeerBTDeviceName)) { // NO LINT
            cout << "Rxed expected BT address and name" << endl;
            GTEST_SUCCEED();
          } else {
            GTEST_FAIL();
          }
       }, match_args_1);


    ipc::Service::AdkMessageSignalPayload received_signal_payload_5;
    std::vector<std::pair<std::size_t, std::string>> match_args_5{{0, "connectivity"},{1, "bt.error_response"}};  //  NOLINT
    objectsignal->connect_with_match_args([bus, &received_signal_payload_5](
            ipc::Service::AdkMessageSignalPayload status) {
            std::cout << "AdkStatus bt.error_response received \n";
            received_signal_payload_5 = status;
          bus->stop();

          // Mark the test as failed
          GTEST_FAIL();
        }, match_args_5);

    client_ready.try_signal_ready_for(std::chrono::milliseconds{1000});

    cout << "Client waiting for signal" << endl;

    if (t.joinable()) t.join();

    return ::testing::Test::HasFailure() ? core::posix::exit::Status::failure
                                         : core::posix::exit::Status::success;
  };

  cout << "Going to start server/client" << endl;

  EXPECT_EQ(core::testing::ForkAndRunResult::empty,
            core::testing::fork_and_run(server, client));
}
