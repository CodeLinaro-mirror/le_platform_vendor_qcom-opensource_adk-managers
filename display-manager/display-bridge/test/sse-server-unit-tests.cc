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

#include <arpa/inet.h>
#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include <netinet/in.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <cstdlib>
#include <functional>
#include <string>

#include "sse-server.h"

using adk::display::SSEServer;

class SSEServerSocketTest : public ::testing::Test {
 public:
  int mock_server_fd_;
  SSEServer sse_server_;
  int server_fd;
  void mock_callback(std::string callback) {
   ASSERT_STRCASEEQ(kQueryString.c_str(), callback.c_str());
  }
  const int kPortNo = 9000;
  const std::string kQueryString = "display=playback";

 protected:
  virtual void SetUp() {
    std::function<void(std::string)> f_ptr = std::bind(
        &SSEServerSocketTest::mock_callback, this, std::placeholders::_1);
    // Set the callback that the SSEServer should use when it receives a new
    // connection
    sse_server_.SetNewConnectionCallback(f_ptr);
    ASSERT_TRUE(sse_server_.StartServer(false));
  }

  virtual void TearDown() { EXPECT_TRUE(sse_server_.StopServer()); }

 private:
  const int kBacklog = 3;
};

class SSEServerCGITest : public ::testing::Test {
 public:
  void mock_callback(std::string callback) {
    EXPECT_STRCASEEQ(kQueryString.c_str(), callback.c_str());
  }
  const std::string kQueryString = "display=playback";
  SSEServer sse_server_;

 protected:
  virtual void SetUp() {
    std::function<void(std::string)> f_ptr = std::bind(
        &SSEServerCGITest::mock_callback, this, std::placeholders::_1);
    // Set the callback that the SSEServer should use when it receives a new
    // connection
    sse_server_.SetNewConnectionCallback(f_ptr);
  }
};

TEST_F(SSEServerSocketTest, ParseString) {
  std::string input_string = "GET /?" + kQueryString +
                             " HTTP/1.1\r\n"
                             "Host: lx-abrosans:9024\r\n";
  std::string decoded_string;
  sse_server_.ParseString(input_string, &decoded_string);

  EXPECT_STRCASEEQ(kQueryString.c_str(), decoded_string.c_str());
}
TEST_F(SSEServerSocketTest, TestConnectionCallbackFromWebApplication) {
  int sockfd, portno;

  struct sockaddr_in serv_addr;

  portno = kPortNo;
  ASSERT_GE((sockfd = socket(AF_INET, SOCK_STREAM, 0)), 0);

  serv_addr.sin_family = AF_INET;
  serv_addr.sin_addr.s_addr = inet_addr("127.0.0.1");
  serv_addr.sin_port = htons(portno);
  memset(serv_addr.sin_zero, '0', sizeof(serv_addr.sin_zero));
  int connect_return;
  EXPECT_GE(connect_return = connect(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)),
            0);
  if(connect_return <0)
  {
    std::cout << errno <<std::endl;
    ASSERT_EQ(errno, 0);
  }

  std::string connect_header = "GET /?" + kQueryString +
                               " HTTP/1.1\r\n"
                               "Host: lx-abrosans:9024\r\n"
                               "Connection: keep-alive\r\n";

 ASSERT_GE(write(sockfd, connect_header.c_str(), strlen(connect_header.c_str())), 0);
}

TEST_F(SSEServerSocketTest, TestSendEvent) {
  int sockfd, portno;
  struct sockaddr_in serv_addr;

  portno = kPortNo;
  ASSERT_GE((sockfd = socket(AF_INET, SOCK_STREAM, 0)), 0);

  serv_addr.sin_family = AF_INET;
  serv_addr.sin_addr.s_addr = inet_addr("127.0.0.1");
  serv_addr.sin_port = htons(portno);
  memset(serv_addr.sin_zero, '0', sizeof(serv_addr.sin_zero));

  ASSERT_GE(connect(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)),
            0);

  std::string connect_header = "GET /?" + kQueryString +
                               " HTTP/1.1\r\n"
                               "Host: lx-abrosans:9024\r\n"
                               "Connection: keep-alive\r\n";
  char buffer[256];
  write(sockfd, connect_header.c_str(), strlen(connect_header.c_str()));
  read(sockfd, buffer, 255);
  char buffer2[256];

  sse_server_.SendEvent("test", "info");
  read(sockfd, buffer2, 255);

  std::string expected_response =
      "HTTP/1.1 200 OK\r\n"
      "Access-Control-Allow-Origin: *\r\n"
      "Content-Type: text/event-stream\r\n\r\n"
      "event: info\r\n"
      "data: test\r\n\r\n";

  EXPECT_STRCASEEQ(expected_response.c_str(), buffer2);
}

TEST_F(SSEServerCGITest, FailWithNoQueryStringEnvironmentVariable) {
  EXPECT_FALSE(sse_server_.StartServer(true));
}

TEST_F(SSEServerCGITest, StartServer) {
  EXPECT_EQ(0, setenv("QUERY_STRING", kQueryString.c_str(), 1));
  EXPECT_TRUE(sse_server_.StartServer(true));
}

TEST_F(SSEServerCGITest, SendEvent) {
  EXPECT_EQ(0, setenv("QUERY_STRING", kQueryString.c_str(), 1));
  EXPECT_TRUE(sse_server_.StartServer(true));
  std::stringstream cout_capture;

  auto old_buffer = std::cout.rdbuf(cout_capture.rdbuf());

  sse_server_.SendEvent("test", "info");

  std::cout.rdbuf(old_buffer);  // reset
  std::string expected_response =
      "HTTP/1.1 200 OK\r\n"
      "Access-Control-Allow-Origin: *\r\n"
      "Content-Type: text/event-stream\r\n\r\n"
      "event: info\r\n"
      "data: test\r\n\r\n";

  EXPECT_STRCASEEQ(expected_response.c_str(), cout_capture.str().c_str());
}
TEST(SSEServerMalformed, NoCallbackFunctionSet) {
  const std::string kQueryString = "display=playback";
  SSEServer sse_server_;
  EXPECT_EQ(0, setenv("QUERY_STRING", kQueryString.c_str(), 1));
  EXPECT_FALSE(sse_server_.StartServer(true));
}
// namespace {

//}  // namespace
