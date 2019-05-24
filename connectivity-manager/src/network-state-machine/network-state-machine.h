/*
Copyright (c) 2019, The Linux Foundation. All rights reserved.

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

#ifndef CONNECTIVITY_MANAGER_SRC_NETWORK_STATE_MACHINE_H_
#define CONNECTIVITY_MANAGER_SRC_NETWORK_STATE_MACHINE_H_

#include "wifi-control/wifi-control.h"

#include <memory>
#include <chrono>

#define BOOST_MPL_CFG_NO_PREPROCESSED_HEADERS
#define BOOST_MPL_LIMIT_VECTOR_SIZE 50
#define BOOST_MPL_LIMIT_MAP_SIZE 50
#include <boost/mpl/vector/vector50.hpp>

#include <boost/function.hpp>
#include <boost/smart_ptr.hpp>
#include <sys/time.h>

#include <boost/msm/back/state_machine.hpp>
#include <boost/msm/back/tools.hpp>
#include <boost/msm/front/state_machine_def.hpp>
#include <boost/msm/front/functor_row.hpp>
#include <boost/msm/front/euml/operator.hpp>

namespace msm = boost::msm;
namespace msmf = boost::msm::front;
namespace mpl = boost::mpl;
namespace euml = msmf::euml;

#define ADK_LOG_BACKEND ADK_LOG_BACKEND_STDOUT
#define ADK_LOG_LEVEL adk_log_level::DEBUG
#include "adk/log.h"

namespace adk {
namespace connectivity {
namespace nsm {

/**
 * @struct BaseEvent
 * @brief Base event for the network state machine.
 */
struct BaseEvent {
  virtual ~BaseEvent() {}
  virtual std::string argString() const { return std::string(); }
};

/**
 * @struct WiFiEnableEvent
 * @brief Wi-Fi enable event for the network state machine.
 */
struct WiFiEnableEvent: public BaseEvent {};

/**
 * @struct WiFiDisableEvent
 * @brief Wi-Fi disable event for the network state machine.
 */
struct WiFiDisableEvent: public BaseEvent {};

/**
 * @struct WiFiConnectingEvent
 * @brief Wi-Fi connecting event for the network state machine.
 */
struct WiFiConnectingEvent: public BaseEvent {};

/**
 * @struct WiFiConnectedEvent
 * @brief Wi-Fi connected event for the network state machine.
 */
struct WiFiConnectedEvent: public BaseEvent {};

/**
 * @struct WiFiOnboardEvent
 * @brief Wi-Fi onboard event for the network state machine.
 */
struct WiFiOnboardEvent: public BaseEvent {};

/**
 * @struct WiFiScanEvent
 * @brief Wi-Fi scan event for the network state machine.
 */
struct WiFiScanEvent: public BaseEvent {};

/**
 * @struct WiFiConnectEvent
 * @brief Wi-Fi connect event for the network state machine.
 */
struct WiFiConnectEvent: public BaseEvent {};

/**
 * @struct WiFiConnectionTimedoutEvent
 * @brief Wi-Fi connection timeout event for the network state machine.
 */
struct WiFiConnectionTimedoutEvent: public BaseEvent {};

/**
 * @struct WiFiCompleteOnboardingEvent
 * @brief Wi-Fi complete onboarding event for the network state machine.
 */
struct WiFiCompleteOnboardingEvent : public BaseEvent {};

/**
 * @struct WiFiMlanLeadEnabledEvent
 * @brief Wi-Fi Mlan lead event for the network state machine.
 */
struct WiFiMlanLeadEnabledEvent: public BaseEvent {};

/**
 * @struct WiFiMlanOnboardingStartEvent
 * @brief Wi-Fi Mlan onboarding start event for the network state machine.
 */
struct WiFiMlanOnboardingStartEvent : public BaseEvent {};

/**
 * @struct WiFiMlanOnboardingStopEvent
 * @brief Wi-Fi Mlan onboarding stop event for the network state machine.
 */
