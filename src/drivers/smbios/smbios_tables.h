/* Interne SMBIOS Tabellen Datei */

#include <stdint.h>
#include <std/defs.h>
#include <std/stdlib.h>

// SMBIOS Entry Point Structure (32-bit)
struct smbios_entrypoint32 {
    char anchor[4];                     // Sollte "_SM_" sein
    uint8_t checksum;                   // Entry Point Checksum
    uint8_t length;                     // Entry Point Length
    uint8_t major_version;              // Major Version
    uint8_t minor_version;              // Minor Version
    uint16_t max_structure_size;        // Max Structure Size
    uint8_t entry_point_revision;       // Entry Point Revision
    char formatted_area[5];             // Formatted Area
    char intermediate_anchor[5];        // Sollte "_DMI_" sein
    uint8_t intermediate_checksum;      // Intermediate Checksum
    uint16_t structure_table_length;    // Structure Table Length
    uint32_t structure_table_address;   // Structure Table Address
    uint16_t number_of_structures;      // Number of Structures
    uint8_t bcd_revision;               // BCD Revision
} attr(packed);

// SMBIOS Entry Point Structure (64-bit)
struct smbios_entrypoint64 {
    char anchor[5];                     // Sollte "_SM3_" sein
    uint8_t checksum;                   // Entry Point Checksum
    uint8_t length;                     // Entry Point Length
    uint8_t major_version;              // Major Version
    uint8_t minor_version;              // Minor Version
    uint8_t docrev;                     // Document Revision
    uint8_t entry_point_revision;       // Entry Point Revision
    uint8_t reserved;                   // Reserved
    uint32_t structure_table_max_size;  // Structure Table Max Size
    uint64_t structure_table_address;   // Structure Table Address
} attr(packed);

// SMBIOS Structure Header (NICHT die Struktur selbst, nur der Header)
typedef struct smbios_struct_header {
    uint8_t type;                       // Structure Type
    uint8_t length;                     // Structure Length
    uint16_t handle;                    // Structure Handle
} attr(packed) _smbiosheader_t;

// SMBIOS Platform Information Structure (Type 0)
struct smbios_type0 {
    struct smbios_struct_header header; // Structure Header
    uint8_t vendor;                     // Vendor String Index
    uint8_t firmware_version;           // Firmware Version String Index
    uint16_t bios_starting_address;     // BIOS Starting Address Segment
    uint8_t firmware_release_date;      // Firmware Release Date String Index
    uint8_t firmware_rom_size;          // Firmware ROM Size
    uint64_t characteristics;           // Firmware Characteristics
    uint8_t characteristics_ext[2];     // Firmware Characteristics Extension Byte
    uint8_t firmware_major_release;     // Firmware Major Release
    uint8_t firmware_minor_release;     // Firmware Minor Release
    uint8_t embedded_controller_firmware_major_release; // Embedded Controller Firmware Major Release
    uint8_t embedded_controller_firmware_minor_release; // Embedded Controller Firmware Minor Release
    uint16_t ext_rom_size;              // Extended ROM Size
} attr(packed);

// SMBIOS System Information Structure (Type 1)
struct smbios_type1 {
    struct smbios_struct_header header; // Structure Header
    uint8_t manufacturer;               // Manufacturer String Index
    uint8_t product_name;               // Product Name String Index
    uint8_t version;                    // Version String Index
    uint8_t serial_number;              // Serial Number String Index
    uint8_t uuid[16];                   // UUID
    uint8_t wake_up_type;               // Wake-up Type
    uint8_t sku_number;                 // SKU Number String Index
    uint8_t family;                     // Family String Index
} attr(packed);

