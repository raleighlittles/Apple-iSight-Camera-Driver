![build-badge](https://github.com/raleighlittles/Apple-iSight-Camera-Driver/actions/workflows/main.yml/badge.svg)

# About

Simple camera driver for [Apple iSight](https://en.wikipedia.org/wiki/ISight) Firewire cameras.

# Output

Current output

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


 1748070205698193 | 2025-05-24 00:03:25: Successfully captured a frame!
.............
Frame ID: 0
Frame size: 640 x 480
Frame bytes: 460800
Frame padding bytes: 0
Frame total bytes: 460800
video mode: 66
color coding: 353
YUV byte order: 800
libdc1394 warning: juju: Failed to deallocate iso resources
Done.
```

# TODO

- [ ] Implement decoding of images
- [ ] Integration with UVC driver
- [ ] Valgrind