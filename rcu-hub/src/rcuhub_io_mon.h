/*
* Copyright (c) 2021 The Linux Foundation. All rights reserved.
*
* Redistribution and use in source and binary forms, with or without
* modification, are permitted provided that the following conditions are
* met:
*     * Redistributions of source code must retain the above copyright
*       notice, this list of conditions and the following disclaimer.
*     * Redistributions in binary form must reproduce the above
*       copyright notice, this list of conditions and the following
*       disclaimer in the documentation and/or other materials provided
*       with the distribution.
*     * Neither the name of The Linux Foundation nor the names of its
*       contributors may be used to endorse or promote products derived
*       from this software without specific prior written permission.
*
* THIS SOFTWARE IS PROVIDED "AS IS" AND ANY EXPRESS OR IMPLIED
* WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT
* ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS
* BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
* CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
* SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR
* BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
* WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE
* OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN
* IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/
#ifndef __RCUHUB_IO_MON_H
#define __RCUHUB_IO_MON_H

#include <sys/types.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/errno.h>
#include <sys/select.h>
#include <fcntl.h>
#include <unistd.h>
#include <poll.h>
#include <stdarg.h>
#include <cstring>
#include <iostream>

#define FEATURE_PIPE_IPC        0
#define FEATURE_POLL_LATENCY    0

#define RCUHUB_LOG_LEVEL_ERR    1
#define RCUHUB_LOG_LEVEL_INF    2
#define RCUHUB_LOG_LEVEL_DBG    3

#define LOG_DEBUG(_format_, ...) \
    if (RCUHUB_LOG_LEVEL_DBG <= log_level())\
        log_printf(RCUHUB_LOG_LEVEL_DBG, __FUNCTION__, __LINE__, _format_ __VA_OPT__(,) __VA_ARGS__)

#define LOG_INFO(_format_, ...) \
    if (RCUHUB_LOG_LEVEL_INF <= log_level())\
        log_printf(RCUHUB_LOG_LEVEL_INF, __FUNCTION__, __LINE__, _format_ __VA_OPT__(,) __VA_ARGS__)

#define LOG_ERROR(_format_, ...) \
    if (RCUHUB_LOG_LEVEL_ERR <= log_level())\
        log_printf(RCUHUB_LOG_LEVEL_ERR, __FUNCTION__, __LINE__, _format_ __VA_OPT__(,) __VA_ARGS__)

#if FEATURE_PIPE_IPC
#define NUL_POLL_FDS    2
#else
#define NUL_POLL_FDS    1
#endif


using namespace std;

namespace rcuhub {

    struct IoStatusData {
        unsigned int event_type;
        unsigned int timestamp_h;
        unsigned int timestamp_l;
        unsigned int data;
    };

    class IoMon {
    private:
        const char *    _module_name;
        char *          _log_buffer;
        int             _log_buffer_len;
        int             _log_level;
        struct timeval  _startup_time;
        struct timespec _poll_timeout;
#if FEATURE_POLL_LATENCY
        struct timespec _poll_latency;
#endif
        long            _poll_period;
        int             _fd_evt;
#if FEATURE_PIPE_IPC
        int             _fd_queue[2];  /* _fd_queue[0] : read, _fd_queue[1] : write */
