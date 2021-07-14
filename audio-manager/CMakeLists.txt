cmake_minimum_required(VERSION 3.0)
project(audio-manager)

if("${BASEMACHINE}" MATCHES "qcs40x")
    set(CONFIG_AUDIO_VOLUME_SINK "offload0" CACHE STRING "Name of the sink used for controlling the volume, leave empty for the default sink")
endif()

if(BASEMACHINE)
    message("-- Detected BASEMACHINE = ${BASEMACHINE}")
    add_definitions(-DBASEMACHINE_${BASEMACHINE})
else()
    message(FATAL_ERROR "Set BASEMACHINE type")
endif()

pkg_check_modules(PULSE REQUIRED libpulse)
pkg_check_modules(ADK_MEDIAPLAYER adk-mediaplayer)

find_program(SQLite sqlite3)

if(SQLite)
    execute_process(COMMAND bash "-c" "cat ${CMAKE_CURRENT_SOURCE_DIR}/adk-schema.sql | ${SQLite} ${CMAKE_CURRENT_SOURCE_DIR}/adk.audiomanager.db")
else()
    message("-- SQLite not found, Database can't be created")
endif()

if(CONFIG_AUDIO_DB)
    message("-- Detected Audio Manager Database (CONFIG_AUDIO_DB=${CONFIG_AUDIO_DB})")
else()
    message("-- CONFIG_AUDIO_DB not found (setting default CONFIG_AUDIO_DB)")
    set(CONFIG_AUDIO_DB "${CMAKE_CURRENT_SOURCE_DIR}/adk.audiomanager.db")
endif()

add_definitions(-DCONFIG_FILENAME="${CONFIG_AUDIO_DB}")
if (CONFIG_AUDIO_VOLUME_SINK)
    add_definitions(-DCONFIG_AUDIO_VOLUME_SINK="${CONFIG_AUDIO_VOLUME_SINK}")
endif()

if(UNIT_TESTS_ENABLED)
 add_definitions(-DUNIT_TESTS)
endif()

if("${BASEMACHINE}" MATCHES "qcs40x")
  message("-- Building for BASEMACHINE = QCS40x(ViperTooth)")
  pkg_check_modules(SYSTEMD libsystemdq)

option(WITH_CONTROLLER_MELOD_EFFECTS "compile effects controller for meloD and virtualX effects" ON)
if(WITH_CONTROLLER_MELOD_EFFECTS)
  add_definitions(-DCONTROLLER_MELOD_EFFECTS)
  set(COMMON_SOURCES
    src/main.cc
    src/audio-manager.cc
    src/audio-manager-sdbus.cc
    src/global-controller.cc
    src/global-controller-sdbus.cc
    src/effect-controller.cc
    src/effect-controller-bassboost.cc
    src/effect-controller-equalizer.cc
    src/effect-controller-presetreverb.cc
    src/effect-controller-dap.cc
    src/effect-controller-trumpet.cc
    src/effect-controller-virtualx-soundx.cc
    src/effect-controller-virtualx-mcdynamics.cc
    src/effect-controller-neuralx.cc
    src/effect-controller-meloD.cc
    src/effect-controller-meloD-xover.cc
    src/effect-controller-meloD-multibandlimiter.cc
    src/effect-controller-meloD-voiceplus.cc
    src/effect-controller-meloD-bassplus.cc
    src/effect-controller-dtsx-imax.cc
    src/effect-controller-audiosphere.cc
  )
else()
  set(COMMON_SOURCES
    src/main.cc
    src/audio-manager.cc
    src/audio-manager-sdbus.cc
    src/global-controller.cc
    src/global-controller-sdbus.cc
    src/effect-controller.cc
    src/effect-controller-bassboost.cc
    src/effect-controller-equalizer.cc
    src/effect-controller-presetreverb.cc
    src/effect-controller-trumpet.cc
    src/effect-controller-audiosphere.cc
  )
