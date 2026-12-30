# Companion protocol

Wire contract between the pixel clock and the iOS companion app. Version 1.

The device is the Bluetooth peripheral. The companion is the central. One connection is active at a time. This document describes the bytes on that connection. The C++ codec in this directory encodes and decodes those bytes. It does not open the radio, store credentials, or decide when to reply.

## Transport

| Item | Value |
| --- | --- |
| Device name | `Pixel Clock` |
| GATT service UUID | `0833bf0e-f5b9-48aa-b1e5-f2302081b62f` |
| Inbound characteristic (companion writes a request) | `8477f4a4-5ec0-4ee8-9721-5c0f922cd089`, write with response, encryption required |
| Outbound characteristic (pixel clock notifies a reply) | `929fa0c1-08a7-4b77-bd04-a62a88652607`, notify, encryption required |
| Pieces | The next bytes of one message, in order. A piece has no header of its own. One write or one notification is one piece. A piece holds at most MTU − 3 bytes and may be the whole message. Before an MTU is agreed, the size is 23, so a piece holds at most 20 bytes. |

UUIDs are written in the text form `CBUUID` takes. On the air each UUID is those 16 bytes in reverse order.

The device advertises the service UUID and puts the name in the scan response. It accepts one connection at a time. On connect the device asks to pair with LE Secure Connections Just Works: iOS shows the system pairing dialog with no PIN. The link is encrypted, without a man-in-the-middle check. Both characteristics require that encryption.

The phone turns notifications on for the outbound characteristic before the first request. The phone writes the message to the inbound characteristic, write with response, as one or more pieces in order. The pixel clock notifies the reply the same way.

A write longer than 128 bytes is refused. The pixel clock does not append it. A partial message already waiting stays waiting.

A write that would make the stored bytes longer than 128, or that runs past the length the header declared, is refused. The pixel clock discards that stored message. The phone sends the whole message again.

The layout rules below describe a whole message, after the pieces are joined.

## Message layout

Multi-byte integers are little-endian. A message is a 7-byte header followed by the body. The largest message is 128 bytes (`kMaxMessageBytes`).

| Offset | Type | Field | Rule |
| --- | --- | --- | --- |
| 0 | `u8` | `version` | `1` in this revision |
| 1 | `u8` | `message_type` | see Messages |
| 2 | `u8` | `flags` | `0`. No flags are defined. Any other value is rejected |
| 3 | `u16` | `request_id` | chosen by the companion, echoed on the reply. `0` is reserved |
| 5 | `u16` | `body_length` | number of bytes that follow the header |
| 7 | bytes | `body` | exactly `body_length` bytes |

`body_length` must equal the number of bytes received after the header. A message shorter than 7 bytes, or longer than 128 bytes, is rejected.

## Request ids

The companion picks a non-zero `request_id` for each request. The device copies that id into the reply header. `0` is reserved: the device uses it only when it could not read the request id (the header itself was too short to parse).

A reply header always carries:

- `version` = the protocol version the device speaks (`1`)
- `flags` = `0`
- `request_id` = the request's id, or `0` when that id could not be read

## Messages

The high bit separates requests (`0x01`–`0x7F`) from responses (`0x80`–`0xFF`).

### GetDeviceInfo (`0x01`)

Request. The body is empty.

Reply: `DeviceInfo`.

### SetWifiCredentials (`0x02`)

Request. The body is:

| Offset in body | Type | Field | Rule |
| --- | --- | --- | --- |
| 0 | `u8` | `ssid_length` | `1`..`32` |
| 1 | bytes | `ssid` | `ssid_length` bytes. Raw bytes, not necessarily UTF-8 |
| 1 + `ssid_length` | `u8` | `passphrase_length` | `0`..`64` |
| 2 + `ssid_length` | bytes | `passphrase` | `passphrase_length` bytes |

The body length is exactly `2 + ssid_length + passphrase_length`. The largest body is 98 bytes, so the largest message is 7 + 98 = 105 bytes.

Reply: `Ack`.

`Ack` / `Ok` means the credentials were written to NVS. Joining the network waits for a later change.

The codec checks only those lengths. It does not check whether a passphrase is valid for WPA. A passphrase must be one of:

- empty, for an open network
- 8 to 63 printable ASCII characters
- 64 hexadecimal digits

A passphrase outside those rules is answered with `Rejected` / `InvalidField`. That check is made by the session handler, not by this codec.

### SetTime (`0x03`)

