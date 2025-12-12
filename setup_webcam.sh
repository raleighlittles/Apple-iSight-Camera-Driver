#!/bin/bash

set -x

sudo apt -y install v4l2loopback-dkms

# Load the v4l2loopback kernel module with specific parameters for a virtual DC1394 device
sudo modprobe v4l2loopback video_nr=10 card_label="apple-isight-dc1394" exclusive_caps=1