"""TURN OFF ASW (QUEST LINK) (tools/asw_off.py, beta4.5): the switch, finding OculusDebugToolCLI, the command
file, and never failing a launch. Runs on Linux and Windows."""
import os
import pathlib
import subprocess
import sys
import tempfile

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1] / 'tools'))
import asw_off  # noqa: E402

passed = 0


def check(ok, what):
    global passed
    if not ok:
        print('FAIL:', what)
        sys.exit(1)
    passed += 1


check(asw_off.COMMAND_TEXT == 'server: asw.Off\nexit\n', 'command file text')
check(asw_off.looks_meta('Meta Quest Link'), 'Meta Quest Link is Meta')
check(asw_off.looks_meta('', r'C:\Program Files\Oculus\Support\oculus-runtime\oculus_openxr_64.json'), 'Oculus manifest')
check(not asw_off.looks_meta('Virtual Desktop'), 'Virtual Desktop is not Meta')
check(not asw_off.looks_meta('SteamVR'), 'SteamVR is not Meta')
check(asw_off.looks_meta('oculus'), 'lowercase oculus')
check(asw_off.looks_meta('meta'), 'bare meta matches, same as xr_connect::metaRuntime')
check(asw_off.looks_meta('', 'Meta Horizon/oculus_openxr_64.json'), 'Meta Horizon manifest')
check(not asw_off.looks_meta('VirtualDesktopXR'), 'VirtualDesktopXR is not Meta')

# The switch: on when missing, off only when 0.
check(asw_off.setting_on(''), 'no file: on')
check(asw_off.setting_on('unified_handoff=1\n'), 'no key: on')
check(not asw_off.setting_on('turn_off_asw=0\n'), 'turn_off_asw=0: off')
check(asw_off.setting_on('turn_off_asw=1\r\n'), 'turn_off_asw=1: on')
check(asw_off.setting_on('turn_off_asw=abc\n'), 'bad value: default on')
with tempfile.TemporaryDirectory() as tmp:
    ini = pathlib.Path(tmp) / 'spidy_vr.ini'
    ini.write_bytes(b'\xff\xfet\x00u\x00r\x00n\x00_\x00o\x00f\x00f\x00_\x00a\x00s\x00w\x00=\x000\x00\n\x00')
    check(not asw_off.read_setting(ini), 'UTF-16 ini with turn_off_asw=0')
    check(asw_off.read_setting(pathlib.Path(tmp) / 'missing.ini'), 'missing ini: on')

# Finding the tool: OculusBase, the registry Base, the runtime manifest's folder, Program Files.
env = {'OculusBase': r'D:\Oculus', 'ProgramFiles': r'C:\Program Files'}
bases = asw_off.candidate_bases(r'E:\Meta Horizon\Support\oculus-runtime\oculus_openxr_64.json', env,
                                [r'F:\Oculus'])
check(bases[0] == r'D:\Oculus' and bases[1] == r'F:\Oculus', 'OculusBase then registry Base first')
check(r'E:\Meta Horizon' in bases, 'runtime manifest folder')
check(r'C:\Program Files\Oculus' in bases and r'C:\Program Files\Meta Horizon' in bases, 'Program Files folders')
want = r'F:\Oculus\Support\oculus-diagnostics\OculusDebugToolCLI.exe'
cli, tried = asw_off.find_cli('', {'ProgramFiles': r'C:\Program Files'}, [r'F:\Oculus'],
                              exists=lambda p: p == want)
check(cli == want, 'found through the registry Base')
cli, tried = asw_off.find_cli('', {}, [], exists=lambda p: False)
check(cli is None and len(tried) >= 2, 'not found lists what was tried')

# Running it.
calls = []


def ok_runner(cli, script, timeout):
    calls.append((cli, pathlib.Path(script).read_bytes()))
    return 0, 'server: asw.Off\r\n'


lines, result = asw_off.turn_off_asw('Meta Quest Link', enabled=True, runner=ok_runner,
                                     exists=lambda p: p.endswith('OculusDebugToolCLI.exe'))
check(len(calls) == 1 and calls[0][1].replace(b'\r\n', b'\n') == b'server: asw.Off\nexit\n', 'ran with the command file')
check(calls[0][0].endswith(r'Support\oculus-diagnostics\OculusDebugToolCLI.exe'), 'ran OculusDebugToolCLI.exe')
check('-f' in result and 'exit 0' in result, 'success line names the command')

