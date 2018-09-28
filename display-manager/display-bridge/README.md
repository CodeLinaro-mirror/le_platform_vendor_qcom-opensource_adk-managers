Display Bridge
=============================

The display bridge is a module that connects the qsap IPC with the web based display front end.

Since the front end is written and run on a web browser, a module is required in order to translate the qsap IPC dbus messages to something that can be 
displayed and used by the webpage

The bridge subscribes to QsapStatus messages on the qsap IPC and will send the payload to the webpage in JSON format (since the webpage makes use of javascript)
The JSON contains 3 name/value pairs.
* The namespace of the QsapStatus message
* The name of the QsapStatus message
* The payload of the QsapStatus message

The payload contains a nested JSON object containing a name/value pairs for each key/value pair in the payload.

Example SSE message:
```
HTTP/1.1 200 OK
Access-Control-Allow-Origin: *
Content-Type: 
text/event-stream

event: dbus
data: { "namespace":""display", "name":"volume", "payload":"{"mute":"true", "volume":"5"}"}

```

The configuration of which qsap IPC messages to subscribe to is sent using the http query string 
This is done as part of the javascript call to set up the SSE event source
An example of the format is given below.
display-engine.cgi?namespace1=name1;namespace2=name2

The debug panel in the webpage can be used to add and delete which events to subscribe to when using the 

Example Display
=============================

The example web page implements a 320 x 240 pixel display. The display supports showing track information of song:
* Track Name
* Artist Name
* Album Name
* Album Artwork
* Track Length

The display also supports showing system and status information:
* Current Playback Time.
* Current volume and mute status.
* Wifi, Power, Bluetooth Status icons.

The webpage receives events from the connected SSE source as a JSON object. 
This JSON object contains the following generic information. 
* Namespace
* Name
* Payload

The Payload itself is a JSON object containing the key/value pairs from the IPC Event.

Media playback and track information
=============================

Track information
-----------------------------
The track information of the currently playing song can be set using the following IPC Event format:

* Namespace: "display"
* Name: "new-track"
* Payload:
    * "trackname" : Name of Track
    * "artistname" : Name of Artist
    * "albumname" : Name of Album
    * "tracklength" : Length in ms of the track
    * "albumarturi" : URI of Album Art

The playback position timer and play icon will start when a new-track information is received.

Playback control
-----------------------------
The current state of playback can be updated on the display using the following IPC Event format:
* Namespace: "display"
* Name: "playback"
* Payload:
    * "play" : "true" or "false"


Volume Control
-----------------------------
The current volumet state can be updated on the display using the following IPC Event format:
* Namespace: "display"
* Name: "volume"
* Payload:
    * "mute" : "true" or "false"
    * "volume" : 0 - 10 volume level



Notifications and System Status
=============================

The Display supports two methods for informing the user of system information.

Notifications
-----------------------------

The first method is notifications. These are messages that fade over the album artwork displaying Text. 
To send a notification to the display the following IPC Event format must be used:

* Namespace: "display"
* Name: "notification"
* Payload:
    * "domain" : domain of message
    * "message" : message to be displayed
    * "display_time" : Time in ms to display the message for
    * "priority" : priotity of message

To display multiple messages on the screen use different domains. only one message per domain will be shown.

If the incomming message has a higher or equal priority than the message currently being displayed within a given domain then the message being shown will be overwritten
Once the display_time of the current message has elapsed then the current message priority will be reset to 0. So any incomming message will be shown on a blank display.


Status
-----------------------------

The second method are using the status icons. These icons are static and permanent until an IPC message overwrites them.
There are currently three icon domains: 
* "wifi"
* "power"
* "bluetooth"


To update the icons on the diplay use the following IPC Event format:
* Namespace: "display"
* Name: "status"
* Payload:
    * "domain" : status icon domain
    * "message" : status message

To update the icon an .svg format icon must exist in one of the domain name folders in the status_icons folder with the same name as the message. 
I.E. To update the wifi symbol to a wifi disconnected icon the following IPC message would be send:
* Namespace: "display"
* Name: "status"
* Payload:
    * "domain" : "wifi"
    * "message" : "disconnected"

This will try to display the icon "status_icons/wifi/disconnected.svg"