struct WiFiMlanOnboardingStopEvent  : public BaseEvent {};

/**
 * @struct WiFiMlanStopEvent
 * @brief Wi-Fi Mlan stop event for the network state machine.
 */
struct WiFiMlanStopEvent  : public BaseEvent {};

/**
 * @struct WiFiMlanStartLeadEvent
 * @brief Wi-Fi Mlan lead start event for the network state machine.
 */
struct WiFiMlanStartLeadEvent : public BaseEvent {};

/**
 * @struct WiFiMlanStartSlaveEvent
 * @brief Wi-Fi Mlan slave start event for the network state machine.
 */
struct WiFiMlanStartSlaveEvent : public BaseEvent {};

/**
 * @struct WiFiErrorEvent
 * @brief Wi-Fi error event for the network state machine.
 */
struct WiFiErrorEvent: public BaseEvent {};

/**
 * @struct NetworkStateMachineInternal
 * @brief Class containing the NetworkStateMachine using boost MSM.
 * Handles states for Wi-Fi onboarding, MLAN group formation,
 & switching between Wi-Fi and Ethernet, etc. in connectivity-manager.
 */
struct NetworkStateMachineInternal: public msm::front::state_machine_def<NetworkStateMachineInternal> {

  /**
   * @brief Initialise network state machine with boost MSM front-end functionality.
   * @param[in] wifi_control Pointer to Wi-Fi control object.
   */
  NetworkStateMachineInternal(std::shared_ptr<adk::connectivity::wifi::WiFiControl> wifi_control);

  /**
   * @brief Destructor for network state machine
   */
  ~NetworkStateMachineInternal() {
      ADK_LOG_DEBUG("NetworkStateMachineInternal::exiting");
  };

  /**
   * Network state machine states (boost MSM)
   */

  /**
   * @WiFiDisabled
   * @brief WiFiDisabled state for network state machine.
   * It enters into this state as the default state during reset or
   * when Wi-Fi gets disabled by the user.
   */
  struct WiFiDisabled: public msm::front::state<> {
    const char * name() const { return "WiFiDisabled"; }

    template <class Event, class Fsm>
    void on_entry(Event const&, Fsm &fsm) {
      ADK_LOG_DEBUG("NetworkStateMachineInternal::WiFiDisabled_on_entry()");
    }

    template <class Event, class Fsm>
    void on_exit(Event const&, Fsm &fsm) {
      ADK_LOG_DEBUG("NetworkStateMachineInternal::WiFiDisabled_on_exit()");
    }
  };

  /**
   * @WiFiOnboarding
   * @brief WiFiOnboarding state for network state machine.
   * It enters into this state when Wi-Fi (STA mode) is getting onboarded
   * to home-AP.
   */
  struct WiFiOnboarding: public msm::front::state<> {
    const char * name() const { return "WiFiOnboarding"; }

    template <class Event, class Fsm>
    void on_entry(Event const&, Fsm &fsm) {
      ADK_LOG_DEBUG("NetworkStateMachineInternal::WiFiOnboarding_on_entry()");
    }

    template <class Event, class Fsm>
    void on_exit(Event const&, Fsm &fsm) {
      ADK_LOG_DEBUG("NetworkStateMachineInternal::WiFiOnboarding_on_exit()");
    }
  };

  /**
   * @WiFiHomeSta
   * @brief WiFiHomeSta state for network state machine.
   * It enters into this state when Wi-Fi (STA mode) is onboarded (connected)
   * to home-AP.
   */
  struct WiFiHomeSta: public msm::front::state<> {
    const char * name() const { return "WiFiHomeSta"; }

    template <class Event, class Fsm>
    void on_entry(Event const&, Fsm &fsm) {
      ADK_LOG_DEBUG("NetworkStateMachineInternal::WiFiHomeSTA_on_entry()");
    }

    template <class Event, class Fsm>
    void on_exit(Event const&, Fsm &fsm) {
      ADK_LOG_DEBUG("NetworkStateMachineInternal::WiFiHomeSTA_on_exit()");
    }
  };

