Rules-manager
=============
Listens for specific ADK IPC messages; when matched, emit some other ADK IPC message

Requirements
------------

* Git
* CMake
* A C++ compiler, e.g., GCC, 
* DBus
* sqlite3 (for local host test)

How to build
-----------

```
mkdir build
cd build
cmake ..
make
```

Usage 
===========
Please see following sections on usage and demonstration of the rules-manager

Example Rules
----------
An example rules database has been provided in examplerules.txt use `cat adk-rules.txt | sqlite3 adk.rules.db` to create the database (will require sqlite3 installed)

Starting rules-manager
----------

As this rules-manager relies on dbus, first launch dbus by using:

`dbus-launch`

This will give you two values:


`DBUS_SESSION_BUS_ADDRESS=unix:abstract=/tmp/dbus-ybH21pO8f8,guid=802e3d54ed19996e331122dd5a8711ab`
`DBUS_SESSION_BUS_PID=2612`


These values should be set in **each** terminal you are using. use the export command. i.e

`export DBUS_SESSION_BUS_ADDRESS=unix:abstract=/tmp/dbus-ybH21pO8f8,guid=802e3d54ed19996e331122dd5a8711ab`
`export DBUS_SESSION_BUS_PID=2612`


Rules manager will need to be run in the same folder as the config file. `./rules-manager`

Demonstration
-----------
If you have a program that emits ADK IPC messages then you can configure the rules-manager by modifying the examplerules.txt file to include your events.

To monitor ADK IPC messages, use: 

`adk-message-monitor -a

To emit an ADK IPC message to see it converted by rules manager:
`adk-message-send ' button_pressed { button:CAMFOCUS } '
If using the example database (adk-rules.sql), you should see 2 messages in the adk-monitor view:
First the button_pressed message (from adk-message-send), then led_start_pattern { pattern:3 };
this second message is a result of the match rule.


