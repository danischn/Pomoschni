# Pomoschni
This is a simple pomodoro timer CLI. It was designed to be used with waybar.
It is designed as a client-server architecture. 
To run the server run do:  
`pomoschni`. 
The basic commands to interact with the server are  
`pomomschni status` 

This returns a 

## Installation 
Clone the repository and run:
` Make install `

## Integration with Waybar
Add the module and include this somewhere in the config.
```
    "custom/pomoschni": {
        "format": " {text} ",
        "interval": 1,
        "return-type" : "json",
        "exec": "pomoschni status", // This will also start the server automatically
        "on-click" : "pomoschni toggle",
        "on-click-right" : "pomoschni reset"
    }
```
