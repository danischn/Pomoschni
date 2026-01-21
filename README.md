# Pomoschni
This is a simple pomodoro timer CLI. It was designed to be used with waybar.
It is designed as a client-server architecture.

To start the server:  
`pomoschni`. 

The basic commands to interact with the server are:  
`pomomschni status`  
`pomoschni toggle`  
`pomoschni reset`

The status command will output the state in JSON.  
` {"text": "00:20", "tooltip": "WORK", "seconds": 20} `

The toggle command will pause the time, and the reset command will reset the
state. The initial state of the server is also paused. So you have to run the
toggle command to start the time each time the break is up.


## Configuration

The configuration is done directly in the C file. You need to specify where the
breakscreen.qml file is by configuring the path. The work and break length is
currently configured through changing the macros below.

` c
#define QUICKSHELL_FILE "/home/schnei/Projects/pomoschni/breakscreen.qml"
#define WORK_LEN 45 * 60
#define BREAK_LEN 15 * 60
`

## Installation and build
Clone the repository and run:
` make install `

You should have quickshell installed for the break screen to work.


## Integration with Waybar
Add the module and include this somewhere in the config.
```
    "custom/pomoschni": {
        "format": " {text} ",
        "interval": 1,
        "return-type" : "json",
        "exec": "pomoschni status", // This will also start the server
        "on-click" : "pomoschni toggle",
        "on-click-right" : "pomoschni reset"
    }
````