endif()
  SET (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -ldl -lcutils")

  if(SYSTEMD_FOUND)
    pkg_check_modules(ADK_MEDIAPLAYER adk-mediaplayer)
    add_definitions(-DHAVE_SYSTEMD)
    set(PLAYER_CONTROLLER_SOURCES
      src/player-controller.cc
      src/player-controller-sdbus.cc
      src/prompt-controller.cc
      src/ringtone-controller.cc
      src/device-controller.cc
      src/device-ioevents-handler.cc
      src/pa-sink-graph.cc
      src/device-arm-loopback.cc
      src/device-dsp-loopback.cc
      src/pp-config.cc
    )
  endif()

  link_directories(
    ${ADK_CONFIG_LIBRARY_DIRS}
    ${PULSE_LIBRARY_DIRS}
    ${SYSTEMD_LIBRARY_DIRS}
    ${ADK_MEDIAPLAYER_LIBRARY_DIRS}
  )

  add_executable (
    ${PROJECT_NAME}
    ${COMMON_SOURCES}
    ${PLAYER_CONTROLLER_SOURCES}
  )

  target_link_libraries (
    ${PROJECT_NAME}
    ${CMAKE_THREAD_LIBS_INIT}
    ${ADK_CONFIG_LIBRARIES}
    ${PULSE_LIBRARIES}
    ${SYSTEMD_LIBRARIES}
    ${ADK_MEDIAPLAYER_LIBRARIES}
    ${ADK_MESSAGE_SERVICE_LIBRARIES}
    paqtieffect
    paqtiloopback
  )

  target_include_directories(
    ${PROJECT_NAME} PUBLIC
    ${ADK_CONFIG_INCLUDE_DIRS}
    ${SDBUSCPP_INCLUDE_DIRS}
    ${PULSE_INCLUDE_DIRS}
    ${SYSTEMD_INCLUDE_DIRS}
    ${ADK_MEDIAPLAYER_INCLUDE_DIRS}
  )
endif()

if("${BASEMACHINE}" MATCHES "IPQx")
  message("-- Building for BASEMACHINE = IPQx(Cypress)")

  # Check for the presence of modules needed for GDBUS
  pkg_check_modules(GIO REQUIRED gio-2.0)
  pkg_check_modules(GIOUNIX REQUIRED gio-unix-2.0)
  pkg_check_modules(GLIB REQUIRED glib-2.0)

  set(SOURCES
    src/main.cc
    src/audio-manager.cc
    src/audio-manager-gdbus.cc
    src/global-controller.cc
    src/global-controller-gdbus.cc
    src/player-controller.cc
    src/player-controller-gdbus.cc
    src/prompt-controller.cc)

  link_directories(
    ${ADK_CONFIG_LIBRARY_DIRS}
    ${PULSE_LIBRARY_DIRS}
    ${GIO_LIBRARY_DIRS}
    ${GLIB_LIBRARY_DIRS}
    ${ADK_MEDIAPLAYER_LIBRARY_DIRS}
  )

  add_executable (
    ${PROJECT_NAME}
    ${SOURCES}
  )

  target_link_libraries (
    ${PROJECT_NAME}
    ${CMAKE_THREAD_LIBS_INIT}
    ${ADK_CONFIG_LIBRARIES}
    ${PULSE_LIBRARIES}
    ${GIO_LIBRARIES}
    ${GLIB_LIBRARIES}
    ${ADK_MEDIAPLAYER_LIBRARIES}
    ${ADK_MESSAGE_SERVICE_LIBRARIES}
  )

  target_include_directories(
    ${PROJECT_NAME} PUBLIC
    ${ADK_CONFIG_INCLUDE_DIRS}
    ${PULSE_INCLUDE_DIRS}
    ${GIO_INCLUDE_DIRS}
    ${GLIB_INCLUDE_DIRS}
    ${SDBUSCPP_INCLUDE_DIRS}
    ${ADK_MEDIAPLAYER_INCLUDE_DIRS}
  )
endif()

install(
  TARGETS ${PROJECT_NAME} RUNTIME
  DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(UNIT_TESTS_ENABLED)
 add_subdirectory(test)
endif()
