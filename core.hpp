#pragma once

#include <string>
#include <vector>

struct UsbDevice {
    int id;
    std::string fullInfo;
    std::string path;
};

std::vector<UsbDevice> getUsbDevices();
std::string getImageFile();
void flash(std::string devicePath, std::string imagePath);
void initialize();