# Tuya MCU Protocol Documentation

## Overview

The Tuya MCU protocol is a serial communication protocol used between Tuya WiFi modules and MCUs. This document describes the protocol structure and implementation details.

## Protocol Structure

### Message Format

```
[Header][Length][Command][Data][CRC]
```

- **Header**: 0x55AA (2 bytes)
- **Length**: Data length (2 bytes, little-endian)
- **Command**: Command type (1 byte)
- **Data**: Variable length data
- **CRC**: Checksum (1 byte)

### Command Types

| Command | Value | Description |
|---------|-------|-------------|
| HEART_BEAT | 0x00 | Heartbeat message |
| PRODUCT_INFO | 0x01 | Product information |
| WORK_MODE | 0x02 | Working mode |
| WIFI_STATE | 0x03 | WiFi connection state |
| WIFI_RESET | 0x04 | WiFi reset |
| WIFI_MODE | 0x05 | WiFi mode |
| DATA_QUERY | 0x0A | Data query |
| STATE | 0x07 | State report |
| STATE_QUERY | 0x08 | State query |
| CONTROL | 0x06 | Control command |
| OTA | 0x0B | OTA update |
| OTA_STATE | 0x0C | OTA state |

### Data Format

Data is typically JSON-formatted with the following structure:

```json
{
  "dps": {
    "1": true,
    "2": 50,
    "3": "value"
  }
}
```

Where:
- `dps` = Data Points
- Keys are DPS IDs (strings or integers)
- Values can be boolean, number, or string

## Implementation Details

### CRC Calculation

```c
uint8_t tuya_crc8(uint8_t *data, uint16_t len) {
    uint8_t crc = 0;
    for (uint16_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (uint8_t j = 0; j < 8; j++) {
            if (crc & 0x80) {
                crc = (crc << 1) ^ 0x07;
            } else {
                crc <<= 1;
            }
        }
    }
    return crc;
}
```

### Message Parsing

```c
typedef struct {
    uint16_t header;
    uint16_t length;
    uint8_t command;
    uint8_t *data;
    uint8_t crc;
} tuya_message_t;

bool tuya_parse_message(uint8_t *buffer, uint16_t len, tuya_message_t *msg) {
    if (len < 6) return false;
    
    msg->header = (buffer[1] << 8) | buffer[0];
    if (msg->header != 0x55AA) return false;
    
    msg->length = (buffer[3] << 8) | buffer[2];
    msg->command = buffer[4];
    msg->data = &buffer[5];
    msg->crc = buffer[5 + msg->length];
    
    // Verify CRC
    uint8_t calculated_crc = tuya_crc8(buffer, 5 + msg->length);
    return calculated_crc == msg->crc;
}
```

## Communication Flow

### Initialization Sequence

1. **Product Info Exchange**
   - MCU sends product information
   - WiFi module acknowledges

2. **Working Mode Setup**
   - Set working mode (MCU or WiFi)
   - Configure communication parameters

3. **Heartbeat Start**
   - Begin periodic heartbeat messages
   - Monitor connection status

### Data Exchange

1. **State Reporting**
   - MCU reports device state changes
   - WiFi module forwards to cloud

2. **Control Commands**
   - Cloud sends control commands
   - WiFi module forwards to MCU
   - MCU executes and reports back

3. **Data Queries**
   - Periodic data queries
   - Status updates

## Error Handling

### Common Errors

- **CRC Error**: Message corruption
- **Length Error**: Invalid message length
- **Command Error**: Unknown command
- **Timeout Error**: No response received

### Recovery Mechanisms

- Automatic retransmission
- Connection reset
- State synchronization

## Security Considerations

- CRC validation prevents corruption
- No built-in encryption (use secure transport)
- Implement rate limiting
- Validate all inputs

## Examples

### Sending a Control Command

```c
void tuya_send_control(uint8_t dps_id, bool value) {
    uint8_t buffer[64];
    uint16_t len = 0;
    
    // Header
    buffer[len++] = 0xAA;
    buffer[len++] = 0x55;
    
    // Length (placeholder)
    buffer[len++] = 0x00;
    buffer[len++] = 0x00;
    
    // Command
    buffer[len++] = 0x06; // CONTROL
    
    // Data: {"dps":{"1":true}}
    const char *json = "{\"dps\":{\"1\":true}}";
    uint8_t json_len = strlen(json);
    memcpy(&buffer[len], json, json_len);
    len += json_len;
    
    // Update length
    buffer[2] = len - 4;
    buffer[3] = (len - 4) >> 8;
    
    // CRC
    buffer[len] = tuya_crc8(buffer, len);
    len++;
    
    // Send
    uart_write_bytes(UART_NUM_0, buffer, len);
}
```

### Receiving a State Report

```c
void tuya_handle_state_report(uint8_t *data, uint16_t len) {
    // Parse JSON data
    cJSON *json = cJSON_Parse((char*)data);
    if (json) {
        cJSON *dps = cJSON_GetObjectItem(json, "dps");
        if (dps) {
            // Process each DPS
            cJSON *dps_item = dps->child;
            while (dps_item) {
                int dps_id = atoi(dps_item->string);
                // Handle different data types
                if (cJSON_IsBool(dps_item)) {
                    bool value = cJSON_IsTrue(dps_item);
                    // Process boolean value
                } else if (cJSON_IsNumber(dps_item)) {
                    double value = dps_item->valuedouble;
                    // Process numeric value
                } else if (cJSON_IsString(dps_item)) {
                    char *value = dps_item->valuestring;
                    // Process string value
                }
                dps_item = dps_item->next;
            }
        }
        cJSON_Delete(json);
    }
}
```

## References

- Tasmota Tuya MCU implementation
- OpenBK7231T Tuya driver
- Community protocol analysis
- Tuya developer documentation (official)

