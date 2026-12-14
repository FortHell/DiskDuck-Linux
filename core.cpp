#include <cstdlib>
#include <vector>
#include <string>
#include <fstream>
#include <iostream>
#include <filesystem>
#include <thread>
#include <chrono>

#include "core.hpp"

std::vector<UsbDevice> getUsbDevices() {
    std::vector<UsbDevice> tempV;
    UsbDevice tempD;
    int nextId = 1;

    std::system("lsblk -d -o NAME,SIZE,MODEL,TRAN | grep usb > /tmp/diskduck_usbdevices.txt");
    std::ifstream file("/tmp/diskduck_usbdevices.txt");

    std::string line;

    while (std::getline(file, line)) {
        tempD.id = nextId;
        ++nextId;
        tempD.fullInfo = line;
        tempD.path = "/dev/" + line.substr(0, line.find(" "));
        
        tempV.push_back(tempD);
    }

    file.close();
    std::remove("/tmp/diskduck_usbdevices.txt");

    return tempV;
}

std::string getImageFile() {
    std::string temp;
    bool okay = false;

    while (!okay) {
        std::cout << "Image file path: ";

        std::getline(std::cin, temp);

        while (!temp.empty() && temp.back() == ' ') {
            temp.pop_back();
        }

        if (temp.empty()) {
            std::cout << "Please define an image file.\n";
            okay = false;
            continue;
        }
        else if (temp.find("\"") != 0 && temp.find("\'") != 0) {
            temp = "\"" + temp + "\"";
            okay = true;
        }
        
        if (temp.find("\"") == 0 || temp.find("\'") == 0) {
            okay = true;
        }

        if ((temp.front() == '"' && temp.back() == '"') ||
            (temp.front() == '\'' && temp.back() == '\'')) {
            temp = temp.substr(1, temp.size() - 2);
        }

        if (!std::filesystem::exists(temp)) {
            std::cout << "Couldn't find your image file. Please double-check the path. (Also, do not use ~)\n";
            okay = false;
            continue;
        }
    }

    return "\"" + temp + "\"";
}

void unmount(std::string devicePath) {
    std::system(("sudo umount " + devicePath + "* 2>/dev/null").c_str());

    if (std::system(("grep -q '^" + devicePath + "' /proc/mounts").c_str()) == 0) {
        std::cout << "Your drive is busy and cannot be unmounted. Please close any programs which are using that USB drive.\nDiskDuck has been closed.\n";
        std::exit(1);
    }
}

void flash(std::string devicePath, std::string imagePath) {
    std::string response;
    int exitCode = -1;

    std::cout << "Are you sure you want to flash this USB device? All data on the USB drive will be lost permanently.\nAre you sure? (y/N): ";
    std::getline(std::cin, response);

    if (response == "y" || response == "Y") {
        unmount(devicePath);
        exitCode = std::system(("sudo dd if=" + imagePath + " of=" + devicePath + " bs=4M status=progress oflag=sync").c_str());

        if (exitCode == 0) {
        std::cout << "Flashing finished. You can now restart your PC.\nDiskDuck has been closed.\n";
        }
        else {
            std::cout << "There was an error flashing your device.\nDiskDuck has been closed.\n";
        }
    }
    else {
        std::cout << "Aborting...\nDiskDuck has been closed.\n";
    }
}

void initialize() {
    int deviceId;
    std::string devicePath;
    std::string imageFile;
    std::vector<UsbDevice> devices;
    bool okay = false;

    std::cout << "Quack! Welcome to DiskDuck!\nTo get started, please select your USB device!\n";

    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    
    devices = getUsbDevices();

    if (devices.empty()) {
        std::cout << "No USB devices found. Quack!\nDiskDuck has been closed.\n";
        return;
    }
    else {
        for (auto& device : devices) {
            std::cout << "[" << device.id << "] | " << device.fullInfo << "\n";
        }
    }

    while (!okay) {
        std::cout << "Number of device: ";

        try {
            std::string tempString;
            std::getline(std::cin, tempString);
            deviceId = std::stoi(tempString) - 1;
            devicePath = devices.at(deviceId).path;
            okay = true;
        }
        catch (...) {
            std::cout << "Invalid number. Please try again.\n";
            okay = false;
        }
    }

    imageFile = getImageFile();

    flash(devicePath, imageFile);
}