  /**
   * @WiFiHomeStaMlanAp
   * @brief WiFiHomeStaMlanAp state for network state machine.
   * It enters into this state (typically for soundbar) when Wi-Fi (STA mode)
   * is onboarded (connected)to home-AP + device has started
   * a MLAN AP for the satellite speakers.
   */
  struct WiFiHomeStaMlanAp: public msm::front::state<> {
    const char * name() const { return "WiFiHomeStaMlanAp"; }

    template <class Event, class Fsm>
    void on_entry(Event const&, Fsm &fsm) {
      ADK_LOG_DEBUG("NetworkStateMachineInternal::WiFiHomeStaMlanAp_on_entry()");
    }

    template <class Event, class Fsm>
    void on_exit(Event const&, Fsm &fsm) {
      ADK_LOG_DEBUG("NetworkStateMachineInternal::WiFiHomeStaMlanAp_on_exit()");
    }
  };

  /**
   * @WiFiMlanOnboarding
   * @brief WiFiMlanOnboarding state for network state machine.
   * It enters into this state for onboarding to a MLAN (soundbar) network.
   */
  struct WiFiMlanOnboarding: public msm::front::state<> {
    const char * name() const { return "WiFiMlanOnboardingStart"; }

    template <class Event, class Fsm>
    void on_entry(Event const&, Fsm &fsm) {
      ADK_LOG_DEBUG("NetworkStateMachineInternal::WiFiMlanOnboardingStart_on_entry()");
    }

    template <class Event, class Fsm>
    void on_exit(Event const&, Fsm &fsm) {
      ADK_LOG_DEBUG("NetworkStateMachineInternal::WiFiMlanOnboardingStart_on_exit()");
    }
  };

  /**
   * @WiFiMlanSta
   * @brief WiFiMlanSta state for network state machine.
   * It enters into this state (typically satellite speaker) after onboarded/
   * connected to MLAN AP (soundbar network).
   */
  struct WiFiMlanSta: public msm::front::state<> {
    const char * name() const { return "WiFiMlanSta"; }

    template <class Event, class Fsm>
    void on_entry(Event const&, Fsm &fsm) {
      ADK_LOG_DEBUG("NetworkStateMachineInternal::WiFiMlanSta_on_entry()");
    }

    template <class Event, class Fsm>
    void on_exit(Event const&, Fsm &fsm) {
      ADK_LOG_DEBUG("NetworkStateMachineInternal::WiFiMlanSta_on_exit()");
    }
  };

  // Initialisation state (after a device reset)
  typedef WiFiDisabled initial_state;

  // Boost MSM actions

  /**
   * @actionWiFiDisable
   * @brief Wi-Fi disable action during the state transition.
   */
  struct actionWiFiDisable {
    template <class Fsm,class Evt,class SourceState,class TargetState>
      void operator()(const Evt &evt, Fsm &fsm, SourceState &source, TargetState &target) const {
      ADK_LOG_DEBUG("NetworkStateMachineInternal::actionWiFiDisable()");
      fsm.wifi_control_->Disable();
    }
  };

  /**
   * @actionWiFiEnableInOnboardingMode
   * @brief Re-enable Wi-Fi in onboarding mode
   */
  struct actionWiFiEnableInOnboardingMode {
    template <class Fsm,class Evt,class SourceState,class TargetState>
      void operator()(const Evt &evt, Fsm &fsm, SourceState &source, TargetState &target) const {
      ADK_LOG_DEBUG("NetworkStateMachineInternal::actionWiFiEnableInOnboardingMode()");
      fsm.wifi_control_->EnableInOnboardMode();
    }
  };

  /**
   * @actionWiFiConnect
   * @brief Wi-Fi connect action during the state transition.
   */
  struct actionWiFiConnect {
    template <class Fsm,class Evt,class SourceState,class TargetState>
      void operator()(const Evt &evt, Fsm &fsm, SourceState &source, TargetState &target) const {
      ADK_LOG_DEBUG("NetworkStateMachineInternal::actionWiFiConnect()");
      fsm.wifi_control_->Connect();
    }
  };

