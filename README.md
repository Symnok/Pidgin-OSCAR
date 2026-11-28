# Pidgin-OSCAR

[Русская версия](README.ru.md)

ICQ and AIM (OSCAR) plugin for Pidgin 2.x on Windows, made to work with
today's ICQ servers: **KICQ** (kicq.ru), **MandarinIM** and **Jimm.Online**.
Based on the OSCAR code from [pidgin/retro-prpl](https://github.com/pidgin/retro-prpl).

![Screenshot](Screenshots/Pidgin_OSCAR_ICQ_AIM_Plugin.png)

## Features

- Choose the server under *Network* on the account's Advanced tab:
  KICQ, MandarinIM, Jimm.Online or Custom.
- MD5 login by default, optional old XOR login, TLS on Jimm.Online.
- Offline messages on KICQ.
- **Account Names** (`accountnames.dll`): shows the account next to each
  contact's name and adds *Buddies > Sort Buddies > By account*.
  Works for every protocol.

## Install

This plugin was developed for Portable version of Pidgin.
If it does not work for standard version, install Portable Apps
https://portableapps.com/ and install Pidgin within Portable apps. Then copy
plugin files into corresponding folders inside Portable Pidgin folder.

1. Quit Pidgin.
2. Copy the contents of `build-win32/portable` into the Pidgin program folder
   (for Pidgin Portable: `PidginPortable\App\Pidgin`):
   - `plugins\libicq.dll`, `plugins\libaim.dll`, `plugins\accountnames.dll`
   - `pixmaps\pidgin\...` (protocol icons and emblems)
3. Start Pidgin, add an ICQ account and pick the *Network* on the Advanced tab.
4. For Account Names: *Tools > Plugins*, enable "Account Names".

## Build

`sh build-win32.sh` in Git Bash, with 32-bit mingw GCC 4.4
(default `D:/QtSDK/mingw/bin`). The result goes to `build-win32/portable`.

## License

GPL v2 or later, see [COPYING](COPYING).
