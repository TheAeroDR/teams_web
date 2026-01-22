# Microsoft Teams Web Qt6 Application

A lightweight desktop client for Microsoft Teams Web built with Qt6, providing a native application experience for desktop users.

[![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/E1E31SPM90)

## Features

- **Native Desktop Experience**: Built with Qt6 for a responsive, native desktop application
- **System Tray Support**: Runs in system tray with notification support (partially working)
- **Notifications**: Desktop notifications for incoming messages (partially working)
- **Camera & Microphone Support**: Full support for audio and video calls
- **D-Bus Integration**: System integration on Linux via D-Bus
- **Download Support**: Handle file downloads directly from Team (I think, untested)
- **Media Capture**: Audio and video capture permissions management

## Requirements

- **Qt6**: Core, Gui, Widgets, WebEngineWidgets, and DBus modules
- **CMake**: Version 3.16 or higher
- **C++17** compatible compiler
- **Linux** (primary platform with D-Bus support)

## Building

### Prerequisites

```bash
# Ubuntu/Debian
sudo apt-get install qt6-base-dev qt6-webengine-dev cmake build-essential

# Fedora
sudo dnf install qt6-qtbase-devel qt6-qtwebengine-devel cmake gcc-c++
```

### Build Steps

```bash
mkdir build
cd build
cmake ..
make
```

### Running

```bash
./msteams
```

## Project Structure

```
├── main.cpp              # Main application entry point
├── CMakeLists.txt        # CMake build configuration
├── resources.qrc         # Qt resource file for icons and assets
├── LICENSE              # Project license
└── README.md            # This file
```

## Configuration

The application automatically:
- Creates a custom Qt WebEngine profile
- Stores data in the standard Qt locations
- Manages notifications and permissions
- Handles system tray integration

## Features in Detail

### Permissions Management
The application automatically grants permissions for:
- Notifications
- Microphone access
- Camera access
- Desktop capture (for screen sharing)

### System Tray
- Minimize to tray on window close
- Quick access from system tray
- Notification support in tray

### Download Handling
Downloads are managed through the standard download request handling in Qt WebEngine.

## Troubleshooting

### No notifications appearing
- Check your desktop environment supports D-Bus notifications
- Ensure notification daemon is running

### Camera/Microphone not working
- Verify permissions are properly set in Teams Web settings
- Check system audio/video input devices

### Connection issues
- Ensure internet connection is stable
- Try restarting the application

## Contributing

Contributions are welcome! Feel free to submit issues and pull requests.

## License

See [LICENSE](LICENSE) file for details.

## Support

If you find this project helpful, consider supporting it:

[![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/E1E31SPM90)


