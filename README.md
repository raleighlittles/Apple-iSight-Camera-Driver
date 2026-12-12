
# About

Simple camera driver for [Apple iSight](https://en.wikipedia.org/wiki/ISight) Firewire cameras

Uses V4L2 to work as webcam in any application like Zoom, OBS, etc.

# Requirements

Requires some kind of PCIe Firewire (IEEE 1394) card

![example PCIE card](https://raleighlittles.github.io/blog/assets/images/firewire-pcie-card.jpg)

# Usage

Connect iSight camera to PC using PCIe card

Install dependencies and setup webcam using shell scripts

Use CMake to buid this application, then run it

In OBS, choose "Video Capture Device (V4L2)" then /dev/video10

Configure the video parameters if needed

![obs screenshot](./outputs/obs-isight-screenshot.png)

Voila! You can now use the iSight camera as a regular webcam.

# Camera details

```
------ Camera information ------
Vendor   | Vendor ID          :     Apple Computer, Inc.  (0x80007) 524295d
Model    | Model ID           :     iSight (0x0) 0d
GUID                          :     0xa2700040de6e7 2857630788609767d
Unit specific ID              :     0xa02d 41005d
IIDC version                  :     547
Unit directory                :     0x43c 1084d
Unit dependent directory      :     0x44c 1100d
Multi-shot capable            ?      No
On-Off switching supported    ?      No

~~~~~~ 1394 Link information ~~~~~
1394b support (Firewire 800)  ?      No
Supported video modes:
 - 65
 - 66
 - 67
```

![Sample screenshot](./outputs/output_bgr_8uc2.png)

# Roadmap

Standalone Firewire to UVC hardware?
