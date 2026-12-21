# ToDo
## Misc
- Need to move from `std::optional` to `std::expected` since read errors look the same as "no data."  
- Windows utf8 converter


## Bugs
- Read errors are silently swallowed — [sdmk2.cpp (line 210)](sdmk2.cpp#L210). A disconnected device, no pending input, and a malformed report all produce std::nullopt. The caller can consequently poll a disconnected device forever.