#endif /* FEATURE_PIPE_IPC */
        struct pollfd   _fd_pollset[NUL_POLL_FDS];
        bool            _terminated;
        char            _buf[512];

    protected:

        IoMon(const char * p_name = "<IoMon> ") :
            _module_name(""),
            _fd_evt(-EINVAL),
            _terminated (false) {

            _module_name = p_name;
            _log_buffer = new char[1024];
            _log_buffer_len = 1024;
            _log_level = RCUHUB_LOG_LEVEL_ERR;

            _poll_period = 5*1000000;
#if FEATURE_POLL_LATENCY
            _poll_latency.tv_sec = -1;
            _poll_latency.tv_nsec = -1;
#endif
            if (IoMon::_startup_time.tv_sec == 0)
                gettimeofday(&_startup_time, NULL);
#if FEATURE_PIPE_IPC
            _fd_queue[0] = -EINVAL;
            _fd_queue[1] = -EINVAL;
#endif /* FEATURE_PIPE_IPC */
        }

        ~IoMon() { delete _log_buffer; }

        int  log_level(void) { return _log_level; }

        void log_printf(int level, const char * func, int line, const char * fmt, ...) {
            struct timeval now;
            int hh, mm, ss, n;
            const char * level_ptr;
            va_list ap;

            gettimeofday(&now, NULL);

            now.tv_sec -= _startup_time.tv_sec;
            now.tv_usec -= _startup_time.tv_usec;
            if (now.tv_usec < 0)
            {
                now.tv_sec--;
                now.tv_usec += 1000000;
            }
            ss = now.tv_sec % 3600;
            hh = now.tv_sec / 3600;
            mm = ss / 60;
            ss = ss % 60;

            level_ptr = (level == RCUHUB_LOG_LEVEL_ERR) ? "ERR" :
                        (level == RCUHUB_LOG_LEVEL_DBG) ? "DBG" : "INF";
            while (1) {
                n = snprintf(_log_buffer, _log_buffer_len,
                             "[%02d:%02d:%02d.%06ld] %8s#%-4d [%s] %s() - ",
                             hh, mm, ss, now.tv_usec, _module_name,
                             line, level_ptr, func);

                va_start(ap, fmt);
                n += vsnprintf(_log_buffer + n, _log_buffer_len - n, fmt, ap);
                va_end(ap);

                if (n < _log_buffer_len)
                {
                    cout << _log_buffer;
                    break;
                }

                delete _log_buffer;
                _log_buffer_len += 1024;
                _log_buffer = new char [_log_buffer_len];
            }
        }

        virtual const char *sysfs_name() = 0;
        virtual bool is_queued_type(void) { return false; }
        virtual void handle(void *data, int len) {          // derived class should override this method
            LOG_INFO("%d bytes received : %s\n", len, (char *)data);
        }
        virtual void handle_timeout(void) { // derived class may override this method for own timer event scheduler
            struct timespec now;
            int ret;

            ret = clock_gettime(CLOCK_BOOTTIME, &now);

            LOG_DEBUG("enter\n");

            if (ret != -1) {
                LOG_INFO("time expired at = {sec:%ld, nsec:%ld}\n", now.tv_sec, now.tv_nsec);
                now.tv_sec -= _poll_timeout.tv_sec;
                now.tv_nsec -= _poll_timeout.tv_nsec;
                if (now.tv_nsec < 0) {
                    now.tv_sec --;
                    now.tv_nsec += 1000000000;
                }
#if FEATURE_POLL_LATENCY
                if ( (       -1 == _poll_latency.tv_sec) ||
                     (now.tv_sec < _poll_latency.tv_sec) ||
                    ((now.tv_sec == _poll_latency.tv_sec) &&
                     (now.tv_nsec < _poll_latency.tv_nsec))) {
                    /* record minimum latency */
                    _poll_latency.tv_sec = now.tv_sec;
                    _poll_latency.tv_nsec = now.tv_nsec;
                }
#endif
                LOG_INFO("time ellapsed   = {sec:%ld, nsec:%ld}\n", now.tv_sec, now.tv_nsec);
#if FEATURE_POLL_LATENCY
                LOG_INFO("minimum latency = {sec:%ld, nsec:%ld}\n", _poll_latency.tv_sec, _poll_latency.tv_nsec);
#endif
            }

            /* set next time for ppoll() to return with timeout */
            set_time_to_wait_for(_poll_period, false);

            LOG_DEBUG("leave\n");
        }

        void get_time_to_wait_for(struct timespec * p_ts) {
            struct timespec now;
            int ret;

            LOG_DEBUG("enter\n");
            LOG_DEBUG("time to expire = {sec:%ld, nsec:%ld}\n", _poll_timeout.tv_sec, _poll_timeout.tv_nsec);

            ret = clock_gettime(CLOCK_BOOTTIME, &now);

            if (ret == -1) {
                p_ts->tv_sec = 0;
                p_ts->tv_nsec = 0;
            } else {
                LOG_DEBUG("now = {sec:%ld, nsec:%ld}!\n", now.tv_sec, now.tv_nsec);

                p_ts->tv_sec = _poll_timeout.tv_sec - now.tv_sec;
                p_ts->tv_nsec = _poll_timeout.tv_nsec - now.tv_nsec;
                if (p_ts->tv_nsec < 0)
                {
                    p_ts->tv_sec--;
                    p_ts->tv_nsec += 1000000000;
                }
                /* compute time to wait until '_poll_timeout' */
                if (p_ts->tv_sec < 0) {
                    p_ts->tv_sec = 0;
                    p_ts->tv_nsec = 0;
                }
            }
            LOG_DEBUG("time_to_wait_for = {sec:%ld, usec:%ld}!\n", p_ts->tv_sec, p_ts->tv_nsec);
            LOG_DEBUG("leave\n");
        }

        void set_time_to_wait_for(long wait_usec, bool from_now = true) {

            LOG_DEBUG("enter\n");

            if (from_now) {
                struct timespec now;
                int ret = clock_gettime(CLOCK_BOOTTIME, &now);

                if (ret == -1) {
                    LOG_DEBUG("%d clock_gettime(CLOCK_BOOTTIME) error!\n");
                } else {
                    _poll_timeout.tv_sec  = now.tv_sec;
                    _poll_timeout.tv_nsec  = now.tv_nsec;
                }
            }
            LOG_DEBUG("wait_for = %ld (usec)\n", wait_usec);

            if (wait_usec > 0) {
                wait_usec  += (_poll_timeout.tv_nsec + 999) / 1000;
                _poll_timeout.tv_sec  += wait_usec / 1000000;
                _poll_timeout.tv_nsec = (wait_usec % 1000000)*1000;
            }

            LOG_DEBUG("time to expire = {sec:%ld, nsec:%ld}\n", _poll_timeout.tv_sec, _poll_timeout.tv_nsec);
            LOG_DEBUG("leave\n");
        }

        void set_time_to_wait_until(struct timespec * p_ts) {

            LOG_DEBUG("enter\n");

            _poll_timeout.tv_sec  = p_ts->tv_sec;
            _poll_timeout.tv_nsec = p_ts->tv_nsec;

            LOG_DEBUG("time to expire = {sec:%ld, nsec:%ld}\n", _poll_timeout.tv_sec, _poll_timeout.tv_nsec);
            LOG_DEBUG("leave\n");
        }

        int  poll_event() {
            struct timespec time_to_wait;
            int ret;

            LOG_DEBUG("enter - fd=%d!\n", _fd_evt);

            get_time_to_wait_for(&time_to_wait);

            ret = ppoll(_fd_pollset, NUL_POLL_FDS, &time_to_wait, NULL);
            if (ret < 0)
                perror("ppoll()");

            LOG_DEBUG("leave - result=%d!\n", ret);
            return ret;
        }

        bool init() {
            if (_fd_evt != -EINVAL) {
                LOG_ERROR("event file descriptor is already initialzied!\n");
                return false;
            }

            if ((_fd_evt = open(sysfs_name(), O_RDONLY)) < 0) {
                LOG_ERROR("failed to open '%s'!\n", sysfs_name());
                _fd_evt = -EINVAL;
                return false;
            }

#if FEATURE_PIPE_IPC
            if (pipe(_fd_queue) < 0) {
                LOG_ERROR("failed to open pipe for inter-thread communication!\n");
                close(_fd_evt);
                _fd_evt = -EINVAL;
                return false;
            }
#endif /* FEATURE_PIPE_IPC */
            _fd_pollset[0].fd = _fd_evt;
            _fd_pollset[0].events = POLLPRI | POLLERR;
            _fd_pollset[0].revents = 0;
#if FEATURE_PIPE_IPC
            _fd_pollset[1].fd = _fd_queue[0];
            _fd_pollset[1].events = POLLPRI | POLLERR | POLLHUP | POLLNVAL;
            _fd_pollset[1].revents = 0;
#endif /* FEATURE_PIPE_IPC */
            _terminated = false;

            while (read(_fd_evt, &_buf, sizeof(_buf)) > 0); // flush

            memset(_buf, 0, sizeof(_buf));

            set_time_to_wait_for(-1);

            _poll_timeout.tv_nsec = 0;

            return true;
        }

        void flush() {
            int len = 0;
            do {
                len = lseek(_fd_evt, 0, SEEK_SET);
                len = read(_fd_evt, _buf, 512);
            } while (is_queued_type() && len > 0);
        }
