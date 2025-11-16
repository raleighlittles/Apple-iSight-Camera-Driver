#!/bin/sh

set -x
set -e

echo "Installing DC1394 library!"
sudo apt-get install -y libdc1394-dev

echo -e "Installing OpenCV"
sudo apt-get install -y libopencv-dev