  /**
   * @actionWiFiEnableInHomeStaMode
   * @brief Re-enable Wi-Fi in home-STA mode (connected to home-AP)
   */
  struct actionWiFiEnableInHomeStaMode{
    template <class Fsm,class Evt,class SourceState,class TargetState>
      void operator()(const Evt &evt, Fsm &fsm, SourceState &source, TargetState &target) const {
      ADK_LOG_DEBUG("NetworkStateMachineInternal::actionWiFiEnableInHomeStaMode()");
      fsm.wifi_control_->EnableInHomeStaMode();
    }
  };

  /**
   * @actionWiFiEnableInHomeStaMlanApMode
   * @brief Re-enable Wi-Fi in STA (connected to home-AP) + MLAN AP mode
   */
  struct actionWiFiEnableInHomeStaMlanApMode{
    template <class Fsm,class Evt,class SourceState,class TargetState>
      void operator()(const Evt &evt, Fsm &fsm, SourceState &source, TargetState &target) const {
      ADK_LOG_DEBUG("NetworkStateMachineInternal::actionWiFiEnableInHomeStaMlanApMode()");
      fsm.wifi_control_->EnableInHomeStaMlanApMode();
    }
  };

  /**
   * @actionWiFiOnboarded
   * @brief Wi-Fi onboarded (connected to home-AP) action during
   * the state transition.
   */
  struct actionWiFiOnboarded {
    template <class Fsm,class Evt,class SourceState,class TargetState>
      void operator()(const Evt &evt, Fsm &fsm, SourceState &source, TargetState &target) const {
      ADK_LOG_DEBUG("NetworkStateMachineInternal::actionWiFiOnboarded()");
      fsm.wifi_control_->SetOnboardedMode();
    }
  };

  /**
   * @actionWiFiReconnectToHomeAp
   * @brief Wi-Fi re-connect with home-AP (without changing the current STA/AP mode)
   */
  struct actionWiFiReconnectToHomeAp {
    template <class Fsm,class Evt,class SourceState,class TargetState>
      void operator()(const Evt &evt, Fsm &fsm, SourceState &source, TargetState &target) const {
      ADK_LOG_DEBUG("NetworkStateMachineInternal::actionWiFiReconnectToHomeAp()");
      fsm.wifi_control_->StaReconnectToHomeAP();
    }
  };

  /**
   * @actionWiFiStartOnboardCompTimer
   * @brief Wi-Fi start onboarding complete timer during the state transition.
   */
  struct actionWiFiStartOnboardCompTimer {
    template <class Fsm,class Evt,class SourceState,class TargetState>
      void operator()(const Evt &evt, Fsm &fsm, SourceState &source, TargetState &target) const {
      ADK_LOG_DEBUG("NetworkStateMachineInternal::actionWiFiStartOnboardCompTimer()");
      fsm.wifi_control_->StartWaitingForOnboardCompleteMessage();
    }
  };

  /**
   * @actionWiFiEnableInMlanSlaveMode
   * @brief Re-enable Wi-Fi in in MLAN slave (STA) mode
   */
  struct actionWiFiEnableInMlanSlaveMode {
    template <class Fsm,class Evt,class SourceState,class TargetState>
      void operator()(const Evt &evt, Fsm &fsm, SourceState &source, TargetState &target) const {
      ADK_LOG_DEBUG("NetworkStateMachineInternal::actionWiFiEnableInMlanSlaveMode()");
      fsm.wifi_control_->EnableInMlanStaMode();
    }
  };

