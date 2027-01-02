#!/usr/bin/env python3
"""Host recording-stub lifecycle tests; no native GPU or loader verification."""
from pathlib import Path
import tempfile,subprocess,os,struct,hashlib,re,wave,zlib
root=Path(__file__).resolve().parents[1]
src=["src/platform/controller_status_switch2.c","src/ui/controller_status_view.c","src/platform/local_update_view.c","src/updates/local_update.c","src/app/time_capsule.c","src/app/museum_articles.c","src/ui/time_capsule_view.c","src/ui/museum_media.c","src/platform/rom_screen_switch2.c","src/discovery/rom_catalog.c","src/ui/rom_view.c","src/platform/store_worker.c","src/ui/store_view.c","src/addons/addon_package.c","src/addons/hpak_catalog.c","src/platform/switch2_graphics.c","src/app/pc_runtime.c","src/platform/pc_runtime_worker.c","src/ui/pc_runtime_view.c","src/ui/steam_library_view.c","src/app/session.c","src/app/launch.c","src/app/stream_handoff.c","src/platform/stream_worker.c","src/ui/stream_view.c","src/app/library_view.c","src/app/virtual_apps.c","src/app/navigation_state.c","src/app/home_placement.c","src/app/direct_drag.c","src/app/cartridge.c","src/platform/cartridge_ns.c","src/app/file_browser.c","src/ui/file_browser_view.c","src/app/file_ops.c","src/ui/file_ops_panel.c","src/app/diagnostics.c","src/ui/diagnostics_view.c","src/ui/home_placement_view.c","src/app/organization.c","src/app/brerun_association.c","src/ui/brerun_link_view.c","src/app/installed_titles.c","src/app/system_status.c","src/platform/system_switch2.c","src/app/cpu_metrics.c","src/platform/cpu_metrics_switch2.c","src/platform/pointer_switch2.c","src/platform/hot_reload_switch2.c","src/platform/plugins_switch2.c","src/ui/pointer_input.c","src/platform/audio_switch2.c","src/audio/mixer.c","src/audio/compressed_source.c","src/audio/vorbis_source.c","src/audio/track_tags.c","src/audio/album_art.c","src/platform/album_art_worker.c","src/audio/music_source.c","src/audio/local_player.c","src/audio/local_catalog.c","src/audio/local_playlist.c","src/ui/local_player_view.c","src/audio/preferences.c","src/ui/audio_view.c","src/ui/layout_config.c","src/ui/system_view.c","src/platform/installed_ns.c","src/ui/organization_view.c","src/app/update_center.c","src/app/release_check.c","src/app/release_transport.c","src/ui/update_view.c",
     "src/core/library.c","src/discovery/scan.c","src/discovery/nro_metadata.c","src/discovery/nup_metadata.c","src/core/sha256.c","src/ui/menu_view.c","src/ui/home_toolbar.c",
     "src/ui/appearance.c","src/ui/raster.c","src/ui/raster_worker.c","src/ui/background.c","src/ui/icon_decode.c","src/ui/icon_cache.c","src/ui/icon_override.c","src/ui/accessibility.c","src/ui/developer_overlay.c","src/ui/search_view.c","src/ui/controls.c","src/ui/tutorial.c","src/ui/artwork_cache.c","src/platform/background_worker.c","tests/native_graphics_stub/stub.c"]
