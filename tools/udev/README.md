# Littlebot USB Permission Configuration

## Overview

The Littlebot firmware development environment uses the Texas Instruments In-Circuit Debug Interface (ICDI) to program and debug the TM4C123 LaunchPad.

Linux USB device permissions must be configured to allow programming and debugging without administrative privileges.

This configuration is performed manually because it modifies the host operating system.

## Requirements

- Linux with udev support.
- Administrative privileges for initial configuration.
- Texas Instruments TM4C123 LaunchPad.
- An existing `users` group.

## Installation

Execute the following commands from the repository root.

### 1. Verify group membership

```bash
getent group users
id -nG
```

If necessary, add the current user to the group:

```bash
sudo usermod -aG users "$USER"
```

Log out and log back in to apply the updated group membership.

### 2. Install the udev rule

```bash
sudo install -m 0644 \
    tools/udev/99-littlebot-icdi.rules \
    /etc/udev/rules.d/99-littlebot-icdi.rules
```

### 3. Reload the udev configuration

```bash
sudo udevadm control --reload-rules
```

Disconnect and reconnect the LaunchPad.

## Verification

Verify the installed udev rule:

```bash
make check-udev
```

Verify hardware detection:

```bash
make check-hardware
```

Verify USB access by programming an existing firmware binary:

```bash
make flash-only
```

Firmware programming must be performed without `sudo`.

## Uninstallation

Remove the installed udev rule:

```bash
sudo rm -f /etc/udev/rules.d/99-littlebot-icdi.rules
```

Reload the udev configuration:

```bash
sudo udevadm control --reload-rules
```

Disconnect and reconnect the LaunchPad.

## Security Considerations

The udev rule grants USB read and write access to members of the `users` group for the specified ICDI USB device.

The Littlebot development environment does not automatically install system-wide configuration files, modify user group membership or request administrative privileges.