// SMBIOS Baseboard Information Structure (Type 2)
struct smbios_type2 {
    struct smbios_struct_header header; // Structure Header
    uint8_t manufacturer;               // Manufacturer String Index
    uint8_t product;                    // Product Name String Index
    uint8_t version;                    // Version String Index
    uint8_t serial_number;              // Serial Number String Index
    uint8_t asset_tag;                  // Asset Tag String Index
    uint8_t feature_flags;              // Feature Flags
    uint8_t location_in_chassis;        // Location in Chassis String Index
    uint16_t chassis_handle;            // Chassis Handle
    uint8_t board_type;                 // Board Type
    uint8_t number_of_contained_object_handles; // Number of Contained Object Handles
    uint16_t contained_object_handles[]; // Contained Object Handles (variable length von number_of_contained_object_handles)
} attr(packed);

// SMBIOS System Enclosure or Chassis Information Structure (Type 3)
struct smbios_type3 {
    struct smbios_struct_header header; // Structure Header
    uint8_t manufacturer;               // Manufacturer String Index
    uint8_t type;                       // Chassis Type
    uint8_t version;                    // Version String Index
    uint8_t serial_number;              // Serial Number String Index
    uint8_t asset_tag;                  // Asset Tag String Index
    uint8_t bootup_state;               // Boot-up State
    uint8_t power_supply_state;         // Power Supply State
    uint8_t thermal_state;              // Thermal State
    uint8_t security_status;            // Security Status
    uint32_t oem_defined;               // OEM-definend
    uint8_t height;                     // Height
    uint8_t number_of_power_cords;      // Number of Power Cords
    uint8_t contained_element_count;    // Contained Element Count
    uint8_t contained_element_record_length; // Contained Element Record Length
    uint8_t contained_element_records[]; // Contained Element Records (variable length von contained_element_count)
} attr(packed);

// Ende des System Enclosure oder Chassis Information Structure (Type 3)
struct smbios_type3_end {
    uint8_t sku_number;                     // SKU Number String Index
    uint8_t rack_type;                      // Rack Type
    uint8_t rack_height;                    // Rack Height
} attr(packed);

// SMBIOS Processor Information Structure (Type 4)
struct smbios_type4 {
    struct smbios_struct_header header;  // Structure Header
    uint8_t socket_designation;          // Socket Designation String Index
    uint8_t processor_type;              // Processor Type
    uint8_t processor_family;            // Processor Family
    uint8_t processor_manufacturer;      // Processor Manufacturer String Index
    uint8_t processor_id[8];             // Processor ID
    uint8_t processor_version;           // Processor Version String Index
    uint8_t voltage;                     // Voltage
    uint16_t external_clock;             // External Clock
    uint16_t max_speed;                  // Max Speed
    uint16_t current_speed;              // Current Speed
    uint8_t status;                      // Status
    uint8_t processor_upgrade;           // Processor Upgrade
    uint16_t l1_cache_handle;            // L1 Cache Handle
    uint16_t l2_cache_handle;            // L2 Cache Handle
    uint16_t l3_cache_handle;            // L3 Cache Handle
    uint8_t serial_number;               // Serial Number String Index
    uint8_t asset_tag;                   // Asset Tag String Index
    uint8_t part_number;                 // Part Number String Index
    uint8_t core_count;                  // Core Count
    uint8_t core_enabled;                // Core Enabled
    uint8_t thread_count;                // Thread Count
    uint16_t processor_characteristics;  // Processor Characteristics
    uint16_t processor_family2;          // Processor Family 2
    uint16_t core_count2;                // Core Count 2
    uint16_t core_enabled2;              // Core Enabled 2
    uint16_t thread_count2;              // Thread Count 2
    uint16_t thread_enabled;             // Thread Enabled 
} attr(packed);

// Typ 5 & 6 sind veraltet seit V2.1 und werden auf System die diesen Kernel ausführen nicht 
// vorkommen, daher werden diese Strukturen hier nicht definiert.

