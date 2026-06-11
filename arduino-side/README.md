to upload this with `arduino-cli`, use these commands:
```bash
arduino-cli lib install Servo
arduino-cli compile -b arduino:avr:uno .
arduino-cli upload -p /dev/ttyACM0 -b arduino:avr:uno .
```

(note: `/dev/ttyACM0` is a placeholder, replace that with the real board location! you can get that location by plugging in your arduino and running `arduino-cli board list`.)
