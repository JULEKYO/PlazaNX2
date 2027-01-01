#!/usr/bin/env python3
"""Host recording-stub lifecycle tests; no native GPU or loader verification."""
from pathlib import Path
import tempfile,subprocess,os,struct,hashlib,re,wave,zlib
root=Path(__file__).resolve().parents[1]
src=["src/platform/switch2_graphics.c","src/app/session.c","src/app/launch.c","src/app/library_view.c","src/app/organization.c","src/app/installed_titles.c","src/app/system_status.c","src/platform/system_switch2.c","src/platform/pointer_switch2.c","src/platform/hot_reload_switch2.c","src/ui/pointer_input.c","src/platform/audio_switch2.c","src/audio/mixer.c","src/audio/music_source.c","src/audio/preferences.c","src/ui/audio_view.c","src/ui/layout_config.c","src/ui/system_view.c","src/platform/installed_ns.c","src/ui/organization_view.c","src/app/update_center.c","src/app/release_check.c","src/app/release_transport.c","src/ui/update_view.c",
     "src/core/library.c","src/discovery/scan.c","src/discovery/nro_metadata.c","src/discovery/nup_metadata.c","src/core/sha256.c","src/ui/menu_view.c",
     "src/ui/appearance.c","src/ui/raster.c","src/ui/background.c","src/ui/icon_decode.c","src/ui/icon_cache.c","src/ui/icon_override.c","tests/native_graphics_stub/stub.c"]