// SMBIOS Cache Information Structure (Type 7)
struct smbios_type7 {
    struct smbios_struct_header header;  // Structure Header
    uint8_t socket_designation;          // Socket Designation String Index
    uint8_t cache_configuration[2];      // Cache Configuration
    uint16_t maximum_cache_size;         // Maximum Cache Size
    uint16_t installed_cache_size;       // Installed Cache Size
    uint16_t supported_sram_type;        // Supported SRAM Type
    uint16_t current_sram_type;          // Current SRAM Type
    uint8_t cache_speed;                 // Cache Speed
    uint8_t error_correction_type;       // Error Correction Type
    uint8_t system_cache_type;           // System Cache Type
    uint8_t associativity;               // Associativity
    uint32_t maximum_cache_size2;        // Maximum Cache Size 2
    uint32_t installed_cache_size2;      // Installed Cache Size 2
} attr(packed);

// SMBIOS Port Connector Information Structure (Type 8)
struct smbios_type8 {
    struct smbios_struct_header header;  // Structure Header
    uint8_t internal_reference_designator; // Internal Reference Designator String Index
    uint8_t internal_connector_type;     // Internal Connector Type
    uint8_t external_reference_designator; // External Reference Designator String Index
    uint8_t external_connector_type;     // External Connector Type
    uint8_t port_type;                   // Port Type
} attr(packed);

// SMBIOS System Slots Information Structure (Type 9)
struct smbios_type9 {
    struct smbios_struct_header header;  // Structure Header
    uint8_t slot_designation;            // Slot Designation String Index
    uint8_t slot_type;                   // Slot Type
    uint8_t slot_data_bus_width;         // Slot Data Bus Width
    uint8_t current_usage;               // Current Usage
    uint8_t slot_length;                 // Slot Length
    uint16_t slot_id;                    // Slot ID
    uint8_t slot_characteristics1;       // Slot Characteristics 1
    uint8_t slot_characteristics2;       // Slot Characteristics 2
    uint16_t segment_group_number;       // Segment Group Number
    uint8_t bus_number;                  // Bus Number
    uint8_t device_function_number;      // Device/Function Number
    uint8_t data_bus_width;              // Data Bus Width
    uint8_t peer_group_count;            // Peer Group Count
    uint8_t peer_group_list[];           // Peer Group List (variable length von peer_group_count)
} attr(packed);

// SMBIOS System Slots Information Structure (Type 9) - End
struct smbios_type9_end {
    uint8_t slot_information;            // Slot Information
    uint8_t slot_physical_width;         // Slot Physical Width
    uint8_t slot_physical_length;        // Slot Physical Length
    uint16_t slot_pitch;                 // Slot Pitch
    uint8_t slot_heights;                // Slot Heights
} attr(packed);

// SMBIOS Onboard Devices Extended Information Structure (Type 10) ist veraltet
// seit V2.6 und wird wahrscheinlich auf Systemen die diesen Kernel ausführen nicht vorkommen, daher wird diese Struktur hier nicht definiert.

// SMBIOS OEM Strings Structure (Type 11)
struct smbios_type11 {
    struct smbios_struct_header header;  // Structure Header
    uint8_t count;                       // Count of Strings
} attr(packed);

// SMBIOS System Configuration Options Structure (Type 12)
struct smbios_type12 {
    struct smbios_struct_header header;  // Structure Header
    uint8_t count;                       // Count of Strings
} attr(packed);

// SMBIOS BIOS Language Information Structure (Type 13)
struct smbios_type13 {
    struct smbios_struct_header header;  // Structure Header
    uint8_t installable_languages;       // Number of Installable Languages
    uint8_t flags;                       // Flags
    uint8_t reserved[15];                // Reserved
    uint8_t current_language;            // Current Language String Index
} attr(packed);

// SMBIOS Group Associations Structure (Type 14) Item
struct smbios_type14_item {
    uint8_t item_type;                   // Item Type
    uint16_t item_handle;                // Item Handle
} attr(packed);

// SMBIOS Group Associations Structure (Type 14)
struct smbios_type14 {
    struct smbios_struct_header header;  // Structure Header
    uint8_t group_name;                  // Group Name String Index
    struct smbios_type14_item items[];   // Items (variable length)
} attr(packed);

