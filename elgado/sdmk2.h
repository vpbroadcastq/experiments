#pragma once
#include <string>
#include <string_view>
#include <concepts>
#include <type_traits>
#include <ranges>
#include <print>
#include <format>
#include <vector>
#include <thread>
#include <chrono>
#include <optional>



class sdmk2 {
    void* p_ {};

public:
    static std::optional<sdmk2> open() noexcept;

    sdmk2(sdmk2&&);
    sdmk2& operator=(sdmk2&&);
    ~sdmk2();

    std::string get_device_path();
    std::string get_manufacturer();
    std::string get_product_string();
    std::string get_serial_number();

    // Read input report
    // TODO:  If input reports from the mk2 are always 15 bytes, this could be an array
    class input_report {
        std::vector<uint8_t> data {};
    public:
        uint8_t report_id() const;
        uint8_t command_id() const;
        std::span<const uint8_t> payload();
        friend class sdmk2;
    };
    std::optional<sdmk2::input_report> read();

private:
    sdmk2();
    sdmk2(const sdmk2&)=delete;
    sdmk2& operator=(const sdmk2&)=delete;
};




















