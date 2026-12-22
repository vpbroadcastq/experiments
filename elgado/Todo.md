# ToDo
## Misc
- Need to move from `std::optional` to `std::expected` since read errors look the same as "no data."  
- Windows utf8 converter
- `hid_open_path`
- `hid_read_timeout`
- Output reports
- There is probably unnecessary allocation on reads




## Bugs
- Read errors are silently swallowed — [sdmk2.cpp (line 210)](sdmk2.cpp#L210). A disconnected device, no pending input, and a malformed report all produce std::nullopt. The caller can consequently poll a disconnected device forever.
-- A moved-from device.
-- No pending input.
-- An HID read failure.
-- A malformed input report.