// SMBIOS System Event Log Structure (Type 15)
struct smbios_type15 {
    struct smbios_struct_header header;  // Structure Header
    uint16_t log_area_length;            // Log Area Length
    uint16_t log_header_start_offset;    // Log Header Start Offset
    uint16_t log_data_start_offset;      // Log Data Start Offset
    uint8_t access_method;               // Access Method
    uint8_t log_status;                  // Log Status
    uint32_t log_change_token;           // Log Change Token
    uint32_t access_method_address;      // Access Method Address
    uint8_t log_header_format;           // Log Header Format
    uint8_t number_of_supported_log_type_descriptors; // Number of Supported Log Type Descriptors
    uint8_t length_of_each_log_type_descriptor; // Length of Each Log Type Descriptor
    uint8_t log_type_descriptors[];      // Log Type Descriptors (variable length von number_of_supported_log_type_descriptors)
} attr(packed);

// SMBIOS Physical Memory Array Structure (Type 16)
struct smbios_type16 {
    struct smbios_struct_header header;  // Structure Header
    uint8_t location;                    // Location
    uint8_t use;                         // Use
    uint8_t memory_error_correction;     // Memory Error Correction
    uint32_t maximum_capacity;           // Maximum Capacity
    uint16_t memory_error_information_handle; // Memory Error Information Handle
    uint16_t number_of_memory_devices;   // Number of Memory Devices
    uint64_t extended_maximum_capacity;  // Extended Maximum Capacity
} attr(packed);

// SMBIOS Memory Device Structure (Type 17)
struct smbios_type17 {
    struct smbios_struct_header header;  // Structure Header
    uint16_t physical_memory_array_handle;// Physical Memory Array Handle
    uint16_t memory_error_information_handle; // Memory Error Information Handle
    uint16_t total_width;                // Total Width
    uint16_t data_width;                 // Data Width
    uint16_t size;                       // Size
    uint8_t form_factor;                 // Form Factor
    uint8_t device_set;                  // Device Set
    uint8_t device_locator;              // Device Locator String Index
    uint8_t bank_locator;                // Bank Locator String Index
    uint8_t memory_type;                 // Memory Type
    uint16_t type_detail;                // Type Detail
    uint16_t speed;                      // Speed
    uint8_t manufacturer;                // Manufacturer String Index
    uint8_t serial_number;               // Serial Number String Index
    uint8_t asset_tag;                   // Asset Tag String Index
    uint8_t part_number;                 // Part Number String Index
    uint8_t attributes;                  // Attributes
    uint32_t extended_size;              // Extended Size
    uint16_t configured_memory_speed;    // Configured Memory Speed
    uint16_t minimum_voltage;            // Minimum Voltage
    uint16_t maximum_voltage;            // Maximum Voltage
    uint16_t configured_voltage;         // Configured Voltage
    uint8_t memory_technology;           // Memory Technology
    uint16_t memory_operating_mode_capability; // Memory Operating Mode Capability
    uint8_t firmware_version;            // Firmware Version
    uint16_t module_manufacturer_id;     // Module Manufacturer ID
    uint16_t module_product_id;          // Module Product ID
    uint16_t memory_subsystem_controller_manufacturer_id; // Memory Subsystem Controller Manufacturer ID
    uint16_t memory_subsystem_controller_product_id; // Memory Subsystem Controller Product ID
    uint64_t non_volatile_size;          // Non-Volatile Size
    uint64_t volatile_size;              // Volatile Size
    uint64_t cache_size;                 // Cache Size
    uint64_t logical_size;               // Logical Size
    uint32_t extended_speed;             // Extended Speed
    uint32_t extended_configured_memory_speed; // Extended Configured Memory Speed
    uint16_t pmic0_manufacturer_id;      // PMIC0 Manufacturer ID
    uint16_t pmic0_revision_number;      // PMIC0 Revision ID
    uint16_t rcd_manufacturer_id;        // RCD Manufacturer ID
    uint16_t rcd_revision_number;        // RCD Revision ID
} attr(packed);

