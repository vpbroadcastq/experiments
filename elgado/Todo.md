# ToDo
- A default-constructed `input_report` has no data, but its getters access it anyway.  This type needs to ensure its own invariants, not farm the responsibility out to sdmk2::read.

- Need to move from `std::optional` to `std::expected` since read errors look the same as "no data."  

- Windows utf8 converter

- sdmk2 needs to not manipulate "global" hidapi state.  It shouldn't call `hid_exit` for example.  



