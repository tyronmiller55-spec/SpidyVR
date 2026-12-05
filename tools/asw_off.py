r"""TURN OFF ASW (QUEST LINK) (ported to 0.8.8-na-beta4.5, settings revision 33; the owner, Dec 4 t168u, ported Dec 5 t78s561/t79u: "turn off ASW by default").

At game launch, when the session's OpenXR runtime is Meta's (Quest Link) and the spidy_vr.ini switch
`turn_off_asw` is on (the default), the session runs Meta's Oculus Debug Tool command-line tool:

    "<Oculus>\\Support\\oculus-diagnostics\\OculusDebugToolCLI.exe" -f <temp>\\spidy-asw-off.txt

with a temporary command file holding

    server: asw.Off
    exit

The command and the -f command-file form are the ones players use to switch ASW off automatically
(r/oculus guide, Jan 2024, https://www.reddit.com/r/oculus/comments/197lxiy/ ; MSFS VR forum, 2021,
https://forums.flightsimulator.com/t/asynchronous-spacewarp-setting-does-not-stick/346260 ; Oculus VR Dash
Manager issue #4). Meta's own Oculus Debug Tool page documents only the window's Service > (PC)
Asynchronous Spacewarp = Disabled (https://developers.meta.com/vr/documentation/native/pc/dg-debug-tool/).
The change lives in the running Oculus service: players report it goes back to Auto when the Oculus app or
service restarts, which is why it runs at every launch.

The result is printed on the start console and written to %APPDATA%\Spidy\asw-launch.txt, where the
stereo module picks it up for spidy-vr-start.log. Nothing here stops a launch:
a missing tool, a failure or a timeout is logged and the beta3s advice stays. The game folder is never
written. Off (`turn_off_asw=0`): nothing runs, exactly beta4b (advice only).
"""
import os
import pathlib
import re
import subprocess
import sys
import tempfile

SETTING_KEY = 'turn_off_asw'
COMMAND_TEXT = 'server: asw.Off\nexit\n'
RESULT_FILE = 'asw-launch.txt'
RESULT_MAX_AGE_S = 600  # stereo module ignores a result older than this (seconds, UTC stamp)
CLI_RELATIVE = pathlib.PureWindowsPath('Support') / 'oculus-diagnostics' / 'OculusDebugToolCLI.exe'
TIMEOUT_S = 10
ADVICE = ('On Meta Quest Link, set Asynchronous Spacewarp to Disabled in Oculus Debug Tool '
          '(Service > (PC) Asynchronous Spacewarp).')


def looks_meta(runtime_name, manifest=''):
    """Same rule as xr_connect::metaRuntime: the name or manifest contains oculus or meta, any case."""
    return bool(re.search(r'oculus|meta', f'{runtime_name or ""} {manifest or ""}', re.I))


def settings_path(environ=None):
    environ = os.environ if environ is None else environ
    appdata = environ.get('APPDATA')
    return pathlib.Path(appdata) / 'Spidy' / 'spidy_vr.ini' if appdata else None


def setting_on(text):
    """turn_off_asw from spidy_vr.ini text; on when the file or the key is missing (the default)."""
    value = None
    for line in (text or '').splitlines():
        key, equals, raw = line.strip().partition('=')
        if equals and key.strip() == SETTING_KEY:
            try:
                value = int(raw.strip())
            except ValueError:
                pass
    return True if value is None else value != 0


def read_setting(path=None):
    path = settings_path() if path is None else path
    if not path:
        return True
    try:
        data = pathlib.Path(path).read_bytes()
    except OSError:
        return True
    if data[:2] == b'\xff\xfe':
        text = data[2:].decode('utf-16-le', errors='replace')
    else:
        text = data.decode('utf-8-sig', errors='replace')
    return setting_on(text)


def _registry_bases():
    if sys.platform != 'win32':
        return []
    try:
        import winreg
    except ImportError:
        return []
    found = []
    for flags in (winreg.KEY_WOW64_32KEY, winreg.KEY_WOW64_64KEY):
        try:
            with winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE, r'SOFTWARE\Oculus VR, LLC\Oculus', 0,
                                winreg.KEY_READ | flags) as key:
                value = winreg.QueryValueEx(key, 'Base')[0]
                if value:
                    found.append(str(value))
        except OSError:
            pass
    return found


def candidate_bases(manifest='', environ=None, registry_bases=None):
    """Oculus install roots to try, most specific first."""
    environ = os.environ if environ is None else environ
    bases = []
    if environ.get('OculusBase'):
        bases.append(environ['OculusBase'])
    bases += _registry_bases() if registry_bases is None else list(registry_bases)
    # The runtime manifest usually sits under the install: <Oculus>\Support\oculus-runtime\*.json
    parts = re.split(r'[\\/]', str(manifest or ''))
    for index, part in enumerate(parts):
        if part.lower() == 'support' and index > 0:
            bases.append('\\'.join(parts[:index]))
            break
    for variable in ('ProgramFiles', 'ProgramW6432', 'ProgramFiles(x86)'):
        if environ.get(variable):
            bases.append(str(pathlib.PureWindowsPath(environ[variable]) / 'Oculus'))
            bases.append(str(pathlib.PureWindowsPath(environ[variable]) / 'Meta Horizon'))
    bases += [r'C:\Program Files\Oculus', r'C:\Program Files\Meta Horizon']
    unique = []
    for base in bases:
        base = str(base).rstrip('\\/')
        if base and base.lower() not in (b.lower() for b in unique):
            unique.append(base)
    return unique


