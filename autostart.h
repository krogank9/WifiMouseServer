#ifndef AUTOSTART_H
#define AUTOSTART_H

// Start WifiMouseServer (minimized to the tray) when the user logs in.
// Per-user on every platform, so it never needs admin rights:
//   Windows: HKCU\Software\Microsoft\Windows\CurrentVersion\Run
//   Linux:   ~/.config/autostart/WifiMouseServer.desktop
//   macOS:   ~/Library/LaunchAgents/io.github.wifimouse.WifiMouseServer.plist
namespace AutoStart
{
    bool isEnabled();
    // Returns false if the startup entry couldn't be written/removed.
    bool setEnabled(bool enabled);
}

#endif // AUTOSTART_H
