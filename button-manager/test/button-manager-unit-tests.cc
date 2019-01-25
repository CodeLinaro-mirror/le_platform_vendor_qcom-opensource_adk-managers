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

#include <linux/input.h>
#include <adk/message-service/adk-message-service.h>
#include "file-system-interface.h"
#include "file-system.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include "button-manager.h"

using ::testing::AnyNumber;
using ::testing::AtLeast;
using ::testing::DoAll;
using ::testing::Invoke;
using ::testing::InvokeWithoutArgs;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::SetArgPointee;
using ::testing::StartsWith;
using ::testing::Unused;
using ::testing::WithArg;
using ::testing::_;

namespace {

const int kInputDeviceFileDescriptor = 1234;
const int kSelfPipeReadDescriptor = 3456;
const int kSelfPipeWriteDescriptor = 5678;

class MockFileSystem : public adk::posix::FileSystemInterface {
 public:
  MOCK_METHOD2(Open, int(const std::string& file_path, int flags));
  MOCK_METHOD2(Pipe,
               int(int pipe_descriptors[adk::posix::kPipeSize], int flags));
  MOCK_METHOD3(Poll, int(struct pollfd* poll_descriptors,
                         nfds_t num_descriptors, int timeout));
  MOCK_METHOD3(Read, int(int file_descriptor, void* buffer, size_t num_bytes));
  MOCK_METHOD3(Write,
               int(int file_descriptor, const void* buffer, size_t num_bytes));
  MOCK_METHOD1(Close, int(int file_descriptor));

  static int FillPipeDescriptors(int pipe_descriptors[adk::posix::kPipeSize],
                                 Unused) {
    pipe_descriptors[adk::posix::kPipeReadFd] = kSelfPipeReadDescriptor;
    pipe_descriptors[adk::posix::kPipeWriteFd] = kSelfPipeWriteDescriptor;
    return 0;
  }
};

bool GeneratePollIn(int descriptor, struct pollfd* poll_descriptors,
                    nfds_t num_descriptors) {
  // Find descriptor in list
  for (int i = 0; i < num_descriptors; i++) {
    if (poll_descriptors[i].fd == descriptor &&
        poll_descriptors[i].events & POLLIN) {
      // Set flag to indicate new input data available
      poll_descriptors[i].revents = POLLIN;
      return true;
    }
  }
  return false;
}

ACTION_P(GenerateNumInputEventsThenStop, num_events) {
  static int events_sent = 0;

  if (events_sent < num_events) {
    // Send another event until we reach num_events
    if (GeneratePollIn(kInputDeviceFileDescriptor, arg0, arg1)) {
      events_sent++;
      return 1;
    }
    // IUT not listening on descriptor, drop out
  }

  // Simulate graceful stop
  if (GeneratePollIn(kSelfPipeReadDescriptor, arg0, arg1)) {
    return 1;
  } else {
    // IUT not listening for self pipe, return error instead
    return -1;
  }
}

ACTION_P(ReadSingleShortPressOnKey, key_code) {
  struct input_event* event = static_cast<struct input_event*>(arg1);
  static int sequence = 0;

  event->type = EV_KEY;
  event->time.tv_sec = 0;
  event->code = key_code;

  switch (sequence++) {
    case 0:
      event->time.tv_usec = 0;
      event->value = 1;
      return sizeof(*event);
    case 1:
      event->time.tv_usec = 100 * 1000;  // 100ms
      event->value = 0;
      return sizeof(*event);
    default:
      return 0;
  }
}

class MockAdkMessageService: public adk::msg::AdkMessageService {
  public:
  MockAdkMessageService() :adk::msg::AdkMessageService("button_test"){};
  MOCK_METHOD1(Send,bool(const AdkMessage &adk_message));
  MOCK_METHOD0(Initialise,bool());

};

class ButtonManagerSimplePublicApiTest : public ::testing::Test {
 public:
  ButtonManagerSimplePublicApiTest()
      : button_manager_(&message_service_, &file_system_) {}

  void SetUp() {
    ON_CALL(file_system_, Open(StartsWith("/dev/input/"), _))
        .WillByDefault(Return(kInputDeviceFileDescriptor));
    ON_CALL(file_system_, Pipe(_, _))
        .WillByDefault(Invoke(MockFileSystem::FillPipeDescriptors));
    ON_CALL(file_system_, Poll(_, _, _))
        .WillByDefault(GenerateNumInputEventsThenStop(0));
    ON_CALL(message_service_, Initialise())
        .WillByDefault(Return(true));
  }

