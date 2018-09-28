Button Manager
=============================

Button manager is responsible for detecting physical key presses and
translating them into messages on the ADK IPC bus.

It is configured with a mapping of physical keys/combinations to virtual
button IDs, which are themselves mapped onto ADK IPC status signals.

The current implementation supports detecting press/release events of both
single keys and combinations of multiple keys, calculating the press duration,
and emitting the corresponding status signal by looking it up in a config
database for that combination/duration.

Three key press durations are currently supported: short, long, and very long.
The threshold duration for a long press or a very long press is configurable,
and anything less than the long press threshold is considered a short press.
Debounce etc is handled by the low level linux driver, as is the mapping of
keys to pyhsical GPIOs, via the devicetree (DTS) - button manager is designed
to listen for input events from the linux gpio-keys driver. It does this by
reading from an "event" device under /dev/input - this path is also
configurable in the config database.

Currently, as we haven't modified anything in the device tree yet, the only
available buttons on the apq8017 target are the "volume up" and "camera focus"
buttons on /dev/input/event2, which is what the default config database is
currently set up to use. However, conveniently, on my Ubuntu machine at least,
/dev/input/event2 happens to point to the keyboard. There are some standard PC
keyboard key combinations (CTRL, ALT, etc.) set up in the test configuration
database, so the application can be tested on-host without any change to the
configuration. Otherwise, simply set the "ui.button.input_device_path" config
key to the appropriate input event device.

How to build
------------

Build the parent project: [adk-modules](../README.md).

To build just the button-manager part of the adk-modules project, after
running cmake for adk-modules run the following from the root build directory:

```
make button-manager
```

To build and run the unit tests (if enabled and googletest is available):

```
make button-unit-tests
```

Usage
-----

To run the project on the Linux host machine, a config database is required in
the current working directory. Assuming you are in the root build directory to
start off with, a test database can be generated using sqlite3 like so:

```
cd button-manager
sqlite3 qsap.button.db < ../../button-manager/test/test.qsapschema.txt
```

Then the executable can be launched from the same directory:

```
./button-manager
```

Button manager will then listen for events on the configured input device
(`/dev/input/event2` by default), and print emitted IPC signals to stdout, as
well as all key presses it detects (useful for discovering the Linux key codes
of unmapped keys). If you have a keyboard physically connected to your Linux
machine (i.e. not via an ssh terminal) you can try pressing some keys e.g. CTRL,
ALT, etc... or cominations thereof.

ADK IPC Signals
----------------

Button manager always emits ADK IPC signals in the `Button` namespace. Three
different status signals are currently supported:

* `pressed` - For normal short key presses (less than the long_press_duration)
* `long_pressed` - For long key presses (greater than long_press_duration but less than very_long_press_duration)
* `very_long_pressed` - For very long key presses (greater than very_long_press_duration)

Button manager does not emit any command signals.

The status signals are emitted when the key or combination is first released.
For combinations this means when any key in the set is released, even if others
are still held down, and a new combination will not be detected until all keys
are then released.

The name (configurable) of the key or combination is communicated through the
payload (3rd) parameter of the status signal, as an entry in the map of type
string, with key "button". For example, a long press of a key called "CTRL"
would emit the following status signal:

| Parameter Index | Parameter Name | Type | Value |
|-----------------|----------------|------|-------|
| 0 | Emitter namespace | string | "Button" |
| 1 | Status name | string | "long_pressed" |
| 2 | Payload | dict/map | "button":"CTRL" |

Status: Button.long_pressed  
Payload: button="CTRL"

Configuration
-------------

Button Manager uses the ADK Config Library to manage its configuration. It
expects to find an ADK config database with the filename "adk.button.db" in
the current working directory, unless the file path is overridden during the
cmake stage of the build using the `CONFIG_BUTTON_DB` define, like so:

`cmake -D CONFIG_BUTTON_DB="/path/to/adk.button.db" ../`

In fact this is what the yocto bitbake recipe does when building for the target
platform, to relocate the database to `/data/adk.button.db`. This is the file
you need to modify (using the adkcfg CLI tool) in order to alter the behaviour
of Button Manager on the target. The file is initially pulled in from the
adk-data repository, but can also be generated using sqlite3, for example from
the test file [test/test.adkschema.txt](test/test.adkschema.txt), like so:

`sqlite3 adk.button.db < test.adkschema.txt`

Of course this file can be checked out and modified as an alternative to using
adkcfg, then run through sqlite3 as above and adb pushed to `/data/` on the
target (the Button Manager service will need to be restarted for the changes to
take effect, or alternatively power cycle the board). On the host platform, it
can simply be copied to the working directory of the executable you are running.

The following configuration keys are currently supported:

| Key | Description | Default/Example Value | Type |
|-----|-------------|-----------------------|------|
| ui.button.input_device_path | Path to event device on which to listen for input events | "/dev/input/event2" | string |
| ui.button.long_press_duration | Threshold duration (in ms) above which a key press will be considered a "long press" | 1000 | uint |
| ui.button.very_long_press_duration | Threshold duration (in ms) above which a key press will be considered a "very long press" | 3000 | uint |
| ui.button.combinations.count | Number of entries in the key combinations table | 11 | uint |
| ui.button.combinations.\<n\>... | The key combinations table itself, where \<n\> is in the range (0 ≤ n < ui.button.combinations.count), i.e. a zero-based index. |  | <n/a> |
| ui.button.combinations.\<n\>.key_count | Number of keys in this specific key combination (can be omitted, in which case is inferred from number of key_\<i\> entries). Maximum is 5. | 1 | uint |
| ui.button.combinations.\<n\>.key_\<i\> | Linux key ID of a key in the combination, \<i\> being in the range (0 ≤ i < ui.button.combinations.\<n\>.key_count) or if key_count is omitted then in the range (0 ≤ i < 5), i.e. a zero-based index. Entry is ignored if the key ID is 0. | 115 | uint16 |
| ui.button.combinations.\<n\>.logical_button | Logical ADK button ID to assign to this key combination | 0 | uint |
| ui.button.mappings.count | Number of entries in the IPC name mapping table | 9 | uint |
| ui.button.mappings.\<n\>... | The IPC name table itself (maps logical button IDs to their names used on the ADK IPC bus), where \<n\> is in the range (0 ≤ n < ui.button.mappings.count), i.e. a zero-based index. |  | <n/a> |
| ui.button.mappings.\<n\>.button_id | Logical button ID that this mapping is for | 0 | uint |
| ui.button.mappings.\<n\>.ipc_name | Name used for this button in the "button" key of the IPC status signal payload. Defaults to the button_id (converted to a string) if omitted. | "CTRL" | string |

Testing
-------

Unit tests are run automatically when `make` is invoked from the parent
adk-modules project, if building for the host platform. To run just the unit
tests for button-manager on their own, run the `button-unit-tests` make target:

```
make button-unit-tests
```

The ADK config test database will be generated automatically, if it doesn't
already exist or isn't up to date. The tests will re-run on each invocation.
They (and the database) can be manually rebuilt if required using clean, like
any other regular make target:

```
make clean button-unit-tests
```

Each test executable is also a make target of its own, and can be manipulated
in a similar way. To run an individual test executable, simply invoke it
directly from the build directory, so it can find the test config database
(which needs to be available in the current working directory). For example,
starting from the root adk-modules/build directory after everything has been
built, you could run:

```
cd button-manager/test
./button-config-unit-tests
```

Since the test database is generated in adk-modules/build/button-manager/test/
by default.
