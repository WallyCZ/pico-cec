#include "class/hid/hid.h"
#include "tusb.h"

#include "cec-config.h"
#include "cec-user.h"

/**
 * Default EDID probe delay in milliseconds.
 *
 * Number of milliseconds to delay the EDID probe. The DDC bus is shared and a
 * delay can avoid access conflicts.
 */
static const uint32_t default_edid_delay_ms = 5000;

/**
 * Default physical address.
 *
 * 0x0000 is typically reserved for the television and we never claim it.
 * Thus, use 0x0000 to indicate "auto-query over HDMI-DCD".
 */
static const uint16_t default_physical_addr = 0x0000;

/**
 * Default logical address.
 *
 * Valid values are 0x00 through to 0x0f.
 * 0x00 is the TV, 0x0f is unregistered, both are treated as 'auto-allocate'.
 * Anything else is treated as 'hardcoded'.
 */
static const uint8_t default_logical_addr = 0x0f;

/**
 * Default device type.
 *
 * One of "playback" or "recording" enumeration.
 */
static const uint8_t default_device_type = CEC_CONFIG_DEVICE_TYPE_PLAYBACK;

/**
 * HID key combo structure.
 */
typedef struct {
  uint8_t modifier;  // HID modifier bits: Ctrl, Shift, Alt, GUI
  uint8_t key;       // The key code
} hid_key_combo_t;

/**
 * Default (Kodi) key mapping from CEC user control to HID keyboard entry.
 */
static const hid_key_combo_t default_kodi_user_keymap[UINT8_MAX] = {
    [CEC_USER_SELECT] = {0, HID_KEY_ENTER},
    [CEC_USER_UP] = {0, HID_KEY_ARROW_UP},
    [CEC_USER_DOWN] = {0, HID_KEY_ARROW_DOWN},
    [CEC_USER_LEFT] = {0, HID_KEY_ARROW_LEFT},
    [CEC_USER_RIGHT] = {0, HID_KEY_ARROW_RIGHT},
    [CEC_USER_SETUP_MENU] = {0, HID_KEY_C},
    [CEC_USER_EXIT] = {0, HID_KEY_BACKSPACE},
    [CEC_USER_0] = {0, HID_KEY_0},
    [CEC_USER_1] = {0, HID_KEY_1},
    [CEC_USER_2] = {0, HID_KEY_2},
    [CEC_USER_3] = {0, HID_KEY_3},
    [CEC_USER_4] = {0, HID_KEY_4},
    [CEC_USER_5] = {0, HID_KEY_5},
    [CEC_USER_6] = {0, HID_KEY_6},
    [CEC_USER_7] = {0, HID_KEY_7},
    [CEC_USER_8] = {0, HID_KEY_8},
    [CEC_USER_9] = {0, HID_KEY_9},
    [CEC_USER_DISPLAY_INFO] = {0, HID_KEY_I},
    [CEC_USER_PLAY] = {0, HID_KEY_P},
    [CEC_USER_STOP] = {0, HID_KEY_X},
    [CEC_USER_PAUSE] = {0, HID_KEY_SPACE},
    [CEC_USER_REWIND] = {0, HID_KEY_R},
    [CEC_USER_FAST_FWD] = {0, HID_KEY_F},
    [CEC_USER_SUB_PICTURE] = {0, HID_KEY_L},
    [CEC_USER_F1_BLUE] = {KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_I},
    [CEC_USER_F2_RED] = {0, HID_KEY_H},
    [CEC_USER_F3_GREEN] = {KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_E},
    [CEC_USER_F4_YELLOW] = {KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_M},
    {0, 0},
};

/**
 * Key mapping for MiSTer integration, from LaserBearIndustries.
 */
static const hid_key_combo_t default_mister_user_keymap[UINT8_MAX] = {
    [CEC_USER_SELECT] = {0, HID_KEY_ENTER},
    [CEC_USER_UP] = {0, HID_KEY_ARROW_UP},
    [CEC_USER_DOWN] = {0, HID_KEY_ARROW_DOWN},
    [CEC_USER_LEFT] = {0, HID_KEY_ARROW_LEFT},
    [CEC_USER_RIGHT] = {0, HID_KEY_ARROW_RIGHT},
    [CEC_USER_SETUP_MENU] = {0, HID_KEY_F12},
    [CEC_USER_EXIT] = {0, HID_KEY_F12},
    [CEC_USER_0] = {0, HID_KEY_0},
    [CEC_USER_1] = {0, HID_KEY_1},
    [CEC_USER_2] = {0, HID_KEY_2},
    [CEC_USER_3] = {0, HID_KEY_3},
    [CEC_USER_4] = {0, HID_KEY_4},
    [CEC_USER_5] = {0, HID_KEY_5},
    [CEC_USER_6] = {0, HID_KEY_6},
    [CEC_USER_7] = {0, HID_KEY_7},
    [CEC_USER_8] = {0, HID_KEY_8},
    [CEC_USER_9] = {0, HID_KEY_9},
    [CEC_USER_DISPLAY_INFO] = {0, HID_KEY_I},
    [CEC_USER_PLAY] = {0, HID_KEY_F12},
    [CEC_USER_STOP] = {0, HID_KEY_F12},
    [CEC_USER_PAUSE] = {0, HID_KEY_F12},
    [CEC_USER_REWIND] = {0, HID_KEY_F12},
    [CEC_USER_FAST_FWD] = {0, HID_KEY_F12},
    [CEC_USER_SUB_PICTURE] = {0, HID_KEY_L},
    {0, 0},
};

void cec_config_set_default(cec_config_t *config) {
  if (config == NULL) {
    return;
  }
  config->edid_delay_ms = default_edid_delay_ms;
  config->physical_address = default_physical_addr;
  config->logical_address = default_logical_addr;
  config->device_type = default_device_type;
#if KEYMAP_DEFAULT_KODI
  config->keymap_type = CEC_CONFIG_KEYMAP_KODI;
#elif KEYMAP_DEFAULT_MISTER
  config->keymap_type = CEC_CONFIG_KEYMAP_MISTER;
#else
#error "Unknown default keymap."
#endif
}

void cec_config_set_keymap(cec_config_t *config) {
  if (config == NULL) {
    return;
  }

  const hid_key_combo_t *default_keymap = NULL;

  switch (config->keymap_type) {
    case CEC_CONFIG_KEYMAP_CUSTOM:
      break;
    case CEC_CONFIG_KEYMAP_KODI:
      default_keymap = &default_kodi_user_keymap[0];
      break;
    case CEC_CONFIG_KEYMAP_MISTER:
      default_keymap = &default_mister_user_keymap[0];
      break;
    default:
      return;
  }

  // set only the keys, keynames are finalised in cec_config_complete()
  for (unsigned int i = 0; i < UINT8_MAX; i++) {
    config->keymap[i].key = default_keymap[i].key | (default_keymap[i].modifier << 8);
  }
}

void cec_config_complete(cec_config_t *config) {
  for (uint8_t i = 0; i < UINT8_MAX; i++) {
    if (config->keymap[i].key != 0x00) {
      const char *name = cec_user_control_name[i];
      config->keymap[i].name = name;
    }
  }
}
