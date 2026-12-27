# The following lines of boilerplate have to be in your project's
# CMakeLists in this exact order for cmake to work correctly
cmake_minimum_required(VERSION 3.16)

# Add this line to disable the specific warning
add_compile_options(-Wno-missing-field-initializers)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
# "Trim" the build. Include the minimal set of components, main, and anything it depends on.
idf_build_set_property(MINIMAL_BUILD ON)

set(PROJECT_VER "2.6.1")
project(xiaozhi)

# Use full scans and prefer the saved first network when several APs are available.
idf_component_get_property(wlib 78__esp-wifi-connect COMPONENT_LIB)
idf_component_get_property(wdir 78__esp-wifi-connect COMPONENT_DIR)
get_target_property(ws ${wlib} SOURCES)
list(FILTER ws EXCLUDE REGEX "(^|/)wifi_station[.]cc$")
file(READ "${wdir}/wifi_station.cc" src)
string(REPLACE "if (use_saved_channels_scan_)" "if (false)" src "${src}")
string(REPLACE "connect_queue_.push_back(record);" "if (it == ssid_list.begin() && (connect_queue_.empty() || connect_queue_.front().ssid != record.ssid)) connect_queue_.insert(connect_queue_.begin(),record); else connect_queue_.push_back(record);" src "${src}")
# Try at most two distinct radios for the generic fallback SSID per scan.
string(REPLACE "if (it != ssid_list.end()) {" "if (it != ssid_list.end()) { if (it->ssid == \"device\" && std::count_if(connect_queue_.begin(),connect_queue_.end(),[](const auto& q){ return q.ssid == \"device\"; }) >= 2) continue;" src "${src}")
string(REPLACE "if (remember_bssid_) {" "if (remember_bssid_ || ap_record.ssid == \"device\") {" src "${src}")
string(REPLACE "this_->reconnect_count_ < MAX_RECONNECT_COUNT" "this_->reconnect_count_ < (this_->ssid_ == \"device\" ? 0 : 2)" src "${src}")
# Keep the station connection queue independent of screen-initiated scans.
string(REPLACE "this_->HandleScanResult();" "extern bool ama_manual_scan(); if (!ama_manual_scan()) this_->HandleScanResult();" src "${src}")
string(REPLACE "esp_wifi_scan_get_ap_records(&ap_num, ap_records);" "esp_wifi_scan_get_ap_records(&ap_num, ap_records); extern void ama_scan_cache(wifi_ap_record_t*, uint16_t); ama_scan_cache(ap_records,ap_num);" src "${src}")
file(WRITE "${CMAKE_BINARY_DIR}/ama_station.cc" "${src}")
list(APPEND ws "${CMAKE_BINARY_DIR}/ama_station.cc")
set_property(TARGET ${wlib} PROPERTY SOURCES "${ws}")
