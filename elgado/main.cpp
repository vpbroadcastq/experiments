#include <hidapi/hidapi.h>
#include <print>
#include <format>
#include <vector>
#include <thread>
#include <chrono>

#include "utils.h"


int main(int argc, char* argv[]) {
    int init_result = hid_init();
    if (init_result != 0) {
        std::println("hid_init() == {}",init_result);
        return 1;
    }

    // unsigned short vendor_id, unsigned short product_id, const wchar_t *serial_number
    hid_device* h = hid_open(0x0fd9, 0x0080, nullptr);
    if (!h) {
        std::println("Failed to hid_open()");
        return 1;
    }

    // Turn on nonblocking mode.  hid_read returns immediately if there is no data
    [[maybe_unused]] int result_blkng = hid_set_nonblocking(h, 1);

    std::wstring dest;
    // Read the Manufacturer String
    {
        dest.clear();
        dest.resize(1000, L'\0');
        int res = hid_get_manufacturer_string(h, dest.data(), dest.size());
        std::println("Manufacturer String: {}", wstr_to_utf8(dest));
    }

    // Read the Product String
    {
        dest.clear();
        dest.resize(1000, L'\0');
        int res = hid_get_product_string(h, dest.data(), dest.size());
        std::println("Product String: {}", wstr_to_utf8(dest));
    }

    
	// Read the Serial Number String
	{
        dest.clear();
        dest.resize(1000, L'\0');
        int res = hid_get_serial_number_string(h, dest.data(), dest.size());
        std::println("Serial Number String: {}", wstr_to_utf8(dest));
    }

	// Read Indexed String 1
    {
        dest.clear();
        dest.resize(1000, L'\0');
        int res = hid_get_indexed_string(h, 1, dest.data(), dest.size());
        std::println("Indexed String 1: {}", wstr_to_utf8(dest));
    }

    // Just try to read...
    {
        std::vector<unsigned char> v{};
        while (true) {
            v.resize(1000,0);
            int res = hid_read(h, reinterpret_cast<unsigned char*>(v.data()), v.size());

            if (res == -1) {
                std::println("hid_read() == -1");
            } else if (res == 0) {
                std::println("hid_read() returned 0 bytes");
            } else {
                v.resize(res);
                std::println("hid_read() returned {} bytes:", res);
                std::string bytes{};
                to_hex(std::back_insert_iterator(bytes), v, ' ');
                std::println("{}",bytes);
            }
            v.clear();
            std::this_thread::sleep_for(std::chrono::milliseconds(5000));
        }
    }

    int exit_result = hid_exit();
    if (exit_result != 0) {
        std::println("hid_init() == {}", exit_result);
        return 1;
    }

    std::println("hi");
    return 0;
}





