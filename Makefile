CC ?= cc
CFLAGS ?= -O2
WARN = -std=c11 -pedantic -Wall -Wextra -Werror
BUILD = build-host
.PHONY: test test-sanitize clean
test: $(BUILD)/test_service_view $(BUILD)/test_virtual_apps $(BUILD)/test_library $(BUILD)/test_scan $(BUILD)/test_library_config $(BUILD)/test_session $(BUILD)/test_menu_view $(BUILD)/test_appearance $(BUILD)/test_launch $(BUILD)/test_library_view $(BUILD)/test_raster $(BUILD)/test_mixer $(BUILD)/test_game_library $(BUILD)/test_update_center $(BUILD)/test_organization $(BUILD)/test_installed_titles $(BUILD)/test_system_status $(BUILD)/test_icon_metadata $(BUILD)/test_audio_preferences $(BUILD)/test_layout_config $(BUILD)/test_nup_metadata $(BUILD)/test_pointer_input $(BUILD)/test_background $(BUILD)/test_music_source $(BUILD)/test_sd_fallback $(BUILD)/test_config_fat_replace $(BUILD)/test_home_view $(BUILD)/test_menu_r36 $(BUILD)/test_folder_card_art $(BUILD)/test_nine_block_folders $(BUILD)/test_folder_antialias $(BUILD)/test_polished_art $(BUILD)/test_museum_articles $(BUILD)/test_raster_sampling $(BUILD)/test_accessibility $(BUILD)/test_controls_tutorial $(BUILD)/test_search $(BUILD)/test_virtual_folders $(BUILD)/test_artwork_cache $(BUILD)/test_background_worker $(BUILD)/test_background_worker_real $(BUILD)/test_async_scan $(BUILD)/test_navigation_state $(BUILD)/test_raster_glyph_cache $(BUILD)/test_home_placement $(BUILD)/test_file_browser $(BUILD)/test_diagnostics $(BUILD)/test_cartridge $(BUILD)/test_icon_state $(BUILD)/test_system_icons $(BUILD)/test_home_placement_view $(BUILD)/test_pointer_drag $(BUILD)/test_title_catalog $(BUILD)/test_catalog_cover $(BUILD)/test_quick_startup $(BUILD)/test_raster_japanese $(BUILD)/test_raster_perf $(BUILD)/test_system_temperature $(BUILD)/test_raster_worker $(BUILD)/test_raster_worker_native $(BUILD)/test_brerun_association $(BUILD)/test_icon_observer $(BUILD)/test_home_toolbar $(BUILD)/test_direct_drag $(BUILD)/test_discovery_r41 $(BUILD)/test_plugins_switch2 $(BUILD)/test_file_ops $(BUILD)/test_file_ops_fat $(BUILD)/test_file_ops_panel $(BUILD)/test_cpu_metrics $(BUILD)/test_cpu_native $(BUILD)/test_rom_catalog $(BUILD)/test_rom_view $(BUILD)/test_developer_overlay $(BUILD)/test_pc_runtime $(BUILD)/test_pc_runtime_worker $(BUILD)/test_time_capsule $(BUILD)/test_visual_qa $(BUILD)/test_local_update $(BUILD)/test_local_update_native_guard $(BUILD)/plaza_updatectl
	./$(BUILD)/test_service_view
	./$(BUILD)/test_virtual_apps
	./$(BUILD)/test_library
	./$(BUILD)/test_scan
	./$(BUILD)/test_library_config
	./$(BUILD)/test_session
	./$(BUILD)/test_menu_view
	./$(BUILD)/test_appearance
	./$(BUILD)/test_launch
	./$(BUILD)/test_library_view
	./$(BUILD)/test_raster
	./$(BUILD)/test_mixer
	./$(BUILD)/test_game_library
	./$(BUILD)/test_update_center
	./$(BUILD)/test_organization
	./$(BUILD)/test_installed_titles
	./$(BUILD)/test_system_status
	./$(BUILD)/test_icon_metadata
	./$(BUILD)/test_audio_preferences
	./$(BUILD)/test_layout_config
	./$(BUILD)/test_nup_metadata
	./$(BUILD)/test_pointer_input
	./$(BUILD)/test_background
	./$(BUILD)/test_music_source
	./$(BUILD)/test_sd_fallback
	./$(BUILD)/test_home_view
	./$(BUILD)/test_config_fat_replace
	./$(BUILD)/test_menu_r36
	./$(BUILD)/test_folder_card_art
	./$(BUILD)/test_nine_block_folders
	./$(BUILD)/test_folder_antialias
	./$(BUILD)/test_polished_art
	./$(BUILD)/test_museum_articles
	./$(BUILD)/test_raster_sampling parallel
	./$(BUILD)/test_accessibility
	./$(BUILD)/test_controls_tutorial
	./$(BUILD)/test_search
	./$(BUILD)/test_virtual_folders
	./$(BUILD)/test_artwork_cache
	./$(BUILD)/test_background_worker
	./$(BUILD)/test_background_worker_real
	./$(BUILD)/test_async_scan
	./$(BUILD)/test_navigation_state
	./$(BUILD)/test_raster_glyph_cache
	./$(BUILD)/test_home_placement
	./$(BUILD)/test_file_browser
	./$(BUILD)/test_diagnostics
	./$(BUILD)/test_cartridge
	./$(BUILD)/test_icon_state
	./$(BUILD)/test_system_icons
	./$(BUILD)/test_home_placement_view
	./$(BUILD)/test_pointer_drag
	./$(BUILD)/test_title_catalog
	./$(BUILD)/test_catalog_cover
	./$(BUILD)/test_quick_startup
	./$(BUILD)/test_raster_japanese
	./$(BUILD)/test_raster_perf 12 parallel
	./$(BUILD)/test_system_temperature
	./$(BUILD)/test_raster_worker
	./$(BUILD)/test_raster_worker_native
	./$(BUILD)/test_brerun_association
	./$(BUILD)/test_icon_observer
	./$(BUILD)/test_home_toolbar
	./$(BUILD)/test_direct_drag
	$(MAKE) test-drag-visual
	./$(BUILD)/test_discovery_r41
	./$(BUILD)/test_plugins_switch2
	./$(BUILD)/test_rom_catalog
	./$(BUILD)/test_rom_view
	./$(BUILD)/test_file_ops
	./$(BUILD)/test_file_ops_fat
	./$(BUILD)/test_file_ops_panel
	./$(BUILD)/test_cpu_metrics
	./$(BUILD)/test_cpu_native
	./$(BUILD)/test_developer_overlay
	./$(BUILD)/test_pc_runtime
	./$(BUILD)/test_pc_runtime_worker
	./$(BUILD)/test_time_capsule
	./$(BUILD)/test_visual_qa
	./$(BUILD)/test_local_update
	./$(BUILD)/test_local_update_native_guard
	python3 tests/test_update_interop.py
	python3 tests/test_audio_timing.py
	$(MAKE) test-local-player
	$(MAKE) test-stream-handoff
	python3 tests/test_installed_ns.py
	python3 tests/test_native_smoke.py
	python3 tests/test_native_graphics.py
	python3 tests/test_device_package.py
