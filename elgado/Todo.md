# ToDo
## Misc
- Need to move from `std::optional` to `std::expected` since read errors look the same as "no data."  
- Windows utf8 converter


## Bugs
- Self-move assignment destroys the device connection — [sdmk2.cpp (line 128)](sdmk2.cpp#L128). sd = std::move(sd) closes the handle, deletes the implementation, and leaves p_ null. Subsequent device operations dereference a null pointer.

- Read errors are silently swallowed — [sdmk2.cpp (line 210)](sdmk2.cpp#L210). A disconnected device, no pending input, and a malformed report all produce std::nullopt. The caller can consequently poll a disconnected device forever.

- Partial writes reported as successful — [sdmk2.cpp (line 349)](sdmk2.cpp#L349). All five setters check only result != -1. HIDAPI returns the number of bytes written, so even a zero-byte or partial write would be considered successful.

- Incomplete report validation — [sdmk2.cpp (line 64)](sdmk2.cpp#L64), [219–293 (line 219)](sdmk2.cpp#L219). input_report::create() accepts arbitrary report IDs, commands, and payload lengths as long as the buffer is sufficiently large. The firmware getters ignore the declared payload length, and the serial-number getter accepts undocumented lengths, including zero. See Elgato's protocol reference.






