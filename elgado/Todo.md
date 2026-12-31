# ToDo
## Misc
- Need to move from `std::optional` to `std::expected` since read errors look the same as "no data."  
- `hid_read_timeout`
- There is probably unnecessary allocation on reads




## Bugs
- Read errors are silently swallowed — [sdmk2.cpp (line 210)](sdmk2.cpp#L210). A disconnected device, no pending input, and a malformed report all produce std::nullopt. The caller can consequently poll a disconnected device forever.
-- A moved-from device.
-- No pending input.
-- An HID read failure.
-- A malformed input report.

## Fake HIDAPI

See [CMake.md](CMake.md) for how the demo and tests select their HIDAPI implementations.

- [ ] Use the scoped mock to test queued input and feature reports, short
  writes and failures during multi-chunk uploads.