$(BUILD)/test_library: src/core/library.c src/core/library.h tests/test_library.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core src/core/library.c tests/test_library.c -o $@
$(BUILD)/test_scan: src/core/library.c src/core/library.h src/discovery/scan.c src/discovery/nro_metadata.c src/discovery/nup_metadata.c src/core/sha256.c src/discovery/scan.h tests/test_scan.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core -Isrc/discovery src/core/library.c src/discovery/scan.c src/discovery/nro_metadata.c src/discovery/nup_metadata.c src/core/sha256.c tests/test_scan.c -o $@
$(BUILD)/test_library_config: src/core/library.c src/core/library.h tests/test_library_config.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core src/core/library.c tests/test_library_config.c -o $@
$(BUILD)/test_session: src/core/library.c src/core/library.h src/discovery/scan.c src/discovery/nro_metadata.c src/discovery/nup_metadata.c src/core/sha256.c src/discovery/scan.h src/app/session.c src/app/session.h tests/test_session.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core -Isrc/discovery -Isrc/app src/core/library.c src/discovery/scan.c src/discovery/nro_metadata.c src/discovery/nup_metadata.c src/core/sha256.c src/app/session.c tests/test_session.c -o $@
$(BUILD)/test_menu_view: src/ui/menu_view.c src/ui/menu_view.h tests/test_menu_view.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/ui src/ui/menu_view.c tests/test_menu_view.c -o $@
$(BUILD)/test_appearance: src/ui/menu_view.c src/ui/menu_view.h src/ui/appearance.c src/ui/appearance.h tests/test_appearance.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/ui src/ui/menu_view.c src/ui/appearance.c tests/test_appearance.c -o $@
$(BUILD)/test_launch: src/core/library.c src/core/library.h src/discovery/scan.c src/discovery/nro_metadata.c src/discovery/nup_metadata.c src/core/sha256.c src/discovery/scan.h src/app/session.c src/app/session.h src/app/launch.c src/app/launch.h tests/test_launch.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core -Isrc/discovery -Isrc/app src/core/library.c src/discovery/scan.c src/discovery/nro_metadata.c src/discovery/nup_metadata.c src/core/sha256.c src/app/session.c src/app/launch.c tests/test_launch.c -o $@
$(BUILD)/test_library_view: src/core/library.c src/app/library_view.c src/app/virtual_apps.c tests/test_library_view.c src/core/library.h src/app/library_view.h
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core -Isrc/app -Isrc/discovery src/core/library.c src/app/library_view.c src/app/virtual_apps.c tests/test_library_view.c -o $@
$(BUILD)/test_raster: src/ui/menu_view.c src/ui/appearance.c src/ui/raster.c tests/test_raster.c src/ui/raster.h src/ui/plaza_font.inc src/ui/menu_view.h src/ui/appearance.h
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/ui src/ui/menu_view.c src/ui/appearance.c src/ui/raster.c tests/test_raster.c -o $@
$(BUILD)/test_mixer: src/audio/mixer.c tests/test_mixer.c src/audio/mixer.h
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/audio src/audio/mixer.c tests/test_mixer.c -o $@
$(BUILD)/test_game_library: src/core/library.c src/discovery/scan.c src/discovery/nro_metadata.c src/discovery/nup_metadata.c src/core/sha256.c src/app/session.c src/app/launch.c src/app/library_view.c src/app/virtual_apps.c tests/test_game_library.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core -Isrc/app -Isrc/discovery src/core/library.c src/discovery/scan.c src/discovery/nro_metadata.c src/discovery/nup_metadata.c src/core/sha256.c src/app/session.c src/app/launch.c src/app/library_view.c src/app/virtual_apps.c tests/test_game_library.c -o $@
$(BUILD)/test_update_center: src/app/update_center.c src/app/release_check.c src/app/release_transport.c src/ui/update_view.c src/ui/menu_view.c tests/test_update_center.c src/app/update_center.h src/ui/update_view.h
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/app -Isrc/ui src/app/update_center.c src/app/release_check.c src/app/release_transport.c src/ui/update_view.c src/ui/menu_view.c tests/test_update_center.c -o $@
$(BUILD)/test_organization: src/core/library.c src/app/library_view.c src/app/virtual_apps.c src/app/organization.c src/ui/menu_view.c src/ui/organization_view.c src/ui/icon_override.c src/core/sha256.c tests/test_organization.c src/app/organization.h src/ui/organization_view.h
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core -Isrc/app -Isrc/discovery -Isrc/ui src/core/library.c src/app/library_view.c src/app/virtual_apps.c src/app/organization.c src/ui/menu_view.c src/ui/organization_view.c src/ui/icon_override.c src/core/sha256.c tests/test_organization.c -o $@
$(BUILD)/test_installed_titles: src/core/library.c src/app/installed_titles.c tests/test_installed_titles.c src/app/installed_titles.h src/core/library.h
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core -Isrc/app src/core/library.c src/app/installed_titles.c tests/test_installed_titles.c -o $@
$(BUILD)/test_system_status: src/app/system_status.c src/ui/system_view.c src/ui/menu_view.c tests/test_system_status.c src/app/system_status.h src/ui/system_view.h
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/app -Isrc/ui src/app/system_status.c src/ui/system_view.c src/ui/menu_view.c tests/test_system_status.c -o $@
$(BUILD)/test_icon_metadata: src/core/library.c src/discovery/nro_metadata.c src/ui/icon_decode.c src/ui/icon_cache.c src/ui/icon_override.c src/core/sha256.c src/ui/menu_view.c src/ui/raster.c tests/test_icon_metadata.c third_party/stb/stb_image.h tests/icon_fixtures.h
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core -Isrc/discovery -Isrc/ui src/core/library.c src/discovery/nro_metadata.c src/ui/icon_decode.c src/ui/icon_cache.c src/ui/icon_override.c src/core/sha256.c src/ui/menu_view.c src/ui/raster.c tests/test_icon_metadata.c -o $@
$(BUILD)/test_audio_preferences: src/audio/preferences.c src/ui/audio_view.c src/ui/menu_view.c tests/test_audio_preferences.c src/audio/preferences.h src/audio/device.h
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/audio -Isrc/ui src/audio/preferences.c src/ui/audio_view.c src/ui/menu_view.c tests/test_audio_preferences.c -o $@
$(BUILD)/test_layout_config: src/ui/menu_view.c src/ui/layout_config.c tests/test_layout_config.c src/ui/layout_config.h src/ui/menu_view.h
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/ui src/ui/menu_view.c src/ui/layout_config.c tests/test_layout_config.c -o $@
$(BUILD)/test_nup_metadata: src/core/library.c src/core/sha256.c src/discovery/scan.c src/discovery/nro_metadata.c src/discovery/nup_metadata.c tests/test_nup_metadata.c src/discovery/nup_metadata.h src/core/sha256.h tests/icon_fixtures.h
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core -Isrc/discovery src/core/library.c src/core/sha256.c src/discovery/scan.c src/discovery/nro_metadata.c src/discovery/nup_metadata.c tests/test_nup_metadata.c -o $@
$(BUILD)/test_pointer_input: src/ui/menu_view.c src/ui/pointer_input.c tests/test_pointer_input.c src/ui/pointer_input.h src/ui/menu_view.h
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/ui src/ui/menu_view.c src/ui/pointer_input.c tests/test_pointer_input.c -o $@
test-sanitize:
	mkdir -p $(BUILD)
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/core src/core/library.c tests/test_library.c -o $(BUILD)/test_library_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_library_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/core -Isrc/discovery src/core/library.c src/discovery/scan.c src/discovery/nro_metadata.c src/discovery/nup_metadata.c src/core/sha256.c tests/test_scan.c -o $(BUILD)/test_scan_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_scan_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/core src/core/library.c tests/test_library_config.c -o $(BUILD)/test_library_config_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_library_config_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/core -Isrc/discovery -Isrc/app src/core/library.c src/discovery/scan.c src/discovery/nro_metadata.c src/discovery/nup_metadata.c src/core/sha256.c src/app/session.c tests/test_session.c -o $(BUILD)/test_session_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_session_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/ui src/ui/menu_view.c tests/test_menu_view.c -o $(BUILD)/test_menu_view_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_menu_view_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/ui src/ui/menu_view.c src/ui/appearance.c tests/test_appearance.c -o $(BUILD)/test_appearance_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_appearance_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/core -Isrc/discovery -Isrc/app src/core/library.c src/discovery/scan.c src/discovery/nro_metadata.c src/discovery/nup_metadata.c src/core/sha256.c src/app/session.c src/app/launch.c tests/test_launch.c -o $(BUILD)/test_launch_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_launch_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/core -Isrc/app -Isrc/discovery src/core/library.c src/app/library_view.c src/app/virtual_apps.c tests/test_library_view.c -o $(BUILD)/test_library_view_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_library_view_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/ui src/ui/menu_view.c src/ui/appearance.c src/ui/raster.c tests/test_raster.c -o $(BUILD)/test_raster_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_raster_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/audio src/audio/mixer.c tests/test_mixer.c -o $(BUILD)/test_mixer_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_mixer_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/core -Isrc/app -Isrc/discovery src/core/library.c src/discovery/scan.c src/discovery/nro_metadata.c src/discovery/nup_metadata.c src/core/sha256.c src/app/session.c src/app/launch.c src/app/library_view.c src/app/virtual_apps.c tests/test_game_library.c -o $(BUILD)/test_game_library_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_game_library_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/app -Isrc/ui src/app/update_center.c src/app/release_check.c src/app/release_transport.c src/ui/update_view.c src/ui/menu_view.c tests/test_update_center.c -o $(BUILD)/test_update_center_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_update_center_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/core -Isrc/app -Isrc/discovery -Isrc/ui src/core/library.c src/app/library_view.c src/app/virtual_apps.c src/app/organization.c src/ui/menu_view.c src/ui/organization_view.c src/ui/icon_override.c src/core/sha256.c tests/test_organization.c -o $(BUILD)/test_organization_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_organization_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/core -Isrc/app src/core/library.c src/app/installed_titles.c tests/test_installed_titles.c -o $(BUILD)/test_installed_titles_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_installed_titles_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/app -Isrc/ui src/app/system_status.c src/ui/system_view.c src/ui/menu_view.c tests/test_system_status.c -o $(BUILD)/test_system_status_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_system_status_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/core -Isrc/discovery -Isrc/ui src/core/library.c src/discovery/nro_metadata.c src/ui/icon_decode.c src/ui/icon_cache.c src/ui/icon_override.c src/core/sha256.c src/ui/menu_view.c src/ui/raster.c tests/test_icon_metadata.c -o $(BUILD)/test_icon_metadata_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_icon_metadata_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/audio -Isrc/ui src/audio/preferences.c src/ui/audio_view.c src/ui/menu_view.c tests/test_audio_preferences.c -o $(BUILD)/test_audio_preferences_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_audio_preferences_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/ui src/ui/menu_view.c src/ui/layout_config.c tests/test_layout_config.c -o $(BUILD)/test_layout_config_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_layout_config_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/core -Isrc/discovery src/core/library.c src/core/sha256.c src/discovery/scan.c src/discovery/nro_metadata.c src/discovery/nup_metadata.c tests/test_nup_metadata.c -o $(BUILD)/test_nup_metadata_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_nup_metadata_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/ui src/ui/menu_view.c src/ui/pointer_input.c tests/test_pointer_input.c -o $(BUILD)/test_pointer_input_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_pointer_input_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/ui src/ui/background.c src/ui/icon_decode.c src/ui/raster.c src/ui/menu_view.c tests/test_background.c -o $(BUILD)/test_background_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_background_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/audio src/audio/mixer.c src/audio/music_source.c tests/test_music_source.c -o $(BUILD)/test_music_source_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_music_source_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Itests/native_graphics_stub -Isrc/platform -Isrc/app src/platform/system_switch2.c src/app/system_status.c tests/test_sd_fallback.c -o $(BUILD)/test_sd_fallback_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_sd_fallback_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/core -Isrc/ui -Isrc/audio src/core/library.c src/ui/appearance.c src/ui/layout_config.c src/ui/menu_view.c src/audio/preferences.c tests/test_config_fat_replace.c -Wl,--wrap=rename -o $(BUILD)/test_config_fat_replace_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_config_fat_replace_sanitize
	ASAN_OPTIONS=detect_leaks=0 PLZ_HOST_SANITIZE=1 python3 tests/test_audio_timing.py
	ASAN_OPTIONS=detect_leaks=0 PLZ_HOST_SANITIZE=1 python3 tests/test_local_device.py
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/core -Isrc/app -Isrc/discovery src/core/library.c src/app/library_view.c src/app/virtual_apps.c src/app/organization.c tests/test_home_view.c -o $(BUILD)/test_home_view_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_home_view_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/ui src/ui/menu_view.c tests/test_menu_r36.c  -o $(BUILD)/test_menu_r36_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_menu_r36_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -pthread -DPLZ_RASTER_PARALLEL -Isrc/ui src/ui/raster.c src/ui/raster_worker.c tests/test_raster_sampling.c  -o $(BUILD)/test_raster_sampling_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_raster_sampling_sanitize parallel
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/ui src/ui/accessibility.c src/ui/menu_view.c tests/test_accessibility.c -Wl,--wrap=rename -o $(BUILD)/test_accessibility_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_accessibility_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/ui src/ui/controls.c src/ui/tutorial.c src/ui/menu_view.c src/ui/accessibility.c tests/test_controls_tutorial.c -Wl,--wrap=rename -o $(BUILD)/test_controls_tutorial_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_controls_tutorial_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/core -Isrc/app -Isrc/discovery -Isrc/ui src/core/library.c src/app/library_view.c src/app/virtual_apps.c src/ui/search_view.c src/ui/menu_view.c src/ui/raster.c tests/test_search.c  -o $(BUILD)/test_search_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_search_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/core -Isrc/app -Isrc/discovery src/core/library.c src/app/library_view.c src/app/virtual_apps.c src/app/organization.c tests/test_virtual_folders.c  -o $(BUILD)/test_virtual_folders_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_virtual_folders_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/core -Isrc/ui -Itests src/core/library.c src/core/sha256.c src/ui/icon_override.c src/ui/icon_decode.c src/ui/icon_cache.c src/ui/artwork_cache.c tests/test_artwork_cache.c  -o $(BUILD)/test_artwork_cache_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_artwork_cache_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -pthread -Itests/native_graphics_stub -Isrc/platform -Isrc/ui -Itests src/platform/background_worker.c tests/test_background_worker.c  -o $(BUILD)/test_background_worker_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_background_worker_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -pthread -Itests/native_graphics_stub -Isrc/platform -Isrc/ui -Itests src/platform/background_worker.c src/ui/background.c src/ui/icon_decode.c tests/test_background_worker_real.c  -o $(BUILD)/test_background_worker_real_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_background_worker_real_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -pthread -DPLZ_ASYNC_SCAN_HOST_TEST -Itests/native_graphics_stub -Isrc/core -Isrc/discovery -Isrc/app -Isrc/ui src/core/library.c src/discovery/scan.c src/discovery/nro_metadata.c src/discovery/nup_metadata.c src/core/sha256.c src/app/session.c src/ui/artwork_cache.c src/ui/icon_override.c tests/test_async_scan.c -Wl,--wrap=opendir,--wrap=fdopendir,--wrap=plz_nro_metadata_read -o $(BUILD)/test_async_scan_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_async_scan_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/core -Isrc/app -Isrc/discovery src/core/library.c src/app/library_view.c src/app/virtual_apps.c src/app/navigation_state.c tests/test_navigation_state.c -Wl,--wrap=rename -o $(BUILD)/test_navigation_state_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_navigation_state_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -pthread -Isrc/ui src/ui/raster.c tests/test_raster_glyph_cache.c -o $(BUILD)/test_raster_glyph_cache_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_raster_glyph_cache_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/core -Isrc/app -Isrc/discovery -Isrc/ui src/core/library.c src/app/library_view.c src/app/virtual_apps.c src/app/home_placement.c tests/test_home_placement.c  -o $(BUILD)/test_home_placement_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_home_placement_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -pthread -DPLZ_BROWSER_ASYNC_HOST_TEST -Itests/native_graphics_stub -Isrc/core -Isrc/app -Isrc/ui src/core/library.c src/app/file_browser.c src/ui/file_browser_view.c src/ui/menu_view.c src/ui/raster.c tests/test_file_browser.c -Wl,--wrap=opendir,--wrap=fdopendir,--wrap=open -o $(BUILD)/test_file_browser_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_file_browser_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/core -Isrc/app -Isrc/ui src/core/library.c src/app/diagnostics.c src/ui/diagnostics_view.c src/ui/menu_view.c src/ui/raster.c tests/test_diagnostics.c  -o $(BUILD)/test_diagnostics_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_diagnostics_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -D_POSIX_C_SOURCE=200809L -Itests/cartridge_ns_stub src/app/cartridge.c src/platform/cartridge_ns.c tests/test_cartridge.c -Wl,--wrap=rename -o $(BUILD)/test_cartridge_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_cartridge_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/core -Isrc/ui src/core/library.c src/ui/icon_cache.c src/ui/icon_decode.c tests/test_icon_state.c  -o $(BUILD)/test_icon_state_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_icon_state_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/ui src/ui/menu_view.c src/ui/raster.c tests/test_system_icons.c  -o $(BUILD)/test_system_icons_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_system_icons_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/core -Isrc/app -Isrc/discovery -Isrc/ui src/ui/menu_view.c src/ui/pointer_input.c src/ui/home_placement_view.c tests/test_home_placement_view.c -o $(BUILD)/test_home_placement_view_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_home_placement_view_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Itests/native_graphics_stub -Isrc/ui -Isrc/platform src/ui/menu_view.c src/ui/pointer_input.c src/platform/pointer_switch2.c tests/test_pointer_drag.c -o $(BUILD)/test_pointer_drag_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_pointer_drag_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/core -Isrc/app -Isrc/discovery src/core/library.c src/app/library_view.c src/app/virtual_apps.c src/discovery/scan.c src/discovery/nro_metadata.c src/discovery/nup_metadata.c src/core/sha256.c tests/test_title_catalog.c -o $(BUILD)/test_title_catalog_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_title_catalog_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/core -Isrc/ui -Itests src/core/library.c src/core/sha256.c src/ui/icon_override.c src/ui/icon_cache.c src/ui/icon_decode.c tests/test_catalog_cover.c -o $(BUILD)/test_catalog_cover_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_catalog_cover_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/core -Isrc/app -Isrc/discovery src/core/library.c src/discovery/scan.c src/discovery/nro_metadata.c src/discovery/nup_metadata.c src/core/sha256.c src/app/session.c tests/test_quick_startup.c -o $(BUILD)/test_quick_startup_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_quick_startup_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -D_POSIX_C_SOURCE=200809L -Isrc/core -Isrc/discovery -Isrc/ui src/core/library.c src/discovery/nro_metadata.c tests/test_raster_japanese.c -o $(BUILD)/test_raster_japanese_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_raster_japanese_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -pthread -DPLZ_RASTER_PARALLEL -Isrc/ui src/ui/raster.c src/ui/raster_worker.c tests/test_raster_perf.c -o $(BUILD)/test_raster_perf_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_raster_perf_sanitize 4 parallel
	$(CC) -g $(WARN) -fsanitize=address,undefined -Itests/native_graphics_stub -Isrc/platform -Isrc/app src/platform/system_switch2.c src/app/system_status.c tests/test_system_temperature.c -o $(BUILD)/test_system_temperature_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_system_temperature_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -pthread -Isrc/ui src/ui/raster_worker.c tests/test_raster_worker.c -o $(BUILD)/test_raster_worker_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_raster_worker_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -pthread -DPLZ_RASTER_NATIVE_TEST -Itests/raster_worker_native_stub -Isrc/ui src/ui/raster_worker.c tests/test_raster_worker_native.c -o $(BUILD)/test_raster_worker_native_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_raster_worker_native_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/core -Isrc/app -Isrc/discovery -Isrc/ui src/core/library.c src/core/sha256.c src/discovery/scan.c src/discovery/nro_metadata.c src/discovery/nup_metadata.c src/app/session.c src/app/launch.c src/app/brerun_association.c src/ui/brerun_link_view.c src/ui/menu_view.c tests/test_brerun_association.c -o $(BUILD)/test_brerun_association_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_brerun_association_sanitize
	$(CC) -g $(WARN) -fsanitize=address,undefined -Isrc/core -Isrc/ui src/core/library.c src/ui/icon_cache.c src/ui/icon_decode.c tests/test_icon_observer.c -o $(BUILD)/test_icon_observer_sanitize
	ASAN_OPTIONS=detect_leaks=0 ./$(BUILD)/test_icon_observer_sanitize
