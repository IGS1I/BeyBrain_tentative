# BeyBrain Smoke Demo

_note: This branch is dedicated to and for a simulation of the Beybrain device_

This is a custom PCB project utilizing an TI ADS1299 Analog-to-FrontEnd EEG Capable chip to read brainwaves (particulalry the P300 wave) and leverage machine learning with a model that classifies/determines the letter a user was trying to type and the word they are spelling out, to which a P300 speller is utilized.

## Simulation Setup

1) Create virtual environment and install requirements to use host_tools scripts

```
python -m venv .venv
python pip install requirements.txt
```

2) Build Firmware with ESP-IDF

You can either use buttons from IDE extension or this code for the CLI installation:

```
idf.py set-target esp32   # Replace with esp32s3, esp32c3, esp32c6, etc. if using those
idf.py build
idf.py -p PORT flash
```

The `flash` command can also build thr firmware for you.

`PORT` is COM* (e.g., COM3, COM9, etc.) for Windows and /dev/tty/ACM* (e.g., /dev/tty/ACM0, /dev/tty/ACM1, etc.) or /dev/tty/USB* (e.g., /dev/tty/USB0, /dev/tty/USB7, etc.) for Linux operating systems.

Linux ports vary, so it would not be suprising if your board has a different file associated with it, though Windows will be COM*.

## Run Simulation

1) Have Board plugged in and flashed

2) run ```python host_tools/p300_speller_gui.py```

3) Watch magic happen (potentially not)

4) Target word can be changed in the `p300_speller_gui.py` script
