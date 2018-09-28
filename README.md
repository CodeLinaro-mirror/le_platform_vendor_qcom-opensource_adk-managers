ADK Modules
====================

Requirements
------------

* Git
* CMake
* A C++ compiler, e.g. GCC

How to build
------------

To build the entire project for the Linux host machine:

```
mkdir build
cd build
cmake ../
make
```

This will build each manager/engine in a subfolder under `build/<manager>/`.

To also build unit tests, a path to the
[googletest](https://github.com/google/googletest) source directory must be
provided in the cmake step, for example the third line above becomes:

```
cmake -D GTEST_DIR=/local/mnt/workspace/googletest ..
```

Adjust the path as necessary depending on where you cloned the googletest git
repository to. If pointed to a valid directory, cmake will then build GTest,
GMock and the unit tests all on the `make` step, and also run all of the tests
unless explicitly disabled with the `-D WITH_TESTS=OFF` option.

To build an individual component of the project you can make individual targets:

```
make button-manager
make rules-engine
... etc
```

Dependencies
------------

* adk-config
* adk-ipc
* dbus-cpp >= 5.0

### libdbus-cpp5

On Ubuntu 16.04+ you can install libdbus-cpp5 using apt as shown below:
```
sudo apt install libdbus-cpp5-dev
```

On Ubuntu 14.04 you should compile it from source:
```
sudo apt install libboost-all-dev lcov gcovr libprocess-cpp-dev libgtest-dev google-mock cmake3 bzr

cd ~/workspace
git clone https://github.com/google/googletest.git
cd googletest
mkdir build
cd build
cmake ..
make
sudo make install

cd ~/workspace
bzr branch lp:dbus-cpp
cd dbus-cpp
mkdir build
cd build
cmake ..
make
sudo make install
```

Testing
-------

Target tests
------------
Target test application (adk-test) is built and included in the target image
as part of "packagegroup-adk".
Please see "target-test/README.md" for more details.


Unit tests
------------

Unit tests are built automatically when `make` is invoked on the host platform,
if a suitable googletest source directory has been provided to cmake.

`make test` will use ctest to run all of the test executables.

Each test exectuable is also a make target of its own, and can be manipulated
in the usual ways. Each manager/engine should also define its own unit test
target that will run all of its tests - see the specific README for details.
