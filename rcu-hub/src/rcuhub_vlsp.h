/*
* Copyright (c) 2021, The Linux Foundation. All rights reserved.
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
#ifndef __RCUHUB_VLSP_H__
#define __RCUHUB_VLSP_H__

#include <stdint.h>

/* Number of instances supported by VLSP Service */
#define VLSP_MAX_CHANNEL_CNT            8

/* Version for vlsp_svc_gpio_event payload */
#define VLSP_SVC_EVENT_V1               1
#define VLSP_SVC_EVENT_V2               2
#define VLSP_SVC_EVENT_MAX_PAYLOAD      (64-24)

#define VLSP_PERIPHERAL_RPS_PIN         0x00000000  /* RAW Pin State monitor */
#define VLSP_PERIPHERAL_CEC_PIN         0x00010000  /* CEC pin state monitor */
#define VLSP_PERIPHERAL_CEC_BIT         0x00010001  /* CEC bit decoder      */
#define VLSP_PERIPHERAL_CEC_BLK         0x00010002  /* CEC block decoder    */
#define VLSP_PERIPHERAL_CEC_MSG         0x00010003  /* CEC message decoder  */

/*----------------------------------------------------------------------------*/

#define VLSP_MAX_CEC_MSG_LEN         32

/*----------------------------------------------------------------------------*/

typedef uint64_t        vlsp_time_t;

/*----------------------------------------------------------------------------*/
/* Structure for the VLSP_EVENT V1 */
/*----------------------------------------------------------------------------*/
typedef struct vlsp_event_v1_s vlsp_event_v1_t;

struct __attribute__((__packed__)) vlsp_event_v1_s
{
   uint32_t             minor_version;
   /**< Tracks the configuration of this event. */

   uint32_t             channel_id;
   /**< VLSP channel id (0..VLSP_MAX_CHANNEL_CNT-1) */

   vlsp_time_t          time_stamp;
   /**< timestamp of gpio pin state event in microsecond unit.
        @values Any valid unsigned 64bit integer number */

   uint32_t             pin_state;
   /**< 4 bytes of gpio status */
};

/*----------------------------------------------------------------------------*/
/* Structure for the VLSP_SVC_EVENT V2 */
/*----------------------------------------------------------------------------*/
typedef struct vlsp_event_v2_s vlsp_event_v2_t;

struct __attribute__((__packed__)) vlsp_event_v2_s
{
    uint32_t            minor_version; /* 2 */
   /**< Tracks the configuration of this event. */

    uint32_t            channel_id;
    /**< VLSP channel id (0..VLSP_MAX_CHANNEL_CNT-1) */

    vlsp_time_t         time_stamp;
    /**< timestamp of gpio pin state event in microsecond unit.
         @values Any valid unsigned 64bit integer number */

    uint32_t            peripheral_id;
    /**< virtual peripheral identification
         @values
         - 0x00010000   : CEC pin state monitor
         - 0x00010001   : CEC bit decoder
         - 0x00010002   : CEC block decoder
         - 0x00010003   : CEC message decoder
         - others       : reserved
    */

    uint32_t            sequence;
    /**< 4 bytes of sequence number */

    union {

      struct
      {
         uint32_t       pin_state;
         /**< input value : 0 = LOW, 1 : HIGH */
      } pin;

      struct
      {
         uint8_t        bit_data;
         /**< bit data
              @values
              - 0      : '0'
              - 1      : '1'
              - others : undefined
         */
         uint8_t        bit_type;
         /**< 2 bytes of bit type
              @values
              - 1      : start bit
              - 2      : data bit
              - 3      : eom bit
              - 4      : ack bit
              - others : reserved
         */
         uint16_t        bit_index;
         /**< index of bit in the block
              @values
              - 0      : start bit
              - 1      : data bit#0
              - 8      : data bit#7
              - 9      : eom bit
              - 10     : ack bit
              - others : reserved
         */
         uint32_t        bit_period[2];
         /**< low/high pulse period in microsecond unit
         */
      } bit;

      struct
      {
         uint8_t         blk_data;
         /**< block value
              @values  : 0..255
         */
         uint8_t         blk_flags;
         /**< block flags
              @values
              - bit 0  : EOM (end of message)
              - bit 1  : ACK (acknowledge)
              - others : reserved
         */
         uint16_t        blk_index;
         /**< index of block in the message
              @values
              - 0      : header block
              - others : data block
         */
      } blk;

      struct
      {
         uint16_t        msg_length;
         /**< length of message >= 1 */
         uint8_t         msg_flags;
         /**< flag value of last block
              @values
              - bit 0  : EOM (end of message)
              - bit 1  : ACK (acknowledge)
              - others : reserved
         */
         uint8_t         msg_data[1];
         /**< minimum length message (ping) contains header block only
         */
      } msg;

      uint8_t            payload[VLSP_SVC_EVENT_MAX_PAYLOAD];
   };
};
/*----------------------------------------------------------------------------*/

#define SIZEOF_EV2(_payload_field_name_) \
   ((size_t)((vlsp_event_v2_t *)0)->payload + sizeof(((vlsp_event_v2_t *)0)->_payload_field_name_))
#define SIZEOF_EV2_PIN(_msg_)  (SIZEOF_EV2(pin))
#define SIZEOF_EV2_BIT(_msg_)  (SIZEOF_EV2(bit))
#define SIZEOF_EV2_BLK(_msg_)  (SIZEOF_EV2(blk))
#define SIZEOF_EV2_MSG(_msg_)  (SIZEOF_EV2(msg) + ((vlsp_event_v2_t *)&(_msg_))->msg.msg_length - 1)

/*----------------------------------------------------------------------------*/
#endif /* __RCUHUB_VLSP_H__ */
