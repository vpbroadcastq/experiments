#include <hidapi/hidapi.h>
#include <print>
#include <format>
#include <vector>
#include <thread>
#include <chrono>

#include "utils.h"
#include "sdmk2.h"


int main(int argc, char* argv[]) {
    // Turn on nonblocking mode.  hid_read returns immediately if there is no data
    //[[maybe_unused]] int result_blkng = hid_set_nonblocking(h, 1);

    std::optional<sdmk2> sd = sdmk2::open();
    if (!sd) {
        std::println(":(");
    }

    std::println("Device path: {}", sd->get_device_path());
    std::println("Manufacturer String: {}", sd->get_manufacturer());
    std::println("Product String: {}", sd->get_product_string());
    std::println("Serial Number String: {}", sd->get_serial_number());


    {
        while (true) {
            std::this_thread::sleep_for(std::chrono::milliseconds(5000));
            std::optional<sdmk2::input_report> o = sd->read();
            if (!o) {
                continue;
            }

            std::println("Msg:  ReportId={}, CommandId={}, Payload len={}",
                o->report_id(), o->command_id(), o->payload().size());
            std::string payload_bytes{};
            to_hex(std::back_insert_iterator(payload_bytes), o->payload(), ' ');
            std::println("{}\n",payload_bytes);
        }
    }

    // Just try to read...
    /*{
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
        std::println("hid_exit() == {}", exit_result);
        return 1;
    }*/

    std::println("hi");
    return 0;
}