with tempfile.TemporaryDirectory(prefix="plz-graphics-") as tmp:
    d=Path(tmp);exe=d/"graphics"
    subprocess.run(["cc","-pthread",*(["-g","-no-pie","-fsanitize=address,undefined"] if os.environ.get("PLZ_HOST_SANITIZE")=="1" else []),"-D_POSIX_C_SOURCE=200809L","-D__SWITCH2__","-DPLZ_HOST_RECORDING","-DPLZ_PROGRESS_TRACE","-DPLZ_HAVE_COMPRESSED","-DPLZ_RASTER_PARALLEL","-std=c11","-pedantic","-Wall","-Wextra","-Werror",
      *["-I"+str(root/p) for p in ["tests/native_graphics_stub","src/app","src/core","src/discovery","src/ui","src/platform","src/audio","src/addons","src/updates"]],
      *[str(root/p) for p in src],"-Wl,--wrap=plz_local_update_paint","-Wl,--wrap=plz_update_paint","-Wl,--wrap=plz_controller_view_paint","-Wl,--wrap=plz_rom_view_paint","-Wl,--wrap=plz_session_refresh_selected_nro","-Wl,--wrap=plz_icon_override_read_report","-Wl,--wrap=plz_org_inventory_notice_paint","-Wl,--wrap=plz_org_paint_artwork","-Wl,--wrap=plz_session_rescan","-Wl,--wrap=plz_menu_paint_status","-Wl,--wrap=plz_pointer_feedback_paint","-Wl,--wrap=plz_menu_folder_decorations","-Wl,--wrap=plz_direct_drag_paint","-Wl,--wrap=plz_file_browser_accept","-Wl,--wrap=plz_file_browser_back","-Wl,--wrap=plz_plugins_new","-Wl,--wrap=plz_steam_view_paint","-Wl,--wrap=plz_runtime_view_paint","-Wl,--wrap=plz_runtime_review_root","-Wl,--wrap=plz_history_view_open","-Wl,--wrap=plz_history_view_paint","-Wl,--wrap=plz_local_view_paint_art","-Wl,--wrap=plz_file_browser_paint_mode","-Wl,--wrap=plz_file_browser_paint","-Wl,--wrap=plz_diagnostics_view_paint","-Wl,--wrap=plz_search_panel_paint","-Wl,--wrap=plz_store_view_paint","-Wl,--wrap=plz_settings_style_preview","-Wl,--wrap=plz_background_worker_inbox","-Wl,--wrap=plz_background_worker_get","-Wl,--wrap=plz_color_editor_paint","-Wl,--wrap=plz_store_view_tick","-Wl,--wrap=plz_addon_list","-Wl,--wrap=plz_addon_inspect","-lm","-o",str(exe)],check=True)
    (d/"sdmc:/switch").mkdir(parents=True)
    nro=d/"sdmc:/switch/test.nro";data=bytearray(128);data[16:20]=b"NRO0";struct.pack_into("<I",data,24,len(data))
    fixture=(root/"tests/icon_fixtures.h").read_text()
    jpeg=bytes(map(int,re.search(r"jpeg\[\]=\{([^}]+)\}",fixture).group(1).split(",")))
    asset=bytearray(56);asset[:4]=b"ASET"
    struct.pack_into("<QQQQ",asset,8,56,len(jpeg),56+len(jpeg),0x4000)
    nacp=bytearray(0x4000);nacp[:14]=b"Test local art"
    data+=asset+jpeg+nacp
    nro.write_bytes(data);expected=hashlib.sha256(data).hexdigest()
    config=d/"sdmc:/switch/Plaza-NX2/config/plz-appearance.v1"
    def run(mode,expected_code,expected_close=None):
        out=subprocess.run([exe],cwd=d,env={**os.environ,"PLZ_GRAPHICS_TEST":mode},capture_output=True,text=True,timeout=30)
        assert out.returncode==expected_code,(mode,out.returncode,out.stdout,out.stderr)
        if expected_close is not None:assert expected_close in out.stdout,(mode,out.stdout,out.stderr)
        print(mode, out.stdout.strip(),flush=True)
    def reset(name):
        for suffix in ("",".bak",".tmp",".corrupt",".bak.tmp"):
            (config.parent/(name+suffix)).unlink(missing_ok=True)
    nav=config.parent/"navigation.v1"
    def nav_state():
        data=nav.read_bytes()
        assert data.startswith(b"PLZNAV01") and len(data)==40+1024+96+4
        assert zlib.crc32(data[:-4])==struct.unpack_from("<I",data,len(data)-4)[0]
        kind,sort,restore_sort,folder,selected_folder,fallback,filter,flags=struct.unpack_from("<8I",data,8)
        identity=data[40:40+1024].split(b"\0",1)[0].decode()
        query=data[40+1024:40+1024+96].split(b"\0",1)[0].decode()
        return kind,folder,fallback,identity,query,flags
    def style():
        return struct.unpack_from("<I",config.read_bytes(),8)[0] if config.exists() else 5
    # Real monotonic host-only first framebuffer end, not the fake SDK clock.
    # Test uses the actual launcher entry and exercises cold + warm config.
    if os.environ.get("PLZ_STARTUP_PROFILE"):
        assert not (config.parent/"plz-library.v1").exists()
        run("idle_artwork",0,"HOST_STARTUP first present-return mock window-to-frame-end")
        assert (config.parent/"plz-library.v1").exists()
        run("idle_artwork",0,"HOST_STARTUP first present-return mock window-to-frame-end")
        os.environ.pop("PLZ_STARTUP_PROFILE",None)
    run("windowfail",1)
    run("createfail",2)
    run("linearfail",3,"begins=0 ends=0 loads=0")
    run("beginfail",5,"begins=0 ends=0 loads=0")
    # Actual first launch prompt is dismissed and file survives all later sessions.
    run("tutorial",0,"begins=14 ends=14 loads=0")
    tutorial=config.parent/"tutorial.v1"
    assert tutorial.read_bytes().startswith(b"PLZTUT01") and tutorial.read_bytes()[8]==1
    if os.environ.get("PLZ_FRONTEND_V2_ONLY"):
        reset("navigation.v1");reset("virtual-apps.v1")
        run("frontend_v2_home",0,"FRONTEND_V2 all built-ins visible")
        raise SystemExit(0)
    if os.environ.get("PLZ_STORE_COMPAT_ONLY"):
        store_root=config.parent.parent/"store";store_root.mkdir(exist_ok=True)
        metadata=store_root/"core.json";metadata.write_text('{"name":"Fixture","packages":[{"name":"sample","version":"1.0","title":"Synthetic metadata","category":"Tools","file":"sample.nro","sha256":"ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad","size":3,"direct_url":"https://hpak.ouncebrew.org/core/packages/sample/1.0"}]}')
        meta=metadata.read_bytes();reset("navigation.v1")
        run("vapp_shop_library",0,"STORE_COMPAT controller + touch + mouse rendered empty/one result; all restored")
        reset("navigation.v1");run("vapp_shop_resume",0,"STORE_COMPAT controller + touch + mouse rendered empty/one result; all restored")
        assert metadata.read_bytes()==meta
        raise SystemExit(0)
    # Direct account-link helper routes, no account connection. Actual local PCM stays active.
    snapshot=config.parent.parent/"steam-library.tsv";snapshot.write_text("PLZSTEAM1\n2027-01-02T09:00:00Z\n3\n123\tAlpha\n456\tZulu\n789\t日本語\n",encoding="utf-8")
    reset("navigation.v1");run("account_steam_route",0,"ACCOUNT_ROUTE controller, touch, mouse");assert snapshot.is_file();snapshot.unlink()
    track=d/"sdmc:/Music/Account demo.wav";track.parent.mkdir()
    with wave.open(str(track),"wb") as w:
        w.setparams((1,2,48000,0,"NONE","not compressed"));w.writeframes(struct.pack("<h",2222)*48000*45)
    reset("navigation.v1");reset("plz-library.v1");run("account_music_route",0,"ACCOUNT_ROUTE controller, touch, mouse");track.unlink();track.parent.rmdir()
    reset("navigation.v1");reset("plz-library.v1");reset("local-playlist.v1");reset("audio.v1")
    # This focused mode verifies local navigation and QR links only; it does not authenticate accounts.
    from music_group_fixture import music_group_fixture
    music_group_dir=d/"sdmc:/Music"
    if music_group_fixture(music_group_dir):
        run("music_group_route",0,"MUSIC_GROUP actual decoded tags")
        for f in music_group_dir.iterdir():f.unlink()
        music_group_dir.rmdir()
        reset("navigation.v1");reset("plz-library.v1");reset("local-playlist.v1");reset("audio.v1")
    if os.environ.get("PLZ_ACCOUNT_ROUTE_ONLY"):raise SystemExit(0)

    # Same completed touch release through every actual style, at this renderer's real dimensions.
    appearance=config
    prior_appearance=appearance.read_bytes() if appearance.exists() else None
    def touch_style(style):
        body=b"PLZPA001"+struct.pack("<I",style)+bytes(6*24);h=2166136261
        for byte in body:h=((h^byte)*16777619)&0xffffffff
        appearance.write_bytes(body+struct.pack("<I",h))
    for touch_style_id in range(6):
        reset("navigation.v1");touch_style(touch_style_id);run("touch",0,"TOUCH verified press=")
    reset("navigation.v1");touch_style(5)
    run("touch_search",0,"TOUCH verified press=")
    reset("navigation.v1");run("mouse_search",0,"TOUCH verified press=")
    reset("navigation.v1");run("touch_search_controls",0,"TOUCH verified press=")
    reset("navigation.v1");run("mouse_search_controls",0,"TOUCH verified press=")
    for mode in ("touch_cancel","touch_swipe","touch_hold","touch_compete"):
        reset("navigation.v1");run(mode,0,"TOUCH verified press=")
    reset("navigation.v1");run("mouse",0,"POINTER hover and click verified")
    reset("navigation.v1");run("joymouse",0,"POINTER hover and click verified")
    touch_style(1);extra=[]
    for j in range(10):
        f=nro.parent/f"z-touch-{j:02}.nro";f.write_bytes(nro.read_bytes());extra.append(f)
    reset("navigation.v1");run("mouse_scroll",0,"MOUSE scroll actual page changed")
    for f in extra:f.unlink()
    for file in ("plz-library.v1","navigation.v1","plz-appearance.v1"):reset(file)
    if prior_appearance is not None:appearance.write_bytes(prior_appearance)
    run("rom_virtual_home",0,"VIRTUAL HOME")
    run("idle_artwork",0,"begins=70 ends=70 loads=0")
    overlay=config.parent/"developer-overlay.v1"
    run("overlay_save",0,"loads=0 system=0")
    ov=overlay.read_bytes()
    assert ov[:8]==b"PLZOVR01" and zlib.crc32(ov[:-4])==struct.unpack_from("<I",ov,len(ov)-4)[0]
    assert struct.unpack_from("<6H",ov,8)==(1,1,125,40,0,10)
    run("overlay_cancel",0,"loads=0 system=0")
    assert overlay.read_bytes()==ov, "cancel changed saved overlay"
    run("overlay_defaults",0,"loads=0 system=0")
    assert struct.unpack_from("<6H",overlay.read_bytes(),8)==(0,0,100,50,0,10)
    reset("developer-overlay.v1")
    # Full entry point: Advanced -> Store -> inbox preview -> confirmed install,
    # reversible remove and rollback using background thread. No game launch.
    inbox=config.parent.parent/"addon-inbox";inbox.mkdir()
    content=b"synthetic optional package data"
    digest=hashlib.sha256(content).hexdigest()
    archive=(f"PLZADDON1\nid sample\nversion 1.0\nname Sample\ndescription Synthetic test\ntarget nx2\nfile {len(content)} {digest} assets/data.txt\nend\n").encode()+content
    (inbox/"sample.plzaddon").write_bytes(archive)
    run("store_ui",0,"STORE_UI settled install/remove/rollback; delayed calls=")
    active=config.parent.parent/"addons/sample/active"
    assert active.is_file(), "native UI install did not write state"
    sha=hashlib.sha256(archive).hexdigest()
    assert active.read_text()==f"PLZSTATE1\ncurrent {sha}\nprevious -\nenabled 1\n",active.read_text()
    assert (active.parent/"active.bak").read_text()==f"PLZSTATE1\ncurrent -\nprevious {sha}\nenabled 0\n", "native UI rollback did not preserve remove state"
    assert (active.parent/(sha+".pkg")).read_bytes()==archive
    assert (inbox/"sample.plzaddon").read_bytes()==archive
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
    nv=bytearray(40+1024+96+4);nv[:8]=b"PLZNAV01";struct.pack_into("<8I",nv,8,2,1,1,0,0,0,0,0);ident=b"sdmc:/roms/test.nup";nv[40:40+len(ident)]=ident;struct.pack_into("<I",nv,len(nv)-4,zlib.crc32(nv[:-4]));nav.write_bytes(nv)
    run("brerun_cancel",0,"loads=0 system=0")
    assert not (config.parent/"plz-brerun-links.v1").exists(),"cancellation wrote link"
    run("brerun_link",0,"loads=0 system=0")
    links=config.parent/"plz-brerun-links.v1";assert links.exists(),"explicit UI confirmation did not save association"
    assert inv.read_bytes()==raw and short.read_bytes()==sc
    run("brerun_launch",0,"loads=1 system=0")
    sc[64]=7;struct.pack_into("<I",sc,len(sc)-4,zlib.crc32(sc[:-4]));short.write_bytes(sc)
    run("brerun_changed",0,"loads=0 system=0")
    assert inv.read_bytes()==raw and short.read_bytes()==sc
    short.unlink();run("brerun_missing",0,"loads=0 system=0")
    short.write_bytes(sc);run("brerun_remove",0,"loads=0 system=0")
    assert struct.unpack_from("<I",links.read_bytes(),12)[0]==0,"remove did not persist empty association set"
    run("brerun_unlinked",0,"loads=0 system=0")
    assert inv.read_bytes()==raw and short.read_bytes()==sc
    inv.unlink();short.unlink();reset("plz-brerun-links.v1");reset("navigation.v1");reset("plz-library.v1")
    # Native ROM UI through actual Library toolbar + Emulators. Header blobs
    # are synthetic; host-only core has exact fixture SHA; never compiled into
    # Switch 2 release. No physical emulator or game execution.
    rom=d/"sdmc:/roms/A Synthetic NES.nes";rom_data=bytearray(16400);rom_data[:4]=b"NES\x1a";rom_data[4]=1;rom.write_bytes(rom_data)
    prefs=config.parent/"rom-preferences.bin"
    core=d/"sdmc:/retroarch/cores/plz_test_rom_core.nro";core.parent.mkdir(parents=True)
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
    run("rom_missing",0,"loads=0 system=0")
    assert prefs.exists(),"favorite/pin not saved by ROM screen"
    pref=prefs.read_bytes();assert pref[:8]==b"PLZROM01" and pref[76]==3 and hashlib.sha256(pref[:-32]).digest()==pref[-32:]
    assert b"host-fixture" not in pref
    pin_id=hashlib.sha256(b"sdmc:/roms/a synthetic nes.nes").hexdigest().encode()
    library=config.parent/"plz-library.v1"
    assert library.read_bytes()[:8]==b"PLZLIB08" and b"rom:"+pin_id in library.read_bytes()
    bad_core=core.parent/"fceumm_libretro_libnx.nro";bad_core.write_bytes(core_data)
    run("rom_bad_hash",0,"loads=0 system=0")
    bad_core.unlink()
    run("rom_link",0,"loads=0 system=0")
    pref=prefs.read_bytes();assert b"host-fixture" in pref and b"sdmc:/retroarch/cores/plz_test_rom_core.nro" in pref,"explicit verified link not saved"
    run("rom_cancel",0,"loads=0 system=0")
    run("rom_launch",0,"loads=1 system=0")
    run("rom_touch_guard",0,"loads=0 system=0")
    run("rom_touch_launch",0,"loads=1 system=0")
    core_data[-1]=1;core.write_bytes(core_data);run("rom_changed",0,"loads=0 system=0")
    core_data[-1]=0;core.write_bytes(core_data)
    run("rom_content_changed",0,"loads=0 system=0");assert rom.read_bytes()==b"BAD";rom.write_bytes(rom_data)
    run("rom_search",0,"loads=0 system=0")
    assert prefs.read_bytes()[76]==3,"search selection failed to persist favorite/pin"
    reset("navigation.v1")
    run("rom_home_launch",0,"loads=1 system=0")
    core_data[-1]=1;core.write_bytes(core_data);reset("navigation.v1");run("rom_home_changed",0,"loads=0 system=0");core_data[-1]=0;core.write_bytes(core_data)
    reset("navigation.v1");core.unlink();run("rom_home_missing",0,"loads=0 system=0");core.write_bytes(core_data);reset("navigation.v1")
    def rom_pin_flags():
        raw=library.read_bytes();ver,nf,ne=struct.unpack_from("<III",raw,8);pos=24+(4 if ver>=4 else 0)+(4 if ver>=5 else 0)
        for _ in range(nf):
            n=struct.unpack_from("<I",raw,pos+8)[0];pos+=12+n+(4 if ver>=4 else 0)+(4 if ver>=5 else 0)+(4 if ver>=7 else 0)
        for _ in range(ne):
            kind,folder,flags,n=struct.unpack_from("<IIII",raw,pos);pos+=16;identity=raw[pos:pos+n];pos+=n;n=struct.unpack_from("<I",raw,pos)[0];pos+=4+n
            if ver>=3:n=struct.unpack_from("<I",raw,pos)[0];pos+=4+n
            if ver>=4:pos+=8
            if identity==b"rom:"+pin_id:assert kind==5;return flags
        raise AssertionError("durable pin record missing")
    moved=rom.with_name("Moved ROM.nes");rom.rename(moved)
    run("rom_home_stale",0,"loads=0 system=0");assert rom_pin_flags()==5 and moved.read_bytes()==rom_data;moved.rename(rom)
    reset("navigation.v1");run("rom_home_unpin",0,"loads=0 system=0");assert rom_pin_flags()==1
    run("rom_reindex",0,"loads=0 system=0");assert rom_pin_flags()==1 and prefs.read_bytes()[76]==1
    run("rom_repin",0,"loads=0 system=0");assert rom_pin_flags()==5 and prefs.read_bytes()[76]==3
    # Simulate upgrading legacy ROM-only prefs: main library absent, filesystem unchanged.
    reset("plz-library.v1");reset("navigation.v1");run("rom_reindex",0,"loads=0 system=0");assert rom_pin_flags()==5 and prefs.read_bytes()[76]==3
    run("rom_toolbar_assign",0,"loads=0 system=0")
    tb=(config.parent/"toolbar.v1").read_bytes()
    record=12+5*(4+8*(3+1024))+4;assert tb[record:record+3]==bytes([0,11,27]),"Emulators toolbar feature not assigned"
    run("rom_toolbar_open",0,"loads=0 system=0")
    assert prefs.read_bytes()[76]==0,"toolbar did not open actual pinned/favorite ROM view"
    reset("toolbar.v1")
    assert rom.read_bytes()==rom_data and core.read_bytes()==core_data
    rom.unlink();core.unlink();reset("rom-preferences.bin");reset("navigation.v1");reset("plz-library.v1")
    # Standalone Switch2 Dolphin route: local synthetic GC header and synthetic
    # recording-only NRO; no emulator binary/game/saves are downloaded.
    gc=d/"sdmc:/roms/A Synthetic GC.gcm";gc_data=bytearray(0x440);gc_data[:6]=b"TEST01";struct.pack_into(">I",gc_data,0x1c,0xc2339f3d);gc.write_bytes(gc_data)
    dolphin=d/"sdmc:/switch/dolphin/plz_test_dolphin.nro";dolphin.parent.mkdir()
    dolphin.write_bytes(core_data)
    pretend=dolphin.parent/"dolphin-nx2.nro";pretend.write_bytes(core_data)
    run("rom_gc_bad_hash",0,"loads=0 system=0");assert not prefs.exists()
    pretend.unlink()
    run("rom_gc_link",0,"loads=0 system=0");assert b"host-dolphin-fixture" in prefs.read_bytes() and b"sdmc:/switch/dolphin/plz_test_dolphin.nro" in prefs.read_bytes()
    run("rom_gc_launch",0,"loads=1 system=0")
    run("rom_gc_applet",0,"loads=0 system=0")
    core_data[-1]=1;dolphin.write_bytes(core_data);run("rom_gc_changed",0,"loads=0 system=0");core_data[-1]=0;dolphin.write_bytes(core_data)
    run("rom_gc_content_changed",0,"loads=0 system=0");assert gc.read_bytes()==b"BAD";gc.write_bytes(gc_data)
    dolphin.unlink();run("rom_gc_missing",0,"loads=0 system=0")
    assert gc.read_bytes()==gc_data
    gc.unlink();reset("rom-preferences.bin");reset("navigation.v1");reset("plz-library.v1")
    gc=d/"sdmc:/roms/A Synthetic PSP.iso";gc_data=bytearray(32*2048)
    def iso_pair(off,value): struct.pack_into("<I",gc_data,off,value);struct.pack_into(">I",gc_data,off+4,value)
    def iso_record(off,name,block,size,directory):
     gc_data[off]=33+len(name)+(len(name)%2==0);iso_pair(off+2,block);iso_pair(off+10,size);gc_data[off+25]=2 if directory else 0;gc_data[off+28]=gc_data[off+31]=1;gc_data[off+32]=len(name);gc_data[off+33:off+33+len(name)]=name
    pvd=16*2048;gc_data[pvd:pvd+7]=b"\x01CD001\x01";iso_pair(pvd+80,32);gc_data[pvd+129:pvd+131]=b"\x08\x08";iso_record(pvd+156,b".",20,2048,True);iso_record(20*2048,b"PSP_GAME",21,2048,True);iso_record(21*2048,b"PARAM.SFO;1",22,128,False);gc_data[22*2048:22*2048+4]=b"\x00PSF";struct.pack_into("<III",gc_data,22*2048+8,36,64,1);gc.write_bytes(gc_data)
    dolphin=d/"sdmc:/switch/ppsspp-nx/plz_test_psp.nro";dolphin.parent.mkdir()
    dolphin.write_bytes(core_data)
    pretend=dolphin.parent/"PPSSPP-NX2.nro";pretend.write_bytes(core_data)
    run("rom_psp_bad_hash",0,"loads=0 system=0");assert not prefs.exists()
    pretend.unlink()
    run("rom_psp_link",0,"loads=0 system=0");assert b"host-ppsspp-fixture" in prefs.read_bytes() and b"sdmc:/switch/ppsspp-nx/plz_test_psp.nro" in prefs.read_bytes()
    run("rom_psp_launch",0,"loads=1 system=0")
    run("rom_psp_applet",0,"loads=0 system=0")
    core_data[-1]=1;dolphin.write_bytes(core_data);run("rom_psp_changed",0,"loads=0 system=0");core_data[-1]=0;dolphin.write_bytes(core_data)
    run("rom_psp_content_changed",0,"loads=0 system=0");assert gc.read_bytes()==b"BAD";gc.write_bytes(gc_data)
    dolphin.unlink();run("rom_psp_missing",0,"loads=0 system=0")
    assert gc.read_bytes()==gc_data
    gc.unlink();reset("rom-preferences.bin");reset("navigation.v1");reset("plz-library.v1")
    nc=d/"sdmc:/roms/A Synthetic 3DS.3ds";nc_data=bytearray(2048);nc_data[0x100:0x104]=b"NCSD";struct.pack_into("<I",nc_data,0x104,8);struct.pack_into("<II",nc_data,0x120,1,2);nc.write_bytes(nc_data)
    run("rom_3ds_disabled",0,"loads=0 system=0");assert not prefs.exists() and nc.read_bytes()==nc_data;nc.unlink()
    disc=d/"sdmc:/roms/A Synthetic PS2.iso";gc_data=bytearray(32*2048);pvd=16*2048;gc_data[pvd:pvd+7]=b"\x01CD001\x01";iso_pair(pvd+80,32);gc_data[pvd+129:pvd+131]=b"\x08\x08";iso_record(pvd+156,b".",20,2048,True);cnf=b"BOOT2 = cdrom0:\\SYN_000.00;1\r\n";iso_record(20*2048,b"SYSTEM.CNF;1",21,len(cnf),False);gc_data[21*2048:21*2048+len(cnf)]=cnf;disc.write_bytes(gc_data)
    run("rom_ps2_disabled",0,"loads=0 system=0");assert not prefs.exists() and disc.read_bytes()==gc_data;disc.unlink()
    reset("navigation.v1");reset("plz-library.v1")

    # Customization through actual Settings, and exact persisted action after restart.
    toolbar=config.parent/"toolbar.v1"
    run("toolbar_assign_kaihen",0,"loads=0 system=0")
    tb=toolbar.read_bytes();assert tb[:8]==b"PLZTBR01" and zlib.crc32(tb[:-4])==struct.unpack_from("<I",tb,len(tb)-4)[0]
    stride=3+1024;record=12+5*(4+8*stride)+4
    assert tb[record:record+3]==bytes([0,9,27]),"Kaihena shortcut not assigned"
    run("toolbar_kaihen",0,"loads=0 system=0")
    run("settings_kaihen",0,"loads=0 system=0")
    run("settings_diagnostics",0,"loads=0 system=0")
    run("controller_status",0,"CONTROLLER_STATUS real UI read-only queries=")
    report=list(config.parent.glob("diagnostic-*.txt"));assert len(report)==1 and report[0].read_bytes().startswith(b"Plaza-NX2")
    hw=report[0].read_bytes();assert b"latest intervals, frozen on opening diagnostics" in hw and b"p95=1000000 us" in hw and b"1% low FPS: 1.000" in hw and b"GPU elapsed query: N/A" in hw and b"sdmc:" not in hw, hw
    report[0].unlink()
    run("toolbar_assign_app",0,"loads=0 system=0")
    tb=toolbar.read_bytes();assert tb[record]==1 and tb[record+3:record+3+len(b"sdmc:/switch/test.nro")]==b"sdmc:/switch/test.nro"
    run("toolbar_launch",0,"loads=1 system=0")
    assert nro.read_bytes()==data
    (config.parent/"layout.v1").write_text("version=1\nenabled=1\ncolumns=4\nrows=2\n")
    run("toolbar_custom_launch",0,"loads=1 system=0")
    run("toolbar_custom_touch",0,"loads=1 system=0")
    reset("layout.v1")
    reset("toolbar.v1");reset("navigation.v1")
    # Actual Advanced -> Runtime -> inspect -> explicit Open; synthetic files.
    reset("navigation.v1");run("steam_missing",0,"STEAM_LIBRARY explicit local metadata")
    snapshot=config.parent.parent/"steam-library.tsv"
    synthetic="PLZSTEAM1\n2027-01-02T09:00:00Z\n3\n123\tAlpha\n456\tZulu\n789\t日本語\n".encode()
    snapshot.write_bytes(synthetic);reset("navigation.v1");run("steam_snapshot",0,"STEAM_LIBRARY explicit local metadata")
    assert snapshot.read_bytes()==synthetic;snapshot.unlink();reset("navigation.v1")
    runtime=d/"sdmc:/switch/butterscotch";runtime.mkdir();native=runtime/"butterscotch.nro";marker=runtime/"data.win"
    fake=bytearray(128);fake[16:20]=b"NRO0";struct.pack_into("<I",fake,24,128);native.write_bytes(fake)
    run("runtime_missing",0,"loads=0 system=0")
    marker.write_bytes(b"Synthetic marker only")
    run("runtime_catalog",0,"PC_CENTER read-only review");assert native.read_bytes()==fake and marker.read_bytes()==b"Synthetic marker only"
    run("runtime_cancel",0,"loads=0 system=0")
    assert native.read_bytes()==fake and marker.read_bytes()==b"Synthetic marker only"
    run("runtime_open",0,"loads=1 system=0")
    assert native.read_bytes()==fake and marker.read_bytes()==b"Synthetic marker only"
    run("runtime_changed",0,"loads=0 system=0")
    assert native.read_bytes()[60]==77 and marker.read_bytes()==b"Synthetic marker only"
    native.unlink();marker.unlink();runtime.rmdir();reset("navigation.v1");reset("plz-library.v1")
    runtime=d/"sdmc:/switch/doom";runtime.mkdir();native=runtime/"doom.nro";marker=runtime/"doom2.wad";cfg1=runtime/"default.cfg";cfg2=runtime/"chocolate-doom.cfg"
    fake=bytearray(128);fake[16:20]=b"NRO0";struct.pack_into("<I",fake,24,128);native.write_bytes(fake)
    wad=bytearray(64);wad[:4]=b"IWAD";struct.pack_into("<II",wad,4,3,16);wad[24:29]=b"MAP01";struct.pack_into("<II",wad,32,12,1);wad[40:47]=b"PLAYPAL";struct.pack_into("<II",wad,48,13,1);wad[56:64]=b"COLORMAP";marker.write_bytes(wad)
    run("runtime_doom_aux",0,"loads=0 system=0");cfg1.write_bytes(b"cfg");cfg2.write_bytes(b"cfg")
    wad[32]=99;marker.write_bytes(wad);run("runtime_doom_bad_wad",0,"loads=0 system=0");wad[32]=12;marker.write_bytes(wad)
    fake[60]=77;native.write_bytes(fake);run("runtime_doom_bad_hash",0,"loads=0 system=0");fake[60]=0;native.write_bytes(fake)
    run("runtime_doom_open",0,"loads=1 system=0");assert marker.read_bytes()==wad and native.read_bytes()==fake
    run("runtime_doom_changed",0,"loads=0 system=0");assert cfg1.read_bytes()==b"cfgM" and marker.read_bytes()==wad
    native.unlink();marker.unlink();cfg1.unlink();cfg2.unlink();runtime.rmdir();reset("navigation.v1");reset("plz-library.v1")
    run("tutorial_reopen",0,"begins=14 ends=14 loads=0")
    run("time_capsule",0,"TIME_CAPSULE verified offline UI opened")
    run("time_capsule_media",0,"TIME_CAPSULE_MEDIA article gallery zoom video unavailable verified")
    run("time_capsule_controller",0,"TIME_CAPSULE_CONTROLLER analog repeat=")
    run("time_capsule_timeline",0,"TIME_CAPSULE_TIMELINE chronology media return verified")
    assert tutorial.read_bytes()[8]==1
    run("fullscreen",0,"begins=14 ends=14 loads=0")
    run("fallback",0,"begins=14 ends=14 loads=0")
    run("dock",0,"begins=14 ends=14 loads=0")
    # Actual queue/backpressure fixture: a scan that cannot finish before
    # the first view frame. All data is synthetic, removed after this test.
    progress_files=[nro.parent/f"progress-{i:03}.nro" for i in range(96)]
    for f in progress_files:f.write_bytes(nro.read_bytes())
    run("progress_status",0,"PROGRESS measured frames=")
    assert "columns=6" in (config.parent/"layout.v1").read_text()
    for f in progress_files:f.unlink()
    reset("plz-appearance.v1");reset("layout.v1");reset("plz-library.v1");reset("navigation.v1")
    run("dock_focus_motion",0,"DOCK_FOCUS real intermediate frame changed")
    assert "columns=6" in (config.parent/"layout.v1").read_text(), "rapid dock focus must not delay activation"
    reset("plz-appearance.v1");reset("layout.v1")

    run("themegrid",0,"begins=14 ends=14 loads=0")
    layout_file=config.parent/"layout.v1"
    assert "enabled=1" in layout_file.read_text() and "columns=6" in layout_file.read_text() and "rows=2" in layout_file.read_text()
    reset("plz-appearance.v1");reset("layout.v1")
    theme_custom=config.parent.parent/"themes/Custom"
    theme_custom.mkdir(parents=True)
    (theme_custom/"layout.cfg").write_text("version=1\nenabled=1\ncolumns=4\nrows=2\n")
    run("theme_custom",0,"begins=14 ends=14 loads=0")
    assert "enabled=1" in layout_file.read_text() and "columns=4" in layout_file.read_text()
    reset("plz-appearance.v1");reset("layout.v1");(theme_custom/"layout.cfg").unlink()
    run("lr_pages",0,"begins=14 ends=14 loads=0")
    assert not config.exists(), "L/R must not create style preferences or change styles"
    run("cancel",0,"begins=12 ends=12 loads=0")
    assert not config.exists(), "Cancelled color editor must not persist a palette"
    theme=config.parent.parent/"themes/Switch2"
    theme.mkdir(parents=True)
    bg=theme/"background.png"
    bg.write_bytes(bytes(map(int,re.search(r"png\[\]=\{([^}]+)\}",fixture).group(1).split(","))))
    original_bg=bg.read_bytes()
    run("theme_assets_touch",0,"THEME_ASSETS actual preview ready and cleared after corrupt reload")
    assert bg.read_bytes()==b"BAD"
    bg.write_bytes(original_bg)
    run("background",0,"begins=14 ends=14 loads=0")
    assert bg.read_bytes()==original_bg and style()==0
    bg.unlink();reset("plz-appearance.v1");reset("layout.v1")
    run("normal",0,"begins=12 ends=12 loads=0")
    assert style()==5 and config.read_bytes().startswith(b"PLZPA001")
    reset("plz-appearance.v1");reset("layout.v1")
    run("icon",0,"begins=14 ends=14 loads=0")
    icons=config.parent.parent/"icons"
    icons.mkdir(exist_ok=True)
    def chunk(kind,data):
        return struct.pack(">I",len(data))+kind+data+struct.pack(">I",zlib.crc32(kind+data)&0xffffffff)
    magenta=b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">IIBBBBB",8,8,8,6,0,0,0))+chunk(b"IDAT",zlib.compress((b"\0"+bytes((255,0,255,255))*8)*8))+chunk(b"IEND",b"")
    custom=icons/(hashlib.sha256(b"sdmc:/switch/test.nro").hexdigest()+".png")
    custom.write_bytes(magenta)
    run("customicon",0,"begins=14 ends=14 loads=0")
    assert custom.read_bytes()==magenta
    run("artwork_info",0,"ARTWORK_INFO worker audits=")
    assert custom.read_bytes()==magenta
    custom.write_bytes(b"synthetic corrupt artwork")
    run("artwork_corrupt",0,"ARTWORK_INFO worker audits=")
    assert custom.read_bytes()==b"synthetic corrupt artwork"
    custom.unlink()
    run("access",0,"begins=14 ends=14 loads=0")
    access=config.parent/"accessibility.v1"
    assert access.read_bytes().startswith(b"PLZACC01") and struct.unpack_from("<H",access.read_bytes(),8)[0]==110
    run("access_restart",0,"begins=14 ends=14 loads=0")
    assert struct.unpack_from("<H",access.read_bytes(),8)[0]==120
    before=access.read_bytes()
    run("access_reset_cancel",0,"begins=14 ends=14 loads=0")
    assert access.read_bytes()==before, "cancelled reset cannot save"
    run("access_reset",0,"begins=14 ends=14 loads=0")
    assert struct.unpack_from("<H",access.read_bytes(),8)[0]==100
    assert not config.exists() and not layout_file.exists(), "scoped reset changed unrelated preferences"
    reset("accessibility.v1")
    run("controls",0,"begins=14 ends=14 loads=0")
    controls=config.parent/"controls.v1"
    assert controls.read_bytes().startswith(b"PLZCTR01") and controls.read_bytes()[8]==6 # Open -> ZL
    run("controls_restart",0,"begins=7 ends=7 loads=1")
    assert nav_state()[3]=="sdmc:/switch/test.nro"
    run("controls_reset",0,"begins=14 ends=14 loads=0")
    assert controls.read_bytes()[8]==0, "controller default restored"
    reset("controls.v1");reset("plz-library.v1");reset("navigation.v1")
    run("updates",0,"begins=16 ends=16 loads=0")
    assert style()==1
    saved=config.read_bytes();assert saved.startswith(b"PLZPA001")
    run("library",0,"begins=14 ends=14 loads=0")
    lib=config.parent/"plz-library.v1"
    assert lib.exists() and lib.read_bytes().startswith(b"PLZLIB01")
    data=lib.read_bytes()
    assert struct.unpack_from("<III",data,24)==(1,0,1), ("real favourite flag persisted",data[:150])
    run("org",0,"begins=22 ends=22 loads=0")
    data=lib.read_bytes()
    assert struct.unpack_from("<I",data,12)[0]==1, "virtual folder saved through controller"
    # Real mixed Home selection -> options -> multiselect -> atomic move.
    multi=[nro.parent/"z01.nro",nro.parent/"z02.nro"]
    for i,p in enumerate(multi,1):
        content=bytearray(nro.read_bytes());at=128+56+len(jpeg)
        title=f"Z{i:02d} fixture".encode();content[at:at+32]=title.ljust(32,b"\0");p.write_bytes(content)
    run("multi_move",0,"begins=22 ends=22 loads=0")
    data=lib.read_bytes()
    version,nfolders,nentries=struct.unpack_from("<III",data,8)
    pos=24+(4 if version>=4 else 0)+(4 if version>=5 else 0)
    folder_ids=[]
    for _ in range(nfolders):
        fid,color,n=struct.unpack_from("<III",data,pos);folder_ids.append(fid);pos+=12+n
        pos+=(4 if version>=4 else 0)+(4 if version>=5 else 0)+(4 if version>=7 else 0)
    members={}
    for _ in range(nentries):
        kind,folder,flags,n=struct.unpack_from("<IIII",data,pos);pos+=16
        ident=data[pos:pos+n].decode();pos+=n
        n=struct.unpack_from("<I",data,pos)[0];pos+=4+n
        if version>=3:n=struct.unpack_from("<I",data,pos)[0];pos+=4+n
        if version>=4:pos+=8
        members[ident]=folder
    assert len(folder_ids)==1 and members["sdmc:/switch/z01.nro"]==members["sdmc:/switch/z02.nro"]==members["sdmc:/switch/test.nro"]==folder_ids[0],members
    for p in multi:p.unlink()
    # The folder created and populated via controller is directly on Home.
    run("folder_back",0,"begins=9 ends=9 loads=1")
    kind,fid,_,identity,_,flags=nav_state()
    assert kind==5 and fid==folder_ids[0] and identity=="sdmc:/switch/test.nro" and flags&2
    run("folder_resume",0,"begins=7 ends=7 loads=1") # restart inside folder, no extra navigation
    assert nav_state()[0:2]==(5,folder_ids[0])
    before_folder=lib.read_bytes()
    run("folder_out_cancel",0,"loads=0 system=0")
    assert lib.read_bytes()==before_folder and nav_state()[0:2]==(5,folder_ids[0])
    run("folder_out",0,"loads=0 system=0")
    out_data=lib.read_bytes()
    def folder_members(data):
        version,nfolders,nentries=struct.unpack_from("<III",data,8)
        pos=24+(4 if version>=4 else 0)+(4 if version>=5 else 0)
        for _ in range(nfolders):
            _,_,n=struct.unpack_from("<III",data,pos);pos+=12+n
            pos+=(4 if version>=4 else 0)+(4 if version>=5 else 0)+(4 if version>=7 else 0)
        found={}
        for _ in range(nentries):
            _,folder,_,n=struct.unpack_from("<IIII",data,pos);pos+=16
            ident=data[pos:pos+n].decode();pos+=n
            n=struct.unpack_from("<I",data,pos)[0];pos+=4+n
            if version>=3:n=struct.unpack_from("<I",data,pos)[0];pos+=4+n
            if version>=4:pos+=8
            found[ident]=folder
        return found
    assert folder_members(out_data)["sdmc:/switch/test.nro"]==0
    # Restore a fixture snapshot solely in the test sandbox. Verify direct
    # move and Undo in one actual launcher run without touching source NRO.
    lib.write_bytes(before_folder)
    reset("home-placement.v1")
    run("folder_out_undo",0,"loads=0 system=0")
    assert folder_members(lib.read_bytes())["sdmc:/switch/test.nro"]==folder_ids[0]
    reset("home-placement.v1")
    reset("plz-library.v1");reset("navigation.v1")
    run("launch_rejected",0,"begins=14 ends=14 loads=0")
    assert not nav.exists(), "rejected loader handoff must not persist navigation"
    run("launch",0,"begins=7 ends=7 loads=1")
    assert lib.read_bytes().startswith(b"PLZLIB04"), "accepted ordinary NRO request stores recent history"
    run("mouse",0,"begins=7 ends=7 loads=1")
    run("joymouse",0,"begins=7 ends=7 loads=1")
    run("touch",0,"begins=4 ends=4 loads=1")
    run("search",0,"SEARCH_ROUTE exact query T;")
    kind,_,_,identity,query,_=nav_state()
    assert kind==11 and identity=="sdmc:/switch/test.nro" and query=="T"
    run("search_resume",0,"begins=7 ends=7 loads=1")
    assert nav_state()[0]==11 and nav_state()[4]=="T"
    reset("navigation.v1")
    # DS is four tiles per default page. The generated Home folder occupies the first row; identical app identity now lies at row 9, not 8.
    extra=[]
    for i in range(1,11):
        p=nro.parent/f"z{i:02}.nro";p.write_bytes(nro.read_bytes());extra.append(p)
    run("ds_pages",0,"begins=8 ends=8 loads=1")
    kind,_,fallback,identity,_,_=nav_state()
    assert kind==10 and fallback==9 and identity=="sdmc:/switch/z08.nro"
    run("nav_resume",0,"begins=7 ends=7 loads=1") # no L/R; directly reopens page 3 selection
    assert nav_state()[2:4]==(9,"sdmc:/switch/z08.nro")
    assert style()==1
    for p in extra:p.unlink()
    reset("plz-library.v1");reset("navigation.v1")
    run("placement",0)
    placement=config.parent/"home-placement.v1"
    raw=placement.read_bytes()
    assert raw.startswith(b"PLZHOM01") and zlib.crc32(raw[:-4])==struct.unpack_from("<I",raw,len(raw)-4)[0]
    pos=16;maps=[]
    for i in range(6):
        mode,records=struct.unpack_from("<II",raw,pos);pos+=8
        entries=[]
        for _ in range(records):
            slot,kind,fid,n=struct.unpack_from("<IIII",raw,pos);pos+=16
            identity=raw[pos:pos+n].decode();pos+=n;entries.append((slot,kind,fid,identity))
        maps.append((mode,entries))
    assert maps[1][0]==2 and (0,2,0xfffffffc,"") in maps[1][1] and any(slot==5 and identity=="sdmc:/switch/test.nro" for slot,_,_,identity in maps[1][1]), maps
    assert all(mode==0 for i,(mode,_) in enumerate(maps) if i!=1), maps
    run("placement_resume",0,"loads=1")
    assert nav_state()[3]=="sdmc:/switch/test.nro"
    reset("home-placement.v1");reset("navigation.v1");reset("plz-library.v1")
    # Real main-screen hold: A press + held, directional motion, release then
    # explicit confirm; no separate edit screen and never a launch.
    reset("plz-appearance.v1");reset("layout.v1")
    run("direct_cancel",0,"loads=0 system=0")
    assert not placement.exists(), "canceled direct hold wrote placement"
    run("direct_hold",0,"loads=0 system=0")
    raw=placement.read_bytes();assert raw.startswith(b"PLZHOM01")
    pos=16;maps=[]
    for i in range(6):
        md,nr=struct.unpack_from("<II",raw,pos);pos+=8;rows=[]
        for _ in range(nr):
            sl,ki,fi,n=struct.unpack_from("<IIII",raw,pos);pos+=16;identity=raw[pos:pos+n].decode();pos+=n;rows.append((sl,ki,fi,identity))
        maps.append((md,rows))
    assert maps[5][0]==2 and (0,2,0xfffffffc,"") in maps[5][1] and any(x[0]==2 and x[3]=="sdmc:/switch/test.nro" for x in maps[5][1]),maps
    reset("home-placement.v1");reset("navigation.v1");reset("plz-library.v1")
    run("direct_undo",0,"loads=0 system=0")
    raw=placement.read_bytes();assert all(struct.unpack_from("<II",raw,16+i*8)==(0,0) for i in range(6)),"Undo failed to restore Automatic"
    reset("home-placement.v1");reset("navigation.v1");reset("plz-library.v1")
    # Earlier installed-title tests expected DS mode, restore their fixture.
    run("theme_ds_restore",0,"loads=0 system=0")
    run("installed",0,"begins=8 ends=8 loads=0 system=1")
    kind,folder,_,identity,_,flags=nav_state()
    assert kind==7 and folder==0xffffffff and identity=="title:0000000000000111" and flags&1
    run("installed_resume",0,"begins=7 ends=7 loads=0 system=1")
    assert nav_state()[3]=="title:0000000000000111"
    reset("navigation.v1")
    # Unknown source on a freshly indexed game must not launch even with no card history.
    reset("cartridge.v1")
    run("card_history",0,"CARTRIDGE queries=")
    assert not nav.exists(), "unverified title without history must never persist navigation"
    run("card_missing",0,"CARTRIDGE queries=")
    card=config.parent/"cartridge.v1"
    assert card.read_bytes().startswith(b"PLZCARD1")
    assert not nav.exists(), "missing cartridge must never persist navigation"
    for mode in ("card_wrong","card_unknown","card_history"):
        run(mode,0,"CARTRIDGE queries=")
        assert not nav.exists(), "blocked physical launch must never persist navigation"
    run("card_retry",0,"CARTRIDGE queries=")
    assert nav_state()[3]=="title:0000000000000111"
    reset("navigation.v1")
    run("card_present",0,"CARTRIDGE queries=")
    assert nav_state()[3]=="title:0000000000000111"
    reset("cartridge.v1")
    protected=d/"sdmc:/switch/private-save.bin"
    protected.write_bytes(b"synthetic read-only file")
    run("browser",0)
    assert protected.read_bytes()==b"synthetic read-only file" and nro.exists()
    protected.unlink()
    prior_library={p.name:p.read_bytes() for p in config.parent.glob("plz-library.v1*") if p.is_file()}
    # Use the immutable ordinary NRO fixture, not the reused library-config
    # bytes in `data` from earlier tests. Check actual scan completion.
    external=d/"sdmc:/AExternal";external.mkdir();manual=external/"Manual.nro";manual_data=nro.read_bytes()
    assert manual_data[16:20]==b"NRO0"
    manual.write_bytes(manual_data)
    run("browser_selected",0,"SELECTED_NRO explicit browser refresh accepted and completed")
    assert manual.read_bytes()==manual_data
    manual.unlink();external.rmdir()
    reset("plz-library.v1")
    for name,payload in prior_library.items():(config.parent/name).write_bytes(payload)
    run("diagnostics",0)
    logs=sorted(config.parent.glob("diagnostic-*.txt"))
    assert len(logs)==2 and logs[0].read_bytes().startswith(b"Plaza-NX2"), logs
    assert all(b"sdmc:" not in x.read_bytes() and b"test.nro" not in x.read_bytes() for x in logs)
    for x in logs: x.unlink()
    run("system",0,"begins=13 ends=13 loads=0 system=0")
    music=config.parent.parent/"music.wav"
    with wave.open(str(music),"wb") as w:
        w.setnchannels(2);w.setsampwidth(2);w.setframerate(48000)
        w.writeframes(struct.pack("<hh",1000,-1000)*4096)
    run("audio",0,"begins=16 ends=16 loads=0 system=0")
    prefs=(config.parent/"audio.v1").read_bytes()
    assert prefs.startswith(b"PLZAUD01") and prefs[8]==75
    track=d/"sdmc:/Music/Local test.wav";track.parent.mkdir()
    with wave.open(str(track),"wb") as w:
        w.setparams((1,2,48000,0,"NONE","not compressed"))
        w.writeframes(struct.pack("<h",2222)*48000*45)
    run("local_player",0,"LOCAL_PLAYER actual PCM observed")
    assert (config.parent/"audio.v1").read_bytes()[8]==80
    assert track.exists()
    run("local_playlist",0,"LOCAL_PLAYER actual PCM observed")
    saved_playlist=(config.parent/"local-playlist.v1").read_bytes()
    assert saved_playlist[:8]==b"PLZLST01" and struct.unpack_from("<III",saved_playlist,8)==(1,1,1)
    assert b"Music/Local test.wav" in saved_playlist and zlib.crc32(saved_playlist[:-4])==struct.unpack_from("<I",saved_playlist,len(saved_playlist)-4)[0]
    reset("local-playlist.v1")
    if os.environ.get("PLZ_ALBUM_TEST")=="1":
        from album_art_fixtures import png,audio
        art1=d/"album-magenta.png";art2=d/"album-green.png"
        png(art1,144,96,(255,0,255));png(art2,96,144,(0,255,0))
        cover1=track.parent/"Album A.flac";cover2=track.parent/"Album B.flac"
        audio(cover1,"flac",art1,seconds=15);audio(cover2,"flac",art2,seconds=15)
        before={p:hashlib.sha256(p.read_bytes()).digest() for p in (cover1,cover2)}
        run("album_player",0,"ALBUM_ART actual selected and playing cover pixels; exit clear")
        assert before=={p:hashlib.sha256(p.read_bytes()).digest() for p in before}
        cover1.unlink();cover2.unlink()
    reset("local-playlist.v1")
    run("layout",0,"begins=14 ends=14 loads=0")
    layout_saved=(config.parent/"layout.v1").read_text()
    assert "enabled=1" in layout_saved and "columns=6" in layout_saved
    assert config.read_bytes()==saved and hashlib.sha256(nro.read_bytes()).hexdigest()==expected
    # Category reset changes only that file; original game and virtual library remain untouched.
    before_appearance=config.read_bytes();before_layout=layout_file.read_bytes()
    before_audio=(config.parent/"audio.v1").read_bytes()
    before_library=lib.read_bytes()
    run("audio_reset",0,"begins=14 ends=14 loads=0")
    assert (config.parent/"audio.v1").read_bytes()[8:12]==bytes((70,70,1,0))
    assert before_appearance==config.read_bytes() and before_layout==layout_file.read_bytes() and before_library==lib.read_bytes()
    run("layout_reset",0,"begins=14 ends=14 loads=0")
    assert "enabled=0" in layout_file.read_text() and config.read_bytes()==before_appearance
    run("appearance_reset",0,"begins=14 ends=14 loads=0")
    assert style()==5 and config.read_bytes()[12:-4]==before_appearance[12:-4]
    run("theme_reset",0,"begins=14 ends=14 loads=0")
    assert style()==5 and not any(config.read_bytes()[12:-4])
    assert before_library==lib.read_bytes() and hashlib.sha256(nro.read_bytes()).hexdigest()==expected
    assert music.exists(), "scoped reset may not delete user audio"
    before={p.name:p.read_bytes() for p in config.parent.iterdir() if p.is_file()}
    run("recovery",0,"begins=8 ends=8 loads=0")
    assert before=={p.name:p.read_bytes() for p in config.parent.iterdir() if p.is_file()}
    run("hotok",0,"HOT_RELOAD requests=1 home_exit=1")
    run("hotpartial",0,"HOT_RELOAD requests=1 home_exit=1")
    run("hotfail",0,"HOT_RELOAD requests=1 home_exit=0")
    run("hotunsupported",0,"HOT_RELOAD requests=0 home_exit=0")
    run("hotcancel",0,"HOT_RELOAD requests=0 home_exit=0")
    run("hotstuck",0,"HOT_RELOAD requests=1 home_exit=1")
    # Optional streaming tool: synthetic NRO only, ordinary loader route.
    stream_path=d/"sdmc:/switch/moonlight-nx2/moonlight-nx2.nro";stream_path.parent.mkdir(exist_ok=True)
    stream=bytearray(128+56+0x4000);stream[16:20]=b"NRO0";struct.pack_into("<I",stream,24,128)
    stream[128:132]=b"ASET";struct.pack_into("<QQQQQQ",stream,136,0,0,56,0x4000,0,0)
    off=184;title=b"Super Moonlight NX2";pub=b"Azkali / UnderwaterOverground / David Kalil Braga"
    stream[off:off+len(title)]=title;stream[off+0x200:off+0x200+len(pub)]=pub;stream[off+0x3060:off+0x3065]=b"1.0.0"
    reset("navigation.v1")
    run("stream_missing",0,"STREAM verified handoff attempts=0 loads=0")
    stream_path.write_bytes(stream)
    for mode in ("stream_cancel","stream_cancel_verify","stream_no_loader"):
        run(mode,0,"STREAM verified handoff attempts=0 loads=0")
        assert not nav.exists() and stream_path.read_bytes()==stream
    run("stream_changed",0,"STREAM verified handoff attempts=0 loads=0")
    assert not nav.exists() and stream_path.read_bytes()[0]==77
    stream_path.write_bytes(stream)
    run("stream_rejected",0,"STREAM verified handoff attempts=1 loads=0")
    assert not nav.exists() and stream_path.read_bytes()==stream
    run("stream_launch",0,"STREAM verified handoff attempts=1 loads=1")
    assert stream_path.read_bytes()==stream
    stream_path.unlink();stream_path.parent.rmdir();reset("navigation.v1");reset("plz-library.v1")
    # Local updater, real UI + worker; no actual executable replacement.
    app=config.parent.parent;live=app/"Plaza-NX2.nro"
    def update_nro(seed,version):
        b=bytearray(128+56+0x4000);b[0]=seed;b[16:20]=b"NRO0";struct.pack_into("<I",b,24,128)
        b[128:132]=b"ASET";struct.pack_into("<QQ",b,152,56,0x4000)
        b[184:184+9]=b"Plaza-NX2";b[184+0x200:184+0x200+9]=b"Plaza-NX2"
        b[184+0x3060:184+0x3060+len(version)]=version
        return bytes(b)
    prior=update_nro(1,b"0.1.0");candidate=update_nro(2,b"0.2.0");live.write_bytes(prior)
    update_inbox=app/"update-inbox";candidate_path=update_inbox/"switch/Plaza-NX2/Plaza-NX2.nro";candidate_path.parent.mkdir(parents=True)
    candidate_path.write_bytes(candidate);update_sha=hashlib.sha256(candidate).hexdigest();old_sha=hashlib.sha256(prior).hexdigest()
    commit="1"*40;(update_inbox/"SHA256SUMS.txt").write_text(f"{update_sha}  switch/Plaza-NX2/Plaza-NX2.nro\n");(update_inbox/"BUILD-COMMIT.txt").write_text(commit+"\n")
    sentinels={d/"sdmc:/hbmenu.nro":b"root original",d/"sdmc:/save-fixture":b"save original",config.parent/"update-test-pref":b"settings original"}
    for path,b in sentinels.items():path.write_bytes(b)
    for mode in ("local_update_probe_cancel","local_update_cancel","local_update_changed"):
        run(mode,0,"loads=0 system=0")
        assert not (app/".plaza-update").exists(),mode
        assert live.read_bytes()==prior and all(path.read_bytes()==b for path,b in sentinels.items())
        if mode=="local_update_changed":assert candidate_path.read_bytes()[0]==77
        candidate_path.write_bytes(candidate)
    run("local_update_stage",0,"loads=0 system=0")
    tx=app/".plaza-update"/update_sha
    assert (tx/"candidate.bin").read_bytes()==candidate
    assert (tx/"request").read_text()==f"PLZUPD1\ncommit {commit}\nold {old_sha} {len(prior)}\nnew {update_sha} {len(candidate)}\nswitch/Plaza-NX2/Plaza-NX2.nro\n"
    assert live.read_bytes()==prior and not (tx/"previous.bin").exists() and all(path.read_bytes()==b for path,b in sentinels.items())
    run("local_update_pending",0,"loads=0 system=0")
    assert live.read_bytes()==prior and (tx/"candidate.bin").read_bytes()==candidate
    print("PASS native local updater UI: preview cancel, busy cancel, changed SHA rejected, exact stage pending and root/config/save untouched")
    if os.environ.get("PLZ_PREVIEW_DIR"):
        for i,name in enumerate(("File Manager","Audio Studio","Workshop","Clock","Retro Library","System Tools","Puzzle Lab","Photo Gallery","Network Tools","Calculator")):
            demo=bytearray(nro.read_bytes());at=128+56+len(jpeg);demo[at:at+0x200]=bytes(0x200);demo[at:at+len(name)]=name.encode();(nro.parent/f"preview-{i}.nro").write_bytes(demo)
        reset("navigation.v1");reset("plz-library.v1");reset("plz-appearance.v1");reset("layout.v1")
        run("preview_demo",0,"begins=14 ends=14 loads=0")
    reset("plz-library.v1");reset("navigation.v1");reset("home-placement.v1");reset("virtual-apps.v1");reset("toolbar.v1");reset("plz-appearance.v1");reset("layout.v1")
    run("vapp_library",0,"VAPPS real Music")
    pin=(config.parent/"virtual-apps.v1").read_bytes()
    assert pin[:8]==b"PLZVAPP1" and struct.unpack_from("<I",pin,8)[0]==3
    reset("navigation.v1")
    run("vapp_resume",0,"VAPPS real Music")
    assert (config.parent/"virtual-apps.v1").read_bytes()==pin
    reset("navigation.v1");reset("toolbar.v1")
    run("vapp_toolbar_assign",0,"loads=0 system=0")
    record=12+5*(4+8*(3+1024))+4;toolbar=config.parent/"toolbar.v1"
    assert toolbar.read_bytes().startswith(b"PLZTBR02") and toolbar.read_bytes()[record:record+3]==bytes([0,12,27])
    run("vapp_toolbar_open",0,"VAPP toolbar history opened")
    run("vapp_music_toolbar_assign",0,"loads=0 system=0")
    assert toolbar.read_bytes().startswith(b"PLZTBR01") and toolbar.read_bytes()[record:record+3]==bytes([0,10,27])
    run("vapp_music_toolbar_open",0,"VAPP toolbar music opened")

    reset("navigation.v1");reset("toolbar.v1")
    original=nro.read_bytes();readonly=d/"sdmc:/safe-readonly.txt";readonly.write_bytes(b"synthetic untouched file");diagnostics_before={p.name for p in config.parent.iterdir() if p.name.startswith("diagnostic")}
    run("vapp_tools_library",0,"VAPP_TOOLS real read-only")
    pins=(config.parent/"virtual-apps.v1").read_bytes()
    assert pins[:8]==b"PLZVAPP2" and struct.unpack_from("<I",pins,8)[0]==15
    reset("navigation.v1");run("vapp_tools_resume",0,"VAPP_TOOLS real read-only")
    assert pins==(config.parent/"virtual-apps.v1").read_bytes()
    reset("navigation.v1");run("vapp_files_toolbar_assign",0,"loads=0 system=0")
    assert toolbar.read_bytes().startswith(b"PLZTBR03") and toolbar.read_bytes()[record:record+3]==bytes([0,13,27])
    run("vapp_files_toolbar_open",0,"VAPP File Manager toolbar opened")
    run("vapp_monitor_toolbar_assign",0,"loads=0 system=0")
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
    new_reports=[p for p in config.parent.iterdir() if p.name.startswith("diagnostic") and p.name not in diagnostics_before]
    assert len(new_reports)==4, new_reports
    for report in new_reports:
        body=report.read_text();assert "Frame history (latest " in body and "Startup first successful present (us): " in body and "Startup original quick discovery complete (us): " in body and "Startup first observed Home action (us): " in body and "oldest to newest" in body and "sdmc:" not in body and "safe-readonly.txt" not in body and "Test local art" not in body
    reset("navigation.v1");reset("toolbar.v1");reset("layout.v1");reset("plz-appearance.v1")
    store_root=config.parent.parent/"store";store_root.mkdir(exist_ok=True)
    metadata=store_root/"core.json";metadata.write_text('{"name":"Fixture","packages":[{"name":"sample","version":"1.0","title":"Synthetic metadata","category":"Tools","file":"sample.nro","sha256":"ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad","size":3,"direct_url":"https://hpak.ouncebrew.org/core/packages/sample/1.0"}]}')
    meta=metadata.read_bytes();before={p.name:p.read_bytes() for p in (config.parent.parent/"addons").rglob("*") if p.is_file()} if (config.parent.parent/"addons").exists() else {}
    run("vapp_shop_library",0,"VAPP_SHOP real independent/local catalog and Theme Studio")
    pins=(config.parent/"virtual-apps.v1").read_bytes()
    assert pins[:8]==b"PLZVAPP3" and struct.unpack_from("<I",pins,8)[0]==63
    assert "columns=6" in (config.parent/"layout.v1").read_text()
    reset("navigation.v1");run("vapp_shop_resume",0,"VAPP_SHOP real independent/local catalog and Theme Studio")
    assert pins==(config.parent/"virtual-apps.v1").read_bytes()
    reset("navigation.v1");reset("layout.v1")
    run("vapp_store_toolbar_assign",0,"loads=0 system=0")
    assert toolbar.read_bytes().startswith(b"PLZTBR04") and toolbar.read_bytes()[record:record+3]==bytes([0,15,27])
    run("vapp_store_toolbar_open",0,"VAPP Store read-only opened")
    run("vapp_studio_toolbar_open",0,"VAPP Theme Studio opened")
    reset("navigation.v1");before_palette=config.read_bytes();layout_before=(config.parent/"layout.v1").read_bytes() if (config.parent/"layout.v1").exists() else None
    run("studio_palette_cancel",0,"STUDIO_PALETTE");assert config.read_bytes()==before_palette
    reset("navigation.v1");run("studio_palette_apply",0,"STUDIO_PALETTE")
    changed_palette=config.read_bytes();assert changed_palette!=before_palette
    # Active style remains unchanged; only confirmed palette bytes change.
    assert changed_palette[:12]==before_palette[:12] and bytes.fromhex("28252400") in changed_palette
    assert ((config.parent/"layout.v1").read_bytes() if (config.parent/"layout.v1").exists() else None)==layout_before
    config.write_bytes(before_palette)
    reset("navigation.v1");run("studio_palette_touch",0,"STUDIO_PALETTE")
    assert config.read_bytes()==changed_palette
    config.write_bytes(before_palette)

    # Local immutable saved palette per style: actual entry, explicit apply, no overwrite or live preview mutation.
    old_toolbar=(config.parent/"toolbar.v1").read_bytes()
    tb=bytearray(b"PLZTBR01"+struct.pack("<I",1))
    for style_id in range(6):tb+=struct.pack("<I",1)+bytes([0,2,27])+bytes(1024)+bytes(7*1027)
    tb+=struct.pack("<I",zlib.crc32(tb));(config.parent/"toolbar.v1").write_bytes(tb)
    for style_id in range(6):
        for mode_name in ("studio_preset_controller","studio_preset_cancel","studio_preset_touch","studio_preset_mouse"):
            reset("navigation.v1")
            preset=config.parent/("plz-palette-preset-%d.v1"%style_id)
            preset.unlink(missing_ok=True)
            orig=bytearray(b"PLZPA001"+struct.pack("<I",style_id)+bytes(144))
            struct.pack_into("<II",orig,12+style_id*24,1,0x123456)
            h=2166136261
            for byte in orig:h=((h^byte)*16777619)&0xffffffff
            orig+=struct.pack("<I",h);config.write_bytes(orig)
            run(mode_name,0,"STUDIO_PRESET verified")
            assert preset.read_bytes()==orig
            result=config.read_bytes()
            if mode_name.endswith("cancel"):assert result!=orig and bytes.fromhex("28252400") in result
            else:assert result==orig
            preset.unlink()
            assert ((config.parent/"layout.v1").read_bytes() if (config.parent/"layout.v1").exists() else None)==layout_before
    config.write_bytes(before_palette)
    (config.parent/"toolbar.v1").write_bytes(old_toolbar)

    # Fixed inbox: real PNG decode, preview/apply/cancel, invalid selection guard and restart on all styles.
    wallcfg=config.parent/"plz-wallpaper-choices.v1"
    wallinbox=config.parent.parent/"themes"/"inbox";wallinbox.mkdir(parents=True,exist_ok=True)
    wallone=wallinbox/"wallpaper-1.png";walltwo=wallinbox/"wallpaper-2.png"
    wallpng=bytes(map(int,re.search(r"png\[\]=\{([^}]+)\}",fixture).group(1).split(",")))
    wallone.write_bytes(wallpng);walltwo.write_bytes(b"invalid image")
    old_toolbar=(config.parent/"toolbar.v1").read_bytes()
    tb=bytearray(b"PLZTBR01"+struct.pack("<I",1))
    for style_id in range(6):tb+=struct.pack("<I",1)+bytes([0,2,27])+bytes(1024)+bytes(7*1027)
    tb+=struct.pack("<I",zlib.crc32(tb));(config.parent/"toolbar.v1").write_bytes(tb)
    for style_id in range(6):
        for mode_name in ("wall_cancel","wall_touch","wall_mouse","wall_apply"):
            reset("navigation.v1");reset("plz-wallpaper-choices.v1")
            orig=bytearray(b"PLZPA001"+struct.pack("<I",style_id)+bytes(144));h=2166136261
            for byte in orig:h=((h^byte)*16777619)&0xffffffff
            orig+=struct.pack("<I",h);config.write_bytes(orig)
            run(mode_name,0,"WALLPAPER_INBOX verified")
            assert config.read_bytes()==orig
            if mode_name=="wall_cancel":assert not wallcfg.exists()
            else:
                wall_expected=b"PLZWAL01"+bytes(1 if i==style_id else 0 for i in range(6));h=2166136261
                for byte in wall_expected:h=((h^byte)*16777619)&0xffffffff
                assert wallcfg.read_bytes()==wall_expected+struct.pack("<I",h)
            assert wallone.read_bytes()==wallpng and walltwo.read_bytes()==b"invalid image"
        reset("navigation.v1");run("wall_resume",0,"WALLPAPER_INBOX verified")
    reset("plz-wallpaper-choices.v1");wallone.unlink();walltwo.unlink();wallinbox.rmdir()
    config.write_bytes(before_palette);(config.parent/"toolbar.v1").write_bytes(old_toolbar)

    # Actual no-controller organization modal on a separate synthetic SD/config.
    for org_mode in ("org_pointer_touch","org_pointer_mouse"):
        with tempfile.TemporaryDirectory(prefix="plz-org-pointer-") as temp_org:
            od=Path(temp_org);oc=od/"sdmc:/switch/Plaza-NX2/config";oc.mkdir(parents=True)
            (od/"sdmc:/switch/test.nro").write_bytes(nro.read_bytes())
            (oc/"tutorial.v1").write_bytes((config.parent/"tutorial.v1").read_bytes())
            tb=bytearray(b"PLZTBR01"+struct.pack("<I",1))
            for st in range(6):
                acts=[0,8,4,3,6,5,2][:3 if st<3 else 7 if st==5 else 5]
                if st==5:acts[0]=7
                tb+=struct.pack("<I",len(acts))
                for k in range(8):tb+=bytes([0,acts[k],27])+bytes(1024) if k<len(acts) else bytes(1027)
            tb+=struct.pack("<I",zlib.crc32(tb));(oc/"toolbar.v1").write_bytes(tb)
            out=subprocess.run([exe],cwd=od,env={**os.environ,"PLZ_GRAPHICS_TEST":org_mode},capture_output=True,text=True,timeout=30)
            assert out.returncode==0 and "ORG_POINTER pages keyboard backspace cancel create verified" in out.stdout,(org_mode,out.returncode,out.stdout,out.stderr)
            assert (od/"sdmc:/switch/test.nro").read_bytes()==nro.read_bytes()
            print(org_mode,out.stdout.strip(),flush=True)
    # Default Home Options: no assigned toolbar shortcut and no controller.
    for options_style in range(8):
        for options_mode in ("home_options_touch","home_options_mouse"):
            with tempfile.TemporaryDirectory(prefix="plz-home-options-") as temp_org:
                od=Path(temp_org);oc=od/"sdmc:/switch/Plaza-NX2/config";oc.mkdir(parents=True)
                (od/"sdmc:/switch/test.nro").write_bytes(nro.read_bytes())
                (oc/"tutorial.v1").write_bytes((config.parent/"tutorial.v1").read_bytes())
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
        rgb=config.read_bytes();style_id=struct.unpack_from("<I",before_palette,8)[0];offset=12+24*style_id
        if rgb_mode.endswith("cancel"):assert rgb==before_palette
        else:
            assert rgb[:offset]==before_palette[:offset] and rgb[offset+8:-4]==before_palette[offset+8:-4]
            mask,color=struct.unpack_from("<II",rgb,offset);assert mask==(struct.unpack_from("<I",before_palette,offset)[0]|1) and color==0x80ff00
        assert ((config.parent/"layout.v1").read_bytes() if (config.parent/"layout.v1").exists() else None)==layout_before
        config.write_bytes(before_palette)

    reset("navigation.v1");run("vapp_search_store",0,"VAPP Store read-only opened")
    reset("navigation.v1");run("vapp_search_studio",0,"VAPP Theme Studio opened")
    after={p.name:p.read_bytes() for p in (config.parent.parent/"addons").rglob("*") if p.is_file()} if (config.parent.parent/"addons").exists() else {}
    assert metadata.read_bytes()==meta and before==after and nro.read_bytes()==original and readonly.read_bytes()==b"synthetic untouched file"
    reset("navigation.v1");reset("toolbar.v1");reset("layout.v1");reset("plz-appearance.v1")
    run("vapp_controller_library",0,"VAPP Controller Manager opened")
    pins=(config.parent/"virtual-apps.v1").read_bytes()
    assert pins[:8]==b"PLZVAPP4" and zlib.crc32(pins[:-4])==struct.unpack_from("<I",pins,len(pins)-4)[0]
    assert (0x504c0008,1,0) in [struct.unpack_from("<III",pins,12+12*j) for j in range(struct.unpack_from("<I",pins,8)[0])]
    reset("navigation.v1");run("vapp_controller_resume",0,"VAPP Controller Manager opened")
    reset("navigation.v1");run("vapp_controller_toolbar_assign",0,"loads=0 system=0")
    assert toolbar.read_bytes().startswith(b"PLZTBR05") and toolbar.read_bytes()[record:record+3]==bytes([0,16,27])
    run("vapp_controller_toolbar_open",0,"VAPP Controller Manager opened")
    reset("navigation.v1");run("vapp_search_controller",0,"VAPP Controller Manager opened")
    reset("navigation.v1");reset("toolbar.v1");reset("layout.v1");reset("plz-appearance.v1")
    run("vapp_updates_library",0,"VAPP Update Center opened")
    pins=(config.parent/"virtual-apps.v1").read_bytes()
    assert pins[:8]==b"PLZVAPP4" and zlib.crc32(pins[:-4])==struct.unpack_from("<I",pins,len(pins)-4)[0]
    assert (0x504c0006,1,0) in [struct.unpack_from("<III",pins,12+12*j) for j in range(struct.unpack_from("<I",pins,8)[0])]
    reset("navigation.v1");run("vapp_updates_resume",0,"VAPP Update Center opened")
    reset("navigation.v1");run("vapp_updates_toolbar_assign",0)
    assert toolbar.read_bytes().startswith(b"PLZTBR06") and toolbar.read_bytes()[record:record+3]==bytes([0,17,27])
    run("vapp_updates_toolbar_open",0,"VAPP Update Center opened")
    reset("navigation.v1");run("vapp_search_updates",0,"VAPP Update Center opened")
    reset("navigation.v1");reset("toolbar.v1");reset("layout.v1");reset("plz-appearance.v1")
    run("vapp_addons_library",0,"VAPP Add-on Manager opened")
    pins=(config.parent/"virtual-apps.v1").read_bytes()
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
    pins=(config.parent/"virtual-apps.v1").read_bytes()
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
    snapshot=config.parent.parent/"steam-library.tsv"
    synthetic="PLZSTEAM1\n2027-01-02T09:00:00Z\n3\n123\tAlpha\n456\tZulu\n789\t日本語\n".encode()
    snapshot.write_bytes(synthetic)
    run("vapp_steam_library",0,"VAPP Steam Library opened")
    pins=(config.parent/"virtual-apps.v1").read_bytes()
    assert pins[:8]==b"PLZVAPP4" and zlib.crc32(pins[:-4])==struct.unpack_from("<I",pins,len(pins)-4)[0]
    assert (0x504c000b,1,0) in [struct.unpack_from("<III",pins,12+12*j) for j in range(struct.unpack_from("<I",pins,8)[0])]
    reset("navigation.v1");run("vapp_steam_resume",0,"VAPP Steam Library opened")
    reset("navigation.v1");run("vapp_steam_toolbar_assign",0)
    assert toolbar.read_bytes().startswith(b"PLZTBR09") and toolbar.read_bytes()[record:record+3]==bytes([0,20,27])
    run("vapp_steam_toolbar_open",0,"VAPP Steam Library opened")
    reset("navigation.v1");run("vapp_search_steam",0,"VAPP Steam Library opened")
    assert snapshot.read_bytes()==synthetic;snapshot.unlink()
    for name in ("plz-library.v1","navigation.v1","virtual-apps.v1","home-placement.v1","toolbar.v1","layout.v1","plz-appearance.v1"):reset(name)
    run("org",0,"loads=0 system=0")
    library=config.parent/"plz-library.v1";assert struct.unpack_from("<I",library.read_bytes(),12)[0]==1
    run("vapp_org_move",0,"VAPP_ORG actual mixed folder move/open/back")
    def virtual_org_record():
        b=(config.parent/"virtual-apps.v1").read_bytes()
        assert b[:8]==b"PLZVAPP4" and zlib.crc32(b[:-4])==struct.unpack_from("<I",b,len(b)-4)[0]
        n=struct.unpack_from("<I",b,8)[0];assert n==11
        return {ident:(flags,folder) for ident,flags,folder in (struct.unpack_from("<III",b,12+12*j) for j in range(n))}
    assert virtual_org_record()[0x504c0001]==(2,1) and b"virtual:music" not in library.read_bytes()
    nav_snapshot=(config.parent/"navigation.v1").read_bytes()
    reset("navigation.v1");run("touch_folder",0,"TOUCH verified press=")
    reset("navigation.v1");(config.parent/"navigation.v1").write_bytes(nav_snapshot)
    # Music was opened within A: restart must restore typed folder and selected app exactly.
    run("vapp_org_resume",0,"VAPP_ORG exact folder restart and remove")
    assert virtual_org_record()[0x504c0001]==(3,0)
    reset("navigation.v1");run("touch_music",0,"MUSIC_SEARCH_TOUCH keyboard=")
    import_audio=d/"sdmc:/Music/Import second.wav"
    with wave.open(str(import_audio),"wb") as w:
        w.setparams((1,2,48000,0,"NONE","not compressed"));w.writeframes(struct.pack("<h",2222)*48000*15)
    import_inbox=config.parent.parent/"playlist-inbox";import_inbox.mkdir()
    (import_inbox/"fixture.m3u8").write_text("Music/Import second.wav\nMusic/Local test.wav\n")
    reset("navigation.v1");run("touch_music_import",0,"MUSIC_IMPORT_TOUCH")
    imported_playlist=(config.parent/"local-playlist.v1").read_bytes()
    assert imported_playlist[:8]==b"PLZLST01" and struct.unpack_from("<III",imported_playlist,8)==(1,1,2)
    assert imported_playlist.find(b"Music/Import second.wav")<imported_playlist.find(b"Music/Local test.wav") and zlib.crc32(imported_playlist[:-4])==struct.unpack_from("<I",imported_playlist,len(imported_playlist)-4)[0]
    reset("local-playlist.v1");import_audio.unlink();(import_inbox/"fixture.m3u8").unlink();import_inbox.rmdir()

    reset("navigation.v1");run("touch_library",0,"TOUCH verified press=")
    # Actual held built-in gesture in explicit manual layout: cancel, controller Undo, touch into same ordinary folder, controller out.
    placement=config.parent/"home-placement.v1"
    manual=b"PLZHOM02"+struct.pack("<II",2,6)+struct.pack("<II",0,0)*5+struct.pack("<II",2,3)
    manual+=struct.pack("<IIII",0,3,0x504c0001,0)+struct.pack("<IIII",1,2,0xfffffffc,0)+struct.pack("<IIII",2,2,1,0)
    placement.write_bytes(manual+struct.pack("<I",zlib.crc32(manual)))
    for drag_mode in ("vapp_drag_cancel","vapp_drag_savefail","vapp_drag_undo","vapp_drag_touch","vapp_drag_out","vapp_drag_mouse","vapp_drag_out"):
        org_file=config.parent/"virtual-apps.v1";prior=org_file.read_bytes();blocked=config.parent/"virtual-apps.v1.tmp"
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
    print("PASS host graphics binding: create/linear/begin failure exits, paired frames, first-launch tutorial persistence, central settings, six scoped reset actions, Cancel and accessibility/controls restart, L/R paging/no style change, DS >4 apps and actual later-page launch, folder create/move/multiselect/open/back and launch, search-to-launch and exact navigation restart (Home page, custom folder, search, auto game folder), rejected launch no navigation write, color cancel/save, known title launch, physical cartridge missing/different/unknown/history blocks with retry/cancel and exact accepted ID, DS manual placement across pages and restart launch, read-only browser and private diagnostics export, Hot Reload outcomes, guarded storage refresh, PCM worker, audio prefs, custom layout, async wallpaper and icon pixels, no style rescan, mouse/Joy-Con/touch double-tap paths and read-only recovery.")