def find_cli(manifest='', environ=None, registry_bases=None, exists=None):
    exists = (lambda p: pathlib.Path(p).is_file()) if exists is None else exists
    tried = []
    for base in candidate_bases(manifest, environ, registry_bases):
        cli = str(pathlib.PureWindowsPath(base) / CLI_RELATIVE)
        tried.append(cli)
        if exists(cli):
            return cli, tried
    return None, tried


def _run(cli, script, timeout):
    flags = getattr(subprocess, 'CREATE_NO_WINDOW', 0)
    done = subprocess.run([cli, '-f', str(script)], stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT, timeout=timeout, creationflags=flags,
                          cwd=str(pathlib.Path(cli).parent))
    return done.returncode, done.stdout.decode('utf-8', errors='replace') if done.stdout else ''


def turn_off_asw(runtime_name, manifest='', enabled=None, runner=None, exists=None,
                 environ=None, registry_bases=None, timeout=TIMEOUT_S):
    """Runs the CLI when it should, and returns (console lines, result line for the start log or None)."""
    if not looks_meta(runtime_name, manifest):
        return [], None
    if enabled is None:
        enabled = read_setting()
    if not enabled:
        line = 'ASW: Turn off ASW (Quest Link) is off; advice only, as beta4b. ' + ADVICE
        return [line], line
    cli, tried = find_cli(manifest, environ, registry_bases, exists)
    if not cli:
        line = ('ASW: OculusDebugToolCLI.exe was not found (looked in: ' + '; '.join(tried) + '). '
                'ASW was not changed. ' + ADVICE)
        return [line], line
    runner = _run if runner is None else runner
    script = None
    try:
        handle, script = tempfile.mkstemp(prefix='spidy-asw-off-', suffix='.txt')
        with os.fdopen(handle, 'w', encoding='utf-8', newline='\r\n') as file:
            file.write(COMMAND_TEXT)
        code, output = runner(cli, script, timeout)
    except subprocess.TimeoutExpired:
        line = f'ASW: {cli} -f <temp script> did not finish within {timeout} s and was stopped. ' + ADVICE
        return [line], line
    except OSError as error:
        line = f'ASW: could not run {cli} ({error}). ASW was not changed. ' + ADVICE
        return [line], line
    finally:
        if script:
            try:
                os.remove(script)
            except OSError:
                pass
    said = ' '.join(output.split())[:300]
    if code == 0:
        line = (f'ASW: ran "{cli}" -f <temp script: server: asw.Off> (exit 0). Meta does not report the '
                'resulting ASW state; if the picture still warps, ' + ADVICE[0].lower() + ADVICE[1:])
    else:
        line = f'ASW: "{cli}" -f <temp script: server: asw.Off> failed (exit {code}). ' + ADVICE
    if said:
        line += f' Tool output: {said}'
    return [line], line


def result_path(environ=None):
    environ = os.environ if environ is None else environ
    appdata = environ.get('APPDATA')
    return pathlib.Path(appdata) / 'Spidy' / RESULT_FILE if appdata else None


def utc_stamp(now=None):
    """UTC YYYY-MM-DDTHH:MM:SSZ, the first line of asw-launch.txt."""
    import datetime
    now = datetime.datetime.now(datetime.timezone.utc) if now is None else now
    return now.strftime('%Y-%m-%dT%H:%M:%SZ')


def parse_result(text):
    """(stamp or None, ASW result line) from a sidecar file's text."""
    if not text:
        return None, ''
    lines = text.replace('\r\n', '\n').replace('\r', '\n').split('\n')
    first = lines[0].strip() if lines else ''
    if len(first) >= 20 and first[4] == '-' and 'T' in first[:20] and first.endswith('Z'):
        rest = '\n'.join(lines[1:]).strip()
        return first, rest
    return None, text.strip()


def result_is_fresh(stamp, now=None, max_age_s=None):
    """True when the UTC stamp is within max_age_s of now. No stamp is stale."""
    import datetime
    if not stamp:
        return False
    max_age_s = RESULT_MAX_AGE_S if max_age_s is None else max_age_s
    now = datetime.datetime.now(datetime.timezone.utc) if now is None else now
    try:
        then = datetime.datetime.strptime(stamp, '%Y-%m-%dT%H:%M:%SZ').replace(tzinfo=datetime.timezone.utc)
    except ValueError:
        return False
    age = (now - then).total_seconds()
    if age < 0:
        return -age <= 60  # small clock skew
    return age <= max_age_s


def encode_result(result, now=None):
    """Sidecar text: UTC stamp, then the ASW: line."""
    return utc_stamp(now) + '\n' + (result or '') + '\n'


def launch(runtime_name, manifest=''):
    """Called by run_game_vr.py after the headset check. Never raises."""
    try:
        lines, result = turn_off_asw(runtime_name, manifest)
    except Exception as error:  # never fail the launch
        lines = [f'ASW: the Turn off ASW step failed ({type(error).__name__}: {error}). ' + ADVICE]
        result = lines[0]
    for line in lines:
        print(line, flush=True)
    path = result_path()
    if path:
        try:
            if result:
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text(encode_result(result), encoding='utf-8')
            else:
                path.unlink(missing_ok=True)  # not a Meta session: no stale line in the start log
        except OSError:
            pass
    return lines
