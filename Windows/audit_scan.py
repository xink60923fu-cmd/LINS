"""Read-only, offline project scan. Reports only rule labels and file locations."""
from pathlib import Path
import re,zipfile,collections
rules={
'private':rb'-----BEGIN (?:OPENSSH |RSA |EC |DSA |ENCRYPTED )?PRIVATE KEY-----',
'token':rb'(?:AKIA|ASIA)[A-Z0-9]{16}|gh[pousr]_[A-Za-z0-9]{30,}|github_pat_\w{40,}|sk-[A-Za-z0-9_-]{20,}|AIza[\w-]{32,}|xox[bpars]-[\w-]{12,}|eyJ[\w-]{15,}\.eyJ[\w-]+\.[\w-]{10,}',
'config':rb'(?i)["\x27](?:api[_-]?key|client[_-]?secret|secret[_-]?key|access[_-]?key|password|passwd|authorization|webhook|api[_-]?token|access[_-]?token|pwd)["\x27]\s*:\s*["\x27](?:bearer )?[a-z0-9+_./=-]{12,}["\x27]',
'endpoint':rb'(?i)(?:postgres(?:ql)?|mysql|redis|mongodb(?:\+srv)?|amqp|mssql)://|https?://[^/\s:]{1,60}:[^/\s]{1,80}@|https://(?:hooks\.slack\.com/services/|discord(?:app)?\.com/api/webhooks/)|-----BEGIN CERTIFICATE-----'}
counts=collections.Counter()
def scan(name,data):
    if re.search(r'(?i)(?:^|/)\.env(?:$|\.)|\.(?:p12|pfx|pem|jks|key|crt|cer|kdbx)$',name):print('sensitive-name',name)
    narrow=data.replace(b'\0',b'') if b'\0' in data else data
    for k,r in rules.items():
        if k=='endpoint' and name.endswith('audit_scan.py'):continue  # scanner contains its own URL-detection regex
        # Generic identifiers such as `token = ++caseVersion` are not credentials.
        # Check key/value assignments only in text sources; scan binaries for concrete token formats.
        if k=='config' and not name.lower().endswith(('.py','.inc','.swift','.c','.js','.cjs','.sh','.bat','.html','.h','.yml','.yaml','.md','.txt')):continue
        if re.search(r,narrow) or (narrow!=data and re.search(r,data)):print(k,name)
    if name.endswith(('.py','.inc','.swift','.c','.js','.cjs','.sh','.bat','.html','.h','.yml','.yaml')):counts['sources']+=1
for f in Path('.').rglob('*'):
    if f.is_symlink() or not f.is_file() or f.parts[0] in ('.git','.aws','.agents','.codex','out','__pycache__') or f.suffix=='.pyc':continue
    counts['files']+=1; scan(str(f),f.read_bytes())
    if f.suffix.lower()=='.zip':
        counts['zips']+=1
        with zipfile.ZipFile(f) as z:
            for i in z.infolist():
                if i.file_size>64000000:print('skipped',f,i.filename);continue
                counts['entries']+=1;scan(str(f)+'!'+i.filename,z.read(i))
print(counts)