with tempfile.TemporaryDirectory(prefix="plz-graphics-") as tmp:
    d=Path(tmp);exe=d/"graphics"
    subprocess.run(["cc","-pthread",*(["-g","-no-pie","-fsanitize=address,undefined"] if os.environ.get("PLZ_HOST_SANITIZE")=="1" else []),"-D__SWITCH2__","-DPLZ_HOST_RECORDING","-std=c11","-pedantic","-Wall","-Wextra","-Werror",
      *["-I"+str(root/p) for p in ["tests/native_graphics_stub","src/app","src/core","src/discovery","src/ui","src/platform","src/audio"]],
      *[str(root/p) for p in src],"-o",str(exe)],check=True)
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
        out=subprocess.run([exe],cwd=d,env={**os.environ,"PLZ_GRAPHICS_TEST":mode},capture_output=True,text=True,timeout=20)
        assert out.returncode==expected_code,(out.returncode,out.stderr)
        if expected_close is not None:assert expected_close in out.stdout,out.stdout
    run("windowfail",1)
    run("createfail",2)
    run("linearfail",3,"begins=0 ends=0 loads=0")
    run("beginfail",5,"begins=0 ends=0 loads=0")
    run("fullscreen",0,"begins=14 ends=14 loads=0")
    run("fallback",0,"begins=14 ends=14 loads=0")
    run("dock",0,"begins=14 ends=14 loads=0")
    run("themegrid",0,"begins=14 ends=14 loads=0")
    layout_file=config.parent/"layout.v1"
    assert "enabled=1" in layout_file.read_text() and "columns=6" in layout_file.read_text() and "rows=2" in layout_file.read_text()
    config.unlink();layout_file.unlink()
    theme_custom=config.parent.parent/"themes/Custom"
    theme_custom.mkdir(parents=True)
    (theme_custom/"layout.cfg").write_text("version=1\nenabled=1\ncolumns=4\nrows=2\n")
    run("theme_custom",0,"begins=14 ends=14 loads=0")
    assert "enabled=1" in layout_file.read_text() and "columns=4" in layout_file.read_text()
    config.unlink();layout_file.unlink();(theme_custom/"layout.cfg").unlink()

    run("cancel",0,"begins=11 ends=11 loads=0")
    assert config.exists() and struct.unpack_from("<I",config.read_bytes(),8)[0]==0, "L/R theme cycle persists independently of cancelled picker"
    config.unlink()
    theme=config.parent.parent/"themes/Switch2"
    theme.mkdir(parents=True)
    bg=theme/"background.png"
    bg.write_bytes(bytes(map(int,re.search(r"png\[\]=\{([^}]+)\}",fixture).group(1).split(","))))
    original_bg=bg.read_bytes()
    run("background",0,"begins=14 ends=14 loads=0")
    assert bg.read_bytes()==original_bg
    bg.unlink()
    run("normal",0,"begins=11 ends=11 loads=0")
    run("icon",0,"begins=14 ends=14 loads=0")
    icons=config.parent.parent/"icons"
    icons.mkdir()
    def chunk(kind,data):
        return struct.pack(">I",len(data))+kind+data+struct.pack(">I",zlib.crc32(kind+data)&0xffffffff)
    magenta=b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">IIBBBBB",8,8,8,6,0,0,0))+chunk(b"IDAT",zlib.compress((b"\0"+bytes((255,0,255,255))*8)*8))+chunk(b"IEND",b"")
    custom=icons/(hashlib.sha256(b"sdmc:/switch/test.nro").hexdigest()+".png")
    custom.write_bytes(magenta)
    run("customicon",0,"begins=14 ends=14 loads=0")
    assert custom.read_bytes()==magenta
    custom.unlink()

    run("updates",0,"begins=11 ends=11 loads=0")
    assert config.exists()
    saved=config.read_bytes();assert saved.startswith(b"PLZPA001") and struct.unpack_from("<I",saved,8)[0]==1
    run("library",0,"begins=11 ends=11 loads=0")
    lib=config.parent/"plz-library.v1"
    assert lib.exists() and lib.read_bytes().startswith(b"PLZLIB01")
    data=lib.read_bytes()
    assert struct.unpack_from("<III",data,24)==(1,0,1), "real favourite flag persisted"
    run("org",0,"begins=12 ends=12 loads=0")
    data=lib.read_bytes()
    assert struct.unpack_from("<I",data,12)[0]==1, "virtual folder saved through controller"
    # Subsequent NRO handoff tests use an isolated fixture without a user folder.
    lib.unlink(); (lib.parent/(lib.name+".bak")).unlink(missing_ok=True)
    run("launch",0,"begins=7 ends=7 loads=1")
    assert lib.read_bytes().startswith(b"PLZLIB04"), "accepted ordinary NRO request stores recent history"
    run("mouse",0,"begins=6 ends=6 loads=1")
    run("joymouse",0,"begins=6 ends=6 loads=1")
    run("touch",0,"begins=6 ends=6 loads=1")
    run("installed",0,"begins=9 ends=9 loads=0 system=1")
    run("system",0,"begins=11 ends=11 loads=0 system=0")
    music=config.parent.parent/"music.wav"
    with wave.open(str(music),"wb") as w:
        w.setnchannels(2);w.setsampwidth(2);w.setframerate(48000)
        w.writeframes(struct.pack("<hh",1000,-1000)*4096)
    run("audio",0,"begins=11 ends=11 loads=0 system=0")
    prefs=(config.parent/"audio.v1").read_bytes()
    assert prefs.startswith(b"PLZAUD01") and prefs[8]==75
    run("layout",0,"begins=14 ends=14 loads=0")
    layout_saved=(config.parent/"layout.v1").read_text()
    assert "enabled=1" in layout_saved and "columns=6" in layout_saved
    assert config.read_bytes()==saved and hashlib.sha256(nro.read_bytes()).hexdigest()==expected
    before={p.name:p.read_bytes() for p in config.parent.iterdir() if p.is_file()}
    run("recovery",0,"begins=8 ends=8 loads=0")
    assert before=={p.name:p.read_bytes() for p in config.parent.iterdir() if p.is_file()}

    run("hotok",0,"HOT_RELOAD requests=1 home_exit=1")
    run("hotpartial",0,"HOT_RELOAD requests=1 home_exit=1")
    run("hotfail",0,"HOT_RELOAD requests=1 home_exit=0")
    run("hotunsupported",0,"HOT_RELOAD requests=0 home_exit=0")
    run("hotcancel",0,"HOT_RELOAD requests=0 home_exit=0")
    run("hotstuck",0,"HOT_RELOAD requests=1 home_exit=1")
    print("PASS host graphics binding: create/linear/begin failure exits, paired frames, color cancel/save, library browsing/favourite and virtual folder save, actual settings/update/system panel and direct kaiHEN reload success, partial, prehandover failure, unsupported, cancel and timeout recording paths, guarded storage refresh, real PCM worker submission, audio prefs, custom layout persistence, theme background pixels and style switching, mouse/Joy-Con/touch double-tap paths and clean return, read-only L+R recovery, fresh NRO and separately revalidated system title request then cleanup")
