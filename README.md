# button gpio (flipper zero app)

a small flipper zero app that turns the ok button into a gpio output you can wire into other projects. hold ok to drive pin 2 (pa7) high, release to drop it low. built in reference pages walk you through wiring it up to an arduino and a servo, so you don't need to dig through old chat logs to remember how everything connects.

## what it does

* holding ok sets pa7 (header pin 2) high
* releasing ok sets pa7 low
* back exits and resets the pin to a safe state
* left and right cycle through reference pages, with dots at the bottom showing how many pages there are and which one you're on

## pages

1. live status, shows whether pa7 is currently high or low
2. flipper to arduino wiring (pin 2 to arduino digital pin 2, pin 8 to arduino gnd)
3. arduino to servo wiring (arduino pin 9, 5v, and gnd to servo signal, power, and ground)
4. servo wire color reference (brown, red, yellow) plus a recommended servo (sg90)

## why pa7 and not pc3

pc3 (header pin 7) is tied into the flipper's own ok button circuitry. driving it as an output while also pressing ok can lock up the firmware entirely. pa7 has no such conflict, which is why this app uses it instead.

## building and installing

requires ufbt.

```
pip install ufbt
```

from inside this folder (the one containing application.fam), run:

```
ufbt
```

then, with the flipper plugged in over usb:

```
ufbt launch
```

## wiring summary

```
flipper pin 2 (pa7) to arduino digital pin 2
flipper pin 8 (gnd) to arduino gnd
```

the arduino pin should be configured as input_pullup. when the flipper drives pa7 high (ok held), the arduino reads that pin as low.

```cpp
const int btnPin = 2;

void setup() {
  pinMode(btnPin, INPUT_PULLUP);
}

void loop() {
  if (digitalRead(btnPin) == LOW) {
    // ok button is currently held on the flipper
  }
}
```

for the servo side, see page 3 in the app, or wire arduino pin 9 to the servo signal wire, 5v to power, and gnd to ground.

## license

gpl-3.0-or-later
