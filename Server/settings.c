#include <stdio.h>
#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"
#include "pico/unique_id.h"
#include "hardware/watchdog.h"
#include "hardware/flash.h"
#include "flash_memory.h"
#include "setting_defaults.h"
#include "settings.h"

static_assert(sizeof(SETTINGS_T) <= FLASH_PAGE_SIZE, "Settings struct too big for Flash");
static SETTINGS_T settings; // settings read from Flash memory at startup


int calculate_checksum(const char *data, int length) {
    int checksum = 0;
    for (int i = 0; i < length; i++) {
        checksum += data[i]; // Simple checksum: sum of bytes
    }
    return checksum;
}


//
// Initialise by getting settings from Flash memory
// If no values found in Flash, set the init_config flag and update Flash for next reboot
//
bool init_settings() {
    bool err;
    SETTINGS_T *flash_settings;

    flash_settings = (SETTINGS_T *)flash_read();
    if (flash_settings == NULL) {
        // No settings found in Flash, so reboot to AP mode
        return(false);
    } else {
        // copy flash contents to settings
        memcpy(&settings, flash_settings, sizeof(SETTINGS_T));
        // verify checksum
        // TBD
    }
    return true;
}

SETTINGS_T * get_settings(){
    return &settings;
}

 bool save_settings() {
    // calculate and save the checksum
    // TBD
    return flash_write((char *)&settings, sizeof(SETTINGS_T));
}

void erase_settings() {
    // This is called from either the long press RESET button (on GPIOxx) or
    // from the Web api when the user presses the Factory Reset button.
    //
    flash_erase();
}