  adk::button::ButtonManager button_manager_;
  // Use real file system since we don't need to check calls for this test case
  NiceMock<MockFileSystem> file_system_;
  MockAdkMessageService message_service_;
};

class ButtonManagerFileSystemInterfaceTest : public ::testing::Test {
 public:
  ButtonManagerFileSystemInterfaceTest()
      : button_manager_(&message_service_, &file_system_) {}

  void SetUp() {
    // Set some non-zero default return values for file system mock
    ON_CALL(file_system_, Open(StartsWith("/dev/input/"), _))
        .WillByDefault(Return(kInputDeviceFileDescriptor));
    ON_CALL(file_system_, Pipe(_, _))
        .WillByDefault(Invoke(MockFileSystem::FillPipeDescriptors));
    ON_CALL(file_system_, Poll(_, _, _))
        .WillByDefault(GenerateNumInputEventsThenStop(0));
    ON_CALL(message_service_, Initialise())
        .WillByDefault(Return(true));
  }

  adk::button::ButtonManager button_manager_;
  // Use fake file system, make it a NiceMock to suppress uninteresting warnings
  NiceMock<MockFileSystem> file_system_;
  NiceMock<MockAdkMessageService> message_service_;
};

TEST(ButtonManagerConstructorTest, NullPointerIpcService) {
  MockFileSystem file_system;
  MockAdkMessageService message_service_;

  adk::button::ButtonManager button_manager(nullptr, &file_system);
  EXPECT_FALSE(button_manager.Run());
}

TEST(ButtonManagerConstructorTest, NullPointerFileSystem) {
  MockAdkMessageService message_service_;
  adk::button::ButtonManager button_manager(&message_service_, nullptr);
  EXPECT_FALSE(button_manager.Run());
}

TEST(ButtonManagerConstructorTest, NullPointerBoth) {
  adk::button::ButtonManager button_manager(nullptr, nullptr);
  EXPECT_FALSE(button_manager.Run());
}

TEST_F(ButtonManagerSimplePublicApiTest, CanRunThenStop) {
  ASSERT_TRUE(button_manager_.Run());
  EXPECT_TRUE(button_manager_.Stop());
}

TEST_F(ButtonManagerSimplePublicApiTest, CantRunTwice) {
  ASSERT_TRUE(button_manager_.Run());
  EXPECT_FALSE(button_manager_.Run());
  button_manager_.Stop();
}

TEST_F(ButtonManagerFileSystemInterfaceTest, OpensAtLeastOneInputDevice) {
  EXPECT_CALL(file_system_, Open(StartsWith("/dev/input/"), _))
      .Times(AtLeast(1));

  EXPECT_TRUE(button_manager_.Run());

  EXPECT_TRUE(button_manager_.Stop());
}

TEST_F(ButtonManagerFileSystemInterfaceTest, ClosesTheInputDeviceItOpens) {
  ON_CALL(file_system_, Open(StartsWith("/dev/input/"), _))
      .WillByDefault(Return(kInputDeviceFileDescriptor));

  EXPECT_CALL(file_system_, Close(_))
      .Times(AnyNumber());  // catch any other Close() calls we don't care about
  EXPECT_CALL(file_system_, Close(kInputDeviceFileDescriptor))
      .Times(1);  // catch the actual Close() call for the file we opened

  button_manager_.Run();
  button_manager_.Stop();
}

TEST_F(ButtonManagerFileSystemInterfaceTest, FailsGracefullyIfOpenFails) {
  ON_CALL(file_system_, Open(StartsWith("/dev/input/"), _))
      .WillByDefault(Return(-1));

  EXPECT_FALSE(button_manager_.Run());
}

TEST_F(ButtonManagerFileSystemInterfaceTest, FailsAndCleansUpIfPipeFails) {
  ON_CALL(file_system_, Open(StartsWith("/dev/input/"), _))
      .WillByDefault(Return(kInputDeviceFileDescriptor));

  ON_CALL(file_system_, Pipe(_, _)).WillByDefault(Return(-1));

  EXPECT_CALL(file_system_, Close(_))
      .Times(AnyNumber());  // catch any other Close() calls we don't care about
  EXPECT_CALL(file_system_, Close(kInputDeviceFileDescriptor))
      .Times(1);  // catch the actual Close() call for the file we opened

  EXPECT_FALSE(button_manager_.Run());
}

TEST_F(ButtonManagerFileSystemInterfaceTest, SimpleSingleShortButtonPress) {
  ON_CALL(file_system_, Poll(_, _, _))
      .WillByDefault(GenerateNumInputEventsThenStop(2));

  ON_CALL(file_system_,
          Read(kInputDeviceFileDescriptor, _, sizeof(struct input_event)))
      .WillByDefault(ReadSingleShortPressOnKey(115));

  EXPECT_CALL(message_service_, Send(_));

  button_manager_.Run();
  button_manager_.Stop();
}

}  // namespace