// SMBIOS Memory Error Information Structure (Type 18)
struct smbios_type18 {
    struct smbios_struct_header header;  // Structure Header
    uint8_t error_type;                  // Error Type
    uint8_t error_granularity;           // Error Granularity
    uint8_t error_operation;             // Error Operation
    uint32_t vendor_syndrome;            // Vendor Syndrome
    uint32_t memory_array_address;       // Memory Array Address
    uint32_t device_address;             // Device Address
    uint32_t resolution;                 // Resolution
} attr(packed);

// SMBIOS Memory Array Mapped Address Structure (Type 19)
struct smbios_type19 {
    struct smbios_struct_header header;  // Structure Header
    uint32_t starting_address;           // Starting Address
    uint32_t ending_address;             // Ending Address
    uint16_t memory_array_handle;        // Memory Array Handle
    uint8_t partition_width;             // Partition Width
    uint64_t extended_starting_address;  // Extended Starting Address
    uint64_t extended_ending_address;    // Extended Ending Address
} attr(packed);

// SMBIOS Memory Device Mapped Address Structure (Type 20)
struct smbios_type20 {
    struct smbios_struct_header header;  // Structure Header
    uint32_t starting_address;           // Starting Address
    uint32_t ending_address;             // Ending Address
    uint16_t memory_device_handle;       // Memory Device Handle
    uint16_t memory_array_mapped_address_handle; // Memory Array Mapped Address Handle
    uint8_t partition_row_position;      // Partition Row Position
    uint8_t interleave_position;         // Interleave Position
    uint8_t interleaved_data_depth;      // Interleaved Data Depth
    uint64_t extended_starting_address;  // Extended Starting Address
    uint64_t extended_ending_address;    // Extended Ending Address
} attr(packed);

// SMBIOS Built-in Pointing Device Structure (Type 21)
struct smbios_type21 {
    struct smbios_struct_header header;  // Structure Header
    uint8_t type;                        // Type
    uint8_t interface;                   // Interface
    uint8_t number_of_buttons;           // Number of Buttons
} attr(packed);

// SMBIOS Portable Battery Structure (Type 22)
struct smbios_type22 {
    struct smbios_struct_header header;  // Structure Header
    uint8_t location;                    // Location String Index
    uint8_t manufacturer;                // Manufacturer String Index
    uint8_t manufacture_date;            // Manufacture Date String Index
    uint8_t serial_number;               // Serial Number String Index
    uint8_t device_name;                 // Device Name String Index
    uint8_t device_chemistry;            // Device Chemistry String Index
    uint16_t design_capacity;            // Design Capacity
    uint16_t design_voltage;             // Design Voltage
    uint8_t sbds_version;                // SBDS Version String Index
    uint8_t maximum_error_in_battery_data; // Maximum Error in Battery Data
    uint16_t sbds_serial_number;         // SBDS Serial Number
    uint16_t sbds_manufacture_date;      // SBDS Manufacture Date
    uint8_t sbds_device_chemistry;       // SBDS Device Chemistry String Index
    uint8_t design_capacity_multiplier;  // Design Capacity Multiplier
    uint32_t oem_specific;               // OEM-specific
} attr(packed);

// SMBIOS System Reset Structure (Type 23)
struct smbios_type23 {
    struct smbios_struct_header header;  // Structure Header
    uint8_t capabilities;                // Capabilities
    uint16_t reset_count;                // Reset Count
    uint16_t reset_limit;                // Reset Limit
    uint16_t timer_interval;             // Timer Interval
    uint16_t timeout;                    // Timeout
} attr(packed);

// SMBIOS Hardware Security Structure (Type 24)
struct smbios_type24 {
    struct smbios_struct_header header;  // Structure Header
    uint8_t hardware_security_settings; // Hardware Security Settings
} attr(packed);

