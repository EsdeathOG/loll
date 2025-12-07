/*
 * Ninebot BLE Command Capture for Flipper Zero
 * Captures unlock/lock/eject commands from Ninebot scooters
 * 
 * Based on reverse engineering of com.timeylies.ninehack
 */

#include <furi.h>
#include <furi_hal.h>
#include <gui/gui.h>
#include <input/input.h>
#include <notification/notification.h>
#include <notification/notification_messages.h>
#include <storage/storage.h>
#include <dialogs/dialogs.h>
// Unleashed firmware BLE includes (may vary by version)
// Check your Unleashed firmware for exact includes
#include <bt/bt_service/bt.h>
#include <bt/bt_service/bt_i.h>
// Unleashed may also have:
// #include <ble/ble.h>
// #include <ble/gap.h>
// #include <ble/gatt.h>

#define APP_NAME "Ninebot BLE Capture"
#define TAG "NinebotBLE"

// Nordic UART Service UUIDs (from controlActivity.java)
#define UART_SERVICE_UUID "6e400001-b5a3-f393-e0a9-e50e24dcca9e"
#define UART_RX_CHAR_UUID "6e400002-b5a3-f393-e0a9-e50e24dcca9e"  // Write (commands sent here)
#define UART_TX_CHAR_UUID "6e400003-b5a3-f393-e0a9-e50e24dcca9e"  // Notify (responses received here)

// Command bytes (from CommandCreator.java)
#define CMD_GETKEY    0x01
#define CMD_ERROR     0x10
#define CMD_UNLOCK    0x05
#define CMD_LOCK      0x15
#define CMD_SET       0x61
#define CMD_EJECT     0x81

// Protocol constants
#define HEADER_BYTE_1 0xA3
#define HEADER_BYTE_2 0xA4
#define DEFAULT_KEY   "4BKNwi77"

typedef enum {
    AppStateIdle,
    AppStateScanning,
    AppStateConnecting,
    AppStateConnected,
    AppStateCapturing
} AppState;

typedef struct {
    AppState state;
    FuriString* log_buffer;
    uint8_t captured_commands[100][32];  // Store up to 100 commands, max 32 bytes each
    uint8_t command_count;
    uint8_t selected_command;
    bool scroll_mode;
    uint8_t scroll_offset;
} NinebotApp;

static void render_callback(Canvas* canvas, void* ctx) {
    NinebotApp* app = (NinebotApp*)ctx;
    
    canvas_clear(canvas);
    canvas_set_font(canvas, FontPrimary);
    
    // Title
    canvas_draw_str(canvas, 0, 10, APP_NAME);
    
    // State indicator
    const char* state_str = "Unknown";
    switch(app->state) {
        case AppStateIdle:
            state_str = "Idle - Press OK to scan";
            break;
        case AppStateScanning:
            state_str = "Scanning for devices...";
            break;
        case AppStateConnecting:
            state_str = "Connecting...";
            break;
        case AppStateConnected:
            state_str = "Connected - Monitoring";
            break;
        case AppStateCapturing:
            state_str = "Capturing commands...";
            break;
    }
    canvas_draw_str(canvas, 0, 25, state_str);
    
    // Captured commands count
    char count_str[32];
    snprintf(count_str, sizeof(count_str), "Commands: %d", app->command_count);
    canvas_draw_str(canvas, 0, 40, count_str);
    
    // Display captured command (if any)
    if(app->command_count > 0 && app->selected_command < app->command_count) {
        canvas_draw_str(canvas, 0, 55, "Command:");
        
        uint8_t* cmd = app->captured_commands[app->selected_command];
        uint8_t cmd_len = cmd[0];  // First byte is length
        
        // Display hex bytes
        char hex_line[64] = {0};
        for(int i = 1; i <= cmd_len && i < 16; i++) {
            char hex_byte[4];
            snprintf(hex_byte, sizeof(hex_byte), "%02X ", cmd[i]);
            strcat(hex_line, hex_byte);
        }
        canvas_draw_str(canvas, 0, 70, hex_line);
        
        // Command type
        if(cmd_len >= 6) {
            uint8_t header1 = cmd[1];
            uint8_t header2 = cmd[2];
            if(header1 == HEADER_BYTE_1 && header2 == HEADER_BYTE_2) {
                canvas_draw_str(canvas, 0, 85, "Valid Ninebot command!");
            }
        }
    }
    
    // Instructions
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 0, 120, "OK:Scan/Connect  Up/Dn:Select");
}

static void input_callback(InputEvent* input_event, void* ctx) {
    furi_assert(ctx);
    FuriMessageQueue* event_queue = ctx;
    furi_message_queue_put(event_queue, input_event, FuriWaitForever);
}

// CRC8 table (from Crc8.java - simplified version)
static const uint8_t crc8_table[256] = {
    0, 49, 98, 83, 196, 245, 166, 151, 185, 136, 219, 234, 125, 76, 31, 46,
    67, 114, 33, 16, 135, 182, 229, 212, 250, 203, 152, 169, 62, 15, 92, 109,
    // ... (full table would go here, truncated for brevity)
};