$(BUILD)/test_background: src/ui/background.c src/ui/icon_decode.c src/ui/raster.c src/ui/menu_view.c tests/test_background.c tests/icon_fixtures.h
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/ui src/ui/background.c src/ui/icon_decode.c src/ui/raster.c src/ui/menu_view.c tests/test_background.c -o $@
$(BUILD)/test_music_source: src/audio/mixer.c src/audio/music_source.c tests/test_music_source.c src/audio/music_source.h
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/audio src/audio/mixer.c src/audio/music_source.c tests/test_music_source.c -o $@
$(BUILD)/test_sd_fallback: src/platform/system_switch2.c src/app/system_status.c tests/test_sd_fallback.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Itests/native_graphics_stub -Isrc/platform -Isrc/app src/platform/system_switch2.c src/app/system_status.c tests/test_sd_fallback.c -o $@
$(BUILD)/test_config_fat_replace: src/core/config_replace.h src/core/library.c src/ui/appearance.c src/ui/layout_config.c src/ui/menu_view.c src/audio/preferences.c tests/test_config_fat_replace.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core -Isrc/ui -Isrc/audio src/core/library.c src/ui/appearance.c src/ui/layout_config.c src/ui/menu_view.c src/audio/preferences.c tests/test_config_fat_replace.c -Wl,--wrap=rename -o $@
$(BUILD)/test_home_view: src/core/library.c src/app/library_view.c src/app/virtual_apps.c src/app/organization.c tests/test_home_view.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core -Isrc/app -Isrc/discovery src/core/library.c src/app/library_view.c src/app/virtual_apps.c src/app/organization.c tests/test_home_view.c -o $@
$(BUILD)/test_menu_r36: src/ui/menu_view.c tests/test_menu_r36.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/ui src/ui/menu_view.c tests/test_menu_r36.c  -o $@
$(BUILD)/test_raster_sampling: src/ui/raster.c src/ui/raster_worker.c tests/test_raster_sampling.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -pthread -DPLZ_RASTER_PARALLEL -Isrc/ui src/ui/raster.c src/ui/raster_worker.c tests/test_raster_sampling.c  -o $@
$(BUILD)/test_accessibility: src/ui/accessibility.c src/ui/menu_view.c tests/test_accessibility.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/ui src/ui/accessibility.c src/ui/menu_view.c tests/test_accessibility.c -Wl,--wrap=rename -o $@
$(BUILD)/test_controls_tutorial: src/ui/controls.c src/ui/tutorial.c src/ui/menu_view.c src/ui/accessibility.c tests/test_controls_tutorial.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/ui src/ui/controls.c src/ui/tutorial.c src/ui/menu_view.c src/ui/accessibility.c tests/test_controls_tutorial.c -Wl,--wrap=rename -o $@
$(BUILD)/test_search: src/core/library.c src/app/library_view.c src/app/virtual_apps.c src/ui/search_view.c src/ui/menu_view.c src/ui/raster.c tests/test_search.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core -Isrc/app -Isrc/discovery -Isrc/ui src/core/library.c src/app/library_view.c src/app/virtual_apps.c src/ui/search_view.c src/ui/menu_view.c src/ui/raster.c tests/test_search.c  -o $@
# Search path CPU profile with synthetic 500 / 4096 entry fixtures.
.PHONY: bench-search-rebuild
bench-search-rebuild: $(BUILD)/bench_search_rebuild
	./$(BUILD)/bench_search_rebuild