// SMBIOS System Power Controls Structure (Type 25)
struct smbios_type25 {
    struct smbios_struct_header header;     // Structure Header
    uint8_t next_scheduled_power_on_month;  // Next Scheduled Power-on Month
    uint8_t next_scheduled_power_on_day;    // Next Scheduled Power-on Day
    uint8_t next_scheduled_power_on_hour;   // Next Scheduled Power-on Hour
    uint8_t next_scheduled_power_on_minute; // Next Scheduled Power-on Minute
    uint8_t next_scheduled_power_on_second; // Next Scheduled Power-on Second
} attr(packed);

// SMBIOS Voltage Probe Structure (Type 26)
struct smbios_type26 {
    struct smbios_struct_header header;  // Structure Header
    uint8_t description;                 // Description String Index
    uint8_t location_and_status;         // Location String Index
    uint16_t maximum_value;              // Maximum Value
    uint16_t minimum_value;              // Minimum Value
    uint16_t resolution;                 // Resolution
    uint16_t tolerance;                  // Tolerance
    uint16_t accuracy;                   // Accuracy
    uint32_t oem_defined;                // OEM-defined
    uint16_t nominal_value;              // Nominal Value
} attr(packed);

// SMBIOS Cooling Device Structure (Type 27)
struct smbios_type27 {
    struct smbios_struct_header header;  // Structure Header
    uint16_t temperature_probe_handle;   // Temperature Probe Handle
    uint8_t device_type_and_status;      // Device Type and Status
    uint8_t cooling_unit_group;          // Cooling Unit Group
    uint32_t oem_defined;                // OEM-defined
    uint16_t nominal_speed;              // Nominal Speed
    uint8_t description;                 // Description String Index
} attr(packed);

// SMBIOS Temperature Probe Structure (Type 28)
struct smbios_type28 {
    struct smbios_struct_header header;  // Structure Header
    uint8_t description;                 // Description String Index
    uint8_t location_and_status;         // Location String Index
    uint16_t maximum_value;              // Maximum Value
    uint16_t minimum_value;              // Minimum Value
    uint16_t resolution;                 // Resolution
    uint16_t tolerance;                  // Tolerance
    uint16_t accuracy;                   // Accuracy
    uint32_t oem_defined;                // OEM-defined
    uint16_t nominal_value;              // Nominal Value
} attr(packed);

// SMBIOS Electric Current Probe (Type 29)
struct smbios_type29 {
    struct smbios_struct_header header; // Structure Header
    uint8_t description;                // Description String Index
    uint8_t location_and_status;        // Location String Index
    uint16_t maximum_value;             // Maximum Value
    uint16_t minimum_value;             // Minimum Value
    uint16_t resolution;                // Resolution
    uint16_t tolerance;                 // Tolerance
    uint16_t accuracy;                  // Accuracy
    uint32_t oem_defined;               // OEM-defined
    uint16_t nominal_value;             // Nominal Value
} attr(packed);

// SMBIOS Out-of-Band Remote Access Structure (Type 30)
struct smbios_type30 {
    struct smbios_struct_header header; // Structure Header
    uint8_t manufacturer;               // Manufacturer String Index
    uint8_t connections;                // Connections
} attr(packed);

// SMBIOS Boot Integrity Services Entry Point Structure (Type 31) ist
// den BIS Vorbehalten und wird deswegen nicht definiert.

// SMBIOS System Boot Information Structure (Type 32)
struct smbios_type32 {
    struct smbios_struct_header header; // Structure Header
    uint8_t reserved[6];                // Reserved
    uint8_t boot_status[];              // Boot Status (Length-10 bytes)
} attr(packed);

// SMBIOS 64-bit Memory Error Information Structure (Type 33)
struct smbios_type33 {
    struct smbios_struct_header header; // Structure Header
    uint8_t error_type;                 // Error Type
    uint8_t error_granularity;          // Error Granularity
    uint8_t error_operation;            // Error Operation
    uint32_t vendor_syndrome;           // Vendor Syndrome
    uint64_t memory_array_address;      // Memory Array Address
    uint64_t device_address;            // Device Address
    uint32_t resolution;                // Resolution
} attr(packed);

