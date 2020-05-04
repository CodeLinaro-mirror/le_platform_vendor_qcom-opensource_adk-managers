/*
Copyright (c) 2018-2020, The Linux Foundation. All rights reserved.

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

#ifndef BUTTON_MANAGER_SRC_FILE_SYSTEM_H_
#define BUTTON_MANAGER_SRC_FILE_SYSTEM_H_

#include <fcntl.h>
#include <poll.h>
#include <sys/timerfd.h>
#include <unistd.h>
#include <string>

#include "file-system-interface.h"

namespace adk {
namespace posix {

class FileSystem : public FileSystemInterface {
 public:
  int Open(const std::string& file_path, int flags) {
    return open(file_path.c_str(), flags);
  }
  int Pipe(int descriptors[kPipeSize], int flags) {
    return pipe2(descriptors, flags);
  }
  int Poll(struct pollfd* descriptors, nfds_t num_descriptors, int timeout) {
    return poll(descriptors, num_descriptors, timeout);
  }
  int TimerCreate(int clockid, int flags) {
    return timerfd_create(clockid, flags);
  }
  int TimerStart(int descriptor, int flags, const struct itimerspec* new_value,
                 struct itimerspec* old_value) {
    return timerfd_settime(descriptor, flags, new_value, old_value);
  }
  int TimerCancel(int descriptor) {
    const struct itimerspec time = {{0, 0}, {0, 0}};
    return timerfd_settime(descriptor, 0, &time, nullptr);
  }
  int Read(int descriptor, void* buffer, size_t num_bytes) {
    return read(descriptor, buffer, num_bytes);
  }
  int Write(int descriptor, const void* buffer, size_t num_bytes) {
    return write(descriptor, buffer, num_bytes);
  }
  int Close(int descriptor) { return close(descriptor); }
};

}  // namespace posix
}  // namespace adk

#endif  // BUTTON_MANAGER_SRC_FILE_SYSTEM_H_
