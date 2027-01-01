import os, pathlib, re, shutil, subprocess, sys
root = pathlib.Path(__file__).resolve().parent.parent
exe = root / 'Build/x64/Test/WinMergeU.exe'
out = root / 'ci_check/out'; out.mkdir(exist_ok=True); work = out / 'run'; work.mkdir(exist_ok=True)
print('application:', exe, exe.exists())
tests = ['FileCompare.UndoRedoNextToGhostLines', 'FileCompare.Issue3881', 'FileCompare.LastLineEOL', 'FileCompare.Issue2702', 'FileCompare.Issue2702_2', 'FileCompare.Issue2702_3',
         'CommandLineTest.*', 'SyntaxHighlight.*', 'CheckTable.Rows', 'CheckTable.LikeApostrophes', 'CheckTable.DumpQuotedRows', 'CheckTable.TypeBeforeQuote', 'CheckTable.CaretDown', 'CheckUndo.DeleteInGhostLines']
lines = []
for t in tests:
    try:
        p = subprocess.run([str(exe), '--gtest_filter=' + t, '--gtest_color=no'], cwd=work, capture_output=True, timeout=400)
        code, text = p.returncode, (p.stdout + p.stderr).decode('utf-8', 'replace')
    except subprocess.TimeoutExpired as e:
        code, text = 'timeout', ((e.stdout or b'') + (e.stderr or b'')).decode('utf-8', 'replace')
    (out / (re.sub(r'\W', '_', t) + '.log')).write_text(text, encoding='utf-8')
    ok = len(re.findall(r'\[       OK \]', text)); bad = len(set(re.findall(r'\[  FAILED  \] (\w+\.\w+)', text)))
    fails = text.count(': error:') + text.count(': Failure')
    asserts = re.findall(r'^.*(?:Assertion failed|Assertion Failed|subscript out of range|ASSERT).*$', text, re.M)
    lines.append('%-34s exit %-12s passed %d failed %d (checks failed %d, asserts %d)' % (t, code if isinstance(code, str) else hex(code & 0xffffffff), ok, bad, fails, len(asserts)))
    print(lines[-1], flush=True)
    for l in re.findall(r'^.*(?:Failure|error:).*(?:\n.*){0,6}', text, re.M)[:4]: print('     ' + l.replace('\n', '\n     ')[:900])
    for l in list(dict.fromkeys(asserts))[:4]: print('     assert: ' + l[:300])
    print('\n'.join('     ' + l for l in text.splitlines() if l.startswith(('caret:', 'undo:', 'lines '))))
    if 'positions compared' in text: print('     ' + re.search(r'positions compared.*', text)[0])
if (work / 'layout.txt').exists(): shutil.copy(work / 'layout.txt', out / 'layout.txt')
(out / 'summary.txt').write_text('\n'.join(lines) + '\n', encoding='utf-8')
