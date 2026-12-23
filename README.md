# BALA2 Fire Self-balancing Robot

BALA2 is a self-balancing robot with runs self-balancing loop out of the box. It uses an ESP32 as its brain and STM32 to interface with motors (builtin 2 motors  and 8 external servos). 

I've look for a setup guide for this robot and the internet came back empty. So, doing my part to add some knowledge to the void. This document will cover the setup, configuration of the board and more.

As I explore the robotics and phycisal world, I'll document my learnings related to the bot and the M5 Stack in general. 

## Out of the box

As you open the box, you'll be greeted with a chassis and a set of wheels. The chassis has a screen in built and a battery. The battery may arrive dead. You better charge it for an hour or two before you get started. Use the USB-C port for charging the bot. 

If you are impatient like me, you can explore the bot with tethered to the charger. 

To turn on the bot, click on the red button power button next to the USB-C port. Out of the box, the robot tries to self-balance and succeeds. The screen shows the tilt angle i.e the pitch. Apart from that, the buttons don't do much. The center button is used to recalibrate the IMU sensor. The documentation says: lay the bot flat on a surface and click Power + Center button to recalibrate. 

> When the bot is lying flat with its wheels off the table/floor, the motors are shut off and do not run.

## Setup

1. Download Arduino IDE
2. Add support for M5Stack
  * In Arduino IDE, open Setting -> **Additional boards manager URLs**
  * Add `https://m5stack.oss-cn-shenzhen.aliyuncs.com/resource/arduino/package_m5stack_index.json`
  * Open **Boards Manager**: Search for `M5Stack` and install
  * Choose Tools -> Board -> M5 Stack -> M5 Fire
3. Install `M5Unified` library using Library Manager. This library manages the screen, buttons, IMU etc. https://github.com/m5stack/m5unified
4. Plugin the board to your computer. You should see a new port detected. 

## Learning Path

It really has been a while since I've used Arduino or any hardware for that matter. So, here I'm going to do a series of basic execises before working on writing self-balancing PIDs or actors.

### 01: Hello!
Well! Time for a customer "Hello World!"! 
Typically in hardware world, it would have been lighting up an LED. But, since we have a pre-built hardware with a screen attached, why not just print a greeting!

This sketch is printing a message and a circle in the top right corner. Mimicing a recording device. A debug line is printed to monitor the uptime. 

Lessons learnt:
1. Ensure baud rate is set correctly in the sketch and Serial Monitor. Otherwise, it is just unintelligible symbols on screen.
2. The folder containing the sketch should have the same name.

> A __sketch__ is a program in Arduino world.

### 02: Interfaces and Sensors
In the second project, I've:
1. Read Gyroscope and Accelerometer off of the sensor
2. Change screen based on the button clicked
3. Display IMU data table with latest reading in one screen and timeseries plot in another

#### Setup for `Interfaces and Sensors`
I see use for some classes across multiple future sketches. So, I've setup a common library to reuse some code. Here are the instructions for Mac/Linux.

```
mkdir -p ~/Documents/Arduino/libraries
cd <project-dir>
ln -s ${PWD}/Bala2Common ~/Documents/Arduino/libraries/Bala2Common
ls -l ~/Documents/Arduino/libraries   # should show: Bala2Common -> <path-to-project>/Bala2Common

```



## References
* https://docs.m5stack.com/en/app/Bala2-Fire
* https://docs.m5stack.com/en/core/Fire
