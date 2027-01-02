#!/usr/bin/env python3
"""Compile actual standalone UI and worker against recording-only SDK doubles."""
from pathlib import Path
import os, subprocess, tempfile

root=Path(__file__).resolve().parents[3]
d=root/'extras/native-https-lab/direct'
with tempfile.TemporaryDirectory(prefix='plz-native-https-ui-') as tmp:
    exe=Path(tmp)/'diagnostic'
    flags=['-g','-no-pie','-fsanitize=address,undefined'] if os.getenv('PLZ_HOST_SANITIZE')=='1' else ['-O2']
    command=['cc',*flags,'-D__SWITCH2__','-DPLZ_DIAGNOSTIC_RECORDING','-std=c11','-Wall','-Wextra','-Werror','-pedantic','-pthread',f'-I{d}/stub',f'-I{d}',f'-I{root}/src/app',*[str(d/p) for p in ('native_release.c','http_release.c','release_diagnostic.c','test_diagnostic.c')],str(root/'src/app/release_check.c'),str(root/'src/app/update_center.c'),*[f'-Wl,--wrap={x}' for x in ('getaddrinfo','freeaddrinfo','socket','fcntl','connect','close')],'-o',str(exe)]
    subprocess.run(command,check=True)
    results={
        'idle': ('Offline. No requests', 'sockets=0 writes=0'),
        'decline': ('Allow one HTTPS metadata check','Offline. No requests','sockets=0 writes=0'),
        'success': ('Plaza-NX2: v2.3 (stable tag)','NX2 BreRun: v2.3 (stable tag)','kaiHEN: v2.3 (stable tag)','sockets=3 writes=3'),
        'certfail': ('failed at TLS handshake','sockets=3 writes=0'),
        'verifyfail': ('failed at TLS verification setup','sockets=3 writes=0'),
        'socketfail': ('Startup failed: Socket initialization','sockets=0 writes=0'),
        'httpfail': ('failed at HTTP response validation','sockets=3 writes=3'),
        'metadatafail': ('failed at Release metadata validation','sockets=3 writes=3'),
        'partial': ('Plaza-NX2: v2.3 (stable tag)','NX2 BreRun: failed at Release metadata validation','kaiHEN: v2.3 (stable tag)'),
        'cancel': ('Cancellation requested','Partial results discarded','sockets=0 writes=0 cancels=1'),
        'cancel_exit': ('Exit requested; retained until worker ends','sockets=0 writes=0 cancels=1'),
        'os_exit': ('sockets=0 writes=0 cancels=1',),
        'console_fail': (),
    }
    for mode,expected in results.items():
        # No network requests are performed: fixture wraps socket/DNS/SSL APIs.
        out=subprocess.run([exe,mode],cwd=tmp,capture_output=True,text=True,timeout=10,check=True).stdout
        assert all(x in out for x in expected),(mode,out)
        assert not (set(Path(tmp).iterdir())-{exe}), 'Unexpected file write by diagnostic'
        if mode not in ('success','partial'):
            assert '(stable tag)' not in out,(mode,out)
        print('PASS diagnostic UI + worker:',mode)
