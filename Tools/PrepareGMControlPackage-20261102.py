from pathlib import Path

root=Path(r'F:\srcuf64bit')
source=root/'Tools/PackageGMControlThai-20261101.py'
dest=root/'Tools/PackageGMControlThai-20261102.py'
assert not dest.exists()
text=source.read_text(encoding='utf-8')
changes=[
    ("OUT=ROOT/'GMConsole-Control-Thai-20261101-01'", "OUT=ROOT/'GMConsole-Control-Thai-20261102-01'"),
    ("LOGS=ROOT/'build-logs/GMConsole-Control-Thai-20261101-01/FinalPass'", "LOGS=ROOT/'build-logs/GMConsole-Control-Thai-20261101-01/ReadyFix-20261102'"),
    ('01/11/2026','02/11/2026'),
    ("eventFixtureChecks=195", "eventFixtureChecks=event_checks"),
    ("    subprocess.run([str(Path(__import__('sys').executable))", "    event_checks=json.loads((TESTS/'Event/Results.json').read_text(encoding='utf-8-sig'))['actualSourceFixtureChecks']\n    assert event_checks>195, 'Updated lifecycle fixtures are required'\n    subprocess.run([str(Path(__import__('sys').executable))"),
    ("'Tools/BuildGMControl-20261101.ps1'):", "'Tools/BuildGMControl-20261101.ps1','Tools/PackageGMControlThai-20261102.py',\n              'Tools/IntegrateGMEventLifecycle-20261102.py'):")
]
for before,after in changes:
    assert text.count(before)==1,(before,text.count(before))
    text=text.replace(before,after)
dest.write_text(text,encoding='utf-8')
print('Prepared final Nov2 package script; not executed')