  /**
   * @actionWiFiMlanOnboardingConnected
   * @brief Wi-Fi Mlan Onboarding connected action during the state transition.
   */
  struct actionWiFiMlanOnboardingConnected {
    template <class Fsm,class Evt,class SourceState,class TargetState>
      void operator()(const Evt &evt, Fsm &fsm, SourceState &source, TargetState &target) const {
      ADK_LOG_DEBUG("NetworkStateMachineInternal::actionWiFiMlanOnboardingConnected()");
      fsm.wifi_control_->SendMlanOnboardingStatus();
    }
  };

  /**
   * @actionWiFiMlanOnboardingStop
   * @brief Wi-Fi Mlan Onboarding stop action during the state transition.
   */
  struct actionWiFiMlanOnboardingStop {
    template <class Fsm,class Evt,class SourceState,class TargetState>
      void operator()(const Evt &evt, Fsm &fsm, SourceState &source, TargetState &target) const {
      ADK_LOG_DEBUG("NetworkStateMachineInternal::actionWiFiMlanOnboardingStop()");
      fsm.wifi_control_->StopMlanOnboarding();
    }
  };

  /**
   * @actionWiFiMlanLeadStart
   * @brief Wi-Fi Mlan start lead action during the state transition.
   */
  struct actionWiFiMlanLeadStart {
    template <class Fsm,class Evt,class SourceState,class TargetState>
      void operator()(const Evt &evt, Fsm &fsm, SourceState &source, TargetState &target) const {
      ADK_LOG_DEBUG("NetworkStateMachineInternal::actionWiFiMlanLeadStart()");
      fsm.wifi_control_->StartMlanLead();
    }
  };

  /**
   * @actionWiFiMlanSlaveStart
   * @brief Wi-Fi Mlan slave lead action during the state transition.
   */
  struct actionWiFiMlanSlaveStart {
    template <class Fsm,class Evt,class SourceState,class TargetState>
      void operator()(const Evt &evt, Fsm &fsm, SourceState &source, TargetState &target) const {
      ADK_LOG_DEBUG("NetworkStateMachineInternal::actionWiFiMlanSlaveStart()");
      fsm.wifi_control_->StartMlanSlave();
    }
  };

  /**
   * @actionWiFiMlanSlaveConnected
   * @brief Wi-Fi Mlan slave connected action during the state transition.
   */
  struct actionWiFiMlanSlaveConnected {
    template <class Fsm,class Evt,class SourceState,class TargetState>
      void operator()(const Evt &evt, Fsm &fsm, SourceState &source, TargetState &target) const {
      ADK_LOG_DEBUG("NetworkStateMachineInternal::actionWiFiMlanSlaveConnected()");
      fsm.wifi_control_->SetMlanSlaveConnected();
    }
  };

  /**
   * @actionWiFiResetMlanState
   * @brief Wi-Fi reset Mlan slave state
   */
  struct actionWiFiResetMlanState {
    template <class Fsm,class Evt,class SourceState,class TargetState>
      void operator()(const Evt &evt, Fsm &fsm, SourceState &source, TargetState &target) const {
      ADK_LOG_DEBUG("NetworkStateMachineInternal::actionWiFiResetMlanState()");
      fsm.wifi_control_->ResetMlanState();
    }
  };

  /**
   * @actionWiFiMlanStop
   * @brief Wi-Fi Mlan stop action during the state transition.
   */
  struct actionWiFiMlanStop {
    template <class Fsm,class Evt,class SourceState,class TargetState>
      void operator()(const Evt &evt, Fsm &fsm, SourceState &source, TargetState &target) const {
      ADK_LOG_DEBUG("NetworkStateMachineInternal::actionWiFiMlanStop()");
      fsm.wifi_control_->StopMlan();
    }
  };

  /**
   * @actionWiFiStartMlanOnboarding
   * @brief Wi-Fi start MLAN onboarding during the state transition.
   */
  struct actionWiFiStartMlanOnboarding {
    template <class Fsm,class Evt,class SourceState,class TargetState>
      void operator()(const Evt &evt, Fsm &fsm, SourceState &source, TargetState &target) const {
      ADK_LOG_DEBUG("NetworkStateMachineInternal::actionWiFiStartMlanOnboarding()");
      fsm.wifi_control_->StartMlanOnboarding();
    }
  };