$(BUILD)/bench_search_rebuild: src/core/library.c src/app/library_view.c src/app/virtual_apps.c src/ui/search_view.c src/ui/menu_view.c src/ui/raster.c tests/bench_search_rebuild.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core -Isrc/app -Isrc/discovery -Isrc/ui $^ -o $@


$(BUILD)/test_virtual_folders: src/core/library.c src/app/library_view.c src/app/virtual_apps.c src/app/organization.c tests/test_virtual_folders.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core -Isrc/app -Isrc/discovery src/core/library.c src/app/library_view.c src/app/virtual_apps.c src/app/organization.c tests/test_virtual_folders.c  -o $@

# Synthetic metadata-only Home folder projection performance profile.
.PHONY: bench-folder-summary
bench-folder-summary: $(BUILD)/bench_folder_summary
	./$(BUILD)/bench_folder_summary
$(BUILD)/bench_folder_summary: src/core/library.c src/ui/menu_view.c src/ui/raster.c tests/bench_folder_summary.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core -Isrc/ui $^ -o $@


$(BUILD)/test_artwork_cache: src/core/library.c src/core/sha256.c src/ui/icon_override.c src/ui/icon_decode.c src/ui/icon_cache.c src/ui/artwork_cache.c tests/test_artwork_cache.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core -Isrc/ui -Itests src/core/library.c src/core/sha256.c src/ui/icon_override.c src/ui/icon_decode.c src/ui/icon_cache.c src/ui/artwork_cache.c tests/test_artwork_cache.c  -o $@
$(BUILD)/test_background_worker: src/platform/background_worker.c tests/test_background_worker.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -pthread -Itests/native_graphics_stub -Isrc/platform -Isrc/ui -Itests src/platform/background_worker.c tests/test_background_worker.c  -o $@
$(BUILD)/test_background_worker_real: src/platform/background_worker.c src/ui/background.c src/ui/icon_decode.c tests/test_background_worker_real.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -pthread -Itests/native_graphics_stub -Isrc/platform -Isrc/ui -Itests src/platform/background_worker.c src/ui/background.c src/ui/icon_decode.c tests/test_background_worker_real.c  -o $@
$(BUILD)/test_async_scan: src/core/library.c src/discovery/scan.c src/discovery/nro_metadata.c src/discovery/nup_metadata.c src/core/sha256.c src/app/session.c src/ui/artwork_cache.c src/ui/icon_override.c tests/test_async_scan.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -pthread -DPLZ_ASYNC_SCAN_HOST_TEST -Itests/native_graphics_stub -Isrc/core -Isrc/discovery -Isrc/app -Isrc/ui src/core/library.c src/discovery/scan.c src/discovery/nro_metadata.c src/discovery/nup_metadata.c src/core/sha256.c src/app/session.c src/ui/artwork_cache.c src/ui/icon_override.c tests/test_async_scan.c -Wl,--wrap=opendir,--wrap=fdopendir,--wrap=plz_nro_metadata_read -o $@
$(BUILD)/test_navigation_state: src/core/library.c src/app/library_view.c src/app/virtual_apps.c src/app/navigation_state.c tests/test_navigation_state.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core -Isrc/app -Isrc/discovery src/core/library.c src/app/library_view.c src/app/virtual_apps.c src/app/navigation_state.c tests/test_navigation_state.c -Wl,--wrap=rename -o $@
$(BUILD)/test_raster_glyph_cache: src/ui/raster.c tests/test_raster_glyph_cache.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -pthread -Isrc/ui src/ui/raster.c tests/test_raster_glyph_cache.c -o $@
$(BUILD)/test_home_placement: src/core/library.c src/app/library_view.c src/app/virtual_apps.c src/app/home_placement.c tests/test_home_placement.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core -Isrc/app -Isrc/discovery -Isrc/ui src/core/library.c src/app/library_view.c src/app/virtual_apps.c src/app/home_placement.c tests/test_home_placement.c  -o $@
$(BUILD)/test_file_browser: src/core/library.c src/app/file_browser.c src/ui/file_browser_view.c src/ui/menu_view.c src/ui/raster.c tests/test_file_browser.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -pthread -DPLZ_BROWSER_ASYNC_HOST_TEST -Itests/native_graphics_stub -Isrc/core -Isrc/app -Isrc/ui src/core/library.c src/app/file_browser.c src/ui/file_browser_view.c src/ui/menu_view.c src/ui/raster.c tests/test_file_browser.c -Wl,--wrap=opendir,--wrap=fdopendir,--wrap=open -o $@
$(BUILD)/test_diagnostics: src/core/library.c src/app/diagnostics.c src/ui/diagnostics_view.c src/ui/menu_view.c src/ui/raster.c tests/test_diagnostics.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core -Isrc/app -Isrc/ui src/core/library.c src/app/diagnostics.c src/ui/diagnostics_view.c src/ui/menu_view.c src/ui/raster.c tests/test_diagnostics.c  -o $@
$(BUILD)/test_cartridge: src/app/cartridge.c src/platform/cartridge_ns.c tests/test_cartridge.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -D_POSIX_C_SOURCE=200809L -Itests/cartridge_ns_stub src/app/cartridge.c src/platform/cartridge_ns.c tests/test_cartridge.c -Wl,--wrap=rename -o $@
$(BUILD)/test_icon_state: src/core/library.c src/ui/icon_cache.c src/ui/icon_decode.c tests/test_icon_state.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core -Isrc/ui src/core/library.c src/ui/icon_cache.c src/ui/icon_decode.c tests/test_icon_state.c  -o $@
$(BUILD)/test_system_icons: src/ui/menu_view.c src/ui/raster.c tests/test_system_icons.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/ui src/ui/menu_view.c src/ui/raster.c tests/test_system_icons.c  -o $@
clean:
	rm -rf $(BUILD)

