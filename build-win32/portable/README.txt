retro-prpl ICQ/AIM for modern ICQ servers - 2026-11-28-kicq2
=====================================================

For Pidgin 2.14 on Windows (32-bit). No installer: copy the "plugins" and
"pixmaps" folders into the Pidgin folder (usually C:\Program Files (x86)\Pidgin)
and merge them. Close Pidgin first. Pidgin 2.14 ships no libicq.dll/libaim.dll,
so nothing of Pidgin's own is replaced.

Files:
  plugins\libicq.dll, plugins\libaim.dll
  plugins\accountnames.dll  (optional, see "Account Names" below)
  pixmaps\pidgin\protocols\16|22|48\icq.png, aim.png
  pixmaps\pidgin\emblems\16\oscar-*.png (6 files)

Add an account: Accounts > Manage > Add, Protocol "ICQ", Username = your UIN.
On the Advanced tab pick the Network:
  KICQ (kicq.ru)            - default
  MandarinIM (mandarin.im)
  Jimm.Online               - uses TLS on port 5193 when Connection security is
                              "Use encryption if available" (the default)
  Custom server             - uses the Server and Port fields
Authentication method: "MD5-based" (default) works on all three; "Old ICQ (XOR)"
is there for old servers that do not know MD5.

Only bytes 0x01-0x7F survive kicq.ru's offline store: messages to an OFFLINE
KICQ contact that contain Cyrillic arrive empty (a server limit). Messages to
online contacts are fine in any language.

Account Names (accountnames.dll) - works with every account, not only ICQ:
  Enable it in Tools > Plugins > "Account Names". It then
  - shows the account after each contact's name, e.g. "MegafonUL  . Mandarin-25751"
    (the account's Local alias if you set one in Accounts > Modify, else
    network-login: KICQ-2053071, Mandarin-25751, XMPP-you@jabber.ru);
  - adds Buddies > Sort Buddies > "By account": inside every group the
    contacts of each account stay together, in the order of the Accounts
    window (drag accounts there to reorder).
  Its Configure button can switch the label off or show it only when more
  than one account is enabled. Nothing is changed on the servers.

To remove: delete the files listed above.