  // Boost MSM Guards

  /**
   * @IsWifiEnabled
   * @brief Guard on Wi-Fi enabled state.
   */
  struct IsWiFiEnabled {
    template <class Fsm,class Evt,class SourceState,class TargetState>
      bool operator()(const Evt&, Fsm& fsm, SourceState&, TargetState&) const {
        ADK_LOG_DEBUG("NetworkStateMachineInternal::IsWiFiEnabled()");
        return fsm.wifi_control_->IsEnabled();
      }
  };

  /**
   * @IsWiFiOnboarded
   * @brief Guard on Wi-Fi onboarded state.
   */
  struct IsWiFiOnboarded {
    template <class Fsm,class Evt,class SourceState,class TargetState>
      bool operator()(const Evt&, Fsm& fsm, SourceState&, TargetState&) const {
        ADK_LOG_DEBUG("NetworkStateMachineInternal::IsWiFiOnboarded()");
        return fsm.wifi_control_->IsOnboarded();
      }
  };

  /**
   * @IsWiFiMlanSlave
   * @brief Guard on Wi-Fi MLAN slave state.
   */
  struct IsWiFiMlanSlave {
    template <class Fsm,class Evt,class SourceState,class TargetState>
      bool operator()(const Evt&, Fsm& fsm, SourceState&, TargetState&) const {
        ADK_LOG_DEBUG("NetworkStateMachineInternal::IsWiFiMlanSlave()");
        return fsm.wifi_control_->IsMlanSlaveEnabled();
      }
  };

  /**
   * @IsWiFiMlanLead
   * @brief Guard on Wi-Fi MLAN lead state.
   */
  struct IsWiFiMlanLead {
    template <class Fsm,class Evt,class SourceState,class TargetState>
      bool operator()(const Evt&, Fsm& fsm, SourceState&, TargetState&) const {
        ADK_LOG_DEBUG("NetworkStateMachineInternal::IsWiFiMlanLead()");
        return fsm.wifi_control_->IsMlanLeadEnabled();
      }
  };


  /**
   * @transition_table
   * @brief Boost MSM state transition table.
   */
  struct transition_table : mpl::vector<

  // msmf::Row<Start,   Event,  Next,
  //           Action,
  //           Guard>

    // WIFI_DISABLED state
     msmf::Row<WiFiDisabled, WiFiEnableEvent,  WiFiMlanSta,
               actionWiFiEnableInMlanSlaveMode,
               IsWiFiMlanSlave >,

     msmf::Row<WiFiDisabled, WiFiEnableEvent,  WiFiOnboarding,
               actionWiFiEnableInOnboardingMode,
               euml::And_<euml::Not_<IsWiFiOnboarded>, euml::Not_<IsWiFiMlanSlave>> >,

     msmf::Row<WiFiDisabled,  WiFiEnableEvent,  WiFiHomeSta,
               actionWiFiEnableInHomeStaMode,
               euml::And_<euml::And_<IsWiFiOnboarded, euml::Not_<IsWiFiMlanLead>>, euml::Not_<IsWiFiMlanSlave>> >,

     msmf::Row<WiFiDisabled, WiFiEnableEvent, WiFiHomeStaMlanAp,
               actionWiFiEnableInHomeStaMlanApMode,
               euml::And_<euml::And_<IsWiFiOnboarded, IsWiFiMlanLead>, euml::Not_<IsWiFiMlanSlave>> >,

     // This self transition/action is to make sure that Wi-Fi is kept disabled after a reset
     // if it was disabled before.
     msmf::Row<WiFiDisabled, WiFiDisableEvent, WiFiDisabled,
               actionWiFiDisable,
               msmf::none   >,

     // WIFI_ONBOARDING state
     msmf::Row<WiFiOnboarding,   WiFiConnectEvent,   msmf::none,
               actionWiFiConnect,
               msmf::none   >,

