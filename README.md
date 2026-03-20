# Description

## Code description

This is a simple program that listens to the gamepad events and trigger Steam launch.

Code in steam-controller-listener.c is listening for specific event  
(in this case, the gamepad button) and trigger Steam launch on 10th workspace of my hyprland.
_For easy use i put executable in /usr/local/bin_

Linux is listening for the gamepad connections and launches C code when gamepad is connected.

## Linux setup

### Step 1

For this to work, you need to setup udev rule in `/etc/udev/rules.d`

You can find the identification params of your deivce by running:

```
udevadm info --attribute-walk --path=$(udevadm info --query=path --name=/dev/input/event19)
```

event19 in this case is the device number of the gamepad that you can find as a button code by running:

```
evtest
```

My rule for example is:

```
ACTION=="add", SUBSYSTEM=="input", ATTRS{name}=="Wireless Controller", ATTRS{id/vendor}=="054c", ATTRS{id/product}=="05c4", SYMLINK+="andor-controller"
```

It listens to my specific gamepad and create a symlink to it for static path to the device.
When you applied this rule, you need to reload udev rules:

```
udevadm control --reload
```

### Step 2

You need to create and run this services from user that runs current media session.
Path for user services is `/home/[username]/.config/systemd/user`

There is two services so that can work:

#### Service 1 **steam-controller-listener.path**

This service is listening for path to device (simlink that was created) and starts the second service.

```
[Unit]
Description=Watch for Andor Controller

[Path]
PathExists=/dev/andor-controller
Unit=steam-controller-listener.service

[Install]
WantedBy=default.target
```

#### Service 2 **steam-controller-listener.service**

This service is starting the actual program that listens to the gamepad events.

```
[Unit]
Description=Steam Controller Listener

[Path]
PathExists=/dev/andor-controller

[Service]
Type=simple
ExecStart=/usr/local/bin/steam-controller-listener

[Install]
WantedBy=default.target
```