// SMBIOS Management Device Structure (Type 34)
struct smbios_type34 {
    struct smbios_struct_header header; // Structure Header
    uint8_t description;                // Description String Index
    uint8_t type;                       // Type
    uint32_t address;                   // Address
    uint8_t address_type;               // Address Type
} attr(packed);

// SMBIOS Management Device Component Structure (Type 35)
struct smbios_type35 {
    struct smbios_struct_header header; // Structure Header
    uint8_t description;                // Description String Index
    uint16_t management_device_handle;  // Management Device Handle
    uint16_t component_handle;          // Component Handle
    uint16_t threshold_handle;          // Threshold Handle
} attr(packed);

// SMBIOS Management Device Threshold Data Structure (Type 36)
struct smbios_type36 {
    struct smbios_struct_header header; // Structure Header
    uint16_t lower_threshold_non_critical; // Lower Threshold Non-critical
    uint16_t upper_threshold_non_critical; // Upper Threshold Non-critical
    uint16_t lower_threshold_critical;  // Lower Threshold Critical
    uint16_t upper_threshold_critical;  // Upper Threshold Critical
    uint16_t lower_threshold_non_recoverable; // Lower Threshold Non-recoverable
    uint16_t upper_threshold_non_recoverable; // Upper Threshold Non-recoverable
} attr(packed);

// SMBIOS Memory Channel Structure (Type 37) Item
struct smbios_type37_item {
    uint8_t memory_device_load;         // Memory Device Load
    uint16_t memory_device_handle;      // Memory Device Handle
} attr(packed);

// SMBIOS Memory Channel (Type 37)
struct smbios_type37 {
    struct smbios_struct_header header; // Structure Header
    uint8_t channel_type;               // Channel Type
    uint8_t maximum_channel_load;       // Maximum Channel Load
    uint8_t memory_device_count;        // Memory Device Count
    uint8_t memory1_device_load;        // Memory1 Device Load
    uint16_t memory_device1_handle;      // Memory Device1 Handle
    struct smbios_type37_item memory_devices[]; // Memory Device Loads (variable length von memory_device_count)
} attr(packed);

// SMBIOS IPMI Device Information Structure (Type 38)
struct smbios_type38 {
    struct smbios_struct_header header; // Structure Header
    uint8_t interface_type;             // Interface Type
    uint8_t ipmi_specification_revision;// IPMI Specification Revision
    uint8_t i2c_target_address;         // I2C Target Address
    uint8_t nv_storage_device_address;  // NV Storage Device Address
    uint64_t base_address;              // Base Address
    uint8_t base_address_modifier;      // Base Address Modifier
    uint8_t interrupt_number;           // Interrupt Number
} attr(packed);

// SMBIOS System Power Supply Structure (Type 39)
struct smbios_type39 {
    struct smbios_struct_header header; // Structure Header
    uint8_t power_unit_group;           // Power Unit Group
    uint8_t location;                   // Location String Index
    uint8_t device_name;                // Device Name String Index
    uint8_t manufacturer;               // Manufacturer String Index
    uint8_t serial_number;              // Serial Number String Index
    uint8_t asset_tag;                  // Asset Tag String Index
    uint8_t model_part_number;          // Model Part Number String Index
    uint8_t revision_level;             // Revision Level String Index
    uint16_t max_power_capacity;        // Max Power Capacity
    uint16_t power_supply_characteristics; // Power Supply Characteristics
    uint16_t input_voltage_probe_handle; // Input Voltage Probe Handle
    uint16_t cooling_device_handle;     // Cooling Device Handle
    uint16_t input_current_probe_handle; // Input Current Probe Handle
} attr(packed);