     msmf::Row<WiFiOnboarding,  WiFiConnectedEvent,  msmf::none,
               actionWiFiStartOnboardCompTimer,
               msmf::none   >,

     msmf::Row<WiFiOnboarding,   WiFiCompleteOnboardingEvent,  WiFiHomeSta,
               actionWiFiEnableInHomeStaMode,
               euml::Not_<IsWiFiMlanLead>    >,

     msmf::Row<WiFiOnboarding,   WiFiCompleteOnboardingEvent,  WiFiHomeStaMlanAp,
               actionWiFiEnableInHomeStaMlanApMode,
               IsWiFiMlanLead  >,

     msmf::Row<WiFiOnboarding,  WiFiMlanStartSlaveEvent,  WiFiMlanSta,
               actionWiFiMlanSlaveStart,
               msmf::none   >,

     msmf::Row<WiFiOnboarding,   WiFiDisableEvent,  WiFiDisabled,
               actionWiFiDisable,
               msmf::none   >,

     // WIFI_HOME_STA state
     msmf::Row<WiFiHomeSta,  WiFiConnectedEvent, WiFiHomeSta,
               actionWiFiOnboarded,
               euml::Not_<IsWiFiOnboarded>   >,

     msmf::Row<WiFiHomeSta, WiFiMlanOnboardingStartEvent, WiFiMlanOnboarding,
               actionWiFiStartMlanOnboarding,
               msmf::none >,

     msmf::Row<WiFiHomeSta,  WiFiMlanStartLeadEvent, WiFiHomeStaMlanAp,
               actionWiFiMlanLeadStart,
               msmf::none   >,

     msmf::Row<WiFiHomeSta,  WiFiMlanStartSlaveEvent, WiFiMlanSta,
               actionWiFiMlanSlaveStart,
               msmf::none   >,

     msmf::Row<WiFiHomeSta, WiFiOnboardEvent, WiFiOnboarding,
               actionWiFiEnableInOnboardingMode,
               msmf::none   >,

     msmf::Row<WiFiHomeSta,  WiFiDisableEvent,  WiFiDisabled,
               actionWiFiDisable,
               msmf::none   >,

     // WIFI_HOME_STA_MLAN_AP state
     msmf::Row<WiFiHomeStaMlanAp,  WiFiConnectedEvent,  WiFiHomeStaMlanAp,
               actionWiFiOnboarded,
               euml::Not_<IsWiFiOnboarded> >,

     msmf::Row<WiFiHomeStaMlanAp,  WiFiMlanOnboardingStartEvent, WiFiMlanOnboarding,
               actionWiFiStartMlanOnboarding,
               msmf::none >,

     msmf::Row<WiFiHomeStaMlanAp, WiFiMlanStopEvent, WiFiHomeSta,
               msmf::ActionSequence_<mpl::vector<actionWiFiMlanStop, actionWiFiEnableInHomeStaMode>>,
               IsWiFiOnboarded >,

     msmf::Row<WiFiHomeStaMlanAp,  WiFiOnboardEvent,  WiFiOnboarding,
               actionWiFiEnableInOnboardingMode,
               msmf::none   >,

     msmf::Row<WiFiHomeStaMlanAp,  WiFiDisableEvent,  WiFiDisabled,
               actionWiFiDisable,
               msmf::none   >,

     // WIFI_MLAN_ONBOARDING state
     msmf::Row<WiFiMlanOnboarding,    WiFiConnectedEvent,           msmf::none,
               actionWiFiMlanOnboardingConnected,
               msmf::none   >,

     msmf::Row<WiFiMlanOnboarding,    WiFiConnectionTimedoutEvent,  WiFiHomeSta,
               actionWiFiReconnectToHomeAp,
               euml::And_<IsWiFiOnboarded, euml::Not_<IsWiFiMlanLead>> >,

     msmf::Row<WiFiMlanOnboarding,    WiFiConnectionTimedoutEvent,  WiFiHomeStaMlanAp,
               actionWiFiReconnectToHomeAp,
               euml::And_<IsWiFiOnboarded, IsWiFiMlanLead> >,