#if FEATURE_PIPE_IPC
        int  push_data(void * data, int len) {
            if (_fd_queue[1] == -EINVAL)
                return -1;
            return write(_fd_queue[1], data, len);
        }
#endif /* FEATURE_PIPE_IPC */
        void monitor() {
            int ret;

            /* wait until there is any data to read from '_fd_evt' */
            ret = poll_event();

            if (ret < 0) {
                LOG_ERROR("poll_event() returned error!\n");
            } else if (ret == 0) {
                LOG_DEBUG("poll_event() returned due to timeout!\n");
                handle_timeout();
            } else if (_fd_pollset[0].fd != -EINVAL && _fd_pollset[0].revents) {
                /* Check if there is any data to read from sysfs file */
                if (_fd_pollset[0].revents & POLLPRI) {
                    int len = 0;
                    do {
                        len = lseek(_fd_evt, 0, SEEK_SET);
                        len = read(_fd_evt, _buf, 512);
                        if (len > 0)
                            handle(_buf, len);
                    } while (is_queued_type() && len > 0);
                }
            }
#if FEATURE_PIPE_IPC
            else if (_fd_pollset[1].fd != -EINVAL && _fd_pollset[1].revents) {
                /* Check if there is any data to read from local queue pipe */
                if (_fd_pollset[1].revents & POLLPRI) {
                    int len = 0;
                    do {
                        len = read(_fd_queue[0], _buf, 512);
                        if (len > 0)
                            handle(_buf, len);
                    } while (len > 0);
                }

                if (_fd_pollset[1].revents & (POLLHUP|POLLERR|POLLNVAL)) {
                    if (_fd_pollset[1].revents & POLLHUP) {
                        LOG_INFO("pipe write handle was closed!\n");
                        LOG_INFO("closing pipe read handle too...\n");
                        close(_fd_queue[0]);
                        _fd_queue[0] = -EINVAL;
                    }
                    _fd_pollset[1].fd = -EINVAL;
                    _terminated = true;
                }
            }
#endif /* FEATURE_PIPE_IPC */
        }

        bool deinit() {
            if (_fd_evt == -EINVAL) {
                LOG_ERROR("deinit on uninitialized instance!\n");
                return false;
            }

            bool ret = !close(_fd_evt);
            _fd_evt = -EINVAL;

#if FEATURE_PIPE_IPC
            close(_fd_queue[0]);  /* close read handle of local queue pipe */
            close(_fd_queue[1]);  /* close write handle of local queue pipe */
#endif /* FEATURE_PIPE_IPC */
            return ret;
        }

    public:
        void set_log_level(int level) {
            _log_level = level;
        }

        void set_poll_period(int period) {
            _poll_period = period;
        }

        void terminate() {
            LOG_DEBUG("enter!\n");
#if FEATURE_PIPE_IPC
            if (_fd_queue[1] != -EINVAL)
            {
                close(_fd_queue[1]);
                _fd_queue[1] = -EINVAL;
                LOG_INFO("pipe write handle is closed!\n");
            }
#endif
            _terminated = true;
            LOG_DEBUG("leave!\n");
        }

        void loop() {

            LOG_DEBUG("enter!\n");
            init();
            flush();

            while (!_terminated) {

                monitor();

            }
            deinit();
            LOG_DEBUG("leave!\n");
        }
    };
};

#endif
