"""Patched full launcher with SDK recording service stubs + actual Mesa GLES pbuffer.
Run from an applied checkout with installed EGL/GLES development headers.
Set PLZ_R39_ROOT for isolated review using sibling R39 original sources.
"""
from pathlib import Path
import os,subprocess,tempfile,struct,ast,hashlib,re,zlib,wave
lab=Path(__file__).resolve().parents[1]
root=Path(os.environ.get('PLZ_R39_ROOT',lab)).resolve()
patched=lab/'integration/patched' if root!=lab else root
source=ast.parse((root/'tests/test_native_graphics.py').read_text())
files=next(ast.literal_eval(n.value) for n in source.body if isinstance(n,ast.Assign) and any(isinstance(t,ast.Name) and t.id=='src' for t in n.targets))
files=[str((patched/f if (patched/f).exists() else root/f)) for f in files]
files += [str(lab/'src/ui/gpu_paint.c'),str(lab/'src/ui/gpu_timer.c'),str(lab/'tests/gpu_window_host.c')]
incs=[patched/'src/ui',lab/'src/ui',lab/'src/platform',*[root/p for p in ['tests/native_graphics_stub','src/app','src/core','src/discovery','src/ui','src/platform','src/audio','src/addons','src/updates']]]
incs.extend(Path(x) for x in os.environ.get('PLZ_GL_HEADERS','').split(':') if x)
with tempfile.TemporaryDirectory(prefix='plz-gpu-full-') as tmp:
 d=Path(tmp);exe=d/'graphics'
 stub=d/'stub_driver.c';stub.write_text('#include \"'+str(root/'tests/native_graphics_stub/stub.c')+'\"\nunsigned plz_test_gpu_loads(void){return loads;}\n__attribute__((destructor)) static void report_virtual(void){if(mode("vapp_steam_library")||mode("vapp_steam_resume")||mode("vapp_search_steam")||mode("vapp_steam_toolbar_open")){assert(steam_intro_frames&&!loads&&!system_launches&&!atomic_load(&runtime_reads)&&!pc_grid_frames&&!pc_desktop_frames);if(mode("vapp_steam_library")||mode("vapp_steam_resume"))assert(steam_grid_frames&&steam_keyboard_frames&&steam_query_frames&&steam_detail_frames&&steam_virtual_return_frames);else assert(!steam_grid_frames&&!steam_missing_frames);puts("VAPP Steam Library opened");}if(mode("steam_missing")||mode("steam_snapshot")){assert(steam_intro_frames&&steam_return_frames&&!loads&&!system_launches&&!atomic_load(&runtime_reads));if(mode("steam_missing"))assert(steam_missing_frames&&!steam_grid_frames);else assert(steam_grid_frames&&steam_keyboard_frames&&steam_query_frames&&steam_detail_frames);puts("STEAM_LIBRARY explicit local metadata / no account");}if(mode("time_capsule_timeline")){assert(history_opens==1&&!loads&&!system_launches&&museum_timeline_frames&&museum_timeline_max>=7&&museum_timeline_citation_frames&&museum_timeline_media_frames&&museum_timeline_return_frames);puts("TIME_CAPSULE_TIMELINE chronology media return verified");}if(mode("vapp_pc_library")||mode("vapp_pc_resume")||mode("vapp_search_pc")||mode("vapp_pc_toolbar_open")){assert(pc_grid_frames&&!loads&&!system_launches);if(mode("vapp_pc_library")||mode("vapp_pc_resume"))assert(pc_detail_frames&&pc_review_frames>=2&&pc_return_frames&&atomic_load(&runtime_reads)==1);puts("VAPP PC Gaming Center opened");}if(mode("runtime_catalog")){assert(pc_grid_frames&&pc_detail_frames&&pc_review_frames>=2&&pc_stream_frames&&pc_desktop_frames&&atomic_load(&runtime_reads)==1&&!loads&&!system_launches);puts("PC_CENTER read-only review and separate streaming/desktop cards");}if(mode("rom_category_pin")){assert(rom_category_step==8&&rom_category_touch_sent&&rom_category_nes&&rom_category_snes&&!loads&&!system_launches);puts("ROM_CATEGORY controller/touch multiselect pins verified");}if(mode("rom_sort_browse")){assert(rom_sort_step==11&&rom_sort_touch_sent&&rom_sort_mouse_step>=3&&rom_sort_alpha&&rom_browse_count==9&&!loads&&!system_launches);puts("ROM_SORT controller/touch/mouse retained selection and category verified");}if(mode("rom_category_resume")){assert(rom_category_step==6&&rom_category_mouse_step==5&&rom_category_nes&&rom_category_snes&&rom_browse_count==9&&!loads&&!system_launches);puts("ROM_CATEGORY restart and mouse unpin/pin verified");}if(mode("rom_console_resume")){assert(rom_grid_step==6&&rom_console_frames&&rom_console_mouse_step==5&&rom_browse_count==9&&!loads&&!system_launches);puts("ROM_CONSOLE restart restores NES library; mouse remember/forget verified");}if(mode("rom_grid_browse")){assert(rom_grid_step==15&&rom_grid_frames>=4&&rom_list_frames>=2&&rom_grid_touch_landed&&rom_console_touch_sent&&rom_console_frames>=2&&!loads&&!system_launches);puts("ROM_GRID controller and touch browsing verified");puts("ROM_CONSOLE remember controller/touch verified");}if(inventory_dialog_mode()){assert(inventory_dialog_frames>=2&&inventory_titles==inventory_dialog_frames&&inventory_reasons==inventory_dialog_frames&&inventory_postdismiss_frames&&!loads&&!system_launches);puts("INVENTORY_NOTICE reason rendered; selection restored");}if(mode("vapp_addons_library")||mode("vapp_addons_resume")||mode("vapp_search_addons")||mode("vapp_addons_toolbar_open")){assert(addon_app_frames&&!store_app_frames&&!loads&&!system_launches);if(mode("vapp_addons_library")||mode("vapp_addons_resume"))assert(addon_inbox_frames&&addon_return_frames);puts("VAPP Add-on Manager opened");}if(mode("vapp_updates_library")||mode("vapp_updates_resume")||mode("vapp_search_updates")||mode("vapp_updates_toolbar_open")){assert(update_app_frames&&!update_legacy_frames&&!loads&&!system_launches);if(mode("vapp_updates_library")||mode("vapp_updates_resume"))assert(update_results&&update_return_frames);puts("VAPP Update Center opened");}if(mode("vapp_controller_library")||mode("vapp_controller_resume")||mode("vapp_search_controller")||mode("vapp_controller_toolbar_open")){assert(controller_roster_frames&&controller_queries>=9&&controller_power_queries>=2&&!loads&&!system_launches);if(mode("vapp_controller_library")||mode("vapp_controller_resume"))assert(controller_return_frames&&controller_test_frames>=2);puts("VAPP Controller Manager opened");}if(mode("vapp_library")||mode("vapp_resume")){assert(virtual_music_frames&&virtual_history_frames&&history_opens==1&&!loads&&!system_launches);printf("VAPPS real Music frames=%u History frames=%u\\n",virtual_music_frames,virtual_history_frames);}if(mode("vapp_toolbar_open")){assert(virtual_history_frames&&history_opens==1&&!loads&&!system_launches);puts("VAPP toolbar history opened");}if(mode("vapp_music_toolbar_open")){assert(virtual_music_frames&&!loads&&!system_launches);puts("VAPP toolbar music opened");}if(mode("vapp_tools_library")||mode("vapp_tools_resume")){assert(file_app_frames>=5&&file_info_frames>=4&&monitor_app_frames>=6&&monitor_history_frames&&(monitor_pages&(1u<<6))&&!loads&&!system_launches);puts("VAPP_TOOLS real read-only");}if(mode("vapp_files_toolbar_open")){assert(file_app_frames&&!loads&&!system_launches);puts("VAPP File Manager toolbar opened");}if(monitor_pointer_mode()){assert(monitor_app_frames&&monitor_report_frames&&monitor_startup_frames&&!loads&&!system_launches);puts("MONITOR_REPORT pointer export verified");}if(mode("vapp_monitor_toolbar_open")){assert(monitor_app_frames&&!loads&&!system_launches);puts("VAPP System Monitor toolbar opened");}if(mode("vapp_search_monitor")){assert(monitor_app_frames&&!loads&&!system_launches);puts("VAPP search monitor opened");}if(mode("vapp_search_files")){assert(file_app_frames&&file_search_frames&&file_query_frames&&file_filtered_frames&&file_sorted_frames&&file_info_frames&&file_root_frames&&!loads&&!system_launches);puts("VAPP search files opened; filename, filter, sort, metadata and root verified");}if(touch_test_mode()||mouse_search_mode()){assert(touch_pressed_frames);if(mode("touch"))assert(loads==1);else if(search_open_mode())assert(search_touch_selected&&search_touch_accept&&loads==1);else if(search_controls_mode())assert(search_next_frames&&search_prev_frames&&search_back_frames&&!loads&&!system_launches);else if(mode("touch_music")||mode("touch_folder")||mode("touch_library"))assert(virtual_music_frames&&!loads&&!system_launches);else assert(!loads&&!system_launches);printf("TOUCH verified press=%u release=%u\\n",touch_pressed_frames,touch_released_frames);}if(mode("touch_library")){assert(library_all_frames&&library_music_taps==1&&library_arrow_taps==library_page_changes&&!library_page_pending&&virtual_music_frames&&!loads&&!system_launches);printf("TOUCH_LIBRARY All frames=%u page taps=%u Music taps=%u\\n",library_all_frames,library_arrow_taps,library_music_taps);}if(mode("touch_music_import")){assert(import_review_frames&&import_result_frames&&import_play_frames&&atomic_load(&import_pcm_verified)&&!loads&&!system_launches);puts("MUSIC_IMPORT_TOUCH verified");}if(mode("touch_music")){assert(music_search_keyboard_frames&&music_search_query_frames&&music_search_closed_frames&&music_sort_modes==15&&!loads&&!system_launches);puts("MUSIC_SEARCH_TOUCH keyboard=verified sort=15");}if(mode("mouse_scroll")){assert(mouse_page_frames&&!loads&&!system_launches);puts("MOUSE scroll actual page changed");}if(mode("mouse")||mode("joymouse")){assert(touch_pressed_frames&&loads==1);puts("POINTER hover and click verified");}if(typed_drag_mode()){assert(typed_drag_confirm&&typed_drag_held&&!loads&&!system_launches);puts("VAPP_DRAG actual typed lift and confirmation");}if(mode("vapp_org_move")){assert(org_music_in_folder&&org_root_restored&&org_folder_count_frames&&virtual_music_frames&&!loads&&!system_launches);puts("VAPP_ORG actual mixed folder move/open/back");}if(mode("vapp_org_resume")){assert(org_music_in_folder&&org_music_root_first&&!loads&&!system_launches);puts("VAPP_ORG exact folder restart and remove");}if(mode("vapp_org_favourites")){assert(org_music_in_favourites&&virtual_music_frames&&!loads&&!system_launches);puts("VAPP_ORG real favourite entry");}if(mode("vapp_org_delete")){assert(org_music_root_first&&!loads&&!system_launches);puts("VAPP_ORG ordinary folder delete returns built-in to Home");}if(mode("vapp_shop_library")||mode("vapp_shop_resume")){assert(store_compat_seen==31u&&store_touch_sent&&store_mouse_sent&&store_app_frames>=7&&store_hpak_frames>=3&&store_search_frames>=2&&store_category_frames&&store_detail_frames&&store_independent_detail_frames&&store_page_frames&&studio_frames>=1&&!loads&&!system_launches);if(mode("vapp_shop_library"))assert(studio_grid_frames);puts("VAPP_SHOP real independent/local catalog and Theme Studio");}if(mode("vapp_store_toolbar_open")||mode("vapp_search_store")){assert(store_app_frames&&!loads&&!system_launches);puts("VAPP Store read-only opened");}if(mode("vapp_studio_toolbar_open")||mode("vapp_search_studio")){assert(studio_frames&&!loads&&!system_launches);puts("VAPP Theme Studio opened");}if(home_options_mode()){assert(home_options_armed&&home_options_canceled&&home_options_picked);puts("HOME_OPTIONS default pointer target/cancel verified");}if(org_pointer_mode()){assert(org_pointer_page2&&org_pointer_back_page&&org_pointer_ab&&org_pointer_bs&&org_pointer_cancel&&org_pointer_created&&org_pointer_actions&&org_pointer_names&&!loads&&!system_launches);puts("ORG_POINTER pages keyboard backspace cancel create verified");}if(rgb_mode()){assert(rgb_frames&&rgb_exact_frames>=2&&rgb_reset_frames&&rgb_home_frames&&touch_pressed_frames>=10&&!rescan_requests&&!loads&&!system_launches);printf("RGB_POINTER exact=%u reset=%u home=%u press=%u\\n",rgb_exact_frames,rgb_reset_frames,rgb_home_frames,touch_pressed_frames);}if(wallpaper_mode()){wall_assert();assert(!rescan_requests&&!loads&&!system_launches);}if(preset_mode()){assert(studio_frames&&studio_palette_frames&&studio_dark_preview&&preset_preview_frames&&!rescan_requests&&!loads&&!system_launches);puts("STUDIO_PRESET verified");}if(mode("studio_palette_cancel")||mode("studio_palette_apply")||mode("studio_palette_touch")){assert(studio_frames&&studio_palette_frames>=3&&studio_dark_preview&&!rescan_requests&&!loads&&!system_launches);printf("STUDIO_PALETTE previews=%u dark=%u touch=%u\\n",studio_palette_frames,studio_dark_preview,studio_touch_stage);if(mode("studio_palette_touch"))assert(studio_touch_stage==2);}if(mode("time_capsule_media")){assert(history_opens==1&&!loads&&!system_launches&&museum_article_frames&&museum_gallery_frames&&museum_zoom_frames&&museum_video_frames);puts("TIME_CAPSULE_MEDIA article gallery zoom video unavailable verified");}if(mode("time_capsule_controller")){assert(history_opens==1&&!loads&&!system_launches&&museum_room_focus_frames&&museum_repeat_max>=3&&museum_article_frames&&museum_gallery_frames&&museum_zoom_frames&&museum_pan_frames&&museum_missing_frames&&museum_video_frames&&museum_pointer_frames>10);puts("TIME_CAPSULE_CONTROLLER analog repeat verified");}}\n');files=[str(stub) if f.endswith('/tests/native_graphics_stub/stub.c') else f for f in files]
 subprocess.run(['cc','-pthread','-O0','-D_POSIX_C_SOURCE=200809L','-D__SWITCH2__','-DPLZ_HOST_RECORDING','-DPLZ_PROGRESS_TRACE','-DPLZ_HAVE_COMPRESSED','-DPLZ_RASTER_PARALLEL','-DPLZ_GPU_RENDERER','-std=c11','-pedantic','-Wall','-Wextra','-Werror',*['-I'+str(p) for p in incs],*files,'-Wl,--wrap=plz_session_refresh_selected_nro','-Wl,--wrap=plz_icon_override_read_report','-Wl,--wrap=plz_org_inventory_notice_paint','-Wl,--wrap=plz_org_paint_artwork','-Wl,--wrap=plz_session_rescan','-Wl,--wrap=plz_menu_paint_status','-Wl,--wrap=plz_pointer_feedback_paint','-Wl,--wrap=plz_menu_folder_decorations','-Wl,--wrap=plz_direct_drag_paint','-Wl,--wrap=plz_local_update_paint','-Wl,--wrap=plz_update_paint','-Wl,--wrap=plz_controller_view_paint','-Wl,--wrap=plz_rom_view_paint','-Wl,--wrap=plz_local_view_paint_art','-Wl,--wrap=plz_file_browser_paint_mode','-Wl,--wrap=plz_file_browser_paint','-Wl,--wrap=plz_diagnostics_view_paint','-Wl,--wrap=plz_search_panel_paint','-Wl,--wrap=plz_store_view_paint','-Wl,--wrap=plz_settings_style_preview','-Wl,--wrap=plz_background_worker_inbox','-Wl,--wrap=plz_background_worker_get','-Wl,--wrap=plz_color_editor_paint','-Wl,--wrap=plz_history_view_paint','-Wl,--wrap=plz_file_browser_accept','-Wl,--wrap=plz_file_browser_back','-Wl,--wrap=plz_plugins_new','-Wl,--wrap=plz_steam_view_paint','-Wl,--wrap=plz_runtime_view_paint','-Wl,--wrap=plz_runtime_review_root','-Wl,--wrap=plz_history_view_open','-Wl,--wrap=plz_store_view_tick','-Wl,--wrap=plz_addon_list','-Wl,--wrap=plz_addon_inspect','-Wl,-l:libEGL.so.1','-Wl,-l:libGLESv2.so.2','-lm','-o',str(exe)],check=True)
 (d/'sdmc:/switch').mkdir(parents=True)
 nro=d/'sdmc:/switch/test.nro';data=bytearray(128);data[16:20]=b'NRO0';struct.pack_into('<I',data,24,len(data));# Share the CPU recorder's real synthetic identity metadata: its controller
 # steers by the displayed filename/title rather than a fixed grid position.
 fixture=(root/'tests/icon_fixtures.h').read_text()
 jpeg=bytes(map(int,re.search(r"jpeg\[\]=\{([^}]+)\}",fixture).group(1).split(",")))
 asset=bytearray(56);asset[:4]=b"ASET"
 struct.pack_into("<QQQQ",asset,8,56,len(jpeg),56+len(jpeg),0x4000)
 nacp=bytearray(0x4000);nacp[:14]=b"Test local art"
 data+=asset+jpeg+nacp
 nro.write_bytes(data);expected=hashlib.sha256(data).hexdigest()
 cfg=d/'sdmc:/switch/Plaza-NX2/config'
 def run(mode,loads=None,needle=None):
  out=subprocess.run([exe],cwd=d,env={**os.environ,'PLZ_GRAPHICS_TEST':mode,'EGL_PLATFORM':'surfaceless'},capture_output=True,text=True,timeout=40)
  assert out.returncode==0,(mode,out.returncode,out.stdout,out.stderr)
  trace=re.search(r'HOST_GPU_CLOSE frames=(\d+) changed=(\d+) nonflat=(\d+) hash=([0-9a-f]+) loads=(\d+)',out.stdout)
  assert trace and int(trace[1])>0 and int(trace[3])==int(trace[1]),(mode,out.stdout)
  if loads is not None:assert int(trace[5])==loads,(mode,out.stdout)
  assert hashlib.sha256(nro.read_bytes()).hexdigest()==expected
  if mode=="store_ui":assert "STORE_UI settled install/remove/rollback; delayed calls=" in out.stdout
  if needle:assert needle in out.stdout,(mode,out.stdout)
  print(mode,out.stdout.strip(),flush=True)
 def reset(name):
  for suffix in ('','.bak','.tmp','.corrupt','.bak.tmp'):(cfg/(name+suffix)).unlink(missing_ok=True)
 run('tutorial',0);assert (cfg/'tutorial.v1').exists()
 if os.environ.get("PLZ_STORE_COMPAT_ONLY"):
     store_root=cfg.parent/"store";store_root.mkdir(exist_ok=True)
     metadata=store_root/"core.json";metadata.write_text('{"name":"Fixture","packages":[{"name":"sample","version":"1.0","title":"Synthetic metadata","category":"Tools","file":"sample.nro","sha256":"ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad","size":3,"direct_url":"https://hpak.ouncebrew.org/core/packages/sample/1.0"}]}')
     meta=metadata.read_bytes();reset("navigation.v1")
     run("vapp_shop_library",0,"STORE_COMPAT controller + touch + mouse rendered empty/one result; all restored")
     reset("navigation.v1");run("vapp_shop_resume",0,"STORE_COMPAT controller + touch + mouse rendered empty/one result; all restored")
     assert metadata.read_bytes()==meta
     raise SystemExit(0)
 # Direct account-link helper routes, no account connection. Actual local PCM stays active.
 snapshot=cfg.parent/"steam-library.tsv";snapshot.write_text("PLZSTEAM1\n2027-01-02T09:00:00Z\n3\n123\tAlpha\n456\tZulu\n789\t日本語\n",encoding="utf-8")
 reset("navigation.v1");run("account_steam_route",0,"ACCOUNT_ROUTE controller, touch, mouse");assert snapshot.is_file();snapshot.unlink()
 track=d/"sdmc:/Music/Account demo.wav";track.parent.mkdir()
 with wave.open(str(track),"wb") as w:
  w.setparams((1,2,48000,0,"NONE","not compressed"));w.writeframes(struct.pack("<h",2222)*48000*45)
 reset("navigation.v1");reset("plz-library.v1");run("account_music_route",0,"ACCOUNT_ROUTE controller, touch, mouse");track.unlink();track.parent.rmdir()
 reset("navigation.v1");reset("plz-library.v1");reset("local-playlist.v1");reset("audio.v1")
 from music_group_fixture import music_group_fixture
 music_group_dir=d/"sdmc:/Music"
 if music_group_fixture(music_group_dir):
     run("music_group_route",0,"MUSIC_GROUP actual decoded tags")
     for f in music_group_dir.iterdir():f.unlink()
     music_group_dir.rmdir()
     reset("navigation.v1");reset("plz-library.v1");reset("local-playlist.v1");reset("audio.v1")
 if os.environ.get("PLZ_ACCOUNT_ROUTE_ONLY"):raise SystemExit(0)

 # Same completed touch release through every actual style, at this renderer's real dimensions.
 appearance=cfg/"plz-appearance.v1"
 prior_appearance=appearance.read_bytes() if appearance.exists() else None
 def touch_style(style):
     body=b"PLZPA001"+struct.pack("<I",style)+bytes(6*24);h=2166136261
     for byte in body:h=((h^byte)*16777619)&0xffffffff
     appearance.write_bytes(body+struct.pack("<I",h))
 for touch_style_id in range(6):
     reset("navigation.v1");touch_style(touch_style_id);run("touch",1,"TOUCH verified press=")
 reset("navigation.v1");touch_style(5)
 run("touch_search",1,"TOUCH verified press=")
 reset("navigation.v1");run("mouse_search",1,"TOUCH verified press=")
 reset("navigation.v1");run("touch_search_controls",0,"TOUCH verified press=")
 reset("navigation.v1");run("mouse_search_controls",0,"TOUCH verified press=")
 for mode in ("touch_cancel","touch_swipe","touch_hold","touch_compete"):
     reset("navigation.v1");run(mode,0,"TOUCH verified press=")
 reset("navigation.v1");run("mouse",1,"POINTER hover and click verified")
 reset("navigation.v1");run("joymouse",1,"POINTER hover and click verified")
 touch_style(1);extra=[]
 for j in range(10):
     f=nro.parent/f"z-touch-{j:02}.nro";f.write_bytes(nro.read_bytes());extra.append(f)
 reset("navigation.v1");run("mouse_scroll",0,"MOUSE scroll actual page changed")
 for f in extra:f.unlink()
 for file in ("plz-library.v1","navigation.v1","plz-appearance.v1"):reset(file)
 if prior_appearance is not None:appearance.write_bytes(prior_appearance)
 run('time_capsule_media',0,'TIME_CAPSULE_MEDIA article gallery zoom video unavailable verified')
 run('time_capsule_controller',0,'TIME_CAPSULE_CONTROLLER analog repeat verified')
 run('time_capsule_timeline',0,'TIME_CAPSULE_TIMELINE chronology media return verified')
 # Actual full GPU host rendering path for Store; local synthetic data only.
 inbox=cfg.parent/"addon-inbox";inbox.mkdir()
 content=b"synthetic optional package data";digest=hashlib.sha256(content).hexdigest()
 archive=(f"PLZADDON1\nid sample\nversion 1.0\nname Sample\ndescription Synthetic test\ntarget nx2\nfile {len(content)} {digest} assets/data.txt\nend\n").encode()+content
 (inbox/"sample.plzaddon").write_bytes(archive)
 run("store_ui",0)
 sha=hashlib.sha256(archive).hexdigest();active=cfg.parent/"addons/sample/active"
 assert active.read_text()==f"PLZSTATE1\ncurrent {sha}\nprevious -\nenabled 1\n"
 assert (active.parent/"active.bak").read_text()==f"PLZSTATE1\ncurrent -\nprevious {sha}\nenabled 0\n"
 assert (active.parent/(sha+".pkg")).read_bytes()==archive
 # Full controller path: selected inventory → Options → link picker → confirm.
 # Synthetic NUP metadata and generated shortcut record, never real game bytes.
 (d/"sdmc:/roms").mkdir()
 inv=d/"sdmc:/roms/test.nup"
 test_name=b"Synthetic game"; raw=bytearray(272+8+len(test_name)); raw[:4]=b"NUP\x01"
 struct.pack_into("<HHQQ",raw,4,128,1,128,136);struct.pack_into("<QQI",raw,56,272,len(raw),1)
 raw[128:132]=b"TOC\x01";struct.pack_into("<IQ",raw,132,1,1);struct.pack_into("<Q",raw,152,136)
 struct.pack_into("<II",raw,188,0xffffffff,0xffffffff);struct.pack_into("<QI",raw,208,272,8+len(test_name));struct.pack_into("<HHI",raw,272,5,0,len(test_name));raw[280:]=test_name
 raw[24:56]=hashlib.sha256(raw[128:264]).digest();inv.write_bytes(raw)
 short=d/"sdmc:/switch/brerun-11111111111111111111111111111111.nro"
 sc=bytearray(128+56+0x4000+280);sc[16:20]=b"NRO0";struct.pack_into("<I",sc,24,128)
 f=len(sc)-280;sc[f:f+8]=b"BRHBC01\n";r=f+8;sc[r:r+32]=b"1"*32;sc[r+33:r+47]=test_name;sc[r+129:r+132]=b"1.0";sc[r+161:r+177]=b"0100123456789abc";sc[r+178:r+180]=bytes([2,1]);sc[r+197:r+229]=b"a"*32
 struct.pack_into("<I",sc,len(sc)-4,zlib.crc32(sc[:-4]));short.write_bytes(sc)
 nv=bytearray(40+1024+96+4);nv[:8]=b"PLZNAV01";struct.pack_into("<8I",nv,8,2,1,1,0,0,0,0,0);ident=b"sdmc:/roms/test.nup";nv[40:40+len(ident)]=ident;struct.pack_into("<I",nv,len(nv)-4,zlib.crc32(nv[:-4]));(cfg/"navigation.v1").write_bytes(nv)
 run("brerun_cancel",0)
 assert not (cfg/"plz-brerun-links.v1").exists(),"cancellation wrote link"
 run("brerun_link",0)
 links=cfg/"plz-brerun-links.v1";assert links.exists(),"explicit UI confirmation did not save association"
 assert inv.read_bytes()==raw and short.read_bytes()==sc
 run("brerun_launch",1)
 sc[64]=7;struct.pack_into("<I",sc,len(sc)-4,zlib.crc32(sc[:-4]));short.write_bytes(sc)
 run("brerun_changed",0,"INVENTORY_NOTICE reason rendered; selection restored")
 assert inv.read_bytes()==raw and short.read_bytes()==sc
 short.unlink();run("brerun_missing",0,"INVENTORY_NOTICE reason rendered; selection restored")
 short.write_bytes(sc);run("brerun_remove",0)
 assert struct.unpack_from("<I",links.read_bytes(),12)[0]==0,"remove did not persist empty association set"
 run("brerun_unlinked",0,"INVENTORY_NOTICE reason rendered; selection restored")
 assert inv.read_bytes()==raw and short.read_bytes()==sc
 inv.unlink();short.unlink();reset("plz-brerun-links.v1");reset("navigation.v1");reset("plz-library.v1")
 # Real GLES paint path with same native-recording synthetic ROM UI flow.
 rom=d/"sdmc:/roms/A Synthetic NES.nes";rom_data=bytearray(16400);rom_data[:4]=b"NES\x1a";rom_data[4]=1;rom.write_bytes(rom_data)
 prefs=cfg/"rom-preferences.bin";core=d/"sdmc:/retroarch/cores/plz_test_rom_core.nro";core.parent.mkdir(parents=True)
 core_data=bytearray(512);core_data[16:20]=b"NRO0";struct.pack_into("<I",core_data,24,512);core.write_bytes(core_data)
 grid_files=[rom.parent/f"Grid fixture {i}.nes" for i in range(8)]
 for f in grid_files:f.write_bytes(rom_data)
 run("rom_grid_browse",0,"ROM_GRID controller and touch browsing verified")
 assert prefs.read_bytes()[:8]==b"PLZROM02" and prefs.read_bytes()[12]==1
 reset("navigation.v1");run("rom_console_resume",0,"ROM_CONSOLE restart restores NES library")
 assert prefs.read_bytes()[12]==1
 reset("navigation.v1");run("rom_category_pin",0,"ROM_CATEGORY controller/touch multiselect pins verified")
 assert prefs.read_bytes()[:8]==b"PLZROM03" and prefs.read_bytes()[12]==1 and struct.unpack_from("<I",prefs.read_bytes(),13)[0]==6
 reset("navigation.v1");run("rom_category_resume",0,"ROM_CATEGORY restart and mouse unpin/pin verified")
 assert prefs.read_bytes()[:8]==b"PLZROM03" and struct.unpack_from("<I",prefs.read_bytes(),13)[0]==6
 reset("navigation.v1");run("rom_sort_browse",0,"ROM_SORT controller/touch/mouse retained selection and category verified");reset("rom-preferences.bin")
 for f in grid_files:assert f.read_bytes()==rom_data;f.unlink()
 assert not prefs.exists();reset("navigation.v1")
 run("rom_missing",0);assert prefs.read_bytes()[76]==3
 bad_core=core.parent/"fceumm_libretro_libnx.nro";bad_core.write_bytes(core_data)
 run("rom_bad_hash",0);bad_core.unlink()
 run("rom_link",0);assert b"host-fixture" in prefs.read_bytes()
 run("rom_launch",1)
 core_data[-1]=1;core.write_bytes(core_data);run("rom_changed",0)
 core_data[-1]=0;core.write_bytes(core_data)
 run("rom_search",0);assert prefs.read_bytes()[76]==3
 reset("navigation.v1");run("rom_home_launch",1)
 reset("navigation.v1");core_data[-1]=1;core.write_bytes(core_data);run("rom_home_changed",0);core_data[-1]=0;core.write_bytes(core_data)
 reset("navigation.v1");core.unlink();run("rom_home_missing",0);core.write_bytes(core_data)
 reset("navigation.v1");moved=rom.with_name("Moved ROM.nes");rom.rename(moved);run("rom_home_stale",0);moved.rename(rom)
 reset("navigation.v1");run("rom_home_unpin",0);run("rom_reindex",0);assert prefs.read_bytes()[76]==1
 run("rom_repin",0);assert prefs.read_bytes()[76]==3
 reset("plz-library.v1");reset("navigation.v1");run("rom_reindex",0);assert (cfg/"plz-library.v1").read_bytes()[:8]==b"PLZLIB08" and prefs.read_bytes()[76]==3
 assert rom.read_bytes()==rom_data and core.read_bytes()==core_data
 rom.unlink();core.unlink();reset("rom-preferences.bin");reset("navigation.v1");reset("plz-library.v1")
 gc=d/"sdmc:/roms/A Synthetic GC.gcm";gc_data=bytearray(0x440);gc_data[:6]=b"TEST01";struct.pack_into(">I",gc_data,0x1c,0xc2339f3d);gc.write_bytes(gc_data)
 dolphin=d/"sdmc:/switch/dolphin/plz_test_dolphin.nro";dolphin.parent.mkdir();dolphin.write_bytes(core_data)
 pretend=dolphin.parent/"dolphin-nx2.nro";pretend.write_bytes(core_data)
 run("rom_gc_bad_hash",0);assert not prefs.exists();pretend.unlink()
 run("rom_gc_link",0);assert b"host-dolphin-fixture" in prefs.read_bytes()
 run("rom_gc_launch",1);run("rom_gc_applet",0)
 core_data[-1]=1;dolphin.write_bytes(core_data);run("rom_gc_changed",0);core_data[-1]=0;dolphin.write_bytes(core_data)
 run("rom_gc_content_changed",0);assert gc.read_bytes()==b"BAD";gc.write_bytes(gc_data)
 dolphin.unlink();run("rom_gc_missing",0);gc.unlink()
 reset("rom-preferences.bin");reset("navigation.v1");reset("plz-library.v1")
 gc=d/"sdmc:/roms/A Synthetic PSP.iso";gc_data=bytearray(32*2048)
 def iso_pair(off,value): struct.pack_into("<I",gc_data,off,value);struct.pack_into(">I",gc_data,off+4,value)
 def iso_record(off,name,block,size,directory):
  gc_data[off]=33+len(name)+(len(name)%2==0);iso_pair(off+2,block);iso_pair(off+10,size);gc_data[off+25]=2 if directory else 0;gc_data[off+28]=gc_data[off+31]=1;gc_data[off+32]=len(name);gc_data[off+33:off+33+len(name)]=name
 pvd=16*2048;gc_data[pvd:pvd+7]=b"\x01CD001\x01";iso_pair(pvd+80,32);gc_data[pvd+129:pvd+131]=b"\x08\x08";iso_record(pvd+156,b".",20,2048,True);iso_record(20*2048,b"PSP_GAME",21,2048,True);iso_record(21*2048,b"PARAM.SFO;1",22,128,False);gc_data[22*2048:22*2048+4]=b"\x00PSF";struct.pack_into("<III",gc_data,22*2048+8,36,64,1);gc.write_bytes(gc_data)
 dolphin=d/"sdmc:/switch/ppsspp-nx/plz_test_psp.nro";dolphin.parent.mkdir();dolphin.write_bytes(core_data)
 pretend=dolphin.parent/"PPSSPP-NX2.nro";pretend.write_bytes(core_data)
 run("rom_psp_bad_hash",0);assert not prefs.exists();pretend.unlink()
 run("rom_psp_link",0);assert b"host-ppsspp-fixture" in prefs.read_bytes()
 run("rom_psp_launch",1);run("rom_psp_applet",0)
 core_data[-1]=1;dolphin.write_bytes(core_data);run("rom_psp_changed",0);core_data[-1]=0;dolphin.write_bytes(core_data)
 run("rom_psp_content_changed",0);assert gc.read_bytes()==b"BAD";gc.write_bytes(gc_data)
 dolphin.unlink();run("rom_psp_missing",0);gc.unlink()
 reset("rom-preferences.bin");reset("navigation.v1");reset("plz-library.v1")
 nc=d/"sdmc:/roms/A Synthetic 3DS.3ds";nc_data=bytearray(2048);nc_data[0x100:0x104]=b"NCSD";struct.pack_into("<I",nc_data,0x104,8);struct.pack_into("<II",nc_data,0x120,1,2);nc.write_bytes(nc_data)
 run("rom_3ds_disabled",0);assert not prefs.exists() and nc.read_bytes()==nc_data;nc.unlink()
 disc=d/"sdmc:/roms/A Synthetic PS2.iso";gc_data=bytearray(32*2048);pvd=16*2048;gc_data[pvd:pvd+7]=b"\x01CD001\x01";iso_pair(pvd+80,32);gc_data[pvd+129:pvd+131]=b"\x08\x08";iso_record(pvd+156,b".",20,2048,True);cnf=b"BOOT2 = cdrom0:\\SYN_000.00;1\r\n";iso_record(20*2048,b"SYSTEM.CNF;1",21,len(cnf),False);gc_data[21*2048:21*2048+len(cnf)]=cnf;disc.write_bytes(gc_data)
 run("rom_ps2_disabled",0);assert not prefs.exists() and disc.read_bytes()==gc_data;disc.unlink()
 reset("navigation.v1");reset("plz-library.v1")

 reset("navigation.v1");run("steam_missing",0,"STEAM_LIBRARY explicit local metadata")
 snapshot=cfg.parent/"steam-library.tsv"
 synthetic="PLZSTEAM1\n2027-01-02T09:00:00Z\n3\n123\tAlpha\n456\tZulu\n789\t日本語\n".encode()
 snapshot.write_bytes(synthetic);reset("navigation.v1");run("steam_snapshot",0,"STEAM_LIBRARY explicit local metadata")
 assert snapshot.read_bytes()==synthetic;snapshot.unlink();reset("navigation.v1")
 runtime=d/"sdmc:/switch/butterscotch";runtime.mkdir();native=runtime/"butterscotch.nro";marker=runtime/"data.win"
 fake=bytearray(128);fake[16:20]=b"NRO0";struct.pack_into("<I",fake,24,128);native.write_bytes(fake);marker.write_bytes(b"Synthetic marker only")
 run("runtime_catalog",0,"PC_CENTER read-only review")
 assert native.read_bytes()==fake and marker.read_bytes()==b"Synthetic marker only"
 native.unlink();marker.unlink();runtime.rmdir();reset("navigation.v1");reset("plz-library.v1")
 runtime=d/"sdmc:/switch/doom";runtime.mkdir();native=runtime/"doom.nro";marker=runtime/"doom2.wad";cfg1=runtime/"default.cfg";cfg2=runtime/"chocolate-doom.cfg"
 fake=bytearray(128);fake[16:20]=b"NRO0";struct.pack_into("<I",fake,24,128);native.write_bytes(fake)
 wad=bytearray(64);wad[:4]=b"IWAD";struct.pack_into("<II",wad,4,3,16);wad[24:29]=b"MAP01";struct.pack_into("<II",wad,32,12,1);wad[40:47]=b"PLAYPAL";struct.pack_into("<II",wad,48,13,1);wad[56:64]=b"COLORMAP";marker.write_bytes(wad)
 run("runtime_doom_aux",0);cfg1.write_bytes(b"cfg");cfg2.write_bytes(b"cfg")
 wad[32]=99;marker.write_bytes(wad);run("runtime_doom_bad_wad",0);wad[32]=12;marker.write_bytes(wad)
 fake[60]=77;native.write_bytes(fake);run("runtime_doom_bad_hash",0);fake[60]=0;native.write_bytes(fake)
 run("runtime_doom_open",1);assert marker.read_bytes()==wad and native.read_bytes()==fake
 run("runtime_doom_changed",0);assert cfg1.read_bytes()==b"cfgM" and marker.read_bytes()==wad
 native.unlink();marker.unlink();cfg1.unlink();cfg2.unlink();runtime.rmdir();reset("navigation.v1");reset("plz-library.v1")
 run('tutorial_reopen',0);run('themegrid',0);assert 'columns=6' in (cfg/'layout.v1').read_text()
 reset('plz-appearance.v1');reset('layout.v1');run('lr_pages',0);assert not (cfg/'plz-appearance.v1').exists()
 run('normal',0);reset('plz-appearance.v1');reset('layout.v1')
 run('library',0);lib=cfg/'plz-library.v1';assert lib.exists()
 run('org',0);assert struct.unpack_from('<I',lib.read_bytes(),12)[0]==1
 for i,n in enumerate(('z01.nro','z02.nro'),1):
  content=bytearray(nro.read_bytes());at=128+56+len(jpeg)
  content[at:at+32]=f"Z{i:02d} fixture".encode().ljust(32,b"\0")
  (nro.parent/n).write_bytes(content)
 run('warm',0);run('multi_move',0)
 content=lib.read_bytes();version,nfolders,nentries=struct.unpack_from('<III',content,8);pos=24+(4 if version>=4 else 0)+(4 if version>=5 else 0);ids=[]
 for _ in range(nfolders):
  fid,color,n=struct.unpack_from('<III',content,pos);ids.append(fid);pos+=12+n+(4 if version>=4 else 0)+(4 if version>=5 else 0)+(4 if version>=7 else 0)
 members={}
 for _ in range(nentries):
  kind,folder,flags,n=struct.unpack_from('<IIII',content,pos);pos+=16;ident=content[pos:pos+n].decode();pos+=n;n=struct.unpack_from('<I',content,pos)[0];pos+=4+n
  if version>=3:n=struct.unpack_from('<I',content,pos)[0];pos+=4+n
  if version>=4:pos+=8
  members[ident]=folder
 assert len(ids)==1 and members['sdmc:/switch/test.nro']==ids[0] and sum(v==ids[0] for v in members.values())>=2,members
 for n in ('z01.nro','z02.nro'):(nro.parent/n).unlink()
 run('folder_back',1);run('folder_resume',1);reset('plz-library.v1');reset('navigation.v1')
 run('launch_rejected',0);assert not (cfg/'navigation.v1').exists();run('launch',1)
 run('search',1)
 run('browser',0)
 prior_library={p.name:p.read_bytes() for p in cfg.glob('plz-library.v1*') if p.is_file()}
 external=d/'sdmc:/AExternal';external.mkdir();manual=external/'Manual.nro';manual.write_bytes(nro.read_bytes())
 run('browser_selected',0);assert manual.read_bytes()==nro.read_bytes()
 manual.unlink();external.rmdir();reset('plz-library.v1')
 for name,payload in prior_library.items():(cfg/name).write_bytes(payload)
 for mode in ('diagnostics','access','layout','audio'):run(mode,0)
 # Actual native local player UI and playlist save via GLES, synthetic PCM only.
 track=d/"sdmc:/Music/Local test.wav";track.parent.mkdir()
 with wave.open(str(track),"wb") as w:
  w.setparams((1,2,48000,0,"NONE","not compressed"));w.writeframes(struct.pack("<h",2222)*48000*45)
 run("local_playlist",0)
 playlist=(cfg/"local-playlist.v1").read_bytes()
 assert playlist[:8]==b"PLZLST01" and struct.unpack_from("<III",playlist,8)==(1,1,1) and b"Music/Local test.wav" in playlist
 assert zlib.crc32(playlist[:-4])==struct.unpack_from("<I",playlist,len(playlist)-4)[0]
 for name in ("plz-library.v1","navigation.v1","home-placement.v1","virtual-apps.v1","toolbar.v1","plz-appearance.v1","layout.v1"):reset(name)
 run("vapp_library",0,"VAPPS real Music")
 pin=(cfg/"virtual-apps.v1").read_bytes()
 assert pin[:8]==b"PLZVAPP1" and struct.unpack_from("<I",pin,8)[0]==3
 reset("navigation.v1");run("vapp_resume",0,"VAPPS real Music")
 assert (cfg/"virtual-apps.v1").read_bytes()==pin
 reset("navigation.v1");reset("toolbar.v1")
 run("vapp_toolbar_assign",0)
 record=12+5*(4+8*(3+1024))+4;toolbar=cfg/"toolbar.v1"
 assert toolbar.read_bytes().startswith(b"PLZTBR02") and toolbar.read_bytes()[record:record+3]==bytes([0,12,27])
 run("vapp_toolbar_open",0,"VAPP toolbar history opened")
 run("vapp_music_toolbar_assign",0)
 assert toolbar.read_bytes().startswith(b"PLZTBR01") and toolbar.read_bytes()[record:record+3]==bytes([0,10,27])
 run("vapp_music_toolbar_open",0,"VAPP toolbar music opened")
 reset("navigation.v1");reset("toolbar.v1")
 original=nro.read_bytes();readonly=d/"sdmc:/safe-readonly.txt";readonly.write_bytes(b"synthetic untouched file")
 diagnostics_before={p.name for p in cfg.iterdir() if p.name.startswith("diagnostic")}
 run("vapp_tools_library",0,"VAPP_TOOLS real read-only")
 pins=(cfg/"virtual-apps.v1").read_bytes()
 assert pins[:8]==b"PLZVAPP2" and struct.unpack_from("<I",pins,8)[0]==15
 reset("navigation.v1");run("vapp_tools_resume",0,"VAPP_TOOLS real read-only")
 assert pins==(cfg/"virtual-apps.v1").read_bytes()
 reset("navigation.v1");run("vapp_files_toolbar_assign",0)
 assert toolbar.read_bytes().startswith(b"PLZTBR03") and toolbar.read_bytes()[record:record+3]==bytes([0,13,27])
 run("vapp_files_toolbar_open",0,"VAPP File Manager toolbar opened")
 run("vapp_monitor_toolbar_assign",0)
 assert toolbar.read_bytes().startswith(b"PLZTBR03") and toolbar.read_bytes()[record:record+3]==bytes([0,14,27])
 run("vapp_monitor_toolbar_open",0,"VAPP System Monitor toolbar opened")
 run("monitor_report_touch",0,"MONITOR_REPORT pointer export verified")
 run("monitor_report_mouse",0,"MONITOR_REPORT pointer export verified")
 reset("navigation.v1");run("vapp_search_files",0,"VAPP search files opened")
 # Built-in File Manager uses actual controller, touch and mouse paths. Existing user file stays byte-for-byte identical.
 protected_workspace=d/"sdmc:/Nintendo/workspace-guard-fixture.txt";protected_parent_exists=protected_workspace.parent.exists();protected_workspace.parent.mkdir(exist_ok=True);protected_workspace.write_bytes(b"untouched protected data")
 for workspace_input in ("controller","touch","mouse"):
     reset("navigation.v1");workspace_root=d/"sdmc:/switch/Plaza-NX2/workspace";assert not workspace_root.exists()
     run("vapp_workspace_"+workspace_input,0,"FILE_WORKSPACE confirmed")
     assert (workspace_root/"A").is_dir() and sorted(p.name for p in workspace_root.iterdir())==["A"]
     assert readonly.read_bytes()==b"synthetic untouched file" and nro.read_bytes()==original and protected_workspace.read_bytes()==b"untouched protected data" and not (d/"sdmc:/A").exists()
     (workspace_root/"A").rmdir();workspace_root.rmdir()
 for rename_input in ("controller","touch","mouse"):
     reset("navigation.v1");workspace_root=d/"sdmc:/switch/Plaza-NX2/workspace";assert not workspace_root.exists()
     (workspace_root/"A").mkdir(parents=True);(workspace_root/"B").mkdir();(workspace_root/"A/note.txt").write_bytes(b"ordinary workspace document");(workspace_root/"B/note.txt").write_bytes(b"untouched target")
     run("vapp_rename_"+rename_input,0,"FILE_RENAME confirmed")
     assert sorted(p.name for p in workspace_root.iterdir())==["B","C"] and (workspace_root/"C/note.txt").read_bytes()==b"ordinary workspace document" and (workspace_root/"B/note.txt").read_bytes()==b"untouched target"
     assert readonly.read_bytes()==b"synthetic untouched file" and nro.read_bytes()==original and protected_workspace.read_bytes()==b"untouched protected data" and not (d/"sdmc:/C").exists()
     for folder in ("B","C"):(workspace_root/folder/"note.txt").unlink();(workspace_root/folder).rmdir()
     workspace_root.rmdir()
 protected_workspace.unlink()
 if not protected_parent_exists:protected_workspace.parent.rmdir()
 reset("navigation.v1");run("vapp_search_monitor",0,"VAPP search monitor opened")
 assert readonly.read_bytes()==b"synthetic untouched file" and nro.read_bytes()==original
 new_reports=[p for p in cfg.iterdir() if p.name.startswith("diagnostic") and p.name not in diagnostics_before]
 assert len(new_reports)==4, new_reports
 for report in new_reports:
     body=report.read_text();assert "Frame history (latest " in body and "Startup first successful present (us): " in body and "Startup original quick discovery complete (us): " in body and "Startup first observed Home action (us): " in body and "oldest to newest" in body and "sdmc:" not in body and "safe-readonly.txt" not in body and "Test local art" not in body
 reset("navigation.v1");reset("toolbar.v1");reset("layout.v1");reset("plz-appearance.v1")
 store_root=cfg.parent/"store";store_root.mkdir(exist_ok=True)
 metadata=store_root/"core.json";metadata.write_text('{"name":"Fixture","packages":[{"name":"sample","version":"1.0","title":"Synthetic metadata","category":"Tools","file":"sample.nro","sha256":"ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad","size":3,"direct_url":"https://hpak.ouncebrew.org/core/packages/sample/1.0"}]}')
 meta=metadata.read_bytes();before={p.name:p.read_bytes() for p in (cfg.parent/"addons").rglob("*") if p.is_file()} if (cfg.parent/"addons").exists() else {}
 run("vapp_shop_library",0,"VAPP_SHOP real independent/local catalog and Theme Studio")
 pins=(cfg/"virtual-apps.v1").read_bytes()
 assert pins[:8]==b"PLZVAPP3" and struct.unpack_from("<I",pins,8)[0]==63
 assert "columns=6" in (cfg/"layout.v1").read_text()
 reset("navigation.v1");run("vapp_shop_resume",0,"VAPP_SHOP real independent/local catalog and Theme Studio")
 assert pins==(cfg/"virtual-apps.v1").read_bytes()
 reset("navigation.v1");reset("layout.v1")
 run("vapp_store_toolbar_assign",0)
 assert toolbar.read_bytes().startswith(b"PLZTBR04") and toolbar.read_bytes()[record:record+3]==bytes([0,15,27])
 run("vapp_store_toolbar_open",0,"VAPP Store read-only opened")
 run("vapp_studio_toolbar_open",0,"VAPP Theme Studio opened")
 appearance=cfg/"plz-appearance.v1";before_palette=appearance.read_bytes();layout_before=(cfg/"layout.v1").read_bytes() if (cfg/"layout.v1").exists() else None
 reset("navigation.v1");run("studio_palette_cancel",0,"STUDIO_PALETTE");assert appearance.read_bytes()==before_palette
 reset("navigation.v1");run("studio_palette_apply",0,"STUDIO_PALETTE");changed_palette=appearance.read_bytes()
 assert changed_palette!=before_palette and changed_palette[:12]==before_palette[:12] and bytes.fromhex("28252400") in changed_palette
 assert ((cfg/"layout.v1").read_bytes() if (cfg/"layout.v1").exists() else None)==layout_before
 appearance.write_bytes(before_palette)
 reset("navigation.v1");run("studio_palette_touch",0,"STUDIO_PALETTE");assert appearance.read_bytes()==changed_palette
 appearance.write_bytes(before_palette)

 # Local immutable saved palette per style: actual entry, explicit apply, no overwrite or live preview mutation.
 old_toolbar=(cfg/"toolbar.v1").read_bytes()
 tb=bytearray(b"PLZTBR01"+struct.pack("<I",1))
 for style_id in range(6):tb+=struct.pack("<I",1)+bytes([0,2,27])+bytes(1024)+bytes(7*1027)
 tb+=struct.pack("<I",zlib.crc32(tb));(cfg/"toolbar.v1").write_bytes(tb)
 for style_id in range(6):
     for mode_name in ("studio_preset_controller","studio_preset_cancel","studio_preset_touch","studio_preset_mouse"):
         reset("navigation.v1")
         preset=cfg/("plz-palette-preset-%d.v1"%style_id)
         preset.unlink(missing_ok=True)
         orig=bytearray(b"PLZPA001"+struct.pack("<I",style_id)+bytes(144))
         struct.pack_into("<II",orig,12+style_id*24,1,0x123456)
         h=2166136261
         for byte in orig:h=((h^byte)*16777619)&0xffffffff
         orig+=struct.pack("<I",h);appearance.write_bytes(orig)
         run(mode_name,0,"STUDIO_PRESET verified")
         assert preset.read_bytes()==orig
         result=appearance.read_bytes()
         if mode_name.endswith("cancel"):assert result!=orig and bytes.fromhex("28252400") in result
         else:assert result==orig
         preset.unlink()
         assert ((cfg/"layout.v1").read_bytes() if (cfg/"layout.v1").exists() else None)==layout_before
 appearance.write_bytes(before_palette)
 (cfg/"toolbar.v1").write_bytes(old_toolbar)

 # Fixed inbox: real PNG decode, preview/apply/cancel, invalid selection guard and restart on all styles.
 wallcfg=cfg/"plz-wallpaper-choices.v1"
 wallinbox=cfg.parent/"themes"/"inbox";wallinbox.mkdir(parents=True,exist_ok=True)
 wallone=wallinbox/"wallpaper-1.png";walltwo=wallinbox/"wallpaper-2.png"
 wallpng=bytes(map(int,re.search(r"png\[\]=\{([^}]+)\}",fixture).group(1).split(",")))
 wallone.write_bytes(wallpng);walltwo.write_bytes(b"invalid image")
 old_toolbar=(cfg/"toolbar.v1").read_bytes()
 tb=bytearray(b"PLZTBR01"+struct.pack("<I",1))
 for style_id in range(6):tb+=struct.pack("<I",1)+bytes([0,2,27])+bytes(1024)+bytes(7*1027)
 tb+=struct.pack("<I",zlib.crc32(tb));(cfg/"toolbar.v1").write_bytes(tb)
 for style_id in range(6):
     for mode_name in ("wall_cancel","wall_touch","wall_mouse","wall_apply"):
         reset("navigation.v1");reset("plz-wallpaper-choices.v1")
         orig=bytearray(b"PLZPA001"+struct.pack("<I",style_id)+bytes(144));h=2166136261
         for byte in orig:h=((h^byte)*16777619)&0xffffffff
         orig+=struct.pack("<I",h);appearance.write_bytes(orig)
         run(mode_name,0,"WALLPAPER_INBOX verified")
         assert appearance.read_bytes()==orig
         if mode_name=="wall_cancel":assert not wallcfg.exists()
         else:
             wall_expected=b"PLZWAL01"+bytes(1 if i==style_id else 0 for i in range(6));h=2166136261
             for byte in wall_expected:h=((h^byte)*16777619)&0xffffffff
             assert wallcfg.read_bytes()==wall_expected+struct.pack("<I",h)
         assert wallone.read_bytes()==wallpng and walltwo.read_bytes()==b"invalid image"
     reset("navigation.v1");run("wall_resume",0,"WALLPAPER_INBOX verified")
 reset("plz-wallpaper-choices.v1");wallone.unlink();walltwo.unlink();wallinbox.rmdir()
 appearance.write_bytes(before_palette);(cfg/"toolbar.v1").write_bytes(old_toolbar)

 # Actual no-controller organization modal on a separate synthetic SD/config.
 for org_mode in ("org_pointer_touch","org_pointer_mouse"):
     with tempfile.TemporaryDirectory(prefix="plz-org-pointer-") as temp_org:
         od=Path(temp_org);oc=od/"sdmc:/switch/Plaza-NX2/config";oc.mkdir(parents=True)
         (od/"sdmc:/switch/test.nro").write_bytes(nro.read_bytes())
         (oc/"tutorial.v1").write_bytes((cfg/"tutorial.v1").read_bytes())
         tb=bytearray(b"PLZTBR01"+struct.pack("<I",1))
         for st in range(6):
             acts=[0,8,4,3,6,5,2][:3 if st<3 else 7 if st==5 else 5]
             if st==5:acts[0]=7
             tb+=struct.pack("<I",len(acts))
             for k in range(8):tb+=bytes([0,acts[k],27])+bytes(1024) if k<len(acts) else bytes(1027)
         tb+=struct.pack("<I",zlib.crc32(tb));(oc/"toolbar.v1").write_bytes(tb)
         out=subprocess.run([exe],cwd=od,env={**os.environ,"PLZ_GRAPHICS_TEST":org_mode,"EGL_PLATFORM":"surfaceless"},capture_output=True,text=True,timeout=40)
         assert out.returncode==0 and "ORG_POINTER pages keyboard backspace cancel create verified" in out.stdout,(org_mode,out.returncode,out.stdout,out.stderr)
         assert (od/"sdmc:/switch/test.nro").read_bytes()==nro.read_bytes()
         trace=re.search(r"HOST_GPU_CLOSE frames=(\d+) changed=(\d+) nonflat=(\d+) hash=([0-9a-f]+) loads=(\d+)",out.stdout)
         assert trace and int(trace[1])>0 and int(trace[3])==int(trace[1]) and int(trace[5])==0,out.stdout
         print(org_mode,out.stdout.strip(),flush=True)
 # Default Home Options: no assigned toolbar shortcut and no controller.
 for options_style in range(8):
     for options_mode in ("home_options_touch","home_options_mouse"):
         with tempfile.TemporaryDirectory(prefix="plz-home-options-") as temp_org:
             od=Path(temp_org);oc=od/"sdmc:/switch/Plaza-NX2/config";oc.mkdir(parents=True)
             (od/"sdmc:/switch/test.nro").write_bytes(nro.read_bytes())
             (oc/"tutorial.v1").write_bytes((cfg/"tutorial.v1").read_bytes())
             options_appearance=bytearray(b"PLZPA001"+struct.pack("<I",min(options_style,5))+bytes(144));h=2166136261
             for byte in options_appearance:h=((h^byte)*16777619)&0xffffffff
             options_appearance+=struct.pack("<I",h);(oc/"plz-appearance.v1").write_bytes(options_appearance)
             if options_style==6:(oc/"layout.v1").write_text("version=1\nenabled=1\ncolumns=6\nrows=2\ngrid_x=42\ngrid_y=174\ngrid_w=1196\ngrid_h=292\ninfo_x=50\ninfo_y=107\ninfo_w=1180\ninfo_h=55\nstatus_x=40\nstatus_y=20\nstatus_w=1200\nstatus_h=56\nactions_x=240\nactions_y=486\nactions_w=800\nactions_h=124\n")
             if options_style==7:(oc/"layout.v1").write_text("version=1\nenabled=1\ninfo_x=65\ninfo_y=72\ninfo_w=300\ninfo_h=55\n")
             out=subprocess.run([exe],cwd=od,env={**os.environ,"PLZ_GRAPHICS_TEST":options_mode,"EGL_PLATFORM":"surfaceless"},capture_output=True,text=True,timeout=45)
             assert out.returncode==0 and "HOME_OPTIONS default pointer target/cancel verified" in out.stdout and "ORG_POINTER pages keyboard backspace cancel create verified" in out.stdout,(options_style,options_mode,out.returncode,out.stdout,out.stderr)
             assert (od/"sdmc:/switch/test.nro").read_bytes()==nro.read_bytes()
             print(options_style,options_mode,out.stdout.strip(),flush=True)
 # Entire custom color editor without controller: both inputs, reset, Cancel and Save.
 for rgb_mode in ("rgb_touch_cancel","rgb_mouse_cancel","rgb_touch_save","rgb_mouse_save"):
     reset("navigation.v1");run(rgb_mode,0,"RGB_POINTER")
     rgb=appearance.read_bytes();style_id=struct.unpack_from("<I",before_palette,8)[0];offset=12+24*style_id
     if rgb_mode.endswith("cancel"):assert rgb==before_palette
     else:
         assert rgb[:offset]==before_palette[:offset] and rgb[offset+8:-4]==before_palette[offset+8:-4]
         mask,color=struct.unpack_from("<II",rgb,offset);assert mask==(struct.unpack_from("<I",before_palette,offset)[0]|1) and color==0x80ff00
     assert ((cfg/"layout.v1").read_bytes() if (cfg/"layout.v1").exists() else None)==layout_before
     appearance.write_bytes(before_palette)

 reset("navigation.v1");run("vapp_search_store",0,"VAPP Store read-only opened")
 reset("navigation.v1");run("vapp_search_studio",0,"VAPP Theme Studio opened")
 after={p.name:p.read_bytes() for p in (cfg.parent/"addons").rglob("*") if p.is_file()} if (cfg.parent/"addons").exists() else {}
 assert metadata.read_bytes()==meta and before==after and nro.read_bytes()==original and readonly.read_bytes()==b"synthetic untouched file"
 reset("navigation.v1");reset("toolbar.v1");reset("layout.v1");reset("plz-appearance.v1")
 run("vapp_controller_library",0,"VAPP Controller Manager opened")
 pins=(cfg/"virtual-apps.v1").read_bytes()
 assert pins[:8]==b"PLZVAPP4" and zlib.crc32(pins[:-4])==struct.unpack_from("<I",pins,len(pins)-4)[0]
 assert (0x504c0008,1,0) in [struct.unpack_from("<III",pins,12+12*j) for j in range(struct.unpack_from("<I",pins,8)[0])]
 reset("navigation.v1");run("vapp_controller_resume",0,"VAPP Controller Manager opened")
 reset("navigation.v1");run("vapp_controller_toolbar_assign",0)
 assert toolbar.read_bytes().startswith(b"PLZTBR05") and toolbar.read_bytes()[record:record+3]==bytes([0,16,27])
 run("vapp_controller_toolbar_open",0,"VAPP Controller Manager opened")
 reset("navigation.v1");run("vapp_search_controller",0,"VAPP Controller Manager opened")
 reset("navigation.v1");reset("toolbar.v1");reset("layout.v1");reset("plz-appearance.v1")
 run("vapp_updates_library",0,"VAPP Update Center opened")
 pins=(cfg/"virtual-apps.v1").read_bytes()
 assert pins[:8]==b"PLZVAPP4" and zlib.crc32(pins[:-4])==struct.unpack_from("<I",pins,len(pins)-4)[0]
 assert (0x504c0006,1,0) in [struct.unpack_from("<III",pins,12+12*j) for j in range(struct.unpack_from("<I",pins,8)[0])]
 reset("navigation.v1");run("vapp_updates_resume",0,"VAPP Update Center opened")
 reset("navigation.v1");run("vapp_updates_toolbar_assign",0)
 assert toolbar.read_bytes().startswith(b"PLZTBR06") and toolbar.read_bytes()[record:record+3]==bytes([0,17,27])
 run("vapp_updates_toolbar_open",0,"VAPP Update Center opened")
 reset("navigation.v1");run("vapp_search_updates",0,"VAPP Update Center opened")
 reset("navigation.v1");reset("toolbar.v1");reset("layout.v1");reset("plz-appearance.v1")
 run("vapp_addons_library",0,"VAPP Add-on Manager opened")
 pins=(cfg/"virtual-apps.v1").read_bytes()
 assert pins[:8]==b"PLZVAPP4" and zlib.crc32(pins[:-4])==struct.unpack_from("<I",pins,len(pins)-4)[0]
 assert (0x504c0009,1,0) in [struct.unpack_from("<III",pins,12+12*j) for j in range(struct.unpack_from("<I",pins,8)[0])]
 reset("navigation.v1");run("vapp_addons_resume",0,"VAPP Add-on Manager opened")
 reset("navigation.v1");run("vapp_addons_toolbar_assign",0)
 assert toolbar.read_bytes().startswith(b"PLZTBR07") and toolbar.read_bytes()[record:record+3]==bytes([0,18,27])
 run("vapp_addons_toolbar_open",0,"VAPP Add-on Manager opened")
 reset("navigation.v1");run("vapp_search_addons",0,"VAPP Add-on Manager opened")
 reset("navigation.v1");reset("toolbar.v1");reset("layout.v1");reset("plz-appearance.v1")
 runtime=d/"sdmc:/switch/butterscotch";runtime.mkdir();native=runtime/"butterscotch.nro";marker=runtime/"data.win"
 fake=bytearray(128);fake[16:20]=b"NRO0";struct.pack_into("<I",fake,24,128);native.write_bytes(fake);marker.write_bytes(b"Synthetic marker only")
 run("vapp_pc_library",0,"VAPP PC Gaming Center opened")
 pins=(cfg/"virtual-apps.v1").read_bytes()
 assert pins[:8]==b"PLZVAPP4" and zlib.crc32(pins[:-4])==struct.unpack_from("<I",pins,len(pins)-4)[0]
 assert (0x504c000a,1,0) in [struct.unpack_from("<III",pins,12+12*j) for j in range(struct.unpack_from("<I",pins,8)[0])]
 reset("navigation.v1");run("vapp_pc_resume",0,"VAPP PC Gaming Center opened")
 reset("navigation.v1");run("vapp_pc_toolbar_assign",0)
 assert toolbar.read_bytes().startswith(b"PLZTBR08") and toolbar.read_bytes()[record:record+3]==bytes([0,19,27])
 run("vapp_pc_toolbar_open",0,"VAPP PC Gaming Center opened")
 reset("navigation.v1");run("vapp_search_pc",0,"VAPP PC Gaming Center opened")
 assert native.read_bytes()==fake and marker.read_bytes()==b"Synthetic marker only"
 native.unlink();marker.unlink();runtime.rmdir()
 reset("navigation.v1");reset("toolbar.v1");reset("layout.v1");reset("plz-appearance.v1")
 snapshot=cfg.parent/"steam-library.tsv"
 synthetic="PLZSTEAM1\n2027-01-02T09:00:00Z\n3\n123\tAlpha\n456\tZulu\n789\t日本語\n".encode()
 snapshot.write_bytes(synthetic)
 run("vapp_steam_library",0,"VAPP Steam Library opened")
 pins=(cfg/"virtual-apps.v1").read_bytes()
 assert pins[:8]==b"PLZVAPP4" and zlib.crc32(pins[:-4])==struct.unpack_from("<I",pins,len(pins)-4)[0]
 assert (0x504c000b,1,0) in [struct.unpack_from("<III",pins,12+12*j) for j in range(struct.unpack_from("<I",pins,8)[0])]
 reset("navigation.v1");run("vapp_steam_resume",0,"VAPP Steam Library opened")
 reset("navigation.v1");run("vapp_steam_toolbar_assign",0)
 assert toolbar.read_bytes().startswith(b"PLZTBR09") and toolbar.read_bytes()[record:record+3]==bytes([0,20,27])
 run("vapp_steam_toolbar_open",0,"VAPP Steam Library opened")
 reset("navigation.v1");run("vapp_search_steam",0,"VAPP Steam Library opened")
 assert snapshot.read_bytes()==synthetic;snapshot.unlink()
 for name in ("plz-library.v1","navigation.v1","virtual-apps.v1","home-placement.v1","toolbar.v1","layout.v1","plz-appearance.v1"):reset(name)
 run("org",0)
 library=cfg/"plz-library.v1";assert struct.unpack_from("<I",library.read_bytes(),12)[0]==1
 run("vapp_org_move",0,"VAPP_ORG actual mixed folder move/open/back")
 def virtual_org_record():
     b=(cfg/"virtual-apps.v1").read_bytes()
     assert b[:8]==b"PLZVAPP4" and zlib.crc32(b[:-4])==struct.unpack_from("<I",b,len(b)-4)[0]
     n=struct.unpack_from("<I",b,8)[0];assert n==11
     return {ident:(flags,folder) for ident,flags,folder in (struct.unpack_from("<III",b,12+12*j) for j in range(n))}
 assert virtual_org_record()[0x504c0001]==(2,1) and b"virtual:music" not in library.read_bytes()
 nav_snapshot=(cfg/"navigation.v1").read_bytes()
 reset("navigation.v1");run("touch_folder",0,"TOUCH verified press=")
 reset("navigation.v1");(cfg/"navigation.v1").write_bytes(nav_snapshot)
 # Music was opened within A: restart must restore typed folder and selected app exactly.
 run("vapp_org_resume",0,"VAPP_ORG exact folder restart and remove")
 assert virtual_org_record()[0x504c0001]==(3,0)
 reset("navigation.v1");run("touch_music",0,"MUSIC_SEARCH_TOUCH keyboard=")
 import_audio=d/"sdmc:/Music/Import second.wav"
 with wave.open(str(import_audio),"wb") as w:
     w.setparams((1,2,48000,0,"NONE","not compressed"));w.writeframes(struct.pack("<h",2222)*48000*15)
 import_inbox=cfg.parent/"playlist-inbox";import_inbox.mkdir()
 (import_inbox/"fixture.m3u8").write_text("Music/Import second.wav\nMusic/Local test.wav\n")
 reset("navigation.v1");run("touch_music_import",0,"MUSIC_IMPORT_TOUCH")
 imported_playlist=(cfg/"local-playlist.v1").read_bytes()
 assert imported_playlist[:8]==b"PLZLST01" and struct.unpack_from("<III",imported_playlist,8)==(1,1,2)
 assert imported_playlist.find(b"Music/Import second.wav")<imported_playlist.find(b"Music/Local test.wav") and zlib.crc32(imported_playlist[:-4])==struct.unpack_from("<I",imported_playlist,len(imported_playlist)-4)[0]
 reset("local-playlist.v1");import_audio.unlink();(import_inbox/"fixture.m3u8").unlink();import_inbox.rmdir()


 reset("navigation.v1");run("touch_library",0,"TOUCH verified press=")
 # Actual held built-in gesture in explicit manual layout: cancel, controller Undo, touch into same ordinary folder, controller out.
 placement=cfg/"home-placement.v1"
 manual=b"PLZHOM02"+struct.pack("<II",2,6)+struct.pack("<II",0,0)*5+struct.pack("<II",2,3)
 manual+=struct.pack("<IIII",0,3,0x504c0001,0)+struct.pack("<IIII",1,2,0xfffffffc,0)+struct.pack("<IIII",2,2,1,0)
 placement.write_bytes(manual+struct.pack("<I",zlib.crc32(manual)))
 for drag_mode in ("vapp_drag_cancel","vapp_drag_savefail","vapp_drag_undo","vapp_drag_touch","vapp_drag_out","vapp_drag_mouse","vapp_drag_out"):
     org_file=cfg/"virtual-apps.v1";prior=org_file.read_bytes();blocked=cfg/"virtual-apps.v1.tmp"
     if drag_mode=="vapp_drag_savefail":blocked.mkdir()
     reset("navigation.v1");run(drag_mode,0,"VAPP_DRAG actual typed lift and confirmation")
     if drag_mode in ("vapp_drag_cancel","vapp_drag_savefail"):assert org_file.read_bytes()==prior
     if drag_mode=="vapp_drag_savefail":assert blocked.is_dir();blocked.rmdir()
     assert virtual_org_record()[0x504c0001]==((2,1) if drag_mode in ("vapp_drag_touch","vapp_drag_mouse") else (3,0)),drag_mode
     assert struct.pack("<IIII",0,3,0x504c0001,0) in placement.read_bytes(),drag_mode
 assert nro.read_bytes()==original and readonly.read_bytes()==b"synthetic untouched file"
 reset("home-placement.v1")
 reset("navigation.v1");run("vapp_org_favourites",0,"VAPP_ORG real favourite entry")
 reset("navigation.v1");run("vapp_org_delete",0,"VAPP_ORG ordinary folder delete returns built-in to Home")
 assert struct.unpack_from("<I",library.read_bytes(),12)[0]==0 and virtual_org_record()[0x504c0001]==(3,0)
 assert nro.read_bytes()==original and readonly.read_bytes()==b"synthetic untouched file"
 print('Full launcher GPU host pbuffer lifecycle: scripted flows PASS, real pixels and ordinary NRO loader recording')