// SMBIOS Additional Information Structure (Type 40) Header Item
struct smbios_type40_item {
    uint8_t length;                     // Length of the Additional Information Entry
    uint16_t referenced_handle;         // Referenced Handle
    uint8_t references_offset;         // Referenced Offset
    uint8_t string;
} attr(packed);

// SMBIOS Additional Information Structure (Type 40) (Parsing der Einträge muss Code machen, da die Einträge variabel sind)
struct smbios_type40 {
    struct smbios_struct_header header; // Structure Header
    uint8_t number_of_additional_information_entries; // Number of Additional Information Entries
} attr(packed);

// SMBIOS Onboard Devices Extended Information Structure (Type 41)
struct smbios_type41 {
    struct smbios_struct_header header; // Structure Header
    uint8_t reference_designation;      // Reference Designation String Index
    uint8_t device_type;                // Device Type
    uint8_t device_type_instance;       // Device Type Instance
    uint16_t segment_group_number;      // Segment Group Number
    uint8_t bus_number;                 // Bus Number
    uint8_t device_function_number;     // Device/Function Number
} attr(packed);

// SMBIOS Management Controller Host Interface Structure (Type 42)
struct smbios_type42 {
    struct smbios_struct_header header; // Structure Header
    uint8_t interface_type;             // Interface Type
    uint8_t interface_type_specific_data_length; // Interface Type Specific Data Length
    uint8_t interface_type_specific_data[]; // Interface Type Specific Data (variable length von interface_type_specific_data_length)
} attr(packed);

// SMBIOS Management Controller Host Interface Structure (Type 42) - End
struct smbios_type42_end {
    uint8_t number_of_protocol_records; // Number of Protocol Records
    uint8_t protocol_records[];         // Protocol Records (variable length von number_of_protocol_records)
} attr(packed);

// SMBIOS TPM Device Structure (Type 43)
struct smbios_type43 {
    struct smbios_struct_header header; // Structure Header
    uint8_t vendor_id[4];               // Vendor ID String Index
    uint8_t major_spec_version;         // Major Spec Version
    uint8_t minor_spec_version;         // Minor Spec Version
    uint32_t firmware_version1;         // Firmware Version 1
    uint32_t firmware_version2;         // Firmware Version 2
    uint8_t description;                // Description String Index
    uint64_t characteristics;           // Characteristics
    uint32_t oem_defined;                // OEM-defined
} attr(packed);

// SMBIOS OEM-specific Structure (Type 44) ist nicht wirklich wichtig

// SMBIOS Firmware Inventory Information Structure (Type 45)
struct smbios_type45 {
    struct smbios_struct_header header; // Structure Header
    uint8_t firmware_component_name;          // Firmware Component Name String Index
    uint8_t firmware_version;                 // Firmware Version String Index
    uint8_t firmware_version_format;          // Firmware Version Format
    uint8_t firmware_id;                      // Firmware ID String Index
    uint8_t firmware_id_format;               // Firmware ID Format
    uint8_t firmware_release_date;            // Firmware Release Date String Index
    uint8_t manufacturer;                     // Manufacturer String Index
    uint8_t lowest_supported_firmware_version;// Lowest Supported Firmware Version String Index
    uint64_t image_size;                      // Image Size
    uint16_t characteristics;                 // Characteristics
    uint8_t number_of_associated_components;  // Number of Associated Components
    uint16_t associated_components[];         // Associated Components (variable length von number_of_ass
} attr(packed);

// SMBIOS String property ID (Type 46)
struct smbios_type46 {
    struct smbios_struct_header header; // Structure Header
    uint16_t property_id;               // Property Name String Index
    uint8_t property_value;             // Property Value String Index
    uint16_t parent_handle;                // Parent Handle
} attr(packed);

// SMBIOS Inactive (Type 127) Structure ist einfach nur ein Marker, dass die Struktur nicht aktiv ist und wird daher nicht definiert.

// SMBIOS End-of-Table (Type 127) Structure ist ebenfalls nur ein Marker, dass die Struktur das Ende der Tabelle markiert und wird daher nicht definiert.