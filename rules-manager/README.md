Rules-manager
=============
Listens to signals on dbus and matches those based on rules from a config file to emmit other signals

Requirements
------------

* Git
* CMake
* A C++ compiler, e.g., GCC, 
* DBus

How to build
-----------

```
mkdir build
cd build
cmake ../
make
```

Usage 
===========
Please see following sections on usage and demonstration of the rules-manager

Example Rules
----------
An example rules database has been provided in examplerules.txt use `cat examplerules.txt | sqlite3 adk.rules.db` to create the database (will require sqlite3 installed)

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
If you have a program that emits messages on the dbus then you can configure the rules-manager by modifying the examplerules.txt file to include your events.

To monitor events on dbus use: 

`dbus-monitor`

Use the following command to emit messages on the dbus. Use this in conjunction with the `dbus-monitor` to prove functionality. modify arg0, arg1, arg 2, arg3, string arguments according to the adk1.service specification

`dbus-send --session  --type=signal /com/qualcomm/qti/adk1 com.qualcomm.qti.adk1.service.QsapStatus string:"Audio" string:"volume" string:"mute:0, volume:1 (max:100)" string:""`