Request. The companion manages the time zone. It sends UTC date and time, a UTC offset, a DST offset, and the fields that say when DST applies. The clock does not look up an IANA name.

The body is always 20 bytes:

| Offset in body | Type | Field | Unit / rule |
| --- | --- | --- | --- |
| 0 | `u8` | `time_source` | `0` set manually, `1` sync over Bluetooth, `2` sync over Wi-Fi |
| 1 | `u16` | `year` | UTC year, `1970`..`65535` |
| 3 | `u8` | `month` | UTC month, `1`..`12` |
| 4 | `u8` | `day` | UTC day, `1`.. days in that month, including leap years |
| 5 | `u8` | `hour` | UTC hour, `0`..`23` |
| 6 | `u8` | `minute` | UTC minute, `0`..`59` |
| 7 | `u8` | `second` | UTC second, `0`..`59` |
| 8 | `i16` | `utc_offset_minutes` | minutes east of UTC, `-720`..`840` |
| 10 | `i16` | `dst_offset_minutes` | extra minutes while DST applies, `-120`..`120` |
| 12 | `u8` | `dst_start_month` | `1`..`12` when DST is used |
| 13 | `u8` | `dst_start_week` | `1`..`5` (`5` = last such weekday) |
| 14 | `u8` | `dst_start_weekday` | `0`..`6`, Sunday = `0` |
| 15 | `u8` | `dst_start_hour` | local standard hour, `0`..`23` |
| 16 | `u8` | `dst_end_month` | `1`..`12` when DST is used |
| 17 | `u8` | `dst_end_week` | `1`..`5` (`5` = last such weekday) |
| 18 | `u8` | `dst_end_weekday` | `0`..`6`, Sunday = `0` |
| 19 | `u8` | `dst_end_hour` | local DST hour, `0`..`23` |

Body length is exactly 20. Any other length is `MalformedBody`.

| `time_source` | Name | UTC date and time, offsets, DST fields |
| --- | --- | --- |
| `0x00` | `SetManually` | time to set |
| `0x01` | `SyncOverBluetooth` | time to set |
| `0x02` | `SyncOverWifi` | UTC date and time may be placeholders; offsets and DST fields are real |

The body always carries every field so every `SetTime` has one layout. For `SyncOverWifi`, Wi-Fi sync only retrieves the time in UTC and does not include the time zone. The UTC date and time may be placeholders. `utc_offset_minutes`, `dst_offset_minutes`, and the DST window fields are real. The codec still range-checks every field.

Hour is 24-hour UTC. The panel’s 12-hour or 24-hour face is a display choice.

Year is a `u16` with no 2099 cap. The minimum year is `1970`. A year before `1970`, including `0`, is `InvalidField`. Month and day are a real calendar date, including leap years. `2024-02-29` is valid. `2025-02-29` and `2026-04-31` are `InvalidField`.

`utc_offset_minutes` is ISO-style: east of UTC is positive. Toronto standard time is `-300`. POSIX TZ uses the opposite sign.

Local standard time = UTC + `utc_offset_minutes`. Local DST time = UTC + `utc_offset_minutes` + `dst_offset_minutes`.

When DST is not used:

```text
dst_offset_minutes = 0
dst_start_month, week, weekday, hour = 0
dst_end_month, week, weekday, hour = 0
```

| Case | Result |
| --- | --- |
| `dst_offset_minutes` is `0` and every DST window field is `0` | DST unused, accepted |
| `dst_offset_minutes` is `0` and any DST window field is not `0` | `InvalidField` |
| `dst_offset_minutes` is not `0` and a window field is out of range | `InvalidField` |
| `dst_offset_minutes` is not `0` and start equals end | `InvalidField` |

When DST is used, start and end are the yearly rule: month, week of that weekday, weekday, and hour. Week `5` means the last such weekday in the month.

Reply: `Ack`.

`Ack` / `Ok` means Bluetooth accepted the decoded request. It does not mean the panel is showing the time.

### DisplayPairCode (`0x04`)

Request. Four digits. The rest of the firmware later shows them as `PAIR` plus those digits.

| Offset in body | Type | Field | Rule |
| --- | --- | --- | --- |
| 0 | `u8` | `digit_0` | ASCII `'0'`..`'9'` (`0x30`..`0x39`) |
| 1 | `u8` | `digit_1` | ASCII `'0'`..`'9'` |
| 2 | `u8` | `digit_2` | ASCII `'0'`..`'9'` |
| 3 | `u8` | `digit_3` | ASCII `'0'`..`'9'` |