lines, result = asw_off.turn_off_asw('Meta Quest Link', enabled=False, runner=ok_runner, exists=lambda p: True)
check(len(calls) == 1 and 'off' in result and 'advice only' in result, 'switch off: nothing runs, advice only')

lines, result = asw_off.turn_off_asw('Virtual Desktop', enabled=True, runner=ok_runner, exists=lambda p: True)
check(lines == [] and result is None and len(calls) == 1, 'not Meta: nothing')

lines, result = asw_off.turn_off_asw('Meta Quest Link', enabled=True, runner=ok_runner, exists=lambda p: False,
                                     environ={}, registry_bases=[])
check('was not found' in result and len(calls) == 1, 'missing tool: logged, no run')


def bad_runner(cli, script, timeout):
    return 3, 'error'


lines, result = asw_off.turn_off_asw('Oculus', enabled=True, runner=bad_runner, exists=lambda p: True)
check('failed (exit 3)' in result, 'nonzero exit: logged as failed')


def timeout_runner(cli, script, timeout):
    raise subprocess.TimeoutExpired(cli, timeout)


lines, result = asw_off.turn_off_asw('Oculus', enabled=True, runner=timeout_runner, exists=lambda p: True)
check('did not finish' in result, 'timeout: logged')


def crash_runner(cli, script, timeout):
    raise OSError('access denied')


lines, result = asw_off.turn_off_asw('Oculus', enabled=True, runner=crash_runner, exists=lambda p: True)
check('could not run' in result, 'OS error: logged')

# launch() never raises and writes the result file under %APPDATA%\Spidy.
with tempfile.TemporaryDirectory() as tmp:
    old = os.environ.get('APPDATA')
    os.environ['APPDATA'] = tmp
    try:
        saved = asw_off.turn_off_asw
        def boom(*a, **k):
            raise RuntimeError('boom')
        asw_off.turn_off_asw = boom
        lines = asw_off.launch('Meta Quest Link')
        check(lines and 'failed' in lines[0], 'launch swallows errors')
        asw_off.turn_off_asw = saved
        asw_off.launch('Meta Quest Link')
        check((pathlib.Path(tmp) / 'Spidy' / 'asw-launch.txt').is_file(), 'result file written')
        body = (pathlib.Path(tmp) / 'Spidy' / 'asw-launch.txt').read_text(encoding='utf-8')
        stamp, line = asw_off.parse_result(body)
        check(stamp and stamp.endswith('Z') and line.startswith('ASW:'), 'sidecar has a UTC stamp and the ASW line')
        check(asw_off.result_is_fresh(stamp), 'a just-written result is fresh')
        asw_off.launch('SteamVR')
        check(not (pathlib.Path(tmp) / 'Spidy' / 'asw-launch.txt').exists(), 'no stale result for a non-Meta session')
    finally:
        if old is None:
            os.environ.pop('APPDATA', None)
        else:
            os.environ['APPDATA'] = old


# Sidecar stamp: a missing or old stamp is stale; a current one is fresh.
import datetime
now = datetime.datetime(2026, 12, 4, 19, 40, 0, tzinfo=datetime.timezone.utc)
stamp, line = asw_off.parse_result(asw_off.encode_result('ASW: ran ok', now))
check(stamp == '2026-12-04T19:40:00Z' and line == 'ASW: ran ok', 'encode/parse round-trip')
check(asw_off.result_is_fresh(stamp, now=now), 'same-second stamp is fresh')
check(asw_off.result_is_fresh(stamp, now=now + datetime.timedelta(seconds=599)), 'just inside 10 min is fresh')
check(not asw_off.result_is_fresh(stamp, now=now + datetime.timedelta(seconds=601)), 'just over 10 min is stale')
check(not asw_off.result_is_fresh(None), 'no stamp is stale')
check(not asw_off.result_is_fresh(''), 'empty stamp is stale')
stamp2, line2 = asw_off.parse_result('ASW: ran ok\n')
check(stamp2 is None and line2.startswith('ASW:'), 'legacy unstamped sidecar has no stamp')
check(not asw_off.result_is_fresh(stamp2), 'legacy unstamped sidecar is stale')

print(f'{passed}/{passed} asw-off checks passed')