$(BUILD)/test_home_placement_view: src/ui/menu_view.c src/ui/pointer_input.c src/ui/home_placement_view.c tests/test_home_placement_view.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core -Isrc/app -Isrc/discovery -Isrc/ui src/ui/menu_view.c src/ui/pointer_input.c src/ui/home_placement_view.c tests/test_home_placement_view.c -o $@

$(BUILD)/test_pointer_drag: src/ui/menu_view.c src/ui/pointer_input.c src/platform/pointer_switch2.c tests/test_pointer_drag.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Itests/native_graphics_stub -Isrc/ui -Isrc/platform src/ui/menu_view.c src/ui/pointer_input.c src/platform/pointer_switch2.c tests/test_pointer_drag.c -o $@

$(BUILD)/test_title_catalog: src/core/library.c src/app/library_view.c src/app/virtual_apps.c src/discovery/scan.c src/discovery/nro_metadata.c src/discovery/nup_metadata.c src/core/sha256.c tests/test_title_catalog.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core -Isrc/app -Isrc/discovery src/core/library.c src/app/library_view.c src/app/virtual_apps.c src/discovery/scan.c src/discovery/nro_metadata.c src/discovery/nup_metadata.c src/core/sha256.c tests/test_title_catalog.c -o $@

$(BUILD)/test_catalog_cover: src/core/library.c src/core/sha256.c src/ui/icon_override.c src/ui/icon_cache.c src/ui/icon_decode.c tests/test_catalog_cover.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core -Isrc/ui -Itests src/core/library.c src/core/sha256.c src/ui/icon_override.c src/ui/icon_cache.c src/ui/icon_decode.c tests/test_catalog_cover.c -o $@

$(BUILD)/test_quick_startup: src/core/library.c src/discovery/scan.c src/discovery/nro_metadata.c src/discovery/nup_metadata.c src/core/sha256.c src/app/session.c tests/test_quick_startup.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core -Isrc/app -Isrc/discovery src/core/library.c src/discovery/scan.c src/discovery/nro_metadata.c src/discovery/nup_metadata.c src/core/sha256.c src/app/session.c tests/test_quick_startup.c -o $@