Body length is exactly 4. Leading zeros are kept: `0042` is four bytes `30 30 34 32`.

ASCII digits match the text the panel will show. A packed integer would drop leading zeros.

Reply: `Ack`.

`Ack` / `Ok` means Bluetooth accepted the decoded request. It does not mean the panel is showing `PAIR####`.

### HidePairCode (`0x05`)

Request. Stop showing the pair code. The body is empty. A non-empty body is `MalformedBody`.

Reply: `Ack`.

`Ack` / `Ok` means Bluetooth accepted the decoded request. It does not mean the panel has hidden a pair code.

### Ack (`0x80`)

Response. The body is one byte:

| Offset in body | Type | Field |
| --- | --- | --- |
| 0 | `u8` | `status` |

`status` uses the status table below. `Ok` (`0x00`) means the request was applied. `StorageFailed` (`0x20`) is a handler outcome, not a layout error.

### DeviceInfo (`0x81`)

Response to `GetDeviceInfo`. The body is:

| Offset in body | Type | Field | Rule |
| --- | --- | --- | --- |
| 0 | `u8` | `protocol_version` | version the device speaks (`1`) |
| 1 | `u8` | `firmware_version_length` | `0`..`32` |
| 2 | bytes | `firmware_version` | `firmware_version_length` UTF-8 bytes |

The 32-byte cap matches `esp_app_desc_t::version`. The body length is exactly `2 + firmware_version_length`.

### Rejected (`0xFF`)

Response when the device rejects a request before the handler runs, and when a handler rejects a field. The body is:

| Offset in body | Type | Field |
| --- | --- | --- |
| 0 | `u8` | `code` |

`code` uses the status table. The reply header echoes `request_id`. When the header could not be read, `request_id` is `0`.

## Status codes

One table covers decoder results, `Ack.status`, and `Rejected.code`.

| Code | Name | Meaning |
| --- | --- | --- |
| `0x00` | `Ok` | Success. On `Ack`, the request was applied |
| `0x01` | `MessageTooShort` | Fewer than 7 header bytes |
| `0x02` | `MessageTooLong` | More than 128 bytes |
| `0x03` | `UnsupportedVersion` | `version` is not `1` |
| `0x04` | `UnsupportedFlags` | `flags` is not `0` |
| `0x05` | `BodyLengthMismatch` | `body_length` is not the number of bytes that follow the header |
| `0x06` | `UnknownMessageType` | `message_type` is not one of the types in this document |
| `0x07` | `MalformedBody` | The body size or structure does not match its message type |
| `0x08` | `InvalidField` | A field is outside its range, or a passphrase fails the WPA rule above |
| `0x20` | `StorageFailed` | The handler could not persist the request. Carried on `Ack` |

Layout and validation failures use `Rejected`. A request that was understood uses `Ack`. For `SetWifiCredentials`, that includes `StorageFailed`. For `SetTime`, `DisplayPairCode`, and `HidePairCode`, `Ack` / `Ok` means Bluetooth accepted the decoded request.

## Version handling

The device speaks protocol version `1` and writes that value in every header it sends. `DeviceInfo.protocol_version` is the same number.

If a request's `version` is not `1`, the device replies with `Rejected` / `UnsupportedVersion`. That reply's header `version` is the version the device speaks (`1`), not the version from the request. The companion uses that byte to see which protocol the device implements.

`flags` must be `0`. A non-zero flags byte is `Rejected` / `UnsupportedFlags`. No flag bits are assigned in version 1.

## Examples

Bytes are hexadecimal. Multi-byte fields are little-endian.

### GetDeviceInfo, `request_id` `0x0001`

```text
01 01 00 01 00 00 00
```

| Bytes | Field |
| --- | --- |
| `01` | version 1 |
| `01` | GetDeviceInfo |
| `00` | flags |
| `01 00` | request_id `0x0001` |
| `00 00` | body_length 0 |

### SetWifiCredentials, `request_id` `0x1234`, SSID `home`, passphrase `password`

```text
01 02 00 34 12 0E 00 04 68 6F 6D 65 08 70 61 73 73 77 6F 72 64
```

| Bytes | Field |
| --- | --- |
| `01` | version 1 |
| `02` | SetWifiCredentials |
| `00` | flags |
| `34 12` | request_id `0x1234` |
| `0E 00` | body_length 14 |
| `04` | ssid_length 4 |
| `68 6F 6D 65` | ssid `home` |
| `08` | passphrase_length 8 |
| `70 61 73 73 77 6F 72 64` | passphrase `password` |

