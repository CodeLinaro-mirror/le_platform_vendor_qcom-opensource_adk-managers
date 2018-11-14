 LED Manager
=============================

 The LED Manager Service contains a scheduler which is responsible for driving
 GPIOs (LEDs) in response to incoming ADK IPC messages.


Requirements
------------

* Git
* CMake
* A C++ compiler, e.g., GCC

Dependencies
------------

* adk-config
* adk-ipc
* dbus-cpp
* dbus-1

How to build
------------

To build the project for the Linux host machine:

```
mkdir build
cd build
cmake ../
make
```

Usage
-----

To run the project on the Linux host machine (following on from 'How to build' above):

```
sqlite3 src/adk.led.db < ../led-manager.adkschema.txt
src/led-manager
```

LED manager will then listen for events on the ADK IPC interface.

The LED manager is comprised of a set of classes.
At the lowest level, there is a GPIO class which is used to drive a specific GPIO.
There is a Group class, which maintains a list of GPIOs. A LED Group can be Set().
A Pattern is a definition of state transitions. The exact definition depends on the pattern type.
Finally there is a "functional owner" class which semantically groups the patterns together for
a given functional block, for example WiFi or Audio.
An RGBLed defines a 3-color LED. These LEDs are controlled using red, green and blue values between 0
and 255.
A functional group can only have one patten running at a time, since the pattern is supposed
to represent the state of that functional block.
The functional group is expected to have a 1:1 mapping with the LED group.
The application calls pattern->Start(). When this happens, any pattern which is currently
running on the pattern's group is stopped first, then the new pattern starts.

See the adk led.h documentation for up to date information.
  
A maximum of 64 LEDs can be added to the system. This is controlled by max_num_leds in ledconfig.cc. LED IDs above this number will not be added.
  
A group can have LEDs added to it but not removed.
Calling set() on a group of LEDs causes all LEDs in the group to be set.
The groups are configured via the config database.

A maximum of 64 groups can be added to the system. This is controlled by max_num_led_groups in led.cc. Group IDs above this number will not be added.
For each group, you must define the number of LEDs in the group, and then for each LED in the group, assign an LED from the LED group with:

Each pattern has a type identifier which will be referenced by the configuration file.
Patterns repeat infinitely

Configuration is done using the config database.
A maximum of 64 patterns can be added to the system. This is controlled by max_num_led_patterns in ledconfig.cc. Pattern IDs above this number will not be added.



Configuration
-------------

LED Manager uses the ADK Config Library to manage its configuration. It expects to find an ADK config database with the filename "adk.led.db" in the same directory as the executable, unless the file path is overridden during the cmake stage of the build using the `CONFIG_LED_DB` define:

`cmake -DCONFIG_LED_DB="/path/to/adk.led.db" ../`

This is what the yocto bitbake recipe does when building for the target platform, to relocate the database to `/data/adk.led.db`. This is the file you need to modify (using the adkcfg CLI tool) in order to alter the behaviour of LED Manager on the target. The file is initially pulled in from the adk-data repository, but can also be generated using sqlite3 from the file [led-manager.adkschema.txt](led-manager.adkschema.txt), like:

`sqlite3 adk.led.db < adk.led.sql`

This file can be checked out and modified as an alternative to using adkcfg, then run through sqlite3 as above and adb pushed to `/data/` on the target (the LED Manager service will need to be restarted for the changes to take effect, or alternatively power cycle the board). On the host platform, it can simply be copied to the same directory as the executable you are running.

See the documentation 

ADK IPC Commands
-----------------

The following ADK IPC Commands are currently supported:

| Namespace | Message | Arg | Arg | Description |
|-----------|---------|-----|-----|-------------|
| led | start_pattern | pattern=P | N/A | Start pattern P running, stops previous pattern on the same group |
| led | stop_pattern | pattern=P | N/A | Stop pattern P from running, or any other pattern in its group |
| led | indicate_direction_pattern | pattern=P, direction=D | N/A | Using pattern P, indicate angle D on the circluar LED array |
| led | reverse_direction_pattern | pattern=P, direction=D | N/A | Using pattern P, rewind the direction pattern from angle D on the circluar LED array |
| led | indicate_percent_pattern | pattern=P, percent=N | N/A | Using pattern P, indicate percentage N on the circluar LED array |


Testing
-------


To test the LED Manager, use the adkipc-send.py utility, for example:<br>
`adkipc-send.py led start_pattern "{'pattern': String(0, variant_level=1)}"`<br>
`adkipc-send.py led indicate_direction_pattern "{'pattern': String(0, variant_level=1), <br>
                                                 'direction': String(90, variant_level=1)}"`<br>
`adkipc-send.py led stop_pattern "{'pattern': String(0, variant_level=1)}"`<br>
`adkipc-send.py led indicate_percent_pattern "{'pattern': String(11, variant_level=1), 'percent': String(100, variant_level=1)}"` <br>