$(BUILD)/test_raster_japanese: src/core/library.c src/discovery/nro_metadata.c tests/test_raster_japanese.c src/ui/raster.c src/ui/plaza_font.inc $(wildcard src/ui/japanese_font/*.inc)
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -D_POSIX_C_SOURCE=200809L -Isrc/core -Isrc/discovery -Isrc/ui src/core/library.c src/discovery/nro_metadata.c tests/test_raster_japanese.c -o $@

$(BUILD)/test_raster_perf: src/ui/raster.c src/ui/raster_worker.c tests/test_raster_perf.c src/ui/raster.c src/ui/plaza_font.inc $(wildcard src/ui/japanese_font/*.inc)
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -pthread -DPLZ_RASTER_PARALLEL -Isrc/ui src/ui/raster.c src/ui/raster_worker.c tests/test_raster_perf.c -o $@

$(BUILD)/test_system_temperature: src/platform/system_switch2.c src/app/system_status.c tests/test_system_temperature.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Itests/native_graphics_stub -Isrc/platform -Isrc/app src/platform/system_switch2.c src/app/system_status.c tests/test_system_temperature.c -o $@

$(BUILD)/test_raster_worker: src/ui/raster_worker.c tests/test_raster_worker.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -pthread -Isrc/ui src/ui/raster_worker.c tests/test_raster_worker.c -o $@

$(BUILD)/test_raster_worker_native: src/ui/raster_worker.c tests/test_raster_worker_native.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -pthread -DPLZ_RASTER_NATIVE_TEST -Itests/raster_worker_native_stub -Isrc/ui src/ui/raster_worker.c tests/test_raster_worker_native.c -o $@

$(BUILD)/test_brerun_association: src/core/library.c src/core/sha256.c src/discovery/scan.c src/discovery/nro_metadata.c src/discovery/nup_metadata.c src/app/session.c src/app/launch.c src/app/brerun_association.c src/ui/brerun_link_view.c src/ui/menu_view.c tests/test_brerun_association.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core -Isrc/app -Isrc/discovery -Isrc/ui src/core/library.c src/core/sha256.c src/discovery/scan.c src/discovery/nro_metadata.c src/discovery/nup_metadata.c src/app/session.c src/app/launch.c src/app/brerun_association.c src/ui/brerun_link_view.c src/ui/menu_view.c tests/test_brerun_association.c -o $@

$(BUILD)/test_icon_observer: src/core/library.c src/ui/icon_cache.c src/ui/icon_decode.c tests/test_icon_observer.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core -Isrc/ui src/core/library.c src/ui/icon_cache.c src/ui/icon_decode.c tests/test_icon_observer.c -o $@


$(BUILD)/test_home_toolbar: src/ui/home_toolbar.c src/ui/menu_view.c src/core/library.c tests/test_home_toolbar.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core -Isrc/ui $^ -o $@
$(BUILD)/test_direct_drag: src/app/direct_drag.c src/app/home_placement.c src/app/library_view.c src/app/virtual_apps.c src/core/library.c src/ui/menu_view.c tests/test_direct_drag.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -D_POSIX_C_SOURCE=200809L -Isrc/app -Isrc/core -Isrc/ui -Isrc/discovery $^ -o $@
$(BUILD)/test_discovery_r41: src/core/library.c src/discovery/scan.c src/discovery/nro_metadata.c src/discovery/nup_metadata.c src/core/sha256.c src/app/session.c src/app/launch.c tests/test_discovery_r41.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core -Isrc/app -Isrc/discovery $^ -o $@

$(BUILD)/test_plugins_switch2: src/platform/plugins_switch2.c tests/test_plugins_switch2.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -DPLZ_HOST_RECORDING -pthread -Itests/plugins_stub -Isrc/platform $^ -o $@

$(BUILD)/test_file_ops: src/app/file_ops.c src/core/sha256.c tests/test_file_ops.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core -Isrc/app $^ -o $@
$(BUILD)/test_file_ops_fat: src/app/file_ops.c src/core/sha256.c tests/test_file_ops.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -DPLZ_TEST_FAT -D__SWITCH__ -Isrc/core -Isrc/app $^ -Wl,--wrap=rename -o $@
$(BUILD)/test_file_ops_panel: src/app/file_ops.c src/ui/file_ops_panel.c src/app/file_browser.c src/ui/file_browser_view.c src/ui/menu_view.c src/core/library.c src/core/sha256.c tests/test_file_ops_panel.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -pthread -Isrc/core -Isrc/app -Isrc/ui $^ -o $@

.PHONY: test-local-player
test-local-player:
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) src/audio/mixer.c src/audio/local_player.c tests/test_local_player.c -o $(BUILD)/test_local_player
	./$(BUILD)/test_local_player
	$(CC) $(CFLAGS) $(WARN) -Isrc/audio -Isrc/core -Isrc/ui src/ui/local_player_view.c src/ui/menu_view.c tests/test_local_view.c -o $(BUILD)/test_local_view
	./$(BUILD)/test_local_view
	python3 tests/test_local_device.py

$(BUILD)/test_cpu_metrics: src/app/cpu_metrics.c tests/test_cpu_metrics.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/app $^ -o $@

$(BUILD)/test_cpu_native: src/app/cpu_metrics.c src/platform/cpu_metrics_switch2.c tests/test_cpu_native.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -DPLZ_CPU_NATIVE_TEST -pthread -Itests/cpu_metrics_native_stub -Isrc/app -Isrc/platform $^ -o $@

.PHONY: test-stream-handoff
STREAM_TEST_SRC := src/core/library.c src/discovery/scan.c src/discovery/nro_metadata.c src/discovery/nup_metadata.c src/core/sha256.c src/app/stream_handoff.c
test-stream-handoff:
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core -Isrc/discovery $(STREAM_TEST_SRC) tests/test_stream_handoff.c -o $(BUILD)/test_stream_handoff
	./$(BUILD)/test_stream_handoff
	$(CC) $(CFLAGS) $(WARN) -pthread -Itests/native_graphics_stub -Isrc/core -Isrc/discovery -Isrc/app $(STREAM_TEST_SRC) src/platform/stream_worker.c tests/test_stream_worker.c -o $(BUILD)/test_stream_worker
	./$(BUILD)/test_stream_worker
	$(CC) $(CFLAGS) $(WARN) -Isrc/platform -Isrc/app -Isrc/core -Isrc/discovery -Isrc/ui $(STREAM_TEST_SRC) src/ui/stream_view.c src/ui/menu_view.c tests/test_stream_view.c -o $(BUILD)/test_stream_view
	./$(BUILD)/test_stream_view
	python3 tests/test_ultrahand_status_package.py

# Optional data add-on / official read-only catalog regressions.
.PHONY: test-store
test: test-store
test-store: $(BUILD)/test_addon_package $(BUILD)/test_hpak_catalog $(BUILD)/test_store_view
	./$(BUILD)/test_addon_package
	./$(BUILD)/test_hpak_catalog
	./$(BUILD)/test_store_view
$(BUILD)/test_addon_package: src/addons/addon_package.c src/addons/addon_package.h src/core/sha256.c tests/test_addon_package.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/addons -Isrc/core src/addons/addon_package.c src/core/sha256.c tests/test_addon_package.c -o $@
$(BUILD)/test_hpak_catalog: src/addons/hpak_catalog.c src/addons/hpak_catalog.h src/core/sha256.c tests/test_hpak_catalog.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/addons -Isrc/core src/addons/hpak_catalog.c src/core/sha256.c tests/test_hpak_catalog.c -o $@
$(BUILD)/test_store_view: src/platform/store_worker.c src/platform/store_worker.h src/ui/store_view.c src/ui/store_view.h src/addons/plaza_catalog.h src/addons/addon_package.c src/addons/addon_package.h src/addons/hpak_catalog.c src/addons/hpak_catalog.h src/core/sha256.c src/ui/menu_view.c tests/test_store_view.c tests/background_worker_thread_stub.h src/ui/raster.c src/ui/raster.h
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -pthread -DPLZ_STORE_TEST -D_POSIX_C_SOURCE=200809L -Itests/native_graphics_stub -Itests -Isrc/addons -Isrc/core -Isrc/platform -Isrc/ui src/platform/store_worker.c src/ui/store_view.c src/addons/addon_package.c src/addons/hpak_catalog.c src/core/sha256.c src/ui/menu_view.c src/ui/raster.c tests/test_store_view.c -o $@

$(BUILD)/test_rom_catalog: src/discovery/rom_catalog.c src/discovery/rom_catalog.h src/core/sha256.c src/core/config_replace.h tests/test_rom_catalog.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core tests/test_rom_catalog.c src/core/sha256.c -o $@
$(BUILD)/test_rom_view: src/ui/menu_view.c $(wildcard src/ui/console_art/*.inc) src/ui/rom_view.c src/ui/rom_view.h src/discovery/rom_catalog.c src/discovery/rom_catalog.h src/core/sha256.c tests/test_rom_view.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core -Isrc/ui -Isrc/discovery tests/test_rom_view.c src/ui/rom_view.c src/ui/menu_view.c src/discovery/rom_catalog.c src/core/sha256.c -o $@
# Metadata-only ROM Collection browse/rebind CPU profile.
.PHONY: bench-rom-rebuild
bench-rom-rebuild: $(BUILD)/bench_rom_rebuild
	./$(BUILD)/bench_rom_rebuild
$(BUILD)/bench_rom_rebuild: src/ui/menu_view.c src/ui/rom_view.c src/ui/raster.c src/discovery/rom_catalog.c src/core/sha256.c tests/bench_rom_rebuild.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core -Isrc/ui -Isrc/discovery $^ -Wl,--wrap=plz_rom_catalog_count,--wrap=plz_rom_catalog_at,--wrap=plz_rom_catalog_stats,--wrap=plz_rom_preference -o $@


$(BUILD)/test_developer_overlay: src/ui/developer_overlay.c src/ui/menu_view.c tests/test_developer_overlay.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/ui $^ -Wl,--wrap=rename -o $@

PC_RUNTIME_CORE := src/app/pc_runtime.c src/app/session.c src/app/launch.c src/core/library.c src/core/sha256.c src/discovery/scan.c src/discovery/nro_metadata.c src/discovery/nup_metadata.c
$(BUILD)/test_pc_runtime: $(PC_RUNTIME_CORE) tests/test_pc_runtime.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/app -Isrc/core -Isrc/discovery $^ -o $@
$(BUILD)/test_pc_runtime_worker: $(PC_RUNTIME_CORE) src/platform/pc_runtime_worker.c src/ui/pc_runtime_view.c src/ui/menu_view.c tests/test_pc_runtime_worker.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -DPLZ_HOST_RECORDING -pthread -Itests/native_graphics_stub -Itests -Isrc/app -Isrc/core -Isrc/discovery -Isrc/platform -Isrc/ui $(filter %.c,$^) -o $@

$(BUILD)/test_time_capsule: src/app/time_capsule.c src/app/museum_articles.c src/ui/time_capsule_view.c src/ui/museum_media.c src/ui/icon_decode.c tests/test_time_capsule.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/app -Isrc/ui $^ -o $@
# Actual CPU-rendered exhibit media tests, including read-only local image decoding.
.PHONY: test-museum-media
test-museum-media:
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/app -Isrc/ui -Isrc/core -Itests src/app/time_capsule.c src/app/museum_articles.c src/ui/time_capsule_view.c src/ui/museum_media.c src/ui/icon_decode.c src/ui/menu_view.c src/ui/home_toolbar.c src/core/library.c src/ui/raster.c tests/test_museum_media.c -o $(BUILD)/test_museum_media
	$(BUILD)/test_museum_media
test: test-museum-media

$(BUILD)/test_visual_qa: src/ui/menu_view.c src/ui/home_toolbar.c src/core/library.c tests/test_visual_qa.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/ui -Isrc/core $^ -o $@

LOCAL_UPDATE_CORE := src/updates/local_update.c src/core/sha256.c
$(BUILD)/test_local_update: $(LOCAL_UPDATE_CORE) tests/test_local_update.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/updates -Isrc/core $^ -o $@
$(BUILD)/test_local_update_native_guard: $(LOCAL_UPDATE_CORE) tests/test_local_update_native_guard.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -D__SWITCH__ -Isrc/updates -Isrc/core $^ -o $@
$(BUILD)/plaza_updatectl: $(LOCAL_UPDATE_CORE) tools/plaza_updatectl.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/updates -Isrc/core $^ -o $@
.PHONY: test-spotify-companion
test-spotify-companion:
	cd extras/spotify-companion && python3 -m unittest discover -s tests

test: test-rom-pins
.PHONY: test-rom-pins
test-rom-pins: $(BUILD)/test_rom_pins
	$(BUILD)/test_rom_pins
$(BUILD)/test_rom_pins: src/core/library.c src/app/library_view.c src/app/virtual_apps.c src/app/home_placement.c src/app/navigation_state.c tests/test_rom_pins.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core -Isrc/app -Isrc/discovery -Isrc/ui $^ -o $@

.PHONY: test-transfer
test-transfer:
	$(MAKE) -f Makefile.transfer-test test native-test view-test

.PHONY: test-worker-signal test-steam-companion
test-worker-signal: $(BUILD)/test_worker_signal_native $(BUILD)/bench_background_idle
	./$(BUILD)/test_worker_signal_native
	./$(BUILD)/bench_background_idle
$(BUILD)/test_worker_signal_native: src/platform/worker_signal.h tests/test_worker_signal_native.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -pthread -D__SWITCH2__ -Itests/native_graphics_stub -Isrc/platform tests/test_worker_signal_native.c -o $@
$(BUILD)/bench_background_idle: src/platform/worker_signal.h src/platform/background_worker.c tests/bench_background_idle.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -pthread -DPLZ_EXPECT_SIGNAL -Itests/native_graphics_stub -Isrc/platform -Isrc/ui src/platform/background_worker.c tests/bench_background_idle.c -o $@
test: test-worker-signal
test-steam-companion:
	cd extras/steam-companion && python3 -m unittest discover -s tests

.PHONY: test-mtp
test-mtp:
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/transfer src/transfer/mtp_responder.c tests/test_mtp_core.c -o $(BUILD)/test_mtp_core
	./$(BUILD)/test_mtp_core
	python3 tests/test_mtp_roundtrip.py
test: test-mtp test-transfer test-steam-companion

.PHONY: test-native-https-lab
test-native-https-lab:
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) extras/native-https-lab/direct/http_release.c extras/native-https-lab/direct/test_http.c -o $(BUILD)/test_http_release
	./$(BUILD)/test_http_release
	$(CC) $(CFLAGS) $(WARN) -pthread -Iextras/native-https-lab/direct/stub -Isrc/app -Iextras/native-https-lab/direct extras/native-https-lab/direct/native_release.c extras/native-https-lab/direct/http_release.c src/app/release_check.c src/app/update_center.c extras/native-https-lab/direct/test_native.c -Wl,--wrap=getaddrinfo -Wl,--wrap=freeaddrinfo -Wl,--wrap=socket -Wl,--wrap=fcntl -Wl,--wrap=connect -Wl,--wrap=close -o $(BUILD)/test_native_https_lab
	./$(BUILD)/test_native_https_lab
test: test-native-https-lab

.PHONY: test-sd-ready
test-sd-ready:
	python3 tests/test_sd_ready_package.py
test: test-sd-ready

.PHONY: test-raster-opaque bench-cpu-home
test-raster-opaque:
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/ui src/ui/raster.c tests/test_raster_opaque_span.c -o $(BUILD)/test_raster_opaque_span
	./$(BUILD)/test_raster_opaque_span
test: test-raster-opaque

.PHONY: test-raster-menu-clear bench-cpu-menu-clear
test-raster-menu-clear:
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/ui src/ui/raster.c tests/test_raster_menu_clear.c -o $(BUILD)/test_raster_menu_clear
	./$(BUILD)/test_raster_menu_clear
test: test-raster-menu-clear
bench-cpu-menu-clear:
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/ui -Isrc/core src/ui/raster.c src/ui/menu_view.c src/ui/home_toolbar.c src/core/library.c tests/bench_cpu_menu_clear.c -o $(BUILD)/bench_cpu_menu_clear
	./$(BUILD)/bench_cpu_menu_clear
	$(CC) $(CFLAGS) $(WARN) -pthread -DPLZ_RASTER_PARALLEL -Isrc/ui -Isrc/core src/ui/raster.c src/ui/raster_worker.c src/ui/menu_view.c src/ui/home_toolbar.c src/core/library.c tests/bench_cpu_menu_clear.c -o $(BUILD)/bench_cpu_menu_clear_worker
	./$(BUILD)/bench_cpu_menu_clear_worker
bench-cpu-home:
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/ui -Isrc/core src/ui/raster.c src/ui/menu_view.c src/ui/home_toolbar.c src/core/library.c tests/bench_cpu_home_wall.c -o $(BUILD)/bench_cpu_home_wall
	./$(BUILD)/bench_cpu_home_wall

.PHONY: test-discord-companion
test-discord-companion:
	cd extras/discord-companion && python3 -m unittest discover -s tests
test: test-discord-companion

.PHONY: test-original-music
test-original-music:
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -DPLZ_HAVE_OPUSFILE -DPLZ_HAVE_COMPRESSED $$(pkg-config --cflags opusfile) -Isrc/audio src/audio/mixer.c src/audio/music_source.c src/audio/compressed_source.c src/audio/vorbis_source.c src/audio/track_tags.c tests/test_original_music.c $$(pkg-config --libs opusfile) -lm -o $(BUILD)/test_original_music
	./$(BUILD)/test_original_music assets/music/quiet-orbit.opus

# Original alternate menu ambience; exercises the production bounded MP3 decoder.
.PHONY: test-original-hbc
test-original-hbc:
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -DPLZ_HAVE_COMPRESSED -Isrc/audio src/audio/mixer.c src/audio/music_source.c src/audio/compressed_source.c src/audio/vorbis_source.c src/audio/track_tags.c tests/test_original_hbc.c -lm -o $(BUILD)/test_original_hbc
	./$(BUILD)/test_original_hbc assets/music/cloud-lantern.mp3
test: test-original-hbc

.PHONY: test-verify-plaza-zip
test-verify-plaza-zip:
	python3 tests/test_verify_plaza_zip.py
test: test-verify-plaza-zip

.PHONY: test-compressed-audio test-compressed-audio-sanitize
test-compressed-audio:
	python3 tests/test_compressed_audio.py
test-compressed-audio-sanitize:
	ASAN_OPTIONS=detect_leaks=0 PLZ_HOST_SANITIZE=1 python3 tests/test_compressed_audio.py

test: test-local-playlist
.PHONY: test-local-playlist
test-local-playlist: $(BUILD)/test_local_playlist
	$(BUILD)/test_local_playlist
$(BUILD)/test_local_playlist: src/audio/local_playlist.c src/audio/local_player.c src/audio/mixer.c tests/test_local_playlist.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/audio $^ -o $@

.PHONY: test-toolbar-focus-motion
test-toolbar-focus-motion:
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/ui -Isrc/core src/ui/menu_view.c src/ui/raster.c src/ui/home_toolbar.c src/core/library.c tests/test_toolbar_focus_motion.c -o $(BUILD)/test_toolbar_focus_motion
	./$(BUILD)/test_toolbar_focus_motion
test: test-toolbar-focus-motion

.PHONY: test-flagship-dock
test-flagship-dock:
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/ui -Isrc/core src/ui/menu_view.c src/ui/raster.c src/ui/home_toolbar.c src/core/library.c tests/test_flagship_dock.c -o $(BUILD)/test_flagship_dock
	./$(BUILD)/test_flagship_dock
test: test-flagship-dock

.PHONY: test-vorbis-audio test-vorbis-audio-sanitize
test-vorbis-audio:
	python3 tests/test_vorbis_audio.py
test-vorbis-audio-sanitize:
	ASAN_OPTIONS=detect_leaks=0 PLZ_HOST_SANITIZE=1 python3 tests/test_vorbis_audio.py

.PHONY: test-controller-status
test-controller-status:
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Itests/native_graphics_stub -Isrc/platform -Isrc/ui src/platform/controller_status_switch2.c src/ui/controller_status_view.c tests/test_controller_status.c -o $(BUILD)/test_controller_status
	./$(BUILD)/test_controller_status
test: test-controller-status

# Actual renderer with synthetic HID fixtures; optional Mesa path lives in the same source.
.PHONY: test-controller-render
test-controller-render:
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Itests/native_graphics_stub -Isrc/platform -Isrc/ui -Dmain=controller_fixture_main -Dplz_theme_color=fixture_theme_color -c tests/test_controller_status.c -o $(BUILD)/controller_fixture.o
	$(CC) $(CFLAGS) $(WARN) -Itests/native_graphics_stub -Isrc/platform -Isrc/ui src/platform/controller_status_switch2.c src/ui/controller_status_view.c src/ui/raster.c src/ui/menu_view.c src/ui/appearance.c tests/test_controller_render.c $(BUILD)/controller_fixture.o -o $(BUILD)/test_controller_render
	./$(BUILD)/test_controller_render
test: test-controller-render

test: test-rom-standalone

.PHONY: test-rom-grid
test-rom-grid:
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core -Isrc/ui -Isrc/discovery src/ui/menu_view.c src/ui/rom_view.c src/ui/raster.c src/discovery/rom_catalog.c src/core/sha256.c tests/test_rom_grid.c -o $(BUILD)/test_rom_grid
	./$(BUILD)/test_rom_grid
test: test-rom-grid
.PHONY: test-rom-standalone
test-rom-standalone: $(BUILD)/test_rom_standalone
	$(BUILD)/test_rom_standalone
$(BUILD)/test_rom_standalone: src/discovery/rom_catalog.c src/discovery/rom_catalog.h src/core/sha256.c src/core/config_replace.h tests/test_rom_catalog.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -DPLZ_HOST_RECORDING -Isrc/core tests/test_rom_catalog.c src/core/sha256.c -o $@

.PHONY: test-menu-progress
test-menu-progress:
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/ui -Isrc/core src/ui/menu_view.c src/ui/raster.c src/ui/home_toolbar.c src/core/library.c tests/test_menu_progress.c -o $(BUILD)/test_menu_progress
	./$(BUILD)/test_menu_progress
test: test-menu-progress

.PHONY: test-track-tags test-track-tags-sanitize
test-track-tags:
	python3 tests/test_track_tags.py
test-track-tags-sanitize:
	ASAN_OPTIONS=detect_leaks=0 PLZ_HOST_SANITIZE=1 python3 tests/test_track_tags.py

.PHONY: test-fallback-art
test-fallback-art:
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/ui -Isrc/core src/ui/menu_view.c src/ui/raster.c src/ui/home_toolbar.c src/core/library.c tests/test_fallback_art.c -o $(BUILD)/test_fallback_art
	./$(BUILD)/test_fallback_art
test: test-fallback-art

.PHONY: test-native-https-diagnostic
test-native-https-diagnostic:
	python3 extras/native-https-lab/direct/test_diagnostic.py
test: test-native-https-diagnostic

.PHONY: test-album-art test-album-art-sanitize
test-album-art:
	python3 tests/test_album_art.py
test-album-art-sanitize:
	ASAN_OPTIONS=detect_leaks=0 PLZ_HOST_SANITIZE=1 python3 tests/test_album_art.py

.PHONY: test-standalone-music
test-standalone-music:
	python3 tests/test_standalone_music.py

$(BUILD)/test_folder_card_art: src/ui/menu_view.c src/ui/raster.c tests/test_folder_card_art.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/ui src/ui/menu_view.c src/ui/raster.c tests/test_folder_card_art.c -o $@

$(BUILD)/test_virtual_apps: src/core/library.c src/app/library_view.c src/app/virtual_apps.c src/app/home_placement.c src/app/navigation_state.c tests/test_virtual_apps.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core -Isrc/app -Isrc/discovery -Isrc/ui src/core/library.c src/app/library_view.c src/app/virtual_apps.c src/app/home_placement.c src/app/navigation_state.c tests/test_virtual_apps.c -o $@

$(BUILD)/test_nine_block_folders: src/ui/menu_view.c src/ui/raster.c tests/test_nine_block_folders.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/ui src/ui/menu_view.c src/ui/raster.c tests/test_nine_block_folders.c -o $@

$(BUILD)/test_folder_antialias: src/ui/menu_view.c src/ui/raster.c tests/test_folder_antialias.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/ui src/ui/menu_view.c src/ui/raster.c tests/test_folder_antialias.c -o $@

$(BUILD)/test_museum_articles: src/app/museum_articles.c tests/test_museum_articles.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/app src/app/museum_articles.c tests/test_museum_articles.c -o $@

$(BUILD)/test_polished_art: src/ui/menu_view.c src/ui/raster.c tests/test_polished_art.c $(wildcard src/ui/polished_art/*.inc)
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/ui src/ui/menu_view.c src/ui/raster.c tests/test_polished_art.c -o $@

.PHONY: test-drag-visual
test-drag-visual: $(BUILD)/test_drag_visual
	./$(BUILD)/test_drag_visual
$(BUILD)/test_drag_visual: src/app/direct_drag.c src/app/home_placement.c src/app/library_view.c src/app/virtual_apps.c src/core/library.c src/ui/menu_view.c src/ui/raster.c tests/test_drag_visual.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/app -Isrc/core -Isrc/ui -Isrc/discovery $^ -o $@

.PHONY: test-console-art
test: test-console-art
test-console-art: $(BUILD)/test_console_art
	./$(BUILD)/test_console_art
$(BUILD)/test_console_art: src/ui/menu_view.c src/ui/rom_view.c src/ui/raster.c src/discovery/rom_catalog.c src/core/sha256.c tests/test_console_art.c $(wildcard src/ui/console_art/*.inc)
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/ui -Isrc/core -Isrc/discovery $(filter %.c,$^) -o $@

.PHONY: test-update-dashboard
test-update-dashboard: $(BUILD)/test_update_dashboard
	./$(BUILD)/test_update_dashboard
test: test-update-dashboard
$(BUILD)/test_update_dashboard: $(LOCAL_UPDATE_CORE) src/platform/local_update_view.c src/ui/menu_view.c tests/test_update_dashboard.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -pthread -DPLZ_HOST_RECORDING -Itests/native_graphics_stub -Isrc/updates -Isrc/core -Isrc/platform -Isrc/ui $^ -o $@

.PHONY: test-addon-manager
test-addon-manager: $(BUILD)/test_addon_manager
	./$(BUILD)/test_addon_manager
test: test-addon-manager
$(BUILD)/test_addon_manager: src/platform/store_worker.c src/ui/store_view.c src/addons/addon_package.c src/addons/hpak_catalog.c src/core/sha256.c src/ui/menu_view.c src/ui/raster.c tests/test_addon_manager.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -pthread -D_POSIX_C_SOURCE=200809L -Itests/native_graphics_stub -Itests -Isrc/addons -Isrc/core -Isrc/platform -Isrc/ui $^ -o $@

.PHONY: test-worker-core
test-worker-core:
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -DPLZ_WORKER_CORE_TEST -Itests/raster_worker_native_stub -Isrc/platform tests/test_worker_core.c -o $(BUILD)/test_worker_core
	./$(BUILD)/test_worker_core
	$(CC) $(CFLAGS) $(WARN) -DPLZ_WORKER_CORE_TEST -DPLZ_GPU_RENDERER -Itests/raster_worker_native_stub -Isrc/platform tests/test_worker_core.c -o $(BUILD)/test_worker_core_gpu
	./$(BUILD)/test_worker_core_gpu
test: test-worker-core
.PHONY: test-music-search-visual
test-music-search-visual: $(BUILD)/test_music_search_visual
	./$(BUILD)/test_music_search_visual
test: test-music-search-visual
$(BUILD)/test_music_search_visual: src/ui/local_player_view.c src/ui/menu_view.c src/ui/raster.c tests/test_music_search_visual.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/audio -Isrc/core -Isrc/ui $^ -o $@

.PHONY: test-steam-library-view
test: test-steam-library-view
test-steam-library-view: $(BUILD)/test_steam_library_view
	./$(BUILD)/test_steam_library_view
$(BUILD)/test_steam_library_view: src/ui/steam_library_view.c src/ui/menu_view.c src/ui/icon_decode.c tests/test_steam_library_view.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -pthread -D_POSIX_C_SOURCE=200809L -Itests/native_graphics_stub -Itests -Isrc/ui -Isrc/core $^ -o $@


.PHONY: test-library-identity
test-library-identity:
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core src/core/library.c tests/test_library_identity_index.c -Wl,--wrap=calloc -o $(BUILD)/test_library_identity_index
	./$(BUILD)/test_library_identity_index
test: test-library-identity
.PHONY: bench-scan-identity
bench-scan-identity:
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -pthread -DPLZ_ASYNC_SCAN_HOST_TEST -Itests/native_graphics_stub -Isrc/core -Isrc/discovery -Isrc/app -Isrc/ui src/core/library.c src/discovery/scan.c src/discovery/nro_metadata.c src/discovery/nup_metadata.c src/core/sha256.c src/app/session.c src/ui/artwork_cache.c src/ui/icon_override.c tests/bench_scan_identity.c -Wl,--wrap=opendir,--wrap=fdopendir,--wrap=open,--wrap=fread,--wrap=plz_nro_metadata_read -o $(BUILD)/bench_scan_identity
	./$(BUILD)/bench_scan_identity

# Public website links only; no account state or provider connection.
.PHONY: test-official-login-help
test: test-official-login-help
test-official-login-help: $(BUILD)/test_official_login_help
	python3 tests/test_official_login_help.py ./$(BUILD)/test_official_login_help
$(BUILD)/test_official_login_help: $(PC_RUNTIME_CORE) src/platform/pc_runtime_worker.c src/ui/pc_runtime_view.c src/ui/menu_view.c tests/test_official_login_help.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -DPLZ_HOST_RECORDING -pthread -Itests/native_graphics_stub -Itests -Isrc/app -Isrc/core -Isrc/discovery -Isrc/platform -Isrc/ui $(filter %.c,$^) -o $@
$(BUILD)/test_official_login_help $(BUILD)/test_pc_runtime_worker: src/ui/official_login_qr.h

.PHONY: test-console-rooms
test-console-rooms:
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/core -Isrc/ui -Isrc/discovery tests/test_console_rooms.c src/ui/menu_view.c src/ui/raster.c src/discovery/rom_catalog.c src/core/sha256.c -o $(BUILD)/test_console_rooms
	./$(BUILD)/test_console_rooms

$(BUILD)/test_service_view: src/ui/service_view.h src/ui/official_login_qr.h src/ui/menu_view.c tests/test_service_view.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) -Isrc/ui src/ui/menu_view.c tests/test_service_view.c -o $@

.PHONY: test-frontend-v2-native
test-frontend-v2-native:
	PLZ_FRONTEND_V2_ONLY=1 python3 tests/test_native_graphics.py

# HTTPS client (src/net): request engine and console worker, no network used.
.PHONY: test-net
test-net:
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(WARN) src/net/http_response.c src/net/https_engine.c src/core/sha256.c tests/test_https_engine.c -o $(BUILD)/test_https_engine
	$(BUILD)/test_https_engine
	$(CC) $(CFLAGS) $(WARN) -std=gnu11 -pthread -Itests/net_stub -Iextras/native-https-lab/direct/stub -include tests/net_stub/plz_fd.h src/net/https_client_switch2.c src/net/http_response.c src/net/https_engine.c src/core/sha256.c tests/test_https_client.c -o $(BUILD)/test_https_client
	$(BUILD)/test_https_client
test: test-net
