# Operate a Release build of WinMergeU.exe from outside with the same commands as the menu and the keys
import ctypes, ctypes.wintypes as w, pathlib, re, subprocess, sys, time
exe = pathlib.Path(sys.argv[1]).resolve(); out = pathlib.Path(sys.argv[2]).resolve(); out.mkdir(parents=True, exist_ok=True)
u = ctypes.WinDLL('user32', use_last_error=True)
ENUM = ctypes.WINFUNCTYPE(w.BOOL, w.HWND, w.LPARAM)
u.SendMessageTimeoutW.argtypes = [w.HWND, w.UINT, w.WPARAM, w.LPARAM, w.UINT, w.UINT, ctypes.POINTER(ctypes.c_size_t)]
C = dict(BEGIN=21122, DOWN=21110, RIGHT=21102, END=21118, SELDOWN=21111, DELETE=21000, UNDO=57643, REDO=57644, SAVE=57603)
def text(h):
    b = ctypes.create_unicode_buffer(512); u.GetWindowTextW(h, b, 512); return b.value
def cls(h):
    b = ctypes.create_unicode_buffer(128); u.GetClassNameW(h, b, 128); return b.value
def windows(pid):
    r = []
    def f(h, _):
        p = w.DWORD(); u.GetWindowThreadProcessId(h, ctypes.byref(p))
        if p.value == pid and u.IsWindowVisible(h): r.append(h)
        return True
    u.EnumWindows(ENUM(f), 0); return r
def send(h, msg, a=0, b=0, ms=8000):
    res = ctypes.c_size_t(); return u.SendMessageTimeoutW(h, msg, a, b, 2, ms, ctypes.byref(res))
class GUITHREADINFO(ctypes.Structure):
    _fields_ = [('cbSize', w.DWORD), ('flags', w.DWORD)] + [(n, w.HWND) for n in ('hwndActive', 'hwndFocus', 'hwndCapture', 'hwndMenuOwner', 'hwndMoveSize', 'hwndCaret')] + [('rcCaret', w.RECT)]
def typed(main, chars):   # the characters go to the window that has the focus, like the keys
    g = GUITHREADINFO(); g.cbSize = ctypes.sizeof(g); u.GetGUIThreadInfo(u.GetWindowThreadProcessId(main, None), ctypes.byref(g))
    print('   focus:', cls(g.hwndFocus) if g.hwndFocus else None, end='')
    for c in chars: send(g.hwndFocus, 0x102, ord(c), 1)
def scenario(name, left, right, steps, ext='.txt'):
    d = out / name; d.mkdir(exist_ok=True); l, r = d / ('left' + ext), d / ('right' + ext); l.write_bytes(left.encode()); r.write_bytes(right.encode())
    p = subprocess.Popen([str(exe), '/noprefs', '/e', str(l), str(r)]); main = None
    for _ in range(150):
        time.sleep(0.2)
        m = [h for h in windows(p.pid) if cls(h).startswith('WinMergeWindowClassW')]
        if m and 'left' in text(m[0]): main = m[0]; break
    time.sleep(1.5)
    if not main: print(f'{name}: no window', [(cls(h), text(h)) for h in windows(p.pid)]); p.kill(); return
    done = []
    for s in steps:
        if p.poll() is not None: break
        if s.startswith('TYPE '): typed(main, s[5:])
        else: send(main, 0x111, C[s])
        send(main, 0); time.sleep(0.25); done.append(s)
    time.sleep(1.0); code = p.poll()
    boxes = [(cls(h), text(h)) for h in windows(p.pid) if h != main] if code is None else []
    print(f'{name:34s} ' + (f'ENDED with {code & 0xffffffff:#x} after {done[-1]}' if code is not None else 'running') + f' | left file now {l.read_bytes().decode()!r}' + (f' | other windows {boxes}' if boxes else ''), flush=True)
    if code is None: p.kill()
    p.wait()
L, R = 'aaa\r\nabcdefg', 'aaa\r\nabcdefg\r\nbbb\r\nccc\r\n'
print(exe, 'version', subprocess.run(['powershell', '-c', f"(Get-Item '{exe}').VersionInfo.FileVersion"], capture_output=True, text=True).stdout.strip())
at = lambda n: ['BEGIN', 'DOWN'] + ['RIGHT'] * n
for again in (1, 2):
    scenario(f'type_then_delete_in_ghost_{again}', L, R, ['BEGIN', 'DOWN', 'END', 'TYPE x', 'DOWN', 'DOWN', 'DELETE', 'UNDO', 'UNDO', 'SAVE'])
    scenario(f'type_and_save_{again}', L, R, ['BEGIN', 'DOWN', 'END', 'TYPE x', 'SAVE'])
    scenario(f'type_undo_and_save_{again}', L, R, ['BEGIN', 'DOWN', 'END', 'TYPE x', 'UNDO', 'SAVE'])
    scenario(f'delete_at_the_end_{again}', L, R, ['BEGIN', 'DOWN', 'END', 'DELETE', 'UNDO', 'REDO', 'SAVE'])
# the table compare: rows in the report
q = '1,5" pipe,a\r\n2,6" pipe,b\r\n3,elbow,c\r\n4,7" pipe,d\r\n'
ok = '1,"5"" pipe",a\r\n2,"x\r\ny",b\r\n3,"p,q",c\r\n'
odd = ''.join(f'{i}|Fehler bei "bind{chr(34) if i % 3 else ""}|{i * 7}\r\n' for i in range(1, 38))
for name, a in (('report_quotes_in_values', q), ('report_quoted_values', ok), ('report_like_the_issue', odd)):
    d = out / name; d.mkdir(exist_ok=True); l, r, h = d / 'left.csv', d / 'right.csv', d / 'report.html'; l.write_bytes(a.encode()); r.write_bytes((a + '9,end,z\r\n').encode())
    try: c = subprocess.run([str(exe), '/noprefs', '/minimize', '/noninteractive', '/or', str(h), str(l), str(r)], timeout=90).returncode
    except subprocess.TimeoutExpired: c = 'timeout'
    t = h.read_text(encoding='utf-8', errors='replace') if h.exists() else ''
    rows = re.findall(r'<tr[^>]*>(.*?)</tr>', t, re.S); cells = [[re.sub(r'<[^>]+>|\s+', ' ', x).strip() for x in re.findall(r'<td[^>]*>(.*?)</td>', y, re.S)] for y in rows]
    print(f'{name:34s} exit {c} lines in the file {a.count(chr(10))} rows in the report {len([x for x in cells if x])}', flush=True)
    for x in [x for x in cells if x][:6]: print('      ', x[:8])
