"""Compile the actual MenuPick route against mock VM frames from an MSVC x64 shell."""
from pathlib import Path
import subprocess
import tempfile

here = Path(__file__).resolve().parent
source = (here.parents[1]/'native/MenuPick.cpp').read_text(encoding='utf-8')


def section(start, stop):
    return source[source.index(start):source.index(stop, source.index(start))]


# Exclude the runtime install and the resource/metadata preflight. The VM,
# UI and script storage use local test fixtures, including member name lookup.
body = '\n'.join([
    section('using VM =', 'namespace\n{'),
    section('Resume resume{};', 'bool piercingAccessible(const Object &libs, RE::PlayerCharacter *pc, ExtraMenu check)\n{'),
    section('static int takeRequest(', '\n} // namespace bss::menu'),
])
with tempfile.TemporaryDirectory() as tmp:
    Path(tmp,'dispatch.inc').write_text(body,encoding='utf-8')
    subprocess.run(['cl','/std:c++20','/EHsc','/nologo',f'/I{tmp}',str(here/'test_menu_native.cpp')],
                   cwd=tmp,check=True)
    subprocess.run([str(Path(tmp,'test_menu_native.exe'))],cwd=tmp,check=True)