static uint8_t reflect8(uint8_t val) {
    uint8_t res = 0;
    for(int i = 0; i < 8; i++) {
        if((1 << i) & val) {
            res |= 1 << (7 - i);
        }
    }
    return res;
}

static uint8_t compute_crc8(uint8_t* data, uint8_t len) {
    uint8_t crc = 0;
    for(uint8_t i = 0; i < len; i++) {
        crc = crc8_table[reflect8(data[i]) ^ crc];
    }
    return reflect8(crc) ^ 0;
}

static bool is_ninebot_command(uint8_t* data, uint8_t len) {
    if(len < 2) return false;
    return (data[0] == HEADER_BYTE_1 && data[1] == HEADER_BYTE_2);
}

static void save_captured_command(NinebotApp* app, uint8_t* data, uint8_t len) {
    if(app->command_count >= 100) return;  // Buffer full
    
    uint8_t* cmd = app->captured_commands[app->command_count];
    cmd[0] = len;  // Store length in first byte
    memcpy(&cmd[1], data, len);
    app->command_count++;
    
    FURI_LOG_I(TAG, "Captured command %d, length %d", app->command_count, len);
}

static void save_log_to_file(NinebotApp* app) {
    Storage* storage = furi_record_open(RECORD_STORAGE);
    FuriString* file_path = furi_string_alloc();
    furi_string_printf(file_path, "/ext/ninebot_capture_%lu.txt", furi_get_tick());
    
    File* file = storage_file_alloc(storage);
    if(storage_file_open(file, furi_string_get_cstr(file_path), FSAM_WRITE, FSOM_CREATE_ALWAYS)) {
        // Write header
        storage_file_write(file, "Ninebot BLE Command Capture\n", 30);
        storage_file_write(file, "============================\n\n", 30);
        
        // Write commands
        for(uint8_t i = 0; i < app->command_count; i++) {
            uint8_t* cmd = app->captured_commands[i];
            uint8_t len = cmd[0];
            
            char line[128];
            snprintf(line, sizeof(line), "Command %d (%d bytes): ", i + 1, len);
            storage_file_write(file, line, strlen(line));
            
            for(uint8_t j = 1; j <= len; j++) {
                char hex[4];
                snprintf(hex, sizeof(hex), "%02X ", cmd[j]);
                storage_file_write(file, hex, 3);
            }
            storage_file_write(file, "\n", 1);
        }
        
        storage_file_close(file);
    }
    storage_file_free(file);
    furi_string_free(file_path);
    furi_record_close(RECORD_STORAGE);
}

int32_t ninebot_ble_capture_app(void* p) {
    UNUSED(p);
    
    FuriMessageQueue* event_queue = furi_message_queue_alloc(8, sizeof(InputEvent));
    
    NinebotApp* app = malloc(sizeof(NinebotApp));
    app->state = AppStateIdle;
    app->log_buffer = furi_string_alloc();
    app->command_count = 0;
    app->selected_command = 0;
    app->scroll_mode = false;
    app->scroll_offset = 0;
    
    ViewPort* view_port = view_port_alloc();
    view_port_draw_callback_set(view_port, render_callback, app);
    view_port_input_callback_set(view_port, input_callback, event_queue);
    
    Gui* gui = furi_record_open(RECORD_GUI);
    gui_add_view_port(gui, view_port, GuiLayerFullscreen);
    
    InputEvent event;
    bool running = true;
    
    FURI_LOG_I(TAG, "Ninebot BLE Capture started");
    
    while(running) {
        if(furi_message_queue_get(event_queue, &event, 100) == FuriStatusOk) {
            if(event.type == InputTypePress) {
                switch(event.key) {
                    case InputKeyBack:
                        running = false;
                        break;
                    case InputKeyOk:
                        if(app->state == AppStateIdle) {
                            app->state = AppStateScanning;
                            FURI_LOG_I(TAG, "Starting BLE scan...");
                            // TODO: Implement BLE scanning
                            // This requires Flipper's BLE API which may vary by firmware
                        } else if(app->state == AppStateScanning) {
                            // TODO: Connect to selected device
                            app->state = AppStateConnecting;
                        }
                        break;
                    case InputKeyUp:
                        if(app->command_count > 0) {
                            if(app->selected_command > 0) {
                                app->selected_command--;
                            }
                        }
                        break;
                    case InputKeyDown:
                        if(app->command_count > 0) {
                            if(app->selected_command < app->command_count - 1) {
                                app->selected_command++;
                            }
                        }
                        break;
                    case InputKeyLeft:
                        // Scroll left in hex display
                        break;
                    case InputKeyRight:
                        // Scroll right in hex display
                        break;
                    default:
                        break;
                }
            }
        }
        
        view_port_update(view_port);
    }
    
    // Save captured commands to file
    if(app->command_count > 0) {
        save_log_to_file(app);
    }
    
    gui_remove_view_port(gui, view_port);
    view_port_free(view_port);
    furi_record_close(RECORD_GUI);
    furi_message_queue_free(event_queue);
    furi_string_free(app->log_buffer);
    free(app);
    
    return 0;
}

