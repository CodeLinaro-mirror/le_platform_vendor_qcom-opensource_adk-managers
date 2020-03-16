/*
Copyright (c) 2018-2019, The Linux Foundation. All rights reserved.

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

#include <iostream>
#include <fstream>
#include <iostream>
#include "utils.h"
#include "assert.h"
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <string>
#include <array>


#include "adk/log.h"

void CleanStringForShell(std::string *str) {
  std::string source;

  if (str->find('\'') == std::string::npos) {
    source += "'";
    source += *str;
    source += "'";
    source.swap(*str);
    return;
  }

  std::string::iterator it = str->begin();
  std::string::iterator end = str->end();
  while (it != end) {
    for (; *it == '\''; ++it) {
      source += "\\'";
    }
    if (it == end) {
      break;
    }
    source += "'";
    for (; it != end && *it != '\''; ++it) {
      source += *it;
    }
    source += "'";
  }
  source.swap(*str);

  return;
}

bool ExecuteSystem(const char*cmd) {

  assert(cmd != nullptr);

  ADK_LOG_DEBUG("Executing: %s", cmd);

  int result = system(cmd);
  if (!WIFEXITED(result)) {
    return false;
  }

  result = WEXITSTATUS(result);
  if (-1 == result) {
    ADK_LOG_ERROR("System command execution failed, result: %d ", result);
    return false;
  }
  return true;
}

// Run system command and return the outcome\result
std::string ExecuteSystemReturn(const char* cmd) {

    assert(cmd != nullptr);
    ADK_LOG_DEBUG("Executing: %s", cmd);
    std::array<char, 128> buffer;
    std::string result;
    std::unique_ptr<FILE, decltype(&pclose)> pipe(popen(cmd, "r"), pclose);
    if (!pipe) {
        throw std::runtime_error("popen() failed!");
    }
    while (fgets(buffer.data(), buffer.size(), pipe.get()) != nullptr) {
        result += buffer.data();
    }
    return result;
}

// Execute the input Wi-Fi driver command and return the output string on successful execution
bool ExecuteWiFiDriverCmd(const std::string cmd, std::string &cmd_return) {

  cmd_return = ExecuteSystemReturn(cmd.c_str());

  // Wi-Fi driver command doesn't return an error code, instead it returns a "defined" string
  std::size_t cmd_error = cmd_return.find("Failed to connect");

  if (cmd_error == std::string::npos) {
    return true;
  } else {
    return false;
  }
}

// Execute the input Wi-Fi driver command
bool ExecuteWiFiDriverCmd(const std::string cmd) {

  std::string cmd_return;

  // Invoke the ExecuteWiFiDriverCmd() version which inputs cmd_return parameter
  return ExecuteWiFiDriverCmd(cmd, cmd_return);
}

