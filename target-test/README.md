ADK Test
==============
On-target test application for ADK managers.

Requirements
------------

* Git
* CMake
* GTest
* A C++ compiler, e.g., GCC,

Requirements
------------
Modify the peer device details in "src/connectivity-manager-wifi-control.cc" 
and "src/connectivity-manager-bt-control.cc" before building the application. 

Add (IMAGE_INSTALL) "adk-test" to the package to install the required
libraries (e.g. gtest) automatically.


How to build
-----------
rebake qsap-test
adb push tmp-glibc/work/aarch64-oe-linux/adk-test/git-r0/image/usr/bin/adk-test /usr/bin
```


```
How to run
-----------

```
#adb shell on target
export $(cat /tmp/dbus-session)
adk-test