     msmf::Row<WiFiMlanOnboarding,    WiFiMlanOnboardingStopEvent,  WiFiOnboarding,
               msmf::ActionSequence_<mpl::vector<actionWiFiMlanOnboardingStop, actionWiFiEnableInOnboardingMode>>,
               euml::Not_<IsWiFiOnboarded>  >,

     msmf::Row<WiFiMlanOnboarding,    WiFiMlanOnboardingStopEvent,  WiFiHomeSta,
               msmf::ActionSequence_<mpl::vector<actionWiFiMlanOnboardingStop, actionWiFiReconnectToHomeAp>>,
               euml::And_<euml::Not_<IsWiFiMlanLead>, IsWiFiOnboarded>  >,

     msmf::Row<WiFiMlanOnboarding,    WiFiMlanOnboardingStopEvent,  WiFiHomeStaMlanAp,
               msmf::ActionSequence_<mpl::vector<actionWiFiMlanOnboardingStop, actionWiFiReconnectToHomeAp>>,
               euml::And_<IsWiFiMlanLead, IsWiFiOnboarded> >,

     msmf::Row<WiFiMlanOnboarding,  WiFiOnboardEvent,  WiFiOnboarding,
               actionWiFiEnableInOnboardingMode,
               msmf::none   >,

     msmf::Row<WiFiMlanOnboarding, WiFiDisableEvent,  WiFiDisabled,
               actionWiFiDisable,
               msmf::none   >,

     // WIFI_MLAN_STA state
     msmf::Row<WiFiMlanSta,   WiFiConnectedEvent,  msmf::none,
               actionWiFiMlanSlaveConnected,
               euml::Not_<IsWiFiMlanSlave>    >,

     msmf::Row<WiFiMlanSta,  WiFiConnectionTimedoutEvent,  WiFiHomeSta,
               actionWiFiReconnectToHomeAp,
               IsWiFiOnboarded >,

     msmf::Row<WiFiMlanSta, WiFiMlanStopEvent, WiFiHomeSta,
               msmf::ActionSequence_<mpl::vector<actionWiFiMlanStop, actionWiFiReconnectToHomeAp>>,
               IsWiFiOnboarded >,

     msmf::Row<WiFiMlanSta, WiFiMlanStopEvent,  WiFiOnboarding,
               msmf::ActionSequence_<mpl::vector<actionWiFiMlanStop, actionWiFiEnableInOnboardingMode>>,
               euml::Not_<IsWiFiOnboarded>  >,

     msmf::Row<WiFiMlanSta,  WiFiOnboardEvent, WiFiOnboarding,
               actionWiFiEnableInOnboardingMode,
               msmf::none   >,

     msmf::Row<WiFiMlanSta,  WiFiDisableEvent,  WiFiDisabled,
               actionWiFiDisable,
               msmf::none   >

  // There are a few "global" internal transitions handled via
  // no_transition to avoid copying the same Row over and over.
  > {};

  /**
   * @no_transition
   * @brief action on no state transition.
   */
  template <class FSM,class Event>
   void no_transition(Event const& e, FSM&, int state) {
   ADK_LOG_DEBUG("NetworkStateMachineInternal::no_transition() from the current state");
  }

  // Wi-Fi control object pointer
  std::shared_ptr<adk::connectivity::wifi::WiFiControl> wifi_control_;
};

/**
 * @struct NetworkStateMachine
 * @brief Structure containing the NetworkStateMachine functionality.
 */
struct NetworkStateMachine: public msm::back::state_machine<adk::connectivity::nsm::NetworkStateMachineInternal> {
  NetworkStateMachine(std::shared_ptr<adk::connectivity::wifi::WiFiControl> wifi_control);
};

}  //  namespace nsm
}  //  namespace connectivity
}  //  namespace adk

#endif  // CONNECTIVITY_MANAGER_SRC_NETWORK_STATE_MACHINE_H_
