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


private:
    sdmk2();
    sdmk2(const sdmk2&)=delete;
    sdmk2& operator=(const sdmk2&)=delete;
};




