Target Demo
=============================
The display-bridge can be run in two different configurations on target.

CGI Mode
-----------------------------
The easiest way to view the dispaly on the target is to connect to the device's access point which it creates during onboarding.
Once connected to the access point use a browser on your client device such as chrome or firefox to connect to the device address
This may be 192.168.225.1. Then go to the url:
```
192.168.225.1:7000/display-manager/index.html
```
When the web appliciation has loaded click the "subscibe to events" button. There should be a notification saying that the display-bridge has launched. 

Perform a long press on the CAMFOCUS button and the display should receive a notification command.

Standalone server mode
-----------------------------
Since there is no browser on the target this demo is crude.
Open the output from the display-manager server
```
journalctl -fu display-bridge.service
```

In another adb shell use curl to perform a http GET request to show that the dispaly manager loads the requested signal subscriptions properly and sends out a confirmation message.
use the following command to perform the curl GET request:
```
curl localhost:9010?display=status
```

The response should be:
```
event: info
data: Display Bridge connected
```

The log for the display-bridge.servce should be:
```
Started QSAP Display IPC Bridge.
Listener::LaunchQSAPConnection()
request_name_on_bus com.qualcomm.qti.adk1.displaybridge.client
Started QSAP Display IPC Bridge.
Connection request from: 127.0.0.1
RECEIVED:GET /?display=status HTTP/1.1
Host: localhost:9010
User-Agent: curl/7.54.0
Accept: */*
Creating Handler for dbus-match-args:display : status
```
Demo
=============================
A demo webpage has been made that interfaces with the Display Bridge to display simple song meta information recieved from the qsap IPC. 

The webpage can be found in qsap-data/display-manager

There are two methods for running the display-engine. It can either run as a CGI script on a webserver (lighttpd) or it can receive a TCP/IP connection. 
In both configurations the display-engine utilises Server-Sent Events (SSE) to transmit data from the bridge to the webpage. 


Requirements
-----------------------------
* Up to date qsap-ipc including the python qsapipc-send tool for the demo.

Running as CGI
-----------------------------
In order to run the demonstration as a CGI script follow the following steps:

* build the modules by going to the root modules folder.
```
cd modules
mkdir build
cd build
cmake ../
make 
```
* install lighttpd 
* put your dbus-session address in /tmp/dbus-session (Create the file if it doesn't exist)
* `git pull` the latest version of the qsap-data repo to get the display-manager folder
* modify the display-manager/lighttpd.conf file and make sure that the `server.document-root` variable points to the data/display-manager folder.
* make a symbolic link in the display-manager folder to the CGI program in the modules folder. `modules/build/display-manager/display-bridge/display-bridge.cgi`
* run the lighttpd webserver using the lighttpd.conf file - lighttpd -D -F lighttpd.conf
    * The webserver will be running on port 8000
* connect to the server through a browser i.e 127.0.0.1:8000
* make sure the "run as CGI" radio button is selected. 
* press the Subscribe to Events button. 
* Acknowledgement should now read "display bridge launched"
* run the display-demo.sh script. remember to have the dbus-session address envrionment variable set.
* The webpage should display album art and pause and play and change the volume and mute status.
* The IPC messages will be displayed in the Debug panel


Running as Standalone Server
-----------------------------

* build the modules by going to the root modules folder.
```
cd modules
mkdir build
cd build
cmake ../
make 
```
* create a symbolic link to display-bridge.cgi but with the name display-bridge.server
`ln -s display-bridge.cgi display-bridge.server`
    * This will configure the bridge to run as a server not as a CGI script.
* `git pull` the latest version of the qsap-data repo to get the display-manager folder
* Open the index.html page in a browser directly. i.e "file:///local/mnt/workspace/LE.UM.1.3/qsap/modules/display-manager/display-manager/index.html"
* Run the display-bridge through the display-bridge.server sybolic link.
* make sure the "run as standalone TCP/IP server" radio button is selected. 
* press the Subscribe to Events button. 
* Acknowledgement should now read "display bridge launched"
* run the display-demo.sh script. remember to have the dbus-session address envrionment variable set.
* The webpage should display album art and pause and play and change the volume and mute status.
* The IPC messages will be displayed in the Debug panel


