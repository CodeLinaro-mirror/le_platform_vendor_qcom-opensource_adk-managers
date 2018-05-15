ADK Test
==============

Requirements
------------

* Git
* CMake
* GTest
* A C++ compiler, e.g., GCC,

Requirements
------------
Modify the Wi-Fi home AP details in "src/connectivity-manager-wifi-control.cc" 
and rebuild the application if testing against a different AP.


How to build
-----------
rebake lib32-qsap-test
```


```
How to build
-----------

```
#adb shell on target
export $(cat /tmp/dbus-session)
adk-test
