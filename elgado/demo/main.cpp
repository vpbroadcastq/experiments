#include <hidapi/hidapi.h>
#include <expected>
#include <print>
#include <format>
#include <vector>
#include <thread>
#include <chrono>
#include <random>

#include <sdmk2/utils.h>
#include <sdmk2/sdmk2.h>


int main(int argc, char* argv[]) {
    std::expected<sdmk2,sdmk2::error> sd = sdmk2::open();
    if (!sd) {
        std::println("Failed to open device: {}", sd.error().info());
        return 1;
    }

    std::expected<void,sdmk2::error> nonblocking = sd->set_nonblocking_reads();
    if (!nonblocking) {
        std::println("Failed to set nonblocking reads!");
        return 1;
    }

    std::expected<std::string,sdmk2::error> device_path = sd->get_device_path();
    if (device_path) {
        std::println("Device path: {}", *device_path);
    }

    std::expected<std::string,sdmk2::error> manufacturer = sd->get_manufacturer();
    if (manufacturer) {
        std::println("Manufacturer String: {}", *manufacturer);
    }

    std::expected<std::string,sdmk2::error> product_string = sd->get_product_string();
    if (product_string) {
        std::println("Product String: {}", *product_string);
    }

    std::expected<std::string,sdmk2::error> serial_number = sd->get_serial_number();
    if (serial_number) {
        std::println("Serial Number String: {}", *serial_number);
    }

    std::expected<sdmk2::firmware_ver,sdmk2::error> firmware_ld = sd->get_firmware_ver_ld();
    if (firmware_ld) {
        std::println("Firmware version LD:  {} : {}", firmware_ld->checksum, firmware_ld->ver);
    }

    std::expected<sdmk2::firmware_ver,sdmk2::error> firmware_ap2 = sd->get_firmware_ver_ap2();
    if (firmware_ap2) {
        std::println("Firmware version AP2:  {} : {}", firmware_ap2->checksum, firmware_ap2->ver);
    }

    std::expected<sdmk2::firmware_ver,sdmk2::error> firmware_ap1 = sd->get_firmware_ver_ap1();
    if (firmware_ap1) {
        std::println("Firmware version AP1:  {} : {}", firmware_ap1->checksum, firmware_ap1->ver);
    }

    std::expected<std::string,sdmk2::error> sn = sd->get_serial_num();
    if (sn) {
        std::println("Serial number:  {}", *sn);
    }

    std::expected<int32_t,sdmk2::error> sleep_dur = sd->get_sleep_mode_duration();
    if (sleep_dur) {
        std::println("Sleep mode duration:  {}", *sleep_dur);
    }

    std::expected<sdmk2::info,sdmk2::error> device_info = sd->get_device_info();
    if (device_info) {
        std::println("Device info:");
        std::println("  Rows: {}", device_info->nrows);
        std::println("  Columns: {}", device_info->ncols);
        std::println("  Button width: {}", device_info->button_w);
        std::println("  Button height: {}", device_info->button_h);
        std::println("  LCD width: {}", device_info->lcd_w);
        std::println("  LCD height: {}", device_info->lcd_h);
        std::println("  Image bits per pixel: {}", device_info->image_bpp);
        std::println("  Image color scheme: {}", device_info->image_color_scheme);
        std::println("  Button images: {}", device_info->num_button_imgs);
        std::println("  LCD images: {}", device_info->num_lcd_imgs);
        std::println("  Demo frames: {}", device_info->num_frames_demo);
    }

    std::println("Setting full lcd to color = red...");
    std::this_thread::sleep_for(std::chrono::seconds(2));
    std::expected<void,sdmk2::error> set_lcd = sd->fill_lcd(sdmk2::color{.r=255, .g=0, .b=0});
    if (!set_lcd) {
        std::println("Failed to fill_lcd()");
    }

    std::println("Setting first key to color = green...");
    std::this_thread::sleep_for(std::chrono::seconds(2));
    std::expected<void,sdmk2::error> set_key_color = sd->fill_key(0, sdmk2::color{.r=0, .g=255, .b=0});
    if (!set_key_color) {
        std::println("Failed to fill_key()");
    }

    std::println("Setting first key image...");
    std::this_thread::sleep_for(std::chrono::seconds(2));
    std::expected<sdmk2::button_jpeg,sdmk2::error> image = sdmk2::button_jpeg::create("/home/ben/personal/dev/experiments/elgado/resources/sweden.jpg");
    if (!image) {
        std::println("Couldn't load a valid 72x72 JPEG");
    } else if (!sd->set_key_image(0,*image)) {
        std::println("Failed to set_key_image()");
    }

    std::println("Now resetting the screen...");
    std::this_thread::sleep_for(std::chrono::seconds(3));
    std::expected<void,sdmk2::error> show_logo = sd->show_logo();
    if (!show_logo) {
        std::println("Failed to show_logo()");
    }

    std::this_thread::sleep_for(std::chrono::seconds(2));
    {
        std::random_device rdev {};
        std::mt19937 re(rdev());
        std::uniform_int_distribution<int> rkey(0,14);
        std::uniform_int_distribution<uint8_t> rcolor(0,255);

        std::println("Waiting for data...");
        int last_key {};
        while (true) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            int k = rkey(re);
            if (k == last_key) {
                ++k;
                if (k==15) { k=0; }
            }
            last_key=k;
            sdmk2::color c {.r=rcolor(re), .g=rcolor(re), .b=rcolor(re)};
            std::expected<void,sdmk2::error> set_key = sd->fill_key(k,c);
            if (!set_key) {
                std::println("Failed to fill key: {}", set_key.error().info());
                return 1;
            }

            std::expected<sdmk2::input_report,sdmk2::error> report = sd->read();
            if (!report) {
                if (report.error().get_category() == sdmk2::error::category::no_data) {
                    continue;
                }
                if (report.error().info().empty()) {
                    std::println("Failed to read input report.");
                } else {
                    std::println("Failed to read input report: {}", report.error().info());
                }
                return 1;
            }

            std::string payload_bytes{};
            to_hex(std::back_insert_iterator(payload_bytes), report->payload(), ' ');
            std::println("Msg:  ReportId={}, CommandId={}, PayloadLen={}, Data={}",
                report->report_id(), report->command_id(), report->payload().size(), payload_bytes);

            std::expected<sdmk2::full_button_state,sdmk2::error> btn_state = sdmk2::full_button_state::create(*report);
            if (!btn_state) {
                std::println("\tCouldn't read button state!");
                continue;
            }
            if (btn_state->num_down() == 0) {
                std::println("\tAll buttons up!");
                continue;
            }
            std::string btns_down_list;
            for (int i : btn_state->down_buttons()) {
                std::format_to(std::back_insert_iterator(btns_down_list), "{}, ",i);
                sdmk2::color green {.r=0, .g=255, .b=0};
                if (!sd->fill_key(i,green)) {
                    std::println("\tFailed to fill_key()");
                    break;
                }
            }
            std::println("\tButtons down:  {}",btns_down_list);
        }
    }



    /*int exit_result = hid_exit();
    if (exit_result != 0) {
        std::println("hid_exit() == {}", exit_result);
        return 1;
    }*/

    std::println("hi");
    return 0;
}





