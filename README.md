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

### 03: Complementary Filter
Pitch the tilt angle with reference to the vertical axis. As Gyro measures the angular velocity, we can keep track of the changes and itegrate over time to estimate the current angle. However, Gyro has noise and we cannot just rely on it. In the short term, Gyro has the right estimate of current pitch. However, as time passes, the error accumulates and creates a staggering drift. 

Accelerometer on the other hand is noisy in the short term but oscilates around a stable base. Fusing the values together, also called Sensor Fusion, helps us get a good estimate of current pitch and stop Gyro drift or accelerometer noise impact us.

Kalman filter is a common approximation algorithm used in position estimate. But, for pitch detection, complementary filter seems to a good job as long as there isn't a constant acceleration for an extended period.

Complementary filter at it's heart is a system with a Low pass filter to negate the noise of Accelerometers and a High Pass Filter to negate the bias from Gyro. 

Block:
$$
\theta_{k} = \alpha\,(\theta_{k-1} + \omega\,dt) + (1-\alpha)\,\theta_{acc}

where \theta_{k} is the estimate pitch at step `k`, \omega is the angular speed, and \alpha is the blend weight.
$$

To experiment and understand the impact of `alpha`, I've added a built in web page to control `alpha` and view the pitch on a chart. Or, use button A, C to adjust `alpha` up or down. Use button `B` to recalibrate if the estimated pitch drifts off at `alpha` = 1.

The screen displays fused estimate on the left bottom, and estimated pitch with gyro alone and accelerometer alone on the right.

If you let the bot rest for 30s, you'll see a lot of drift in the gyro which can reach wild values. `0.98` seems to be a good starting point where I didn't observe much drift for over 10 mins. Didn't have the patience to monitor for longer. 

### 04: Motor Control
In this sketch, the goal is to control the motors and get the actuator code ready before we embark on PID control loop to attempt self-balance.

### 05: PID (Proportional-Integral-Derivative) controller
PID is a classic feedback controller for reaching a target. In each loop, it computes the `error` (target - current) and combines three terms:
* P - Proportional (Present): pushes in the proportion to the error. The bigger the error, bigger the push. By itself, P overshoots and oscillates around an offset.
* I - Integral (Past): adds up error over time. 
* D - Derivative: reacts to how fast the error is changing and opposes it like a damper. D controls and dampens the oscillations created by P.

```
output = kp·e  +  ki·∫e dt  +  kd·de/dt  
```

In this setup, unfortunately, I couldn't balance the bot. It is running off and falling flat. While I tried to control with a webpage it became difficult to come up with a good combination.

Update (12/25): I was testing on smooth hardwood floor on my table. But, the moment I place it on a carpet, the bot is stable and is able to recover from upto 6-8 degrees of pitch nudge. After a point, it may not stabilize, but tries to stabilies itself and has speed control on a carpet. Using the web page to see the error over time did help in identifying (or rather guessing) Kp and Kd. Ki seemed nearly useless.

Additionally, I tried adding a speed control PID loop. But, it seemed like I might have implemented it incorrectly. Will retry implementation

The next and the most logical step is to simulate in MuJoCo and find a good set of gains for the controller.


## References
* https://docs.m5stack.com/en/app/Bala2-Fire
* https://docs.m5stack.com/en/core/Fire
