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
#ifndef __RCU_VLSP_IO_H
#define __RCU_VLSP_IO_H

#include "rcuhub_io_mon.h"
#include "rcuhub_vlsp.h"

using namespace std;

#define VLSP_SYSFS_IO_MONITOR_FILE      "/sys/class/msm-q6-vlsp/msm-q6-vlsp/vlsp_info"

namespace rcuhub {
    class VLSPIo : public IoMon {
    private:
        static VLSPIo * _instance;
        int             _fd_redirect;   /* either externally created fifo or regular file for logging */
        int             _vlsp_cid;
        char            _evt_log_buffer[512];
        int             _evt_log_length;

        void    evt_log_clear() { _evt_log_length = 0; _evt_log_buffer[0] = 0; };
        void    evt_log_printf(const char * fmt, ...) {
            if (_evt_log_length < 512) {
                va_list ap;
                va_start(ap, fmt);
                _evt_log_length += vsnprintf(_evt_log_buffer + _evt_log_length, 512 - _evt_log_length, fmt, ap);
                va_end(ap);
            }
        }

    protected:
        virtual const char *sysfs_name() { return VLSP_SYSFS_IO_MONITOR_FILE; };
        virtual bool is_queued_type() { return true; }
        virtual void handle(void *data, int len) {
            uint32_t minor_version = *(uint32_t *)data;
            bool redirect_event = false;

            evt_log_clear();

            if (minor_version == VLSP_SVC_EVENT_V1) {
                vlsp_event_v1_t *evt = (vlsp_event_v1_t *)data;

                evt_log_printf(" VLSP EVT { ver=1 ch=%d ts=%llu pin=%d }\n",
                    (int)evt->channel_id, evt->time_stamp, (int)evt->pin_state);

                if ((_vlsp_cid == -1 || _vlsp_cid == (int)evt->channel_id))
                    redirect_event = true;

            } else if (minor_version == VLSP_SVC_EVENT_V2) {
                vlsp_event_v2_t *evt = (vlsp_event_v2_t *)data;

                evt_log_printf(" VLSP EVT { ver=2 ch=%d ts=%llu pid=0x%08x seq=%d",
                    evt->channel_id, evt->time_stamp, evt->peripheral_id, evt->sequence);

                switch(evt->peripheral_id) {
                    case VLSP_PERIPHERAL_CEC_PIN:
                        evt_log_printf(" pin=%d", (int)evt->pin.pin_state);
                        break;
                    case VLSP_PERIPHERAL_CEC_BIT:
                        evt_log_printf(" bit=%d", (int)evt->bit.bit_data);
                        evt_log_printf(" type=%d", (unsigned int)evt->bit.bit_type);
                        evt_log_printf(" index=%d", (unsigned int)evt->bit.bit_index);
                        evt_log_printf(" period=%d,%d", (int)evt->bit.bit_period[0], (int)evt->bit.bit_period[1]);
                        break;
                    case VLSP_PERIPHERAL_CEC_BLK:
                        evt_log_printf(" blk=0x%02x", (int)evt->blk.blk_data);
                        evt_log_printf(" flags=%d", (int)evt->blk.blk_flags);
                        evt_log_printf(" index=%d", (int)evt->blk.blk_index);
                        break;
                    case VLSP_PERIPHERAL_CEC_MSG:
                        evt_log_printf(" src=%d", (evt->msg.msg_data[0] >> 4) & 15);
                        evt_log_printf(" dst=%d", (evt->msg.msg_data[0] & 15));
                        evt_log_printf(" msg[%d]=(", evt->msg.msg_length-1);
                        for (int i=1; i<evt->msg.msg_length; i++)
                        {
                            const char * comma = (i>1) ? "," : "";
                            evt_log_printf("%s0x%02x", comma, (int)(evt->msg.msg_data[i]));
                        }
                        evt_log_printf(")");
                        break;
                    default:
                        evt_log_printf("payload=unknown!");
                        break;
                }

                evt_log_printf(" }\n");

                if ((evt->peripheral_id == VLSP_PERIPHERAL_CEC_PIN) &&
                    (_vlsp_cid == -1 || _vlsp_cid == (int)evt->channel_id))
                    redirect_event = true;

            } else {
                evt_log_printf("VLSP EVT-Unkonwn\n");
            }

            if ((_fd_redirect != -EINVAL) && redirect_event) {
                write(_fd_redirect, _evt_log_buffer + 1, _evt_log_length - 1);
            }

            LOG_INFO(_evt_log_buffer);
        }

    public:
        VLSPIo() : IoMon("VLSP-Io"), _fd_redirect(-EINVAL), _vlsp_cid(-1) {
            set_poll_period(60000000);  /* 60.0 sec */
        }

        ~VLSPIo() {
            if (_fd_redirect != -EINVAL)
                close(_fd_redirect);
        }

        bool config_logger(const char * filepath, int cid) {
            if ((_fd_redirect = open(filepath, O_WRONLY|O_APPEND|O_CREAT, 0666)) < 0) {
                LOG_ERROR("failed to open '%s' to redirect vlsp event-v1!\n", filepath);
                _fd_redirect = -EINVAL;
                return false;
            }
            _vlsp_cid = cid;
            return true;
        }

        static VLSPIo *instance() {
            if (!VLSPIo::_instance)
                VLSPIo::_instance = new VLSPIo;

            return _instance;
        }
    };
};

#endif  // __RCU_VLSP_IO_H