### SetTime set manually, `request_id` `0x1234`, UTC 2026-12-30 18:45:07, Toronto rules

Local standard time is UTC−5. DST adds 60 minutes. DST starts the second Sunday in March at 02:00 standard time and ends the first Sunday in November at 02:00 DST.

```text
01 03 00 34 12 14 00 00 EA 07 0C 1E 12 2D 07 D4 FE 3C 00 03 02 00 02 0B 01 00 02
```

| Bytes | Field |
| --- | --- |
| `01` | version 1 |
| `03` | SetTime |
| `00` | flags |
| `34 12` | request_id `0x1234` |
| `14 00` | body_length 20 |
| `00` | SetManually |
| `EA 07` | year 2026 |
| `0C` | month 12 |
| `1E` | day 30 |
| `12` | hour 18 UTC |
| `2D` | minute 45 |
| `07` | second 7 |
| `D4 FE` | utc_offset_minutes −300 |
| `3C 00` | dst_offset_minutes 60 |
| `03 02 00 02` | DST start: March, week 2, Sunday, hour 2 |
| `0B 01 00 02` | DST end: November, week 1, Sunday, hour 2 |

### SetTime sync over Bluetooth, same UTC time and rules

```text
01 03 00 34 12 14 00 01 EA 07 0C 1E 12 2D 07 D4 FE 3C 00 03 02 00 02 0B 01 00 02
```

`time_source` is `01`. UTC date, time, offsets, and DST fields stay the same.

### SetTime sync over Wi-Fi, `request_id` `0x1234`, Toronto rules

UTC date and time are placeholders. Offset and DST fields are the same Toronto rules as the set-manually example.

```text
01 03 00 34 12 14 00 02 EA 07 0C 1E 00 00 00 D4 FE 3C 00 03 02 00 02 0B 01 00 02
```

| Bytes | Field |
| --- | --- |
| `14 00` | body_length 20 |
| `02` | SyncOverWifi |
| `EA 07 0C 1E` | UTC 2026-12-30 placeholder |
| `00 00 00` | 00:00:00 UTC placeholder |
| `D4 FE` | utc_offset_minutes −300 |
| `3C 00` | dst_offset_minutes 60 |
| `03 02 00 02` | DST start: March, week 2, Sunday, hour 2 |
| `0B 01 00 02` | DST end: November, week 1, Sunday, hour 2 |

The codec accepts any in-range placeholder UTC date and time on this source. Offsets and DST fields must still pass the same range checks as the other sources.

### DisplayPairCode, pair code `0427`, `request_id` `0x1234`

```text
01 04 00 34 12 04 00 30 34 32 37
```

| Bytes | Field |
| --- | --- |
| `01` | version 1 |
| `04` | DisplayPairCode |
| `00` | flags |
| `34 12` | request_id `0x1234` |
| `04 00` | body_length 4 |
| `30 34 32 37` | digits `0427` |

### HidePairCode, `request_id` `0x1234`

```text
01 05 00 34 12 00 00
```

| Bytes | Field |
| --- | --- |
| `01` | version 1 |
| `05` | HidePairCode |
| `00` | flags |
| `34 12` | request_id `0x1234` |
| `00 00` | body_length 0 |

### Ack `Ok`, `request_id` `0x1234`

```text
01 80 00 34 12 01 00 00
```

| Bytes | Field |
| --- | --- |
| `01` | version 1 |
| `80` | Ack |
| `00` | flags |
| `34 12` | request_id `0x1234` |
| `01 00` | body_length 1 |
| `00` | status `Ok` |

### DeviceInfo, `request_id` `0x0001`, firmware version `1.0.0`

```text
01 81 00 01 00 07 00 01 05 31 2E 30 2E 30
```

| Bytes | Field |
| --- | --- |
| `01` | version 1 |
| `81` | DeviceInfo |
| `00` | flags |
| `01 00` | request_id `0x0001` |
| `07 00` | body_length 7 |
| `01` | protocol_version 1 |
| `05` | firmware_version_length 5 |
| `31 2E 30 2E 30` | firmware_version `1.0.0` |

### Rejected `InvalidField`, `request_id` `0`

```text
01 FF 00 00 00 01 00 08
```

| Bytes | Field |
| --- | --- |
| `01` | version 1 (the version the device speaks) |
| `FF` | Rejected |
| `00` | flags |
| `00 00` | request_id `0` (the request id was not available) |
| `01 00` | body_length 1 |
| `08` | code `InvalidField` |
