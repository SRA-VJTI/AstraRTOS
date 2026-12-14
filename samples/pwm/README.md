## PWM Sample

This sample uses the PWM driver to run 2 DC motors keeping their duty cycle at 50 percent. They move in the forward direction for 1s and then reverse their direction and move for 1s.

We create config structs for both the motors and define the timer and the channel we use for pwm signals then assign the gpio which is internally mapped to that specific timer and channel.

Here we use TIM2 channel 1 for motor 1 which is mapped to PA5 and TIM3 channel 1 for motor 2 which is mapped to PA6.

It runs a `motor_task()` that runs the loop for the motor motion which has priority 2 and a task stack of 128.
