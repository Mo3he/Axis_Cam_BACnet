# Changelog

## Unreleased

- A setting changed at the moment when the app looked through its settings, which it
  did every 30 seconds, could take 20 seconds or more to save, and the app stood still
  that long. The app no longer looks on a timer: the camera tells it about each change.

## 0.1.6 - 2026-12-28

- Changes to the app; still upstream 1.8.0.
- An object for an AXIS Object Analytics occupancy scenario with a negative ID got
  no value at the start, only at the next change of the count. Cameras used with
  AXIS Camera Station can have scenarios with such IDs.
- The log now says why there is no count at the start: Object Analytics did not
  answer (with the HTTP status), or has no count for that scenario.

## 0.1.5 - 2026-12-22

- Changes to the app; still upstream 1.8.0.
- **Security:** another website could change the app's settings through the
  browser of somebody who was logged in to the camera. Changes now need the
  header `X-BACnet-Action`, which other websites can't send. Scripts that change
  settings through `api/` must send it too, with any value.
  The camera's own API can still be misused this way, which Axis
  [can't change](https://www.axis.com/files/faq/Advisory_Cross-Site_Request_Forgery.pdf):
  don't open other websites while logged in as an administrator.
- New **BBMD address** setting (with port and registration lifetime), for a BMS
  on another subnet: the camera registers with that BBMD as a foreign device,
  so the BMS can find it with Who-Is. Empty by default, which works as before.
- A setting changed through the camera's own API (`param.cgi`) in the moment the
  app starts is now used about 5 seconds later. Before, the app could miss it
  and work with the old value until its next restart.
- New look for the app's page, like Event Engine and the camera's own pages: a
  menu on the left, light and dark, and a layout for phones. It opens on Status,
  with the objects and their live values, or on Settings while the device is not
  enabled. All settings and functions are the same.
- The page tells when there is a newer version, with a link to it, and has a
  *Check for updates* button. The browser asks GitHub at most once a day.
- The menu can be reduced to its icons, with the button at the left of the header.
- Asked to stop while it was still starting, as right after an update, the app
  could miss that and stop only after up to 90 seconds. It now stops at once.
- Stopping or updating the app took 15 to 90 seconds on some cameras, until
  AXIS OS ended it. It now stops at once.
- After an update, the browser fetches the page's new style and script files by itself.
  Before, it could go on using the old ones, and the page looked wrong until a forced refresh.

## 0.1.4 - 2026-12-12

- Update to upstream 1.8.0.
- Update the bundled cJSON to 1.7.19 (hardening fixes from upstream).

## 0.1.3 - 2026-11-29

- Answers BACnet/IP on cameras with a link-local address: when the network
  interface listed its zeroconf address (169.254.x.x) first, as on an AXIS
  P7304, the BACnet device was bound to that address and no BACnet client on
  the LAN could reach it. It now uses the interface's routable address.
- Starts on AXIS OS 11.11 again: the app used an event API that only exists
  from AXIS OS 12 and stopped at start with "undefined symbol". On OS 11 it now
  falls back to the older API.
- Release 0.1.3.
- Settings can no longer hold a line break, whoever set it (settings page,
  API or `param.cgi`): the app removes it within 30 s. AXIS OS cannot read a
  line break back from a setting, so the next install or upgrade failed,
  AXIS OS removed the app, and installing it again could fail the same way.

## 0.1.2 - 2026-11-25

- Release 0.1.2.
- Fix: 0.1.1 could fail to start on AXIS OS releases with GLib older than
  2.76, because it used `g_string_free_and_steal`.
- Saving the objects or device settings took about 2 seconds per object,
  because event subscriptions were removed synchronously on the main loop. They
  are now removed asynchronously and a save takes well under a second.

## 0.1.1 - 2026-11-24

- Release 0.1.1.

## 0.1.0

- First beta: read-only BACnet/IP device (protocol revision 28) with Analog,
  Binary and Multi-state Value objects bound to camera events, COV
  subscriptions, and a settings page with an event picker. See docs/PICS.md.
