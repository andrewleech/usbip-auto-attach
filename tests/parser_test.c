#include "../src/parser.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Helper macro for assertions with messages */
#define ASSERT_MSG(condition, message) \
    if (!(condition)) { \
        fprintf(stderr, "Assertion failed: (" #condition "), %s\n", message); \
        exit(1); /* Exit with failure */ \
    }

void test_parse_usbip_port() {
    printf("Running test_parse_usbip_port...\n");
    const char* attached_output_busid = 
        "Imported USB devices\n"
        "====================\n"
        "Port 00: <Port in Use> at Full Speed(12Mbps)\n"
        "       unknown vendor : unknown product (1234:5678)\n"
        "       1-1 -> usbip://192.168.1.1:3240/7-4\n"
        "           -> remote bus/dev 007/004\n"
        "Port 01: <Port in Use> at High Speed(480Mbps)\n"
        "       Other Vendor : Other Product (aaaa:bbbb)\n"
        "        2-2 -> usbip://192.168.1.1:3240/8-1 bus/dev 008/002\n";
    
    const char* attached_output_devid = 
        "Imported USB devices\n"
        "====================\n"
        "Port 01: <Port in Use> at High Speed(480Mbps)\n"
        "       Example Corp : Example Device (abcd:ef01)\n"
        "       3-2 -> usbip://10.0.0.5:3240/devid=0123456789abcdef\n"
        "           -> remote bus/dev 001/002\n"
        "Port 02: <Port in Use> at Super Speed(5Gbps)\n"
        "        Another Corp : Another Device (beef:cafe)\n"
        "         4-1 -> usbip://10.0.0.5:3240/devid=fedcba9876543210 bus/dev 002/003\n";
    
    const char* not_attached_output = 
        "Imported USB devices\n"
        "====================\n";
    
    const char* not_attached_output_with_error = 
        "Imported USB devices\n"
        "====================\n"
        "usbip: error: failed to open /usr/share/hwdata//usb.ids\n";

    /* Test busid attach */
    ASSERT_MSG(parse_usbip_port(attached_output_busid, "7-4", 1) == 1, "BusID 7-4 should be attached");
    ASSERT_MSG(parse_usbip_port(attached_output_busid, "8-1", 1) == 1, "BusID 8-1 should be attached");
    ASSERT_MSG(parse_usbip_port(attached_output_busid, "1-1", 1) == 0, "BusID 1-1 should NOT be attached (it's the local port)");
    ASSERT_MSG(parse_usbip_port(attached_output_busid, "9-9", 1) == 0, "BusID 9-9 should NOT be attached (doesn't exist)");
    ASSERT_MSG(parse_usbip_port(not_attached_output, "7-4", 1) == 0, "BusID 7-4 should NOT be attached (empty output)");
    ASSERT_MSG(parse_usbip_port(not_attached_output_with_error, "7-4", 1) == 0, "BusID 7-4 should NOT be attached (error output)");

    /* Test devid attach */
    ASSERT_MSG(parse_usbip_port(attached_output_devid, "0123456789abcdef", 0) == 1, "DevID ...abcdef should be attached");
    ASSERT_MSG(parse_usbip_port(attached_output_devid, "fedcba9876543210", 0) == 1, "DevID ...3210 should be attached");
    ASSERT_MSG(parse_usbip_port(attached_output_devid, "deadbeefdeadbeef", 0) == 0, "DevID deadbeef... should NOT be attached (doesn't exist)");
    ASSERT_MSG(parse_usbip_port(not_attached_output, "0123456789abcdef", 0) == 0, "DevID ...abcdef should NOT be attached (empty output)");
    ASSERT_MSG(parse_usbip_port(not_attached_output_with_error, "0123456789abcdef", 0) == 0, "DevID ...abcdef should NOT be attached (error output)");

    printf("test_parse_usbip_port PASSED\n");
}

void test_parse_usbip_list() {
    printf("Running test_parse_usbip_list...\n");
    
    const char* available_output = 
        "Exportable USB devices\n"
        "======================\n"
        " - 127.0.0.1\n"
        "        7-4: unknown vendor : unknown product (2e8a:000f)\n"
        "           : USB\\VID_2E8A&PID_000F\\D83ACDDEF8D410EB\n"
        "           : (Defined at Interface level) (00/00/00)\n"
        "        1-2: Some other device (1111:2222)\n"
        "           : ...\n"
        "usbip: error: failed to open /usr/share/hwdata//usb.ids\n";
    
    const char* not_available_output = 
        "Exportable USB devices\n"
        "======================\n"
        " - 127.0.0.1\n"
        "        1-2: Some other device (1111:2222)\n"
        "           : ...\n"
        "usbip: error: failed to open /usr/share/hwdata//usb.ids\n";
    
    const char* empty_output = 
        "Exportable USB devices\n"
        "======================\n"
        " - 127.0.0.1\n"
        "usbip: error: failed to open /usr/share/hwdata//usb.ids\n";
    
    const char* empty_output_no_host = 
        "Exportable USB devices\n"
        "======================\n"
        "usbip: error: failed to open /usr/share/hwdata//usb.ids\n";

    ASSERT_MSG(parse_usbip_list(available_output, "7-4") == 1, "BusID 7-4 should be available");
    ASSERT_MSG(parse_usbip_list(available_output, "1-2") == 1, "BusID 1-2 should be available");
    ASSERT_MSG(parse_usbip_list(available_output, "9-9") == 0, "BusID 9-9 should NOT be available");

    ASSERT_MSG(parse_usbip_list(not_available_output, "7-4") == 0, "BusID 7-4 should NOT be available");
    ASSERT_MSG(parse_usbip_list(not_available_output, "1-2") == 1, "BusID 1-2 should be available (other device)");

    ASSERT_MSG(parse_usbip_list(empty_output, "7-4") == 0, "BusID 7-4 should NOT be available (empty list)");
    ASSERT_MSG(parse_usbip_list(empty_output_no_host, "7-4") == 0, "BusID 7-4 should NOT be available (no host output)");

    printf("test_parse_usbip_list PASSED\n");
}

void test_parse_usbip_list_by_vidpid() {
    printf("Running test_parse_usbip_list_by_vidpid...\n");

    const char* output =
        "Exportable USB devices\n"
        "======================\n"
        " - 10.255.255.254\n"
        "        4-1: Yubico.com : Yubikey 4/5 OTP+U2F+CCID (1050:0407)\n"
        "           : USB\\VID_1050&PID_0407\\6&3681BA90&0&1\n"
        "        6-2: Other : Device (ABCD:EF01)\n";

    const char* duplicates =
        "Exportable USB devices\n"
        "======================\n"
        " - 10.255.255.254\n"
        "        4-1: First : Match (1050:0407)\n"
        "        7-3: Second : Match (1050:0407)\n";

    char busid[64] = {0};
    ASSERT_MSG(parse_usbip_list_by_vidpid(output, "1050:0407", busid, sizeof(busid)) == 1, "VID:PID 1050:0407 should resolve");
    ASSERT_MSG(strcmp(busid, "4-1") == 0, "VID:PID should resolve busid 4-1");

    memset(busid, 0, sizeof(busid));
    ASSERT_MSG(parse_usbip_list_by_vidpid(output, "abcd:ef01", busid, sizeof(busid)) == 1, "VID:PID match should be case-insensitive");
    ASSERT_MSG(strcmp(busid, "6-2") == 0, "Uppercase source should match lowercase selector");

    memset(busid, 0, sizeof(busid));
    ASSERT_MSG(parse_usbip_list_by_vidpid(output, "0000:0000", busid, sizeof(busid)) == 0, "Unknown VID:PID should not resolve");

    memset(busid, 0, sizeof(busid));
    ASSERT_MSG(parse_usbip_list_by_vidpid(duplicates, "1050:0407", busid, sizeof(busid)) == 1, "Duplicate VID:PID should resolve");
    ASSERT_MSG(strcmp(busid, "4-1") == 0, "Duplicate VID:PID should return first match");

    printf("test_parse_usbip_list_by_vidpid PASSED\n");
}

void test_parse_usbip_port_by_vidpid() {
    printf("Running test_parse_usbip_port_by_vidpid...\n");
    const char* output =
        "Imported USB devices\n"
        "====================\n"
        "Port 00: <Port in Use> at Full Speed(12Mbps)\n"
        "       Yubico : YubiKey (1050:0407)\n"
        "       1-1 -> usbip://192.168.1.1:3240/7-4\n"
        "Port 01: <Port in Use> at High Speed(480Mbps)\n"
        "       Other Vendor : Other Product (ABCD:EF01)\n"
        "       2-2 -> usbip://10.0.0.5:3240/8-1\n";
    char small[2];

    ASSERT_MSG(parse_usbip_port_by_vidpid(output, "1050:0407", "192.168.1.1") == 1, "Attached from host should match");
    ASSERT_MSG(parse_usbip_port_by_vidpid(output, "abcd:ef01", "10.0.0.5") == 1, "Match should be case-insensitive");
    ASSERT_MSG(parse_usbip_port_by_vidpid(output, "1050:0407", "10.0.0.5") == 0, "Same VID:PID from other host should not match");
    ASSERT_MSG(parse_usbip_port_by_vidpid(output, "1050:0407", "192.168.1.11") == 0, "Host prefix should not match");
    ASSERT_MSG(parse_usbip_port_by_vidpid(output, "abcd:ef01", "192.168.1.1") == 0, "VID:PID must be in same port block");
    ASSERT_MSG(parse_usbip_port_by_vidpid("", "1050:0407", "192.168.1.1") == 0, "Empty output should not match");
    ASSERT_MSG(parse_usbip_port_by_vidpid(NULL, "1050:0407", "192.168.1.1") == 0, "NULL output should not match");

    const char* unknown_host =
        "libusbip: error: fopen\n"
        "libusbip: error: read_record\n"
        "Imported USB devices\n"
        "====================\n"
        "Port 00: <Port in Use> at Full Speed(12Mbps)\n"
        "       Yubico.com : Yubikey 4/5 OTP+U2F+CCID (1050:0407)\n"
        "       1-1 -> unknown host, remote port and remote busid\n"
        "           -> remote bus/dev 002/001\n";
    ASSERT_MSG(parse_usbip_port_by_vidpid(unknown_host, "1050:0407", "10.255.255.254") == 0, "Unknown host cannot be confirmed as attached from host");

    ASSERT_MSG(parse_usbip_list_by_vidpid(NULL, "1050:0407", small, sizeof(small)) == 0, "NULL list output should not resolve");
    ASSERT_MSG(parse_usbip_list_by_vidpid(" 1-10: Yubico : YubiKey (1050:0407)\n", "1050:0407", small, sizeof(small)) == 0,
               "Too-small buffer should not resolve");

    printf("test_parse_usbip_port_by_vidpid PASSED\n");
}

int main() {
    test_parse_usbip_port();
    test_parse_usbip_list();
    test_parse_usbip_list_by_vidpid();
    test_parse_usbip_port_by_vidpid();
    printf("All tests PASSED\n");
    return 0;